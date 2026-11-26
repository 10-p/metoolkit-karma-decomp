/* glm_skeletal.c — the recovered MdtSkeletalGlm against the GlmLib.dll code it was recovered from.
 *
 * Built and run by glm_skeletal.sh, i386 only (the oracle is 32-bit MSVC code). Two programs share this file:
 * the oracle object (lab/glmlib/allobj/*.o, GlmLib.dll's bytes, every symbol prefixed glm_) is linked beside the
 * recovered product, and the comparisons below call both on identical inputs.
 *
 *   api        every API function of the revision, from fresh joints, with random arguments: the revision's
 *              fields (0x160-0x193), the header fields Create sets and every getter's result, BIT FOR BIT.
 *   recovered  a chain of bodies held by skeletal joints of every cone and twist option, hard and soft
 *              limits, stepped by the recovered world. Each joint's bclFunction is a SHADOW: it runs GlmLib's
 *              solver function and the recovered one on the same constraint list and compares everything
 *              they write, then leaves GlmLib's rows in place, so the trajectory is the shipped code's and
 *              every call is measured on the state the shipped code would have seen. The row bookkeeping
 *              (counters, Jsize/Jofs/Jbody, the partition counts) must agree exactly, the values within
 *              VALUE_BOUND (below: what MSVC's x87 register allocation leaves).
 *   self       the control: GlmLib's solver against itself through the same shadow. Must read 0.
 *   sdk        the NEGATIVE control, and the measurement behind "one shared implementation": the SDK's
 *              MdtBclAddSkeletal (cosine only) on an SDK joint set up with the same options and angles,
 *              against GlmLib's rows. It must differ past the bound, or this gate could not see the revision.
 *   trajectory informative: each solver alone over the whole run, against GlmLib's (the SDK's for scale).
 *
 * The x87 control word is set to MSVC's (0x027f, 53-bit) for every arm: the shipped code ran under it (the
 * retail game's trace shows 0x027f throughout, analysis/native-work/KARMA-AB-STATE.md in Unreal II's tree).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <Mdt.h>
#include <MdtKea.h>
#include "MdtSkeletalGlm.h"

#define STD __attribute__((stdcall))

/* ---- the oracle: GlmLib.dll's code, its symbols prefixed glm_ (objcopy) ---- */
extern MdtSkeletalGlmID STD glm_MdtSkeletalGlmCreate(MdtWorldID);
extern void STD glm_MdtSkeletalGlmReset(MdtSkeletalGlmID);
extern MdtSkeletalGlmID STD glm_MdtConstraintDCastSkeletalGlm(MdtConstraintID);
extern int STD glm_MdtSkeletalGlmGetConeOption(MdtSkeletalGlmID);
extern int STD glm_MdtSkeletalGlmGetTwistOption(MdtSkeletalGlmID);
#define G(n) extern MeReal STD glm_MdtSkeletalGlmGet##n(MdtSkeletalGlmID);
G(ConePrimaryLimitAngle) G(ConeSecondaryLimitAngle) G(ConeStiffness) G(ConeDamping)
G(TwistLimitAngle) G(TwistStiffness) G(TwistDamping)
#undef G
extern void STD glm_MdtSkeletalGlmSetConeOption(MdtSkeletalGlmID, int);
extern void STD glm_MdtSkeletalGlmSetTwistOption(MdtSkeletalGlmID, int);
#define S(n) extern void STD glm_MdtSkeletalGlmSet##n(MdtSkeletalGlmID, MeReal);
S(ConePrimaryLimitAngle) S(ConeSecondaryLimitAngle) S(ConeStiffness) S(ConeDamping)
S(TwistLimitAngle) S(TwistStiffness) S(TwistDamping)
#undef S
extern void STD glm_MdtBclAddSkeletalGlm(MdtKeaConstraints *, void *, MdtKeaTransformation *, MdtKeaBody **, void *);

