/* pair_cases.h — the case set for Unreal II XMP's three vehicle collision pairs, ONE generator shared by
 * difftest_pair.c (each recovered interaction against the shipped one, i386, 200,000 cases) and pair_lp64.c
 * (the whole product at i386, LP64 and wasm32 against the shipped library and against its 32-bit control).
 *
 *   McdBoxCylinderIntersect     model1 a box,      model2 a cylinder    (registered as types 2 x 4)
 *   McdBoxSphereIntersect       model1 a box,      model2 a sphere      (2 x 1)
 *   McdCylinderSphereIntersect  model1 a cylinder, model2 a sphere      (4 x 1)
 *
 * WHY. XMP's census (a KCar Raptor, Juggernaut and Harbinger driven in XMP-Garden and XMP-Sirocco, 2026-12-06)
 * enters these three 389, 7,609 and 37 times — tyres against chassis, crates and each other — and no UT2004
 * run, scene or gate of this repository had executed any of them but their registration.
 *
 * THE SHAPES are the game's, in Karma units (50 Unreal units each). XMP makes them from a static mesh's
 * FKAggregateGeom (engine KUtils.cpp: McdBoxCreate, McdCylinderCreate, McdSphereCreate) and from Golem's
 * ragdoll solids (GlmRagdoll.cpp: sphere, cylinder, box):
 *   box       a chassis (the Raptor's is about 6 x 3.2 x 1.2), a crate (0.6-2.6 on a side) or a slab (a ramp,
 *             a plate: 0.04-0.3 thick)
 *   cylinder  a tyre (the Raptor's: radius 0.68, 34 Unreal units; 0.45-1.25, 0.3-1.0 wide) or a ragdoll limb
 *             (radius 0.06-0.25, 0.4-1.6 long)
 *   sphere    a tyre (0.45-1.25), a head or a hand (0.08-0.3), a boulder (1.25-2.5)
 * The world frame of model1 is near the origin, at the scale of an XMP map (around XMP-Garden's vehicle bay,
 * 642.8 85.0 -8.8 Karma units, upright with a random yaw: f32 spacing there is 6e-5), or far out at random.
 *
 * SIX CATEGORIES, a case's index modulo six in difftest_pair.c:
 *   scatter    random orientations and positions across both bounding spheres: every regime, in proportion
 *   resting    model2 on a face (box) or on the cap or side (cylinder) of model1, within +-2 contact
 *              tolerances of touching: a tyre rolling on a crate or a chassis, lying flat on one, cambered
 *              onto its rim; the regime a game spends its contacts in
 *   deep       deep penetration: along a face normal up to 0.8 of the smaller shape, or model2's centre inside
 *              model1 (the inside branches: the box's nearest face, the cylinder's face-or-side choice)
 *   near-miss  just outside the tolerance (up to 0.05 of the shape beyond it), and straddling it: the gap at
 *              (1 + k/1024) contact tolerances, k in -16..16
 *   edge       along a direction inside an edge's or a vertex's normal cone: a sphere on a box edge or
 *              corner, a tyre's rim on a box edge, a sphere on a cylinder's rim; touching, overlapping and
 *              beyond
 *   grid       EXACT ties: axis-aligned orientations (rows of 0 and +-1), sizes on a 1/32 grid, positions on
 *              a 1/64 grid, the world origin snapped to it, a point of contact on an edge or a corner or at a
 *              face's centre, a box that is a cube with model2 at its centre: where two features are exactly
 *              as near and the classification (`dims`) is a tie-break, which is the input KD_GRID showed the
 *              random tier never reaches (test/README.md)
 *
 * HOW A GAP IS EXACT, whatever the shapes. A direction d in model1's frame; model1's support point x1 along d
 * (a point of model1 furthest along d) and model2's x2 along -d; model2 placed so that x2 = x1 + g d. The plane
 * through x1 normal to d then separates the two by exactly g when g > 0, so they are g apart (they touch at
 * g = 0); g < 0 overlaps them by -g along d. Where a support set is a face or an edge (a component of d
 * exactly zero in that shape's frame) a point of it is drawn, so a resting tyre's line of contact lies
 * anywhere on the face. The only error is the float rounding of the two transforms and of Karma's own
 * arithmetic: 1e-7 near the origin, 6e-5 at the bay.
 *
 * ⚠ BIT-IDENTICAL INPUTS IN EVERY BUILD OF pair_lp64.c: integer draws times 2^-24, IEEE + - * / and sqrt only
 * (no trigonometry: angles come from rejection sampling), ONE DRAW PER STATEMENT (C leaves the order of a
 * call's arguments unspecified and x86 and aarch64 gcc differ; lineseg_lp64.c), and the harness compiled with
 * SSE scalar math and -ffp-contract=off at every width. Each case draws from its own stream, seeded from
 * (pair, category, index), so a triple names the same configuration whatever the case count.
 */
