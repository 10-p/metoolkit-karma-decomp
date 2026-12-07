/* pair_lp64.c — Unreal II XMP's three vehicle collision pairs (pair_cases.h) through Karma's framework the way
 * XMP's engine calls them, over one seeded case set. Built four times by pair_lp64.sh and compared by
 * pair_compare.py:
 *
 *   ref     MathEngine's SHIPPED i386 archives                     what XMP's DLLs run
 *   c32     the recovered product at i386, SSE math                the 32-bit control
 *   c64     the recovered product at LP64                          native x86-64, Win64, arm64
 *   wasm32  the recovered product as emcc builds it, under node    the web
 *
 * WHY. UT2004 registers Box x Cylinder, Box x Sphere and Cylinder x Sphere and never calls them; XMP's tyres call
 * them (389, 7,609 and 37 times in its census). difftest_pair.c compares each recovered interaction with the
 * shipped one at i386; nothing ran them at 64-bit pointer width, where a field read at its i386 offset (the
 * framework's mScale that McdBoxCylinderIntersect reads, a model's TM) reads something else, or at wasm32, where
 * an indirect call to a function of another type traps — and XMP's farfield calls every one of these through
 * the interaction table (engine KFarfield.cpp KBatchIntersectBucket: `McdFrameworkGetInteractions(...)
 * ->intersectFn`, then `(*fn)(&p, &r)`), as this file does.
 *
 * One line per case, floats as 8-hex-digit bit patterns, `u` for a field the function did not write:
 *
 *   <pair> <category> <index> <input digest> <knife> <ret> <touch> <count> <normal x y z>
 *          { <dims> <separation> <position x y z> <normal x y z> } x count
 *
 * ⚠ A FIELD THE FUNCTION DID NOT WRITE IS NOT A RESULT. Each case runs twice, the result, the contact array and
 * the stack beneath the call filled with two different patterns, and a field that differs between the two runs
 * prints `u` (lineseg_lp64.c does the same). The result normal is written only when the pair overlaps.
 *
 * `knife` says whether the case is a knife edge FOR THIS BUILD, when model2's world origin moves 4 units in the
 * last place along any axis or a row of either model's rotation moves 4 ulps: bit 0, the discrete answer (ret,
 * touch, count, every contact's dims) changes; bit 1, it does not but a value moves by more than 1e-3. That is the
 * shipped library's own resolution; pair_compare.py lets the candidate decide differently from the reference
 * only on bit 0, and differ in a value only on either (difftest_pair.c's KD_JITTER, measured per case).
 *
 * ⚠ THE INPUTS ARE BIT-IDENTICAL IN EVERY BUILD (pair_cases.h says how); the digest proves it per case, and the
 * comparator refuses a case whose digest differs.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MeMath.h"
#include "McdFrame.h"
#include "McdModel.h"
#include "McdGeometry.h"
#include "McdPrimitives.h"
#include "McdSphere.h"
#include "McdBox.h"
#include "McdCylinder.h"
#include "McdConvexMesh.h"
#include "McdAggregate.h"
#include "McdNull.h"
#include "McdInteractions.h"
#include "McdModelPair.h"
#include "pair_cases.h"

#define MAXC 400                  /* the engine hands over 400 contacts at least (KBatchIntersectBucket) */

typedef struct {
    int ret, touch, count;
    float normal[3];
    McdContact c[MAXC];
} Res;

static McdFrameworkID fw;
static McdGeometryID geo[3];      /* a box, a cylinder, a sphere, resized for every case */
static McdModelID model[2];
static MeMatrix4 tm[2];           /* Karma keeps the POINTER */

static unsigned int bits(float f) { unsigned int u; memcpy(&u, &f, 4); return u; }
static int nudge = 4;             /* ulps: the knife edges' input moves (argv[2]) */

static void __attribute__((noinline)) poison_stack(unsigned char v)
{
    volatile unsigned char buf[16384];
    int i;
    for (i = 0; i < (int)sizeof buf; i++) buf[i] = v;
}

static McdContact contacts[MAXC];

static void __attribute__((noinline)) call_once(McdIntersectFn fn, unsigned char pat, Res *out)
{
    McdModelPair pair;
    McdIntersectResult r;
    memset(&pair, 0, sizeof pair);
    pair.model1 = model[0];
    pair.model2 = model[1];
    memset(&r, pat, sizeof r);
    memset(contacts, pat, sizeof contacts);
    r.pair = &pair;
    r.contacts = contacts;
    r.contactMaxCount = MAXC;
    poison_stack(pat);
    out->ret = fn(&pair, &r);
    out->touch = r.touch;
    out->count = r.contactCount;
    memcpy(out->normal, r.normal, sizeof out->normal);
    memcpy(out->c, contacts, sizeof contacts);
}

