/* mcdspace_lp64.c — McdSpace and its axis-sort broadphase (CxSmallSort), driven through every entry point
 * a game that keeps its own McdSpace calls, against MathEngine's SHIPPED library.
 *
 * Built four times by mcdspace_lp64.sh and compared there by float_sentinel_compare.py, as
 * float_sentinel.c is:
 *
 *   ref    MathEngine's SHIPPED i386 archives       — the reference
 *   c32    the recovered product at i386, SSE math   — wasm32's arithmetic and pointer width
 *   c64    the recovered product at LP64             — native x86-64, Win64, arm64 (KD_CC64 for another)
 *   wasm32 the recovered product as emcc builds it   — run under node, where an indirect call to a
 *                                                      function of another type traps
 *
 * UT2004 never enters McdSpace (it has its own broadphase): the execution census reads 0 of its 34
 * functions, so no other gate here creates, fills, queries or destroys a space. A game that uses it —
 * Unreal II's engine and its Golem ragdolls: McdSpaceAxisSortCreate, Insert, Update, Freeze, Remove and
 * Destroy every level, MstBridge's pair walk every step — found four defects in that code, each one a
 * fault: the table's complete-object destructor (a double free in McdSpaceDestroy, every width),
 * CxSmallSort::New marking its free records through the wrong field and CxSmallSort::Remove reading the
 * i386 record stride (LP64), and the line-segment queries and model iterator walking the record list at
 * its i386 size (LP64). ../../proven.txt STRUCTOR-VARIANTS, LP64-CXSMALLSORT-RECORDS.
 *
 * Four spheres of radius 0.5 on the x axis: m0 at 0 and m1 at 0.6 overlap, m2 at 3 and m3 at 3.6
 * overlap. A pair (i, j) is the bit i*4+j of a mask, so a set of pairs is one exact float whatever
 * order the space reports it in.
 *
 * One line per case, floats as 8-hex-digit bit patterns, as float_sentinel.c prints them:
 *
 *   <case> <ret> <defined mask> <v0> ... <v7>
 *
 * Each case runs twice under two stack poison patterns, IN A CHILD PROCESS: a case that faults or aborts
 * (glibc stops a double free) prints `ret = -1000 - signal` with nothing else defined, so the comparator
 * names it and the remaining cases still run. `argv[1]` names one case to run alone, which is how the
 * wasm32 leg runs them (node, one process per case: wasm has no fork, and a trap ends the module).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
#include <unistd.h>
#include <sys/wait.h>
#endif
#include "MeMath.h"
#include "McdFrame.h"
#include "McdModel.h"
#include "McdGeometry.h"
#include "McdPrimitives.h"
#include "McdSphere.h"
#include "McdSpace.h"
#include "McdModelPair.h"
#include "McdModelPairContainer.h"
#include "McdPlane.h"
#include "MdtWorld.h"
#include "MdtBody.h"
#include "MstUniverse.h"
#include "MstUtils.h"
#include "MePool.h"
#include "MstBridge.h"

#define NV 8
#define NM 4

static unsigned int bits(float f) { unsigned int u; memcpy(&u, &f, 4); return u; }

static void __attribute__((noinline)) poison_stack(unsigned char v)
{
    volatile unsigned char buf[16384];
    int i;
    for (i = 0; i < (int)sizeof buf; i++) buf[i] = v;
}

typedef int (*case_fn)(unsigned char pat, float *v);

static void run_here(const char *name, case_fn fn)
{
    float v1[NV], v2[NV];
    int r1, r2, k, mask = 0;
    memset(v1, 0, sizeof v1); memset(v2, 0, sizeof v2);
    poison_stack(0x3f); r1 = fn(0x3f, v1);
    poison_stack(0x41); r2 = fn(0x41, v2);
    if (r1 == r2) mask |= 1;
    for (k = 0; k < NV; k++)
        if (bits(v1[k]) == bits(v2[k])) mask |= 2 << k;
    printf("%s %d %03x", name, r1, mask);
    for (k = 0; k < NV; k++) printf(" %08x", bits(v1[k]));
    printf("\n");
}

static const char *only;          /* argv[1]: run that case alone (the wasm32 leg: one per process) */

static void run(const char *name, case_fn fn)
{
    if (only && strcmp(only, name) != 0)
        return;
#if defined(_WIN32) || defined(__EMSCRIPTEN__)
    run_here(name, fn);
#else
    int st = 0, k;
    pid_t pid;
    fflush(stdout);
    pid = fork();
    if (pid == 0) {
        run_here(name, fn);
        fflush(stdout);
        _exit(0);
    }
    if (pid < 0 || waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 0) {
        printf("%s %d 001", name, -1000 - (WIFSIGNALED(st) ? WTERMSIG(st) : 0));
        for (k = 0; k < NV; k++) printf(" 00000000");
        printf("\n");
    }
#endif
}