#ifndef PAIR_CASES_H
#define PAIR_CASES_H

#include <math.h>
#include <string.h>

enum { PC_BOXCYL, PC_BOXSPHERE, PC_CYLSPHERE, PC_NPAIR };
enum { PC_SCATTER, PC_REST, PC_DEEP, PC_NEAR, PC_EDGE, PC_GRID, PC_NCAT };
static const char *const pc_pair_name[PC_NPAIR] = { "box-cylinder", "box-sphere", "cylinder-sphere" };
static const char *const pc_cat_name[PC_NCAT] = { "scatter", "resting", "deep", "near-miss", "edge", "grid" };

enum { PC_BOX, PC_CYL, PC_SPHERE };

typedef struct {
    int kind;          /* PC_BOX, PC_CYL, PC_SPHERE */
    double h[3];       /* box: half extents; cylinder: radius, half-height; sphere: radius. Float values. */
} PcShape;

typedef struct {
    PcShape s1, s2;
    float tm1[4][4], tm2[4][4];  /* Karma's TMs: rows 0-2 the local axes in world space, row 3 the origin */
    double gap;        /* the gap it was built with along its direction (0 where none was set) */
    int sub;           /* which construction of the category made it */
} PcCase;

/* ---- deterministic numbers ------------------------------------------------------------------------ */

static unsigned int pc_rs;
static unsigned int pc_next(void) { pc_rs ^= pc_rs << 13; pc_rs ^= pc_rs >> 17; pc_rs ^= pc_rs << 5; return pc_rs; }
static double pc_u01(void) { return (double)(pc_next() >> 8) * (1.0 / 16777216.0); }
static double pc_uab(double a, double b) { return a + (b - a) * pc_u01(); }
static int pc_int(int n) { return (int)(pc_next() % (unsigned int)n); }
static double pc_sign(void) { return (pc_next() & 1) ? 1.0 : -1.0; }
static double pc_f(double x) { return (double)(float)x; }                  /* what Karma will hold */
static double pc_snap(double x, double q) { return floor(x / q + 0.5) * q; }   /* to a grid of q */

static void pc_seed(int pair, int cat, int idx)
{
    pc_rs = 2166136261u;
    pc_rs = (pc_rs ^ (unsigned int)pair) * 16777619u;
    pc_rs = (pc_rs ^ (unsigned int)cat) * 16777619u;
    pc_rs = (pc_rs ^ (unsigned int)idx) * 16777619u;
    pc_rs ^= pc_rs >> 15;
    pc_rs |= 1;
}

/* ---- vectors and rotations (rows: the local axes in the parent frame) ------------------------------ */