static unsigned int digest;
static void dg(const void *p, int n)
{
    const unsigned char *c = (const unsigned char *)p;
    int i;
    for (i = 0; i < n; i++) { digest ^= c[i]; digest *= 16777619u; }
}

static void set_shape(int slot, const PcShape *s, float *dims)
{
    McdGeometryID g;
    if (s->kind == PC_BOX) {
        g = geo[0];
        dims[0] = (float)(2 * s->h[0]); dims[1] = (float)(2 * s->h[1]); dims[2] = (float)(2 * s->h[2]);
        McdBoxSetDimensions(g, dims[0], dims[1], dims[2]);
    } else if (s->kind == PC_CYL) {
        g = geo[1];
        dims[0] = (float)s->h[0]; dims[1] = (float)(2 * s->h[1]); dims[2] = 0;
        McdCylinderSetRadius((McdCylinderID)g, dims[0]);
        McdCylinderSetHeight((McdCylinderID)g, dims[1]);
    } else {
        g = geo[2];
        dims[0] = (float)s->h[0]; dims[1] = dims[2] = 0;
        McdSphereSetRadius((McdSphereID)g, dims[0]);
    }
    McdModelSetGeometry(model[slot], g);
}

/* the discrete answer: ret, touch, count and every contact's dims, as a string */
static void signature(const Res *r, char *s, int n)
{
    int k, at = snprintf(s, n, "%d %d %d", r->ret, r->touch, r->count);
    for (k = 0; k < r->count && k < MAXC && at < n - 8; k++)
        at += snprintf(s + at, n - at, " %x", (unsigned)(unsigned short)r->c[k].dims);
}

static float ulps(float x, int k)          /* x moved k units in the last place */
{
    unsigned int u = bits(x);
    if (x == 0.0f) return k > 0 ? 1e-30f : -1e-30f;
    if ((u >> 31) == 0) u += k; else u -= k;
    memcpy(&x, &u, 4);
    return x;
}

static double fdiff(float a, float b) { double d = (double)a - b; return d < 0 ? -d : d; }

/* how far the values of two answers with the same decisions lie apart, contact by contact in their order */
static double moved(const Res *a, const Res *b)
{
    double m = 0;
    int i, j;
    for (j = 0; j < 3; j++) if (fdiff(a->normal[j], b->normal[j]) > m) m = fdiff(a->normal[j], b->normal[j]);
    for (i = 0; i < a->count && i < MAXC; i++) {
        if (fdiff(a->c[i].separation, b->c[i].separation) > m) m = fdiff(a->c[i].separation, b->c[i].separation);
        for (j = 0; j < 3; j++) {
            if (fdiff(a->c[i].position[j], b->c[i].position[j]) > m)
                m = fdiff(a->c[i].position[j], b->c[i].position[j]);
            if (fdiff(a->c[i].normal[j], b->c[i].normal[j]) > m) m = fdiff(a->c[i].normal[j], b->c[i].normal[j]);
        }
    }
    return m;
}