#if defined(__i386__) && !defined(KD_GLM_NO_ORACLE)
/* ---- what the oracle calls: stdcall thunks onto the recovered cdecl functions (stack realigned to 16) ---- */
#define PUSH(k) "  pushl " #k "(%ebp)\n"
#define THUNK_HEAD(name, pad) __asm__(".text\n.globl glm_" name "\nglm_" name ":\n" \
    "  pushl %ebp\n  movl %esp, %ebp\n  andl $-16, %esp\n  subl $" pad ", %esp\n"
#define THUNK_TAIL(name, pop) "  call " name "\n  movl %ebp, %esp\n  popl %ebp\n  ret $" pop "\n");
THUNK_HEAD("BaseConstraintCreate", "12") PUSH(8) THUNK_TAIL("BaseConstraintCreate", "4")
THUNK_HEAD("BaseConstraintReset", "12") PUSH(8) THUNK_TAIL("BaseConstraintReset", "4")
THUNK_HEAD("MdtConstraintDisable", "12") PUSH(8) THUNK_TAIL("MdtConstraintDisable", "4")
THUNK_HEAD("MdtConstraintIsEnabled", "12") PUSH(8) THUNK_TAIL("MdtConstraintIsEnabled", "4")
THUNK_HEAD("MdtBclEndConstraint", "8") PUSH(12) PUSH(8) THUNK_TAIL("MdtBclEndConstraint", "8")
THUNK_HEAD("MeQuaternionFromTM", "8") PUSH(12) PUSH(8) THUNK_TAIL("MeQuaternionFromTM", "8")
THUNK_HEAD("_Z27MdtBclAddSphericalRowsWorldP17MdtKeaConstraintsPKfS2_S2_S2_iS2_S2_", "0")
    PUSH(36) PUSH(32) PUSH(28) PUSH(24) PUSH(20) PUSH(16) PUSH(12) PUSH(8)
THUNK_TAIL("_Z27MdtBclAddSphericalRowsWorldP17MdtKeaConstraintsPKfS2_S2_S2_iS2_S2_", "32")
/* MSVC's __CIasin: the argument in ST0, the result in ST0. */
__asm__(".text\n.globl glm__CIasin\nglm__CIasin:\n"
        "  pushl %ebp\n  movl %esp, %ebp\n  andl $-16, %esp\n  subl $16, %esp\n"
        "  fstpl (%esp)\n  call asin\n  movl %ebp, %esp\n  popl %ebp\n  ret\n");
#else
/* Without the oracle (KD_GLM_NO_ORACLE: the LP64 leg of glm_skeletal.sh, at both widths): only `plain` runs, which
   holds the recovered revision's 64-bit trajectory to its own 32-bit one. The oracle's names abort if reached. */
#define NO_ORACLE(r, n, p) r STD n p { abort(); }
NO_ORACLE(MdtSkeletalGlmID, glm_MdtSkeletalGlmCreate, (MdtWorldID w))
NO_ORACLE(void, glm_MdtSkeletalGlmReset, (MdtSkeletalGlmID j))
NO_ORACLE(MdtSkeletalGlmID, glm_MdtConstraintDCastSkeletalGlm, (MdtConstraintID c))
NO_ORACLE(int, glm_MdtSkeletalGlmGetConeOption, (MdtSkeletalGlmID j))
NO_ORACLE(int, glm_MdtSkeletalGlmGetTwistOption, (MdtSkeletalGlmID j))
#define G(n) NO_ORACLE(MeReal, glm_MdtSkeletalGlmGet##n, (MdtSkeletalGlmID j))
G(ConePrimaryLimitAngle) G(ConeSecondaryLimitAngle) G(ConeStiffness) G(ConeDamping)
G(TwistLimitAngle) G(TwistStiffness) G(TwistDamping)
#undef G
NO_ORACLE(void, glm_MdtSkeletalGlmSetConeOption, (MdtSkeletalGlmID j, int o))
NO_ORACLE(void, glm_MdtSkeletalGlmSetTwistOption, (MdtSkeletalGlmID j, int o))
#define S(n) NO_ORACLE(void, glm_MdtSkeletalGlmSet##n, (MdtSkeletalGlmID j, MeReal v))
S(ConePrimaryLimitAngle) S(ConeSecondaryLimitAngle) S(ConeStiffness) S(ConeDamping)
S(TwistLimitAngle) S(TwistStiffness) S(TwistDamping)
#undef S
NO_ORACLE(void, glm_MdtBclAddSkeletalGlm, (MdtKeaConstraints *k, void *c, MdtKeaTransformation *t, MdtKeaBody **b, void *p))
#endif