static double pc_dot(const double *a, const double *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void pc_scale_to_unit(double *v)
{
    double n = sqrt(pc_dot(v, v));
    v[0] /= n; v[1] /= n; v[2] /= n;
}
static void pc_cross(double *o, const double *a, const double *b)
{
    o[0] = a[1] * b[2] - a[2] * b[1];
    o[1] = a[2] * b[0] - a[0] * b[2];
    o[2] = a[0] * b[1] - a[1] * b[0];
}
static void pc_unit(double *v)                 /* a uniform direction, by rejection */
{
    for (;;) {
        double x = pc_uab(-1, 1);
        double y = pc_uab(-1, 1);
        double z = pc_uab(-1, 1);
        double q = x * x + y * y + z * z;
        if (q > 0.01 && q <= 1.0) { v[0] = x; v[1] = y; v[2] = z; pc_scale_to_unit(v); return; }
    }
}
static void pc_unit2(double *c, double *s)     /* a uniform direction in a plane */
{
    for (;;) {
        double x = pc_uab(-1, 1);
        double y = pc_uab(-1, 1);
        double q = x * x + y * y;
        if (q > 0.01 && q <= 1.0) { q = sqrt(q); *c = x / q; *s = y / q; return; }
    }
}
static void pc_ident(double R[3][3])
{
    memset(R, 0, 9 * sizeof(double));
    R[0][0] = R[1][1] = R[2][2] = 1;
}
static void pc_rot_random(double R[3][3])      /* from a uniform unit quaternion */
{
    double q[4], n;
    for (;;) {
        q[0] = pc_uab(-1, 1);
        q[1] = pc_uab(-1, 1);
        q[2] = pc_uab(-1, 1);
        q[3] = pc_uab(-1, 1);
        n = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
        if (n > 0.05 && n <= 1.0) break;
    }
    n = sqrt(n);
    double w = q[0] / n, x = q[1] / n, y = q[2] / n, z = q[3] / n;
    R[0][0] = 1 - 2 * (y * y + z * z); R[0][1] = 2 * (x * y + w * z);     R[0][2] = 2 * (x * z - w * y);
    R[1][0] = 2 * (x * y - w * z);     R[1][1] = 1 - 2 * (x * x + z * z); R[1][2] = 2 * (y * z + w * x);
    R[2][0] = 2 * (x * z + w * y);     R[2][1] = 2 * (y * z - w * x);     R[2][2] = 1 - 2 * (x * x + y * y);
}
static void pc_rot_axis(double R[3][3])        /* one of the 24 proper rotations with entries 0 and +-1 */
{
    static const int perms[6][3] = { {0,1,2}, {1,2,0}, {2,0,1}, {0,2,1}, {2,1,0}, {1,0,2} };
    static const int parity[6] = { 1, 1, 1, -1, -1, -1 };
    int p = pc_int(6), i, j;
    double s0 = pc_sign();
    double s1 = pc_sign();
    double sg[3] = { s0, s1, parity[p] * s0 * s1 };     /* det +1: a reflection is not a rotation */
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) R[i][j] = 0;
        R[i][perms[p][i]] = sg[i];
    }
}
/* Row 2 is w (unit), rows 0 and 1 a random right-handed pair perpendicular to it: a cylinder whose axis is w,
   at a random roll about it. A component of w that is exactly 0 stays exactly 0 in row 2. */
static void pc_rot_from_axis(double R[3][3], const double *w)
{
    double r[3], u[3], v[3];
    for (;;) {
        pc_unit(r);
        double k = pc_dot(r, w);
        u[0] = r[0] - k * w[0]; u[1] = r[1] - k * w[1]; u[2] = r[2] - k * w[2];
        if (pc_dot(u, u) > 0.05) break;
    }
    pc_scale_to_unit(u);
    pc_cross(v, w, u);
    memcpy(R[0], u, sizeof u); memcpy(R[1], v, sizeof v); memcpy(R[2], w, 3 * sizeof(double));
}

/* ---- the shapes ----------------------------------------------------------------------------------- */