static McdFrameworkID fw;
static McdModelID m[NM];
static MeMatrix4 tm[NM];
static const float mx[NM] = { 0.0f, 0.6f, 3.0f, 3.6f };

static int index_of(McdModelID x)
{
    int i;
    for (i = 0; i < NM; i++)
        if (m[i] == x) return i;
    return 15;
}

static float pair_bit(McdModelPair *p)
{
    int a = index_of(p->model1), b = index_of(p->model2), t;
    if (a > b) { t = a; a = b; b = t; }
    return (float)(1 << ((a * 4 + b) & 31));
}

/* every pair the space reports now: hello, staying and goodbye counts and masks into v[at..at+5] */
static void pairs(McdSpaceID s, float *v, int at)
{
    McdSpacePairIterator it;
    McdModelPairContainer *c = McdModelPairContainerCreate(64);
    int k, more;
    for (k = 0; k < 6; k++) v[at + k] = 0;
    McdSpacePairIteratorBegin(s, &it);
    do {
        int n, i;
        McdModelPair **a;
        McdModelPairContainerReset(c);
        more = McdSpaceGetPairs(s, &it, c);
        a = McdModelPairContainerGetHelloArray(c, &n);
        for (i = 0; i < n; i++) { v[at] += 1; v[at + 1] += pair_bit(a[i]); }
        a = McdModelPairContainerGetStayingArray(c, &n);
        for (i = 0; i < n; i++) { v[at + 2] += 1; v[at + 3] += pair_bit(a[i]); }
        a = McdModelPairContainerGetGoodbyeArray(c, &n);
        for (i = 0; i < n; i++) { v[at + 4] += 1; v[at + 5] += pair_bit(a[i]); }
    } while (more);
    McdModelPairContainerDestroy(c);
}

static McdSpaceID filled(void)
{
    McdSpaceID s = McdSpaceAxisSortCreate(fw, McdAllAxes, 16, 32);
    int i;
    for (i = 0; i < NM; i++) {
        McdSpaceInsertModel(s, m[i]);
        McdSpaceUpdateModel(m[i]);
    }
    McdSpaceUpdateAll(s);
    return s;
}

/* last model first, so no removal has a later model to touch: only c_remove_low reaches Remove's second loop */
static void empty(McdSpaceID s)
{
    int i;
    for (i = NM - 1; i >= 0; i--)
        if (McdModelGetSpace(m[i]) == s) McdSpaceRemoveModel(m[i]);
}

/* insert, update, report: the two overlapping pairs say hello, then stay */
static int c_pairs(unsigned char pat, float *v)
{
    McdSpaceID s = filled();
    (void)pat;
    pairs(s, v, 0);
    McdSpaceUpdateAll(s);
    pairs(s, v, 2);
    v[6] = (float)McdSpaceIsChanging(s);
    empty(s);
    return 1;
}

/* remove the LOWER model of an overlapping pair: CxSmallSort::Remove's second loop (the models after it) */
static int c_remove_low(unsigned char pat, float *v)
{
    McdSpaceID s = filled();
    int r;
    (void)pat;
    pairs(s, v, 2);
    r = McdSpaceRemoveModel(m[0]);
    McdSpaceUpdateAll(s);
    pairs(s, v, 0);
    v[6] = (float)(McdModelGetSpace(m[0]) == 0);
    empty(s);
    return r;
}

/* remove the HIGHER model of an overlapping pair: Remove's first loop, the control */
static int c_remove_high(unsigned char pat, float *v)
{
    McdSpaceID s = filled();
    int r;
    (void)pat;
    pairs(s, v, 2);
    r = McdSpaceRemoveModel(m[1]);
    McdSpaceUpdateAll(s);
    pairs(s, v, 0);
    v[6] = (float)(McdModelGetSpace(m[1]) == 0);
    empty(s);
    return r;
}