static void set_cw(unsigned short cw) { __asm__ volatile("fldcw %0" :: "m"(cw)); }

static unsigned rnd_state = 12345;
static unsigned rnd(void) { rnd_state = rnd_state * 1103515245u + 12345u; return rnd_state >> 1; }
static float frand(float lo, float hi) { return lo + (hi - lo) * (float)(rnd() % 1000000) / 1000000.0f; }
static unsigned fbits(float f) { unsigned u; memcpy(&u, &f, 4); return u; }

/* ======================================================================= api */
static int cmp_joint(const char *what, MdtSkeletalGlmID r, MdtSkeletalGlmID o)
{
    int bad = 0;
    if (memcmp((char *)r + 0x160, (char *)o + 0x160, sizeof(MdtSkeletalGlm) - 0x160)) bad++;
    if (r->head.tag != o->head.tag || r->head.maxRows != o->head.maxRows ||
        r->head.setBodyFunc != o->head.setBodyFunc || r->head.setAxisFunc != o->head.setAxisFunc ||
        r->head.flags != o->head.flags) bad++;
    if (bad) {
        printf("  [ DIFF ] api %s:", what);
        for (size_t k = 0x160; k < sizeof(MdtSkeletalGlm); k += 4)
            if (memcmp((char *)r + k, (char *)o + k, 4))
                printf(" +%#zx %08x/%08x", k, *(unsigned *)((char *)r + k), *(unsigned *)((char *)o + k));
        printf("\n");
    }
    return bad;
}