static void pc_box(PcShape *s, int grid)
{
    int kind = pc_int(10), i;
    s->kind = PC_BOX;
    if (kind < 4) {                        /* a chassis */
        s->h[0] = pc_uab(1.5, 5.0);
        s->h[1] = pc_uab(0.8, 2.5);
        s->h[2] = pc_uab(0.3, 1.25);
    } else if (kind < 8) {                 /* a crate */
        double e = pc_uab(0.3, 1.3);
        for (i = 0; i < 3; i++) s->h[i] = e * pc_uab(0.8, 1.25);
    } else {                               /* a slab: a ramp, a plate */
        int thin = pc_int(3);
        for (i = 0; i < 3; i++) s->h[i] = pc_uab(0.5, 3.0);
        s->h[thin] = pc_uab(0.02, 0.15);
    }
    if (grid) {
        if (pc_int(4) == 0) s->h[1] = s->h[2] = s->h[0];      /* a cube: ties between axes */
        for (i = 0; i < 3; i++) { s->h[i] = pc_snap(s->h[i], 1.0 / 32); if (s->h[i] < 1.0 / 32) s->h[i] = 1.0 / 32; }
    }
    for (i = 0; i < 3; i++) s->h[i] = pc_f(s->h[i]);
}
static void pc_cyl(PcShape *s, int grid)
{
    s->kind = PC_CYL;
    if (pc_int(4) != 0) {                  /* a tyre */
        s->h[0] = pc_uab(0.45, 1.25);
        s->h[1] = pc_uab(0.15, 0.5);
    } else {                               /* a ragdoll limb */
        s->h[0] = pc_uab(0.06, 0.25);
        s->h[1] = pc_uab(0.2, 0.8);
    }
    s->h[2] = 0;
    if (grid) {
        s->h[0] = pc_snap(s->h[0], 1.0 / 32); if (s->h[0] < 1.0 / 32) s->h[0] = 1.0 / 32;
        s->h[1] = pc_snap(s->h[1], 1.0 / 32); if (s->h[1] < 1.0 / 32) s->h[1] = 1.0 / 32;
    }
    s->h[0] = pc_f(s->h[0]); s->h[1] = pc_f(s->h[1]);
}
static void pc_sphere(PcShape *s, int grid)
{
    int kind = pc_int(20);
    s->kind = PC_SPHERE;
    if (kind < 12) s->h[0] = pc_uab(0.45, 1.25);        /* a tyre */
    else if (kind < 17) s->h[0] = pc_uab(0.08, 0.3);    /* a head, a hand */
    else s->h[0] = pc_uab(1.25, 2.5);                   /* a boulder */
    s->h[1] = s->h[2] = 0;
    if (grid) { s->h[0] = pc_snap(s->h[0], 1.0 / 32); if (s->h[0] < 1.0 / 32) s->h[0] = 1.0 / 32; }
    s->h[0] = pc_f(s->h[0]);
}
static double pc_bound(const PcShape *s)       /* the bounding radius about the local origin */
{
    switch (s->kind) {
    case PC_BOX: return sqrt(pc_dot(s->h, s->h));
    case PC_CYL: return sqrt(s->h[0] * s->h[0] + s->h[1] * s->h[1]);
    default: return s->h[0];
    }
}
static double pc_minsize(const PcShape *s)     /* the smallest half dimension */
{
    double m = s->h[0];
    if (s->kind == PC_BOX) { if (s->h[1] < m) m = s->h[1]; if (s->h[2] < m) m = s->h[2]; }
    if (s->kind == PC_CYL && s->h[1] < m) m = s->h[1];
    return m;
}

/* A coordinate across [-e, e] for a point of a face or an edge: on the 1/64 grid with `grid`, and then a
   quarter of the time exactly at an end (the edge or the rim itself) and a tenth of the time exactly 0. */
static double pc_across(double e, int grid)
{
    if (!grid) return pc_uab(-0.95, 0.95) * e;
    int k = pc_int(20);
    if (k < 5) return pc_sign() * e;
    if (k < 7) return 0.0;
    return pc_snap(pc_uab(-1, 1) * e, 1.0 / 64);
}

/* The support point of s along the unit direction d (s's frame): a point of s furthest along d, drawn from the
   face or the edge where that is one (a component of d exactly 0). */
static void pc_support(const PcShape *s, const double *d, double *p, int grid)
{
    int i;
    switch (s->kind) {
    case PC_SPHERE:
        for (i = 0; i < 3; i++) p[i] = s->h[0] * d[i];
        break;
    case PC_BOX:
        for (i = 0; i < 3; i++) {
            if (d[i] > 0) p[i] = s->h[i];
            else if (d[i] < 0) p[i] = -s->h[i];
            else p[i] = pc_across(s->h[i], grid);
        }
        break;
    case PC_CYL: {
        double rho = sqrt(d[0] * d[0] + d[1] * d[1]);
        if (rho > 0) {
            p[0] = s->h[0] * d[0] / rho;
            p[1] = s->h[0] * d[1] / rho;
        } else if (grid) {                 /* a point of the cap on the grid: on the axis, on the rim, inside */
            int k = pc_int(4);
            double c = 0, sn = 0;
            if (k == 0) { p[0] = p[1] = 0; }
            else if (k == 1) { int a = pc_int(2); p[a] = pc_sign() * s->h[0]; p[1 - a] = 0; }
            else {
                for (;;) {
                    c = pc_snap(pc_uab(-1, 1) * s->h[0], 1.0 / 64);
                    sn = pc_snap(pc_uab(-1, 1) * s->h[0], 1.0 / 64);
                    if (c * c + sn * sn <= s->h[0] * s->h[0]) break;
                }
                p[0] = c; p[1] = sn;
            }
        } else {                           /* a point of the cap */
            for (;;) {
                double x = pc_uab(-0.95, 0.95);
                double y = pc_uab(-0.95, 0.95);
                if (x * x + y * y <= 0.9) { p[0] = x * s->h[0]; p[1] = y * s->h[0]; break; }
            }
        }
        if (d[2] > 0) p[2] = s->h[1];
        else if (d[2] < 0) p[2] = -s->h[1];
        else p[2] = pc_across(s->h[1], grid);
        break;
    }
    }
}