/* insert, update, freeze, as a level's static model is: then the space must still report its pair */
static int c_freeze(unsigned char pat, float *v)
{
    McdSpaceID s = McdSpaceAxisSortCreate(fw, McdAllAxes, 16, 32);
    int i, r;
    (void)pat;
    for (i = 0; i < NM; i++) {
        McdSpaceInsertModel(s, m[i]);
        McdSpaceUpdateModel(m[i]);
    }
    r = McdSpaceFreezeModel(m[2]);
    McdSpaceUpdateAll(s);
    pairs(s, v, 0);
    v[6] = (float)McdSpaceModelIsFrozen(m[2]);
    r += 2 * McdSpaceUnfreezeModel(m[2]);
    v[7] = (float)McdSpaceModelIsFrozen(m[2]);
    empty(s);
    return r;
}

/* every model the segment along the x axis meets */
static int c_lineseg_all(unsigned char pat, float *v)
{
    McdSpaceID s = filled();
    McdLineSegIntersectResult r[8];
    MeReal o[3] = { -3, 0.1f, 0 }, d[3] = { 6, 0.1f, 0 };
    int n, i;
    memset(r, pat, sizeof r);
    n = McdSpaceGetLineSegIntersections(s, o, d, r, 8);
    v[0] = (float)n;
    v[1] = 0; v[2] = FLT_MAX;
    for (i = 0; i < n && i < 8; i++) {
        v[1] += (float)(1 << index_of(r[i].model));
        if (r[i].distance < v[2]) v[2] = r[i].distance;
    }
    empty(s);
    return n;
}

static int MEAPI accept_all(McdModelID x, void *data) { (void)x; (void)data; return 1; }
static int MEAPI not_m0(McdModelID x, void *data) { (void)data; return x != m[0]; }

static int first_case(unsigned char pat, float *v, int enabled, McdLineSegIntersectEnableCallback cb)
{
    McdSpaceID s = filled();
    McdLineSegIntersectResult r;
    MeReal o[3] = { -3, 0.1f, 0 }, d[3] = { 6, 0.1f, 0 };
    int ret;
    memset(&r, pat, sizeof r);
    ret = enabled ? McdSpaceGetLineSegFirstEnabledIntersection(s, o, d, cb, 0, &r)
                  : McdSpaceGetLineSegFirstIntersection(s, o, d, &r);
    v[0] = r.distance;
    v[1] = (float)index_of(r.model);
    empty(s);
    return ret;
}
static int c_lineseg_first(unsigned char p, float *v) { return first_case(p, v, 0, 0); }
static int c_lineseg_enabled(unsigned char p, float *v) { return first_case(p, v, 1, accept_all); }
static int c_lineseg_not_m0(unsigned char p, float *v) { return first_case(p, v, 1, not_m0); }

/* the model iterator: every model once */
static int c_iterate(unsigned char pat, float *v)
{
    McdSpaceID s = filled();
    McdSpaceModelIterator it;
    McdModelID x;
    (void)pat;
    v[0] = v[1] = 0;
    McdSpaceModelIteratorBegin(s, &it);
    while (McdSpaceGetModel(s, &it, &x)) {
        v[0] += 1;
        v[1] += (float)(1 << index_of(x));
    }
    empty(s);
    return (int)v[0];
}

/* a pair disabled and enabled again */
static int c_enable(unsigned char pat, float *v)
{
    McdSpaceID s = filled();
    int r;
    (void)pat;
    pairs(s, v, 0);
    r = McdSpaceDisablePair(m[2], m[3]);
    v[6] = (float)McdSpacePairIsEnabled(m[2], m[3]);
    McdSpaceUpdateAll(s);
    pairs(s, v, 2);
    r += 2 * McdSpaceEnablePair(m[2], m[3]);
    v[7] = (float)McdSpacePairIsEnabled(m[2], m[3]);
    empty(s);
    return r;
}

/* McdSpaceDestroy, emptied first and with its models still in it (a level change does both) */
static int c_destroy(unsigned char pat, float *v)
{
    McdSpaceID s = filled();
    (void)pat;
    pairs(s, v, 0);
    empty(s);
    McdSpaceDestroy(s);
    s = filled();
    McdSpaceDestroy(s);
    v[6] = 1;
    return 1;
}

/* The life of a level's Karma, as a game that keeps MathEngine's own broadphase and stepper runs it
   (MstUniverse: McdSpaceAxisSortCreate, MstBridgeCreate, MstSetWorldHandlers, MdtWorldCreate): two
   spheres fall onto a plane and onto each other, 60 steps; one leaves the space and the bridge is told
   (its contact group dies through the handler MstSetWorldHandlers installed), its body and model are
   destroyed, 10 more steps; then the universe (McdSpaceDestroy).
   On wasm32 every step makes the calls a cdecl i386 build never type-checks: McdBatchIntersectBucket's
   intersectFn, the destroy callback, the vtable's destructor slot. */