static int api(int n)
{
    MdtWorldID w = MdtWorldCreate(8, 4 * n + 8, 1.0f, 1.0f);
    int bad = 0, checks = 0;
    for (int i = 0; i < n; i++) {
        MdtSkeletalGlmID r = MdtSkeletalGlmCreate(w), o = glm_MdtSkeletalGlmCreate(w);
        if (r->head.bclFunction != (MdtBclAddConstraintFn)MdtBclAddSkeletalGlm ||
            o->head.bclFunction != (MdtBclAddConstraintFn)glm_MdtBclAddSkeletalGlm) {
            printf("  [ DIFF ] api create: bclFunction\n"); bad++;
        }
        bad += cmp_joint("create", r, o); checks++;
        /* angles over two full turns either way, as a caller may pass anything */
        float a = frand(-12.6f, 12.6f), b = frand(-12.6f, 12.6f), c = frand(-12.6f, 12.6f);
        float k[4] = { frand(0, 1e4f), frand(0, 100), (rnd() & 1) ? FLT_MAX : frand(0, 1e6f), frand(0, 10) };
        int co = rnd() % 4, to = rnd() % 3;
        MdtSkeletalGlmSetConePrimaryLimitAngle(r, a);   glm_MdtSkeletalGlmSetConePrimaryLimitAngle(o, a);
        MdtSkeletalGlmSetConeSecondaryLimitAngle(r, b); glm_MdtSkeletalGlmSetConeSecondaryLimitAngle(o, b);
        MdtSkeletalGlmSetTwistLimitAngle(r, c);         glm_MdtSkeletalGlmSetTwistLimitAngle(o, c);
        bad += cmp_joint("angles", r, o); checks++;
        MdtSkeletalGlmSetConeStiffness(r, k[0]);   glm_MdtSkeletalGlmSetConeStiffness(o, k[0]);
        MdtSkeletalGlmSetConeDamping(r, k[1]);     glm_MdtSkeletalGlmSetConeDamping(o, k[1]);
        MdtSkeletalGlmSetTwistStiffness(r, k[2]);  glm_MdtSkeletalGlmSetTwistStiffness(o, k[2]);
        MdtSkeletalGlmSetTwistDamping(r, k[3]);    glm_MdtSkeletalGlmSetTwistDamping(o, k[3]);
        MdtSkeletalGlmSetConeOption(r, co);        glm_MdtSkeletalGlmSetConeOption(o, co);
        MdtSkeletalGlmSetTwistOption(r, to);       glm_MdtSkeletalGlmSetTwistOption(o, to);
        bad += cmp_joint("setters", r, o); checks++;
#define GET(nm) do { float x = MdtSkeletalGlmGet##nm(r), y = glm_MdtSkeletalGlmGet##nm(o); checks++; \
        if (fbits(x) != fbits(y)) { printf("  [ DIFF ] api get%s %.9g / %.9g\n", #nm, x, y); bad++; } } while (0)
        GET(ConePrimaryLimitAngle); GET(ConeSecondaryLimitAngle); GET(TwistLimitAngle);
        GET(ConeStiffness); GET(ConeDamping); GET(TwistStiffness); GET(TwistDamping);
#undef GET
        checks += 2;
        if (MdtSkeletalGlmGetConeOption(r) != glm_MdtSkeletalGlmGetConeOption(o)) { printf("  [ DIFF ] api coneopt\n"); bad++; }
        if (MdtSkeletalGlmGetTwistOption(r) != glm_MdtSkeletalGlmGetTwistOption(o)) { printf("  [ DIFF ] api twistopt\n"); bad++; }
        checks++;
        if ((void *)MdtConstraintDCastSkeletalGlm((MdtConstraintID)r) != (void *)glm_MdtConstraintDCastSkeletalGlm((MdtConstraintID)r)) bad++;
        MdtSkeletalGlmReset(r); glm_MdtSkeletalGlmReset(o);
        bad += cmp_joint("reset", r, o); checks++;
    }
    printf("  api     %d joint(s), %d comparison(s), %d difference(s)\n", n, checks, bad);
    return bad;
}

/* ==================================================================== solver */
/* Everything a constraint's solver function may write: the counters and every array up to its maximum. */
typedef struct { MdtKeaConstraints h; char *buf; size_t n; } Snap;
static size_t arr_bytes(const MdtKeaConstraints *k, int which)
{
    /* As MdtKeaConstraintsCreateFromChunk allocates them: the Jacobian blocks for the rows WITH padding,
       every per-row value for the rows without it (max_rows_inc_padding is larger than those arrays). */
    size_t rows = (size_t)k->max_rows_exc_padding, prow = (size_t)k->max_rows_inc_padding;
    size_t cons = (size_t)k->max_constraints;
    switch (which) {
    case 0: return prow / 4 * sizeof(MdtKeaJBlockPair);
    case 1: case 2: case 3: case 4: case 5: case 7: case 8: return rows * sizeof(MeReal);
    case 6: return cons * sizeof(MdtKeaForcePair);
    case 9: case 10: return cons * sizeof(int);
    case 11: return cons * sizeof(MdtKeaBodyIndexPair);
    default: return (size_t)k->max_partitions * sizeof(int);   /* the per-partition counters EndConstraint moves */
    }
}
static void *arr_ptr(const MdtKeaConstraints *k, int which)
{
    void *p[] = { k->Jstore, k->xi, k->c, k->lo, k->hi, k->lambda, k->force, k->slipfactor, k->xgamma,
                  k->Jsize, k->Jofs, k->Jbody, k->num_rows_exc_padding_partition,
                  k->num_rows_inc_padding_partition, k->num_constraints_partition };
    return p[which];
}
#define NARR 15
static void snap(Snap *s, const MdtKeaConstraints *k)
{
    size_t n = 0;
    for (int i = 0; i < NARR; i++) n += arr_ptr(k, i) ? arr_bytes(k, i) : 0;
    if (s->n < n) { s->buf = realloc(s->buf, n); s->n = n; }
    s->h = *k;
    char *q = s->buf;
    for (int i = 0; i < NARR; i++) if (arr_ptr(k, i)) { memcpy(q, arr_ptr(k, i), arr_bytes(k, i)); q += arr_bytes(k, i); }
}
static void restore(const Snap *s, MdtKeaConstraints *k)
{
    *k = s->h;
    const char *q = s->buf;
    for (int i = 0; i < NARR; i++) if (arr_ptr(k, i)) { memcpy(arr_ptr(k, i), q, arr_bytes(k, i)); q += arr_bytes(k, i); }
}
static int verbose;
/* Words that differ between two snapshots of the same list. The counters, the row bookkeeping (Jsize, Jofs,
   Jbody, the per-partition counts) and the header must agree EXACTLY: they say which rows a constraint added.
   The values (Jacobians, xi, c, lo, hi, ...) are compared in units in the last place. */
static long int_diff;
static unsigned max_ulp;
static unsigned ulps(float x, float y)
{
    int a, b; memcpy(&a, &x, 4); memcpy(&b, &y, 4);
    if (a < 0) a = (int)0x80000000 - a;
    if (b < 0) b = (int)0x80000000 - b;
    long long d = (long long)a - b; if (d < 0) d = -d;
    return d > 0x7fffffff ? 0x7fffffff : (unsigned)d;
}
static long diff(const Snap *a, const Snap *b, double *maxd)
{
    long nd = 0;
    if (memcmp(&a->h, &b->h, sizeof a->h)) { nd++; int_diff++; }
    const char *p = a->buf, *q = b->buf;
    for (int i = 0; i < NARR; i++) {
        size_t bytes = arr_ptr(&a->h, i) ? arr_bytes(&a->h, i) : 0;
        for (size_t o = 0; o + 4 <= bytes; o += 4) {
            if (memcmp(p + o, q + o, 4)) {
                nd++;
                if (verbose > 0) { float x, y; memcpy(&x, p + o, 4); memcpy(&y, q + o, 4); verbose--;
                    printf("    array %d word %zu: %.9g / %.9g (%08x/%08x)\n", i, o / 4, x, y,
                           *(unsigned *)(p + o), *(unsigned *)(q + o)); }
                if (i <= 8 && i != 6 ? 1 : i == 6) {           /* float arrays: rows and forces */
                    float x, y; memcpy(&x, p + o, 4); memcpy(&y, q + o, 4);
                    double d = fabs((double)x - (double)y); if (d > *maxd || d != d) *maxd = d;
                    /* ulp only where a value has a magnitude to be in units of: a near-zero entry is the
                       difference of two near-equal products, and its ulp count says nothing */
                    if (fabsf(x) >= 1e-3f || fabsf(y) >= 1e-3f) { unsigned u = ulps(x, y); if (u > max_ulp) max_ulp = u; }
                } else int_diff++;
            }
        }
        p += bytes; q += bytes;
    }
    return nd;
}

enum { ARM_RECOVERED, ARM_SELF, ARM_SDK };
static int arm;
static long calls, rows_seen, words_diff;
static double max_diff;
static Snap s0, so, sr;
static MdtSkeletalID sdk_twin[64];           /* the SDK joint set up like each revision joint (arm sdk) */
static MdtSkeletalGlmID glm_joint[64];
static int njoint;

static void shadow(MdtKeaConstraints *k, void *c, MdtKeaTransformation *t, MdtKeaBody **b, void *p)
{
    snap(&s0, k);
    glm_MdtBclAddSkeletalGlm(k, c, t, b, p);
    snap(&so, k);
    restore(&s0, k);
    if (arm == ARM_RECOVERED) MdtBclAddSkeletalGlm(k, c, t, b, p);
    else if (arm == ARM_SELF) glm_MdtBclAddSkeletalGlm(k, c, t, b, p);
    else {
        int j = 0;
        while (j < njoint && (void *)glm_joint[j] != c) j++;
        MdtSkeletalID s = sdk_twin[j];
        /* the SDK joint carries the same frames and bodies: copy the header across, its own fields stay */
        memcpy(&s->head, &((MdtSkeletalGlmID)c)->head, sizeof s->head);
        MdtBclAddSkeletal(k, s, t, b, p);
    }
    snap(&sr, k);
    calls++;
    rows_seen += so.h.num_rows_inc_padding - s0.h.num_rows_inc_padding;
    words_diff += diff(&so, &sr, &max_diff);
    restore(&so, k);                          /* the shipped code's rows go on */
}

static void oracle_only(MdtKeaConstraints *k, void *c, MdtKeaTransformation *t, MdtKeaBody **b, void *p)
{
    glm_MdtBclAddSkeletalGlm(k, c, t, b, p);
}

/* The bound on the VALUES. x87 evaluation differs between MSVC and gcc in where a 53-bit intermediate is
   rounded to a float — a register MSVC kept, a sqrtf the recovery's kd_compat.h spells where MSVC's fsqrt
   stayed in the register — and the recovered C cannot reproduce MSVC's register allocation, only its
   arithmetic. Measured (600 steps, 4 scenes, 24,000 calls): 9,616 of the words written differ, by at most
   4.8e-7 on entries of order 1 (184 ulp on a value of 1e-3 or more), and none in the row bookkeeping. The
   SDK's solver on the same joints is off by 1.73. The bound is that measurement with headroom, not a
   tolerance chosen to pass: a wrong formula, a wrong field or a branch taken the other way is orders of
   magnitude past it. */
#ifndef VALUE_BOUND
#define VALUE_BOUND 1e-5
#endif

#define NB 10
static unsigned solver(int steps, unsigned seed, double *out_pos)
{
    rnd_state = seed;
    MdtWorldID w = MdtWorldCreate(64, 256, 1.0f, 1.0f);
    MdtWorldSetGravity(w, 0, 0, -9.81f);
    MdtBodyID b[NB];
    for (int i = 0; i < NB; i++) {
        b[i] = MdtBodyCreate(w); MdtBodyEnable(b[i]);
        MdtBodySetPosition(b[i], 0.5f * i, 0, 10.0f);
        MdtBodySetMass(b[i], 1.0f + 0.2f * (i % 3));
        MdtBodySetLinearVelocity(b[i], frand(-2, 2), frand(-2, 2), frand(-2, 2));
        MdtBodySetAngularVelocity(b[i], frand(-6, 6), frand(-6, 6), frand(-6, 6));
    }
    njoint = 0;
    for (int i = 0; i < NB; i++) {
        if (arm == -4) {                            /* the SDK's joint, the same set-up, as UT2004 makes them */
            int co = i % 4, to = (i / 2) % 3;
            float a = frand(0.1f, 1.4f), a2 = frand(0.1f, 1.4f), tw = frand(0.1f, 1.2f);
            float ks = (i % 3 == 0) ? FLT_MAX : frand(10, 5000), kd = (i % 3 == 0) ? FLT_MAX : frand(0, 50);
            MdtSkeletalID s = MdtSkeletalCreate(w);
            MdtConstraintID c = MdtSkeletalQuaConstraint(s);
            MdtConstraintSetBodies(c, b[i], i ? b[i - 1] : 0);
            MdtConstraintSetPosition(c, 0.5f * i - 0.25f, 0, 10.0f);
            MdtConstraintSetAxes(c, 1, 0, 0, 0, 1, 0);
            MdtSkeletalSetConeOption(s, co); MdtSkeletalSetTwistOption(s, to);
            MdtSkeletalSetConePrimaryLimitAngle(s, a); MdtSkeletalSetConeSecondaryLimitAngle(s, a2);
            MdtSkeletalSetTwistLimitAngle(s, tw);
            MdtSkeletalSetConeStiffness(s, ks); MdtSkeletalSetConeDamping(s, kd);
            MdtSkeletalSetTwistStiffness(s, ks); MdtSkeletalSetTwistDamping(s, kd);
            MdtConstraintEnable(c);
            continue;
        }
        MdtSkeletalGlmID j = MdtSkeletalGlmCreate(w);
        MdtConstraintID c = MdtSkeletalGlmQuaConstraint(j);
        MdtConstraintSetBodies(c, b[i], i ? b[i - 1] : 0);   /* the first one holds the chain to the world */
        MdtConstraintSetPosition(c, 0.5f * i - 0.25f, 0, 10.0f);
        MdtConstraintSetAxes(c, 1, 0, 0, 0, 1, 0);
        int co = i % 4, to = (i / 2) % 3;
        float a = frand(0.1f, 1.4f), a2 = frand(0.1f, 1.4f), tw = frand(0.1f, 1.2f);
        float ks = (i % 3 == 0) ? FLT_MAX : frand(10, 5000), kd = (i % 3 == 0) ? FLT_MAX : frand(0, 50);
        MdtSkeletalGlmSetConeOption(j, co); MdtSkeletalGlmSetTwistOption(j, to);
        MdtSkeletalGlmSetConePrimaryLimitAngle(j, a); MdtSkeletalGlmSetConeSecondaryLimitAngle(j, a2);
        MdtSkeletalGlmSetTwistLimitAngle(j, tw);
        MdtSkeletalGlmSetConeStiffness(j, ks); MdtSkeletalGlmSetConeDamping(j, kd);
        MdtSkeletalGlmSetTwistStiffness(j, ks); MdtSkeletalGlmSetTwistDamping(j, kd);
        if (arm >= 0) j->head.bclFunction = (MdtBclAddConstraintFn)shadow;
        if (arm == -3) j->head.bclFunction = (MdtBclAddConstraintFn)oracle_only;
        if (arm == ARM_SDK) {
            MdtSkeletalID s = MdtSkeletalCreate(w);
            MdtSkeletalSetConeOption(s, co); MdtSkeletalSetTwistOption(s, to);
            MdtSkeletalSetConePrimaryLimitAngle(s, a); MdtSkeletalSetConeSecondaryLimitAngle(s, a2);
            MdtSkeletalSetTwistLimitAngle(s, tw);
            MdtSkeletalSetConeStiffness(s, ks); MdtSkeletalSetConeDamping(s, kd);
            MdtSkeletalSetTwistStiffness(s, ks); MdtSkeletalSetTwistDamping(s, kd);
            sdk_twin[njoint] = s;
        }
        glm_joint[njoint++] = j;
        MdtConstraintEnable(c);
    }
    for (int s = 0; s < steps; s++) MdtWorldStep(w, 1.0f / 60.0f);
    unsigned h = 2166136261u;
    for (int i = 0; i < NB; i++) {
        MeMatrix4Ptr tm = MdtBodyGetTransformPtr(b[i]);
        for (int r = 0; r < 4; r++) for (int q = 0; q < 3; q++) {
            float v = tm[r][q]; unsigned u = fbits(v);
            for (int k = 0; k < 4; k++) { h ^= (u >> (8 * k)) & 0xff; h *= 16777619u; }
        }
        if (out_pos) for (int q = 0; q < 3; q++) out_pos[3 * i + q] = tm[3][q];
    }
    MdtWorldDestroy(w);
    return h;
}

int main(int argc, char **argv)
{
    const char *what = argc > 1 ? argv[1] : "all";
    unsigned short cw = 0x027f;
    if (getenv("KD_GLM_CW")) cw = (unsigned short)strtoul(getenv("KD_GLM_CW"), 0, 0);
    set_cw(cw);
    int steps = getenv("KD_GLM_STEPS") ? atoi(getenv("KD_GLM_STEPS")) : 600;
    int fail = 0;
    if (getenv("KD_GLM_VERBOSE")) verbose = atoi(getenv("KD_GLM_VERBOSE"));
    printf("  x87 control word %#06x, %d step(s)\n", cw, steps);
    if (!strcmp(what, "all") || !strcmp(what, "api"))
        fail |= api(2000) != 0;
    static const char *names[] = { "recovered", "self", "sdk" };
    for (int a = ARM_RECOVERED; a <= ARM_SDK; a++) {
        if (strcmp(what, "all") && strcmp(what, names[a])) continue;
        long tc = 0, tr = 0, tw = 0, ti = 0; double tm = 0; unsigned tu = 0;
        for (unsigned seed = 1; seed <= 4; seed++) {
            arm = a; calls = rows_seen = words_diff = int_diff = 0; max_diff = 0; max_ulp = 0;
            solver(steps, seed, 0);
            tc += calls; tr += rows_seen; tw += words_diff; ti += int_diff;
            if (max_diff > tm) tm = max_diff; if (max_ulp > tu) tu = max_ulp;
        }
        printf("  %-9s %ld solver call(s), %ld row(s): %ld word(s) differ — %ld in the row bookkeeping, "
               "values at most %u ulp (%.3g)\n", names[a], tc, tr, tw, ti, tu, tm);
        if (a == ARM_SDK) fail |= tm <= VALUE_BOUND && ti == 0;  /* the negative control must see the revision */
        else if (a == ARM_SELF) fail |= tw != 0;
        else fail |= ti != 0 || !(tm <= VALUE_BOUND);
    }
    if (!strcmp(what, "plain")) {         /* debugging: the recovered revision alone, one line per scene */
        for (unsigned seed = 1; seed <= 4; seed++) { arm = getenv("KD_GLM_ORACLE") ? -3 : -1; printf("  plain seed %u: %08x\n", seed, solver(steps, seed, 0)); fflush(stdout); }
        return 0;
    }
    if (!strcmp(what, "all") || !strcmp(what, "trajectory")) {
        /* Informative, not a verdict: the whole trajectory with each solver alone, against the shipped one's.
           A ragdoll chain is chaotic, so the last-bit differences above grow; the SDK's solver is the scale. */
        double p0[3 * NB], p1[3 * NB], p2[3 * NB], mr = 0, ms = 0;
        for (unsigned seed = 1; seed <= 4; seed++) {
            arm = ARM_SELF; solver(steps, seed, p0);      /* the shadow runs GlmLib's solver in both halves */
            arm = -1;       solver(steps, seed, p1);      /* the recovered solver alone */
            arm = -4;       solver(steps, seed, p2);      /* the SDK's MdtSkeletal joints, same set-up */
            for (int i = 0; i < 3 * NB; i++) {
                if (fabs(p0[i] - p1[i]) > mr) mr = fabs(p0[i] - p1[i]);
                if (fabs(p0[i] - p2[i]) > ms) ms = fabs(p0[i] - p2[i]);
            }
        }
        printf("  trajectory after %d steps, largest body position difference from GlmLib's solver: recovered %.3g,"
               " the SDK's %.3g\n", steps, mr, ms);
    }
    printf("  -> %s\n", fail ? "FAIL" : "PASS");
    return fail;
}