/* A point inside s at up to `frac` of its extent (grid: on the 1/64 grid, sometimes the centre). */
static void pc_inside(const PcShape *s, double frac, double *p, int grid)
{
    int i;
    if (grid && pc_int(3) == 0) { p[0] = p[1] = p[2] = 0; return; }
    switch (s->kind) {
    case PC_BOX:
        for (i = 0; i < 3; i++) p[i] = pc_uab(-frac, frac) * s->h[i];
        break;
    case PC_CYL:
        for (;;) {
            double x = pc_uab(-1, 1);
            double y = pc_uab(-1, 1);
            if (x * x + y * y <= 1) { p[0] = x * frac * s->h[0]; p[1] = y * frac * s->h[0]; break; }
        }
        p[2] = pc_uab(-frac, frac) * s->h[1];
        break;
    default:
        pc_unit(p);
        { double r = pc_uab(0, frac) * s->h[0]; p[0] *= r; p[1] *= r; p[2] *= r; }
    }
    if (grid) for (i = 0; i < 3; i++) p[i] = pc_snap(p[i], 1.0 / 64);
}

/* model2 placed against model1: x2 (model2's support point along -d) = x1 (model1's along d) + g d */
static void pc_place(const PcShape *s1, const PcShape *s2, double R[3][3], const double *d, double g,
                     double *t, int grid)
{
    double x1[3], d2[3], x2l[3];
    int i;
    pc_support(s1, d, x1, grid);
    for (i = 0; i < 3; i++) d2[i] = -pc_dot(R[i], d);
    pc_support(s2, d2, x2l, grid);
    for (i = 0; i < 3; i++)
        t[i] = x1[i] + g * d[i] - (x2l[0] * R[0][i] + x2l[1] * R[1][i] + x2l[2] * R[2][i]);
}

/* A direction of model1's frame: a face normal of a box, a cylinder's cap or side, or one inside the normal
   cone of an edge or a vertex (box) or of the rim (cylinder). Face and cap normals are exact (zeros). */
enum { PC_D_FACE, PC_D_EDGE, PC_D_VERTEX };
static void pc_direction(const PcShape *s1, int what, double *d)
{
    d[0] = d[1] = d[2] = 0;
    if (s1->kind == PC_BOX) {
        int a = pc_int(3);
        if (what == PC_D_FACE) {
            if (pc_int(5) < 3) a = 2;      /* mostly the top: Karma's up is z */
            d[a] = pc_sign();
        } else if (what == PC_D_EDGE) {
            int b = (a + 1 + pc_int(2)) % 3;
            double x = pc_uab(0.02, 1);
            double y = pc_uab(0.02, 1);
            d[a] = pc_sign() * x;
            d[b] = pc_sign() * y;
            pc_scale_to_unit(d);
        } else {
            double x = pc_uab(0.02, 1);
            double y = pc_uab(0.02, 1);
            double z = pc_uab(0.02, 1);
            d[0] = pc_sign() * x;
            d[1] = pc_sign() * y;
            d[2] = pc_sign() * z;
            pc_scale_to_unit(d);
        }
    } else {                               /* a cylinder, axis z */
        double c, sn;
        if (what == PC_D_FACE) {
            if (pc_int(5) < 2) { d[2] = pc_sign(); return; }      /* the cap */
            pc_unit2(&c, &sn); d[0] = c; d[1] = sn;               /* the side */
        } else {                           /* the rim */
            double a = pc_uab(0.02, 1);
            double b = pc_uab(0.02, 1);
            pc_unit2(&c, &sn);
            d[0] = a * c; d[1] = a * sn; d[2] = pc_sign() * b;
            pc_scale_to_unit(d);
        }
    }
}