static void run_case(McdIntersectFn fn, int pair, int cat, int idx, double eps)
{
    PcCase pc;
    Res *a = malloc(sizeof *a), *b = malloc(sizeof *b), *p = malloc(sizeof *p);
    float d1[3], d2[3];
    int i, j, k, knife = 0;
    char base[4096], other[4096];

    pc_make(pair, cat, idx, eps, &pc);
    set_shape(0, &pc.s1, d1);
    set_shape(1, &pc.s2, d2);
    memcpy(tm[0], pc.tm1, sizeof tm[0]);
    memcpy(tm[1], pc.tm2, sizeof tm[1]);
    McdModelUpdate(model[0]);
    McdModelUpdate(model[1]);

    digest = 2166136261u;
    dg(&pair, sizeof pair); dg(&cat, sizeof cat); dg(&idx, sizeof idx);
    dg(d1, sizeof d1); dg(d2, sizeof d2); dg(tm[0], sizeof tm[0]); dg(tm[1], sizeof tm[1]);

    call_once(fn, 0x3f, a);
    call_once(fn, 0x41, b);

    /* the knife: model2's origin `nudge` ulps away along each axis, and each row of either model's rotation
       `nudge` ulps away, in both directions (4 by default). Bit 0: a decision moves; bit 1: the decisions hold
       and a value moves by more than pair_compare.py's 1e-3 (Box x Cylinder's cap lying flat on a face: the cap
       polygon's in-plane axes are a normalised cross product of the rounding noise in the relative rotation, so
       which of its points are reported is decided by rounding — and a nudge of the origin alone does not move
       that noise) */
    signature(a, base, sizeof base);
    for (j = 0; j < 9; j++)                /* 0-2 model2's origin, 3-5 model2's rotation rows, 6-8 model1's */
        for (k = -nudge; k <= nudge; k += 2 * nudge) {
            float keep[3];
            int m = j < 6 ? 1 : 0, row = j < 3 ? 3 : j % 3, e;
            memcpy(keep, tm[m][row], sizeof keep);
            if (j < 3) tm[m][3][j] = ulps(keep[j], k);
            else for (e = 0; e < 3; e++) tm[m][row][e] = ulps(keep[e], k);
            McdModelUpdate(model[m]);
            call_once(fn, 0x3f, p);
            signature(p, other, sizeof other);
            if (strcmp(base, other)) knife |= 1;
            else if (moved(a, p) > 1e-3) knife |= 2;
            memcpy(tm[m][row], keep, sizeof keep);
            McdModelUpdate(model[m]);
        }

    printf("%s %d %d %08x %d", pc_pair_name[pair], cat, idx, digest, knife);
    if (a->ret == b->ret) printf(" %d", a->ret); else printf(" u");
    if (a->touch == b->touch) printf(" %d", a->touch); else printf(" u");
    if (a->count == b->count) printf(" %d", a->count); else printf(" u");
    for (j = 0; j < 3; j++)
        if (bits(a->normal[j]) == bits(b->normal[j])) printf(" %08x", bits(a->normal[j])); else printf(" u");
    if (a->count == b->count)
        for (i = 0; i < a->count && i < MAXC; i++) {
            const McdContact *x = &a->c[i], *y = &b->c[i];
            if (x->dims == y->dims) printf(" %04x", (unsigned)(unsigned short)x->dims); else printf(" u");
            if (bits(x->separation) == bits(y->separation)) printf(" %08x", bits(x->separation)); else printf(" u");
            for (j = 0; j < 3; j++)
                if (bits(x->position[j]) == bits(y->position[j])) printf(" %08x", bits(x->position[j]));
                else printf(" u");
            for (j = 0; j < 3; j++)
                if (bits(x->normal[j]) == bits(y->normal[j])) printf(" %08x", bits(x->normal[j]));
                else printf(" u");
        }
    printf("\n");
    free(a); free(b); free(p);
}

int main(int argc, char **argv)
{
    int n = argc > 1 ? atoi(argv[1]) : 2000, pair, cat, i;
    if (argc > 2 && atoi(argv[2]) > 0) nudge = atoi(argv[2]);
    static const int types[PC_NPAIR][2] = {
        { kMcdGeometryTypeBox, kMcdGeometryTypeCylinder },
        { kMcdGeometryTypeBox, kMcdGeometryTypeSphere },
        { kMcdGeometryTypeCylinder, kMcdGeometryTypeSphere },
    };

    /* XMP's framework, in its order (engine-xmp KarmaSupport.cpp, KInitGameKarma) */
    fw = McdInit(3, 400, 600, 1.f);
    McdPrimitivesRegisterTypes(fw);
    McdPrimitivesRegisterInteractions(fw);
    McdAggregateRegisterType(fw);
    McdAggregateRegisterInteractions(fw);
    McdConvexMeshRegisterType(fw);
    McdConvexMeshPrimitivesRegisterInteractions(fw);
    McdConvexMeshConvexMeshRegisterInteraction(fw);
    McdNullRegisterType(fw);

    geo[0] = (McdGeometryID)McdBoxCreate(fw, 1, 1, 1);
    geo[1] = (McdGeometryID)McdCylinderCreate(fw, 0.5f, 0.5f);
    geo[2] = (McdGeometryID)McdSphereCreate(fw, 0.5f);
    for (i = 0; i < 2; i++) {
        model[i] = McdModelCreate(geo[i]);
        MeMatrix4TMMakeIdentity(tm[i]);
        McdModelSetTransformPtr(model[i], tm[i]);
    }
    double eps = (double)McdModelGetContactTolerance(model[0]) + McdModelGetContactTolerance(model[1]);

    printf("# pair_lp64 pointer=%d cases-per-category=%d nudge=%d tolerance=%08x+%08x\n", (int)sizeof(void *), n, nudge,
           bits(McdModelGetContactTolerance(model[0])), bits(McdModelGetContactTolerance(model[1])));
    for (pair = 0; pair < PC_NPAIR; pair++) {
        McdInteractions *it = McdFrameworkGetInteractions(fw, types[pair][0], types[pair][1]);
        McdIntersectFn fn = it ? it->intersectFn : 0;
        printf("# %s types %d x %d intersect %s\n", pc_pair_name[pair], types[pair][0], types[pair][1],
               fn ? "registered" : "MISSING");
        if (!fn) continue;
        for (cat = 0; cat < PC_NCAT; cat++)
            for (i = 0; i < n; i++)
                run_case(fn, pair, cat, i, eps);
    }
    return 0;
}