static MeMatrix4 plane_tm;          /* MstFixedModelCreate keeps the POINTER: storage that outlives the call */

static int c_universe(unsigned char pat, float *v)
{
    MstUniverseSizes sz = MstUniverseDefaultSizes;
    MstUniverseID u = MstUniverseCreate(&sz);
    McdFrameworkID f;
    McdModelID a, b;
    MeVector3 p;
    int i;
    (void)pat;
    if (!u) return -1;
    f = MstUniverseGetFramework(u);
    McdPrimitivesRegisterTypes(f);
    McdPrimitivesRegisterInteractions(f);
    MdtWorldSetGravity(MstUniverseGetWorld(u), 0, 0, -9.81f);
    MeMatrix4TMMakeIdentity(plane_tm);
    MstFixedModelCreate(u, (McdGeometryID)McdPlaneCreate(f), plane_tm);
    a = MstModelAndBodyCreate(u, (McdGeometryID)McdSphereCreate(f, 0.5f), 1.0f);
    MdtBodySetPosition(McdModelGetBody(a), 0, 0, 0.55f);
    b = MstModelAndBodyCreate(u, (McdGeometryID)McdSphereCreate(f, 0.5f), 1.0f);
    MdtBodySetPosition(McdModelGetBody(b), 0.1f, 0, 1.7f);
    for (i = 0; i < 60; i++)
        MstUniverseStep(u, 1.0f / 60.0f);
    MdtBodyGetPosition(McdModelGetBody(a), p); v[0] = p[2];
    MdtBodyGetPosition(McdModelGetBody(b), p); v[1] = p[0]; v[2] = p[2];
    /* the teardown Unreal II's engine and Golem do: out of the space, the bridge told (the pair says
       goodbye and its contact group is destroyed), then the body and the model */
    McdSpaceRemoveModel(b);
    MstBridgeUpdateTransitions(MstUniverseGetBridge(u), MstUniverseGetSpace(u), MstUniverseGetWorld(u));
    MdtBodyDestroy(McdModelGetBody(b));
    McdModelDestroy(b);
    for (i = 0; i < 10; i++)
        MstUniverseStep(u, 1.0f / 60.0f);
    MdtBodyGetPosition(McdModelGetBody(a), p); v[3] = p[2];
    MstUniverseDestroy(u);
    v[4] = 1;
    return 1;
}

/* MePoolMallocAPI, whose putStruct frees through MeMemoryAPI.destroy[Aligned] */
static int c_pool_malloc(unsigned char pat, float *v)
{
    MePool pool;
    void *s[3];
    int i;
    (void)pat;
    MePoolMallocAPI.init(&pool, 4, 24, 0);
    for (i = 0; i < 3; i++) s[i] = MePoolMallocAPI.getStruct(&pool);
    v[0] = (float)MePoolMallocAPI.getUsed(&pool);
    for (i = 0; i < 3; i++) MePoolMallocAPI.putStruct(&pool, s[i]);
    v[1] = (float)MePoolMallocAPI.getUsed(&pool);
    MePoolMallocAPI.destroy(&pool);
    return (s[0] != 0) + (s[1] != 0) + (s[2] != 0);
}

int main(int argc, char **argv)
{
    int i;
    only = argc > 1 ? argv[1] : 0;
    fw = McdInit(16, 256, 256, 1);
    McdPrimitivesRegisterTypes(fw);
    McdPrimitivesRegisterInteractions(fw);
    printf("# mcdspace_lp64 pointer=%d\n", (int)sizeof(void *));
    for (i = 0; i < NM; i++) {
        m[i] = McdModelCreate((McdGeometryID)McdSphereCreate(fw, 0.5f));
        MeMatrix4TMMakeIdentity(tm[i]);
        tm[i][3][0] = mx[i];
        McdModelSetTransformPtr(m[i], tm[i]);
        McdModelUpdate(m[i]);
    }
    run("space-pairs", c_pairs);
    run("space-remove-low", c_remove_low);
    run("space-remove-high", c_remove_high);
    run("space-freeze", c_freeze);
    run("space-lineseg-all", c_lineseg_all);
    run("space-lineseg-first", c_lineseg_first);
    run("space-lineseg-enabled", c_lineseg_enabled);
    run("space-lineseg-not-m0", c_lineseg_not_m0);
    run("space-iterate", c_iterate);
    run("space-enable-pair", c_enable);
    run("space-destroy", c_destroy);
    run("universe-life", c_universe);
    run("pool-malloc", c_pool_malloc);
    return 0;
}