/* model2's orientation for a construction along d: a cylinder (a tyre) rolling with its axis across d, lying
   with it along d, or cambered onto its rim; anything else at random. */
static void pc_orient2(const PcShape *s2, const double *d, double R[3][3], int rolling)
{
    if (s2->kind == PC_CYL && rolling) {
        int k = pc_int(10);
        double w[3], c, sn;
        if (k < 6 && (d[0] == 0) + (d[1] == 0) + (d[2] == 0) == 2) {
            /* across a face normal, exactly: the axis has a zero where d has its 1 */
            int a = d[0] != 0 ? 0 : d[1] != 0 ? 1 : 2;
            pc_unit2(&c, &sn);
            w[a] = 0; w[(a + 1) % 3] = c; w[(a + 2) % 3] = sn;
        } else if (k < 8) {                /* lying flat: the axis along d */
            memcpy(w, d, sizeof w);
            if (pc_int(2)) { w[0] = -w[0]; w[1] = -w[1]; w[2] = -w[2]; }
        } else {                           /* cambered: up to 0.35 rad off across d */
            double r[3], u[3];
            for (;;) {
                pc_unit(r);
                double k2 = pc_dot(r, d);
                u[0] = r[0] - k2 * d[0]; u[1] = r[1] - k2 * d[1]; u[2] = r[2] - k2 * d[2];
                if (pc_dot(u, u) > 0.05) break;
            }
            pc_scale_to_unit(u);
            double tilt = pc_uab(-0.35, 0.35);
            w[0] = u[0] + tilt * d[0]; w[1] = u[1] + tilt * d[1]; w[2] = u[2] + tilt * d[2];
            pc_scale_to_unit(w);
        }
        pc_rot_from_axis(R, w);
        return;
    }
    pc_rot_random(R);
}

/* model1's world frame: near the origin, around XMP-Garden's vehicle bay (upright, a random yaw, a little
   tilt), or far out at random; grid: axis-aligned, the origin on the 1/64 grid. */
static void pc_world(double R[3][3], double *t, int grid)
{
    static const double bay[3] = { 642.79, 85.04, -8.77 };   /* 32139.5 4252.0 -438.5 Unreal units */
    int k = pc_int(20), i;
    if (grid) {
        pc_rot_axis(R);
        for (i = 0; i < 3; i++) {
            double o = pc_uab(-8, 8);
            t[i] = pc_snap((k < 10 ? 0 : bay[i]) + o, 1.0 / 64);
        }
        return;
    }
    if (k < 9) {
        pc_rot_random(R);
        for (i = 0; i < 3; i++) t[i] = pc_uab(-4, 4);
    } else if (k < 16) {
        double w[3];
        double tx = pc_uab(-0.1, 0.1);
        double ty = pc_uab(-0.1, 0.1);
        w[0] = tx; w[1] = ty; w[2] = 1;
        pc_scale_to_unit(w);
        pc_rot_from_axis(R, w);
        for (i = 0; i < 3; i++) t[i] = bay[i] + pc_uab(-40, 40);
    } else {
        pc_rot_random(R);
        for (i = 0; i < 3; i++) t[i] = pc_uab(-700, 700);
    }
}

/* ---- one case ------------------------------------------------------------------------------------- */

