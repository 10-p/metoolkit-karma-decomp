/* ab_joint.c — the recovered joint solvers against MathEngine's own, call by call, inside the scenes XMP's
 * vehicles and ragdolls make (scene_car.c, scene_hinge.c).
 *
 * WHY. substitute_test.sh puts one recovered object into the scene and reads the trajectory. On the two vehicle
 * scenes it reads MdtBcl and MeMath as first differing at the float floor (6.5e-7 at the car's landing, 7e-10
 * on the hinges) and bisect_object.sh narrows each to one function: MdtBclAddCarWheel, MdtBclAddConeLimit,
 * MeQuaternionFromTM, MeQuaternionFiniteRotation. A trajectory cannot say whether such a difference is the last
 * bit of an x87 register (gcc 3.2 and gcc 15 spill at different places) or a wrong term that happens to start
 * small: a suspension's Kp and Kd swapped first differ by 4.8e-7 too. This asks each CALL instead.
 *
 * HOW. The scene runs on MathEngine's SHIPPED library: its world, its solver, its rows drive. ld --wrap routes
 * every call of the functions below (the joints' bclFunction pointers are stored by the shipped MdtCarWheel.o,
 * MdtHinge.o, ... and resolve to __wrap_*) to a shadow that snapshots the constraint list, runs the shipped
 * function, snapshots, restores, runs the RECOVERED one (the product's object, its symbols renamed rec_*),
 * compares every word the two wrote, and puts the shipped rows back. The row bookkeeping (the counters, Jsize,
 * Jofs, Jbody, the per-partition counts) must agree EXACTLY: it says which rows a constraint added. The values
 * are compared absolutely and in units in the last place. The quaternion functions are compared the same way
 * on their four outputs. glm_skeletal.c's solver arm is the same instrument for GlmLib's skeletal joint.
 *
 * `KD_SELFTEST=1` runs the shipped function on both sides: it must read zero, or the snapshot is measuring
 * itself. Output on stderr, one `ab` line per function; the scene's own CSV goes to stdout (discard it).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <Mdt.h>
#include <MdtKea.h>

typedef void (*bcl_fn)(MdtKeaConstraints *, void *, MdtKeaTransformation *, MdtKeaBody **, void *);

/* ---- the constraint list, everything a solver function may write (glm_skeletal.c's) ---- */
typedef struct { MdtKeaConstraints h; char *buf; size_t n; } Snap;
static size_t arr_bytes(const MdtKeaConstraints *k, int which)
{
    size_t rows = (size_t)k->max_rows_exc_padding, prow = (size_t)k->max_rows_inc_padding;
    size_t cons = (size_t)k->max_constraints;
    switch (which) {
    case 0: return prow / 4 * sizeof(MdtKeaJBlockPair);
    case 1: case 2: case 3: case 4: case 5: case 7: case 8: return rows * sizeof(MeReal);
    case 6: return cons * sizeof(MdtKeaForcePair);
    case 9: case 10: return cons * sizeof(int);
    case 11: return cons * sizeof(MdtKeaBodyIndexPair);
    default: return (size_t)k->max_partitions * sizeof(int);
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
    char *q;
    int i;
    for (i = 0; i < NARR; i++) n += arr_ptr(k, i) ? arr_bytes(k, i) : 0;
    if (s->n < n) { s->buf = realloc(s->buf, n); s->n = n; }
    s->h = *k;
    q = s->buf;
    for (i = 0; i < NARR; i++) if (arr_ptr(k, i)) { memcpy(q, arr_ptr(k, i), arr_bytes(k, i)); q += arr_bytes(k, i); }
}
static void restore(const Snap *s, MdtKeaConstraints *k)
{
    const char *q = s->buf;
    int i;
    *k = s->h;
    for (i = 0; i < NARR; i++) if (arr_ptr(k, i)) { memcpy(arr_ptr(k, i), q, arr_bytes(k, i)); q += arr_bytes(k, i); }
}
static unsigned ulps(float x, float y)
{
    int a, b;
    long long d;
    memcpy(&a, &x, 4); memcpy(&b, &y, 4);
    if (a < 0) a = (int)0x80000000 - a;
    if (b < 0) b = (int)0x80000000 - b;
    d = (long long)a - b; if (d < 0) d = -d;
    return d > 0x7fffffff ? 0x7fffffff : (unsigned)d;
}

typedef struct {
    const char *name;
    long calls, rows, words, book;       /* calls, rows added, value words that differ, bookkeeping words */
    double maxd;                         /* largest absolute difference in a value */
    unsigned maxulp;                     /* largest difference in ulps, on values of 1e-3 or more */
} Stat;

static void value_diff(Stat *st, float x, float y)
{
    double d = fabs((double)x - (double)y);
    if (d > st->maxd || d != d) st->maxd = d;
    if (fabsf(x) >= 1e-3f || fabsf(y) >= 1e-3f) { unsigned u = ulps(x, y); if (u > st->maxulp) st->maxulp = u; }
}

static void diff(Stat *st, const Snap *a, const Snap *b)
{
    const char *p = a->buf, *q = b->buf;
    int i;
    if (memcmp(&a->h, &b->h, sizeof a->h)) st->book++;
    for (i = 0; i < NARR; i++) {
        size_t bytes = arr_ptr(&a->h, i) ? arr_bytes(&a->h, i) : 0, o;
        for (o = 0; o + 4 <= bytes; o += 4) {
            if (!memcmp(p + o, q + o, 4)) continue;
            if (i <= 8) {                                /* the float arrays: rows and forces */
                float x, y;
                memcpy(&x, p + o, 4); memcpy(&y, q + o, 4);
                st->words++;
                value_diff(st, x, y);
            } else
                st->book++;
        }
        p += bytes; q += bytes;
    }
}

static int selftest;
static Snap s0, so, sr;

static void shadow(Stat *st, bcl_fn shipped, bcl_fn recovered, MdtKeaConstraints *k, void *c,
                   MdtKeaTransformation *t, MdtKeaBody **b, void *p)
{
    snap(&s0, k);
    shipped(k, c, t, b, p);
    snap(&so, k);
    restore(&s0, k);
    (selftest ? shipped : recovered)(k, c, t, b, p);
    snap(&sr, k);
    st->calls++;
    st->rows += so.h.num_rows_inc_padding - s0.h.num_rows_inc_padding;
    diff(st, &so, &sr);
    restore(&so, k);                                     /* MathEngine's rows go on */
}

#define BCL(NAME, IDX) \
    void __real_##NAME(MdtKeaConstraints *, void *, MdtKeaTransformation *, MdtKeaBody **, void *); \
    void rec_##NAME(MdtKeaConstraints *, void *, MdtKeaTransformation *, MdtKeaBody **, void *); \
    void __wrap_##NAME(MdtKeaConstraints *k, void *c, MdtKeaTransformation *t, MdtKeaBody **b, void *p) \
    { shadow(&stat[IDX], __real_##NAME, rec_##NAME, k, c, t, b, p); }

static Stat stat[] = {
    { "MdtBclAddCarWheel" }, { "MdtBclAddConeLimit" }, { "MdtBclAddHinge" }, { "MdtBclAddBSJoint" },
    { "MdtBclAddContactGroup" }, { "MeQuaternionFromTM" }, { "MeQuaternionFiniteRotation" },
};
BCL(MdtBclAddCarWheel, 0)
BCL(MdtBclAddConeLimit, 1)
BCL(MdtBclAddHinge, 2)
BCL(MdtBclAddBSJoint, 3)
BCL(MdtBclAddContactGroup, 4)

void __real_MeQuaternionFromTM(MeVector4 q, const MeMatrix4 tm);
void rec_MeQuaternionFromTM(MeVector4 q, const MeMatrix4 tm);
void __wrap_MeQuaternionFromTM(MeVector4 q, const MeMatrix4 tm)
{
    MeVector4 r;
    int i, d = 0;
    __real_MeQuaternionFromTM(q, tm);
    if (selftest) __real_MeQuaternionFromTM(r, tm); else rec_MeQuaternionFromTM(r, tm);
    stat[5].calls++;
    for (i = 0; i < 4; i++) if (memcmp(&q[i], &r[i], 4)) { d = 1; value_diff(&stat[5], q[i], r[i]); }
    stat[5].words += d;
}

void __real_MeQuaternionFiniteRotation(MeVector4 q, const MeVector3 w, const MeReal h);
void rec_MeQuaternionFiniteRotation(MeVector4 q, const MeVector3 w, const MeReal h);
void __wrap_MeQuaternionFiniteRotation(MeVector4 q, const MeVector3 w, const MeReal h)
{
    MeVector4 r;
    int i, d = 0;
    memcpy(r, q, sizeof r);
    __real_MeQuaternionFiniteRotation(q, w, h);
    if (selftest) __real_MeQuaternionFiniteRotation(r, w, h); else rec_MeQuaternionFiniteRotation(r, w, h);
    stat[6].calls++;
    for (i = 0; i < 4; i++) if (memcmp(&q[i], &r[i], 4)) { d = 1; value_diff(&stat[6], q[i], r[i]); }
    stat[6].words += d;
}

int kd_scene_main(int argc, char **argv);

int main(int argc, char **argv)
{
    unsigned i;
    int rc;
    selftest = getenv("KD_SELFTEST") && *getenv("KD_SELFTEST") == '1';
    rc = kd_scene_main(argc, argv);
    for (i = 0; i < sizeof stat / sizeof stat[0]; i++) {
        if (!stat[i].calls) continue;
        if (i < 5)
            fprintf(stderr, "ab %-28s %7ld calls %8ld rows  values differing %6ld  max %.2e (%u ulp)  "
                    "bookkeeping %ld\n", stat[i].name, stat[i].calls, stat[i].rows, stat[i].words,
                    stat[i].maxd, stat[i].maxulp, stat[i].book);
        else
            fprintf(stderr, "ab %-28s %7ld calls  results differing %6ld  max %.2e (%u ulp)\n", stat[i].name,
                    stat[i].calls, stat[i].words, stat[i].maxd, stat[i].maxulp);
    }
    return rc;
}