static void pc_make(int pair, int cat, int idx, double eps, PcCase *c)
{
    double R1[3][3], t1[3], R[3][3], t[3], d[3], g = 0;
    int grid = (cat == PC_GRID), i, j, sub = 0;
    memset(c, 0, sizeof *c);
    pc_seed(pair, cat, idx);
    if (pair == PC_CYLSPHERE) pc_cyl(&c->s1, grid); else pc_box(&c->s1, grid);
    if (pair == PC_BOXCYL) pc_cyl(&c->s2, grid); else pc_sphere(&c->s2, grid);
    pc_world(R1, t1, grid);
    double size = pc_minsize(&c->s1) < pc_minsize(&c->s2) ? pc_minsize(&c->s1) : pc_minsize(&c->s2);

    switch (cat) {
    case PC_SCATTER: {
        double B = 0.75 * (pc_bound(&c->s1) + pc_bound(&c->s2));
        pc_rot_random(R);
        for (i = 0; i < 3; i++) t[i] = pc_uab(-B, B);
        break;
    }
    case PC_REST:
        pc_direction(&c->s1, PC_D_FACE, d);
        pc_orient2(&c->s2, d, R, 1);
        g = pc_uab(-2, 2) * eps;
        pc_place(&c->s1, &c->s2, R, d, g, t, 0);
        break;
    case PC_DEEP:
        sub = pc_int(2);
        if (sub == 0) {                    /* along a face normal */
            pc_direction(&c->s1, PC_D_FACE, d);
            pc_orient2(&c->s2, d, R, 1);
            g = -pc_uab(2 * eps, 0.8 * size + 2 * eps);
            pc_place(&c->s1, &c->s2, R, d, g, t, 0);
        } else {                           /* model2's centre inside model1 */
            if (c->s2.kind == PC_CYL) { pc_unit(d); pc_orient2(&c->s2, d, R, 1); } else pc_rot_random(R);
            pc_inside(&c->s1, 0.95, t, 0);
        }
        break;
    case PC_NEAR:
        sub = pc_int(6);
        pc_direction(&c->s1, sub < 2 ? PC_D_FACE : sub < 4 ? PC_D_EDGE : PC_D_VERTEX, d);
        pc_orient2(&c->s2, d, R, 1);
        if (pc_int(2)) g = eps + pc_uab(0, 0.05) * size;                /* just beyond the tolerance */
        else g = eps * (1.0 + (double)(pc_int(33) - 16) / 1024.0);       /* straddling it */
        pc_place(&c->s1, &c->s2, R, d, g, t, 0);
        break;
    case PC_EDGE:
        sub = pc_int(4);
        pc_direction(&c->s1, sub < 2 ? PC_D_EDGE : PC_D_VERTEX, d);
        pc_orient2(&c->s2, d, R, sub & 1);
        g = (pc_int(3) == 0) ? -pc_uab(0, 0.3) * size : pc_uab(-3, 3) * eps;
        pc_place(&c->s1, &c->s2, R, d, g, t, 0);
        break;
    case PC_GRID: {
        static const double gq[6] = { 0.0, 1.0 / 128, -1.0 / 128, 1.0 / 64, -1.0 / 64, -1.0 / 16 };
        sub = pc_int(4);
        pc_rot_axis(R);
        if (sub == 0) {                    /* model2's centre inside model1: the centre, or on the grid */
            pc_inside(&c->s1, 0.9, t, 1);
            break;
        }
        d[0] = d[1] = d[2] = 0;            /* a face normal (box), the cap or a side (cylinder): exact */
        {
            int a = pc_int(3);
            d[a] = pc_sign();              /* two draws, two statements: see the header */
        }
        if (c->s1.kind == PC_CYL && sub == 1) { d[0] = d[1] = 0; d[2] = pc_sign(); }
        g = (sub == 3) ? eps : gq[pc_int(6)];                            /* sub 3: exactly at the tolerance */
        pc_place(&c->s1, &c->s2, R, d, g, t, 1);
        break;
    }
    }
    c->gap = g;
    c->sub = sub;

    /* the world transforms: R2 = R R1, t2 = t R1 + t1 (rows: local axes in the parent frame) */
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            c->tm1[i][j] = (float)R1[i][j];
            c->tm2[i][j] = (float)(R[i][0] * R1[0][j] + R[i][1] * R1[1][j] + R[i][2] * R1[2][j]);
        }
        c->tm1[i][3] = c->tm2[i][3] = 0;
    }
    for (j = 0; j < 3; j++) {
        c->tm1[3][j] = (float)t1[j];
        c->tm2[3][j] = (float)(t[0] * R1[0][j] + t[1] * R1[1][j] + t[2] * R1[2][j] + t1[j]);
    }
    c->tm1[3][3] = c->tm2[3][3] = 1;
}

#endif
