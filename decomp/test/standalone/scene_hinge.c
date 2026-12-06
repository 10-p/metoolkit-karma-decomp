/*  scene_hinge.c — Unreal II XMP's hinges and cone limits, as its engine and its Golem ragdolls set them up.
 *
 *  WHY THIS EXISTS
 *  ---------------
 *  UT2004's census never enters MdtHinge, and the cone limits and hinges of XMP's maps (KHinge, KConeLimit) and
 *  of its Golem ragdolls (GlmRagdoll.cpp's joint types 3 and 4) are code no scene here drives. scene_chain.c
 *  names MdtHinge as a type only. This drives each way XMP uses them, collision-free (as scene_chain is), so a
 *  difference is the joints' and not a contact's:
 *
 *    door        KHinge HT_Springy to the world: both stops at the desired angle, KStiffness, KDamping,
 *                MdtLimitActivateLimits(1); kicked open, it springs back
 *    fan         KHinge HT_Motor: limits off, MdtLimitSetLimitedForceMotor(K_U2Rad KDesiredAngVel, KMaxTorque)
 *                against gravity
 *    drawbridge  KHinge HT_Controlled: MdtLimitController every step (AKHinge::preKarmaStep), its desired angle
 *                toggled to KAltDesiredAngle half way (the ToggleDesired state)
 *    flap        KHinge HT_Normal: a free hinge, MdtLimitActivateLimits(0)
 *    lamp        a KBSJoint and a KConeLimit (KHalfAngle 8200 = 45 deg, KStiffness 50) to the world, swung past
 *                its cone
 *    arm         Golem's: a torso on a ball joint, a shoulder (ball joint + MdtConeLimit with SetPosition,
 *                SetAxis, half angle, stiffness, damping) and an elbow (MdtHinge with SetAxis, lower and upper
 *                stops with stiffness and restitution, ActivateLimits(!IsActive))
 *
 *  Every constraint is made the way KInitConstraintKarma makes one (SetBodies, BodySetPositionRel and
 *  BodySetAxesRel for both bodies, SetUserData, the parameters, Enable) or the way GlmRagdoll.cpp does
 *  (SetBodies, SetPosition, SetAxis); the world has XMP's settings (scales 0.95, epsilon 0.001, gamma 6 dt) and
 *  gravity is a force per body (AActor::preKarmaStep). 600 steps at 60 Hz with MdtWorldStep.
 *
 *  OUTPUT: the trajectory CSV the other scenes print (step, each body's position), plus each bounded hinge's
 *  MdtLimitGetPosition and every hinge's MdtLimitGetVelocity. stderr: a summary; exit 1 if it blew up.
 */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <MePrecision.h>
#include <MeMath.h>
#include <MdtTypes.h>
#include <MdtWorld.h>
#include <MdtBody.h>
#include <MdtConstraint.h>
#include <MdtBSJoint.h>
#include <MdtHinge.h>
#include <MdtLimit.h>
#include <MdtConeLimit.h>
#include <MdtUtilities.h>

#define STEPS 600
#define DT    (1.0f / 60.0f)
#define K_U2MEScale ((MeReal)0.02)
#define K_U2Rad     ((MeReal)0.000095875262)
#define K_Rad2U     ((MeReal)10430.2192)
#define ZONE_GRAVITY (-950.0f)
#define PI_180      (3.1415925f * 0.0055555557f)     /* GlmRagdoll.cpp's degrees to radians */

enum { HT_Normal, HT_Springy, HT_Motor, HT_Controlled };

typedef struct {                         /* AKHinge's script values */
    MdtHingeID h;
    int KHingeType, KUseAltDesired;
    float KStiffness, KDamping, KDesiredAngVel, KMaxTorque, KDesiredAngle, KProportionalGap, KAltDesiredAngle;
    float KCurrentAngle;
} KHinge;

enum { DOOR, FAN, BRIDGE, FLAP, LAMP, TORSO, UPPER, FORE, NB };
static MdtBodyID body[NB];
static KHinge hinge[4];                  /* door, fan, drawbridge, flap */
static MdtHingeID elbow;

/* `scene_hinge jitter` moves one initial value of every island by one unit in the last place: the same scene,
   nudged, is how far MathEngine's own library departs from itself (vehicle_lp64.sh's envelope) */
static int jitter;
static float J(float x) { return jitter ? nextafterf(x, INFINITY) : x; }

static MdtBodyID make_body(MdtWorldID w, float mass, float lx, float ly, float lz, float x, float y, float z)
{
    MeMatrix3 I;
    MdtBodyID b = MdtBodyCreate(w);
    MdtMakeInertiaTensorBox(mass, lx, ly, lz, I);
    MdtBodySetMass(b, mass);
    MdtBodySetInertiaTensor(b, I);
    MdtBodySetPosition(b, x, y, z);
    MdtBodyDisableNonSphericalInertia(b);
    MdtBodySetAngularVelocityDamping(b, 0);
    MdtBodySetLinearVelocityDamping(b, 0);
    MdtBodyEnable(b);
    return b;
}

/* KInitConstraintKarma: the frames relative to each body (to the world when b2 is null), then the parameters */
static void init_frames(MdtConstraintID c, MdtBodyID b1, MdtBodyID b2, const float *p1, const float *a1,
                        const float *p2, const float *a2, void *user)
{
    MdtConstraintSetBodies(c, b1, b2);
    MdtConstraintBodySetPositionRel(c, 0, p1[0], p1[1], p1[2]);
    MdtConstraintBodySetAxesRel(c, 0, a1[0], a1[1], a1[2], a1[3], a1[4], a1[5]);
    MdtConstraintBodySetPositionRel(c, 1, p2[0], p2[1], p2[2]);
    MdtConstraintBodySetAxesRel(c, 1, a2[0], a2[1], a2[2], a2[3], a2[4], a2[5]);
    MdtConstraintSetUserData(c, user);
}

/* AKHinge::KUpdateConstraintParams */
static void hinge_update_params(KHinge *k)
{
    MdtLimitID lim = MdtHingeGetLimit(k->h);
    MeReal des = (k->KUseAltDesired == 1) ? k->KAltDesiredAngle : k->KDesiredAngle;
    MdtSingleLimitSetStop(MdtLimitGetLowerLimit(lim), K_U2Rad * des);
    MdtSingleLimitSetStiffness(MdtLimitGetLowerLimit(lim), k->KStiffness);
    MdtSingleLimitSetDamping(MdtLimitGetLowerLimit(lim), k->KDamping);
    MdtSingleLimitSetStop(MdtLimitGetUpperLimit(lim), K_U2Rad * des);
    MdtSingleLimitSetStiffness(MdtLimitGetUpperLimit(lim), k->KStiffness);
    MdtSingleLimitSetDamping(MdtLimitGetUpperLimit(lim), k->KDamping);
    if (k->KHingeType == HT_Normal)
        MdtLimitActivateLimits(lim, 0);
    else if (k->KHingeType == HT_Springy)
        MdtLimitActivateLimits(lim, 1);
    else if (k->KHingeType == HT_Motor) {
        MdtLimitActivateLimits(lim, 0);
        MdtLimitSetLimitedForceMotor(lim, K_U2Rad * k->KDesiredAngVel, k->KMaxTorque);
    } else if (k->KHingeType == HT_Controlled)
        MdtLimitActivateLimits(lim, 0);
}

/* AKHinge::preKarmaStep */
static void hinge_pre_step(KHinge *k)
{
    MdtConstraintID c = MdtHingeQuaConstraint(k->h);
    MdtHingeID h = MdtConstraintDCastHinge(c);
    MdtLimitID lim;
    MeReal des;
    if (!h) return;
    lim = MdtHingeGetLimit(h);
    des = (k->KUseAltDesired == 1) ? k->KAltDesiredAngle : k->KDesiredAngle;
    if (k->KHingeType == HT_Controlled)
        MdtLimitController(lim, K_U2Rad * des, K_U2Rad * k->KProportionalGap, K_U2Rad * k->KDesiredAngVel,
                           k->KMaxTorque);
    k->KCurrentAngle = K_Rad2U * MdtLimitGetPosition(lim);
}

static void make_hinge(KHinge *k, MdtWorldID w, MdtBodyID b, const float *p1, const float *a1, const float *p2,
                       const float *a2)
{
    k->h = MdtHingeCreate(w);
    init_frames(MdtHingeQuaConstraint(k->h), b, 0, p1, a1, p2, a2, k);
    hinge_update_params(k);
    MdtConstraintEnable(MdtHingeQuaConstraint(k->h));
}

int main(int argc, char **argv)
{
    MdtWorldID w = MdtWorldCreate(64, 128, 0.95f, 0.95f);
    MdtConstraintID c;
    MdtBSJointID bs;
    MdtConeLimitID cone, shoulder;
    MdtLimitID lim;
    int s, i, nonfinite = 0, escaped = 0;
    double conemax = 0, shouldermax = 0, elbowmin = 0, elbowmax = 0;

    jitter = argc > 1 && strcmp(argv[1], "jitter") == 0;

    MdtWorldSetGravity(w, 0, 0, 0);
    MdtWorldSetAutoDisable(w, 1);
    MdtWorldSetEpsilon(w, 0.001f);
    MdtWorldSetAutoDisableVelocityThreshold(w, 0.1f);
    MdtWorldSetAutoDisableAccelerationThreshold(w, 0.25f);
    MdtWorldSetAutoDisableAngularVelocityThreshold(w, 0.005f);
    MdtWorldSetAutoDisableAngularAccelerationThreshold(w, 0.25f);
    MdtWorldSetGamma(w, MeCLAMP(6 * DT, 0, 0.5f));

    /* door: 1.2 x 0.1 x 2, hinged at its edge on a vertical axis, kicked open */
    {
        static const float p1[3] = { -0.6f, 0, 0 }, p2[3] = { -0.6f, 0, 1 }, ax[6] = { 0, 0, 1, 1, 0, 0 };
        body[DOOR] = make_body(w, 10, 1.2f, 0.1f, 2.0f, 0, 0, 1);
        MdtBodySetAngularVelocity(body[DOOR], 0, 0, J(2.0f));
        MdtBodySetLinearVelocity(body[DOOR], 0, 1.2f, 0);
        hinge[0].KHingeType = HT_Springy; hinge[0].KStiffness = 50; hinge[0].KDamping = 2;
        hinge[0].KProportionalGap = 8200;
        make_hinge(&hinge[0], w, body[DOOR], p1, ax, p2, ax);
    }
    /* fan: a 1.5 m rod on a horizontal axis at its end, motor at a quarter turn a second */
    {
        static const float p1[3] = { -0.75f, 0, 0 }, p2[3] = { 3.25f, 0, 2 }, ax[6] = { 0, 1, 0, 1, 0, 0 };
        body[FAN] = make_body(w, 3, 1.5f, 0.1f, 0.1f, J(4.0f), 0, 2);
        hinge[1].KHingeType = HT_Motor; hinge[1].KStiffness = 50; hinge[1].KProportionalGap = 8200;
        hinge[1].KDesiredAngVel = 16384; hinge[1].KMaxTorque = 60;
        make_hinge(&hinge[1], w, body[FAN], p1, ax, p2, ax);
    }
    /* drawbridge: 3 x 1 x 0.1 at its end, held at 0 by the controller, then raised */
    {
        static const float p1[3] = { -1.5f, 0, 0 }, p2[3] = { 8.0f, 0, 1 }, ax[6] = { 0, 1, 0, 1, 0, 0 };
        body[BRIDGE] = make_body(w, 20, 3.0f, 1.0f, 0.1f, J(9.5f), 0, 1);
        hinge[2].KHingeType = HT_Controlled; hinge[2].KStiffness = 50; hinge[2].KProportionalGap = 8200;
        hinge[2].KDesiredAngVel = 8192; hinge[2].KMaxTorque = 900;
        hinge[2].KDesiredAngle = 0; hinge[2].KAltDesiredAngle = -12000;
        make_hinge(&hinge[2], w, body[BRIDGE], p1, ax, p2, ax);
    }
    /* flap: hanging from its top edge on a free hinge, swinging */
    {
        static const float p1[3] = { 0, 0, 0.5f }, p2[3] = { 14.0f, 0, 2 }, ax[6] = { 1, 0, 0, 0, 1, 0 };
        body[FLAP] = make_body(w, 4, 1.0f, 0.05f, 1.0f, 14.0f, 0, 1.5f);
        MdtBodySetAngularVelocity(body[FLAP], J(3.0f), 0, 0);
        MdtBodySetLinearVelocity(body[FLAP], 0, 1.5f, 0);
        hinge[3].KHingeType = HT_Normal; hinge[3].KStiffness = 50; hinge[3].KProportionalGap = 8200;
        make_hinge(&hinge[3], w, body[FLAP], p1, ax, p2, ax);
    }
    /* lamp: a ball joint and a 45-degree cone limit to the ceiling, swung past the cone */
    {
        static const float p1[3] = { 0, 0, 1.5f }, p2[3] = { 20.0f, 0, 3 }, ax[6] = { 0, 0, 1, 1, 0, 0 };
        body[LAMP] = make_body(w, 5, 0.3f, 0.3f, 0.3f, 20.0f, 0, 1.5f);
        MdtBodySetLinearVelocity(body[LAMP], J(5.0f), 1.0f, 0);
        bs = MdtBSJointCreate(w);
        init_frames(MdtBSJointQuaConstraint(bs), body[LAMP], 0, p1, ax, p2, ax, 0);
        MdtConstraintEnable(MdtBSJointQuaConstraint(bs));
        cone = MdtConeLimitCreate(w);
        init_frames(MdtConeLimitQuaConstraint(cone), body[LAMP], 0, p1, ax, p2, ax, 0);
        /* AKConeLimit::KUpdateConstraintParams */
        if (MdtConstraintDCastConeLimit(MdtConeLimitQuaConstraint(cone))) {
            MdtConeLimitSetConeHalfAngle(cone, K_U2Rad * 8200);
            MdtConeLimitSetStiffness(cone, 50);
            MdtConeLimitSetDamping(cone, 0);
        }
        MdtConstraintEnable(MdtConeLimitQuaConstraint(cone));
    }
    /* Golem's arm: torso on a ball joint, shoulder (ball joint + cone limit), elbow (limited hinge) */
    {
        static const float p1[3] = { 0, 0, 0.4f }, p2[3] = { 26.0f, 0, 2.4f }, ax[6] = { 0, 0, 1, 1, 0, 0 };
        body[TORSO] = make_body(w, 20, 0.5f, 0.3f, 0.8f, 26.0f, 0, 2.0f);
        body[UPPER] = make_body(w, 3, 0.12f, 0.12f, 0.6f, 26.25f, 0, 2.0f);
        body[FORE] = make_body(w, 2, 0.1f, 0.1f, 0.5f, 26.25f, 0, 1.45f);
        MdtBodySetAngularVelocity(body[UPPER], 8.0f, 0, 0);
        MdtBodySetAngularVelocity(body[FORE], 0, J(-25.0f), 0);
        bs = MdtBSJointCreate(w);
        init_frames(MdtBSJointQuaConstraint(bs), body[TORSO], 0, p1, ax, p2, ax, 0);
        MdtConstraintEnable(MdtBSJointQuaConstraint(bs));

        bs = MdtBSJointCreate(w);                                        /* type 1 */
        c = MdtBSJointQuaConstraint(bs);
        MdtConstraintSetBodies(c, body[TORSO], body[UPPER]);
        MdtConstraintSetPosition(c, 26.25f, 0, 2.3f);
        MdtConstraintEnable(c);
        shoulder = MdtConeLimitCreate(w);                                /* type 4 */
        c = MdtConeLimitQuaConstraint(shoulder);
        MdtConstraintSetBodies(c, body[TORSO], body[UPPER]);
        MdtConstraintSetPosition(c, 26.25f, 0, 2.3f);
        MdtConstraintSetAxis(MdtConeLimitQuaConstraint(shoulder), 0, 0, -1);
        MdtConeLimitSetConeHalfAngle(shoulder, 25.0f * PI_180);
        MdtConeLimitSetStiffness(shoulder, 500);
        MdtConeLimitSetDamping(shoulder, 20);
        MdtConstraintEnable(c);
        elbow = MdtHingeCreate(w);                                       /* type 3 */
        c = MdtHingeQuaConstraint(elbow);
        MdtConstraintSetBodies(c, body[UPPER], body[FORE]);
        MdtConstraintSetPosition(c, 26.25f, 0, 1.7f);
        MdtConstraintSetAxis(MdtHingeQuaConstraint(elbow), 0, 1, 0);
        lim = MdtHingeGetLimit(elbow);
        MdtSingleLimitSetStop(MdtLimitGetLowerLimit(lim), 3.1415925f * -5.0f * 0.0055555557f);
        MdtSingleLimitSetStop(MdtLimitGetUpperLimit(lim), 3.1415925f * 60.0f * 0.0055555557f);
        MdtSingleLimitSetStiffness(MdtLimitGetLowerLimit(lim), 10000);
        MdtSingleLimitSetStiffness(MdtLimitGetUpperLimit(lim), 10000);
        MdtSingleLimitSetRestitution(MdtLimitGetLowerLimit(lim), 0.3f);
        MdtSingleLimitSetRestitution(MdtLimitGetUpperLimit(lim), 0.3f);
        MdtLimitActivateLimits(lim, MdtLimitIsActive(lim) == 0);
        MdtConstraintEnable(c);
    }

    printf("step");
    for (i = 0; i < NB; i++) printf(",b%d_x,b%d_y,b%d_z", i, i, i);
    printf(",door_a,bridge_a,flap_a,elbow_a,door_v,fan_v,bridge_v,flap_v,elbow_v\n");
    for (s = 0; s < STEPS; s++) {
        if (s == STEPS / 2) {                   /* the ToggleDesired state's Trigger, and its KWake */
            hinge[2].KUseAltDesired = 1;
            hinge_update_params(&hinge[2]);
            MdtBodyEnable(body[BRIDGE]);
        }
        /* KWorldStepSafeTime's CallPreBodyStep / CallPreConstraintStep: only what is about to be evolved */
        for (i = 0; i < NB; i++)
            if (MdtBodyIsEnabled(body[i]))
                MdtBodyAddForce(body[i], 0, 0, MdtBodyGetMass(body[i]) * ZONE_GRAVITY * K_U2MEScale);
        for (i = 0; i < 4; i++)
            if (MdtBodyIsEnabled(MdtConstraintGetBody(MdtHingeQuaConstraint(hinge[i].h), 0)))
                hinge_pre_step(&hinge[i]);
        MdtWorldStep(w, DT);

        printf("%d", s);
        for (i = 0; i < NB; i++) {
            MeMatrix4Ptr tm = MdtBodyGetTransformPtr(body[i]);
            double x = tm[3][0], y = tm[3][1], z = tm[3][2];
            printf(",%.9g,%.9g,%.9g", x, y, z);
            if (!isfinite(x) || !isfinite(y) || !isfinite(z)) nonfinite++;
            else if (fabs(x) > 1e3 || fabs(y) > 1e3 || fabs(z) > 1e3) escaped++;
        }
        printf(",%.9g,%.9g,%.9g,%.9g", (double)MdtLimitGetPosition(MdtHingeGetLimit(hinge[0].h)),
               (double)MdtLimitGetPosition(MdtHingeGetLimit(hinge[2].h)),
               (double)MdtLimitGetPosition(MdtHingeGetLimit(hinge[3].h)),
               (double)MdtLimitGetPosition(MdtHingeGetLimit(elbow)));
        for (i = 0; i < 4; i++) printf(",%.9g", (double)MdtLimitGetVelocity(MdtHingeGetLimit(hinge[i].h)));
        printf(",%.9g\n", (double)MdtLimitGetVelocity(MdtHingeGetLimit(elbow)));
        {
            /* how far past its cone the lamp swings, and the elbow's range */
            MeMatrix4Ptr tm = MdtBodyGetTransformPtr(body[LAMP]);
            double dx = tm[3][0] - 20.0, dy = tm[3][1], dz = 3.0 - tm[3][2];
            double a = atan2(sqrt(dx * dx + dy * dy), dz);
            double e = MdtLimitGetPosition(MdtHingeGetLimit(elbow));
            MeMatrix4Ptr t = MdtBodyGetTransformPtr(body[TORSO]), ua = MdtBodyGetTransformPtr(body[UPPER]);
            double sa = acos(MeCLAMP(t[2][0] * ua[2][0] + t[2][1] * ua[2][1] + t[2][2] * ua[2][2], -1.0, 1.0));
            if (sa > shouldermax) shouldermax = sa;
            if (a > conemax) conemax = a;
            if (e < elbowmin) elbowmin = e;
            if (e > elbowmax) elbowmax = e;
        }
    }
    fprintf(stderr, "lamp's widest swing : %.1f deg (cone 45)\n", conemax * 57.29578);
    fprintf(stderr, "shoulder's widest  : %.1f deg (cone 25)\n", shouldermax * 57.29578);
    fprintf(stderr, "elbow's range       : %.1f .. %.1f deg (stops -5 .. 60)\n", elbowmin * 57.29578,
            elbowmax * 57.29578);
    fprintf(stderr, "hinge angles        : door %.0f, bridge %.0f, flap %.0f (65536 = 360 deg)\n",
            (double)hinge[0].KCurrentAngle, (double)hinge[2].KCurrentAngle, (double)hinge[3].KCurrentAngle);
    fprintf(stderr, "cone limits         : lamp %.4f/%g/%g, shoulder %.4f/%g/%g\n",
            (double)MdtConeLimitGetConeHalfAngle(cone), (double)MdtConeLimitGetStiffness(cone),
            (double)MdtConeLimitGetDamping(cone), (double)MdtConeLimitGetConeHalfAngle(shoulder),
            (double)MdtConeLimitGetStiffness(shoulder), (double)MdtConeLimitGetDamping(shoulder));
    fprintf(stderr, "non-finite samples  : %d\n", nonfinite);
    fprintf(stderr, "escaped (>1e3)      : %d\n", escaped);
    fprintf(stderr, "VERDICT: %s\n", (nonfinite == 0 && escaped == 0) ? "plausible" : "BLOWN UP");
    MdtWorldDestroy(w);
    return (nonfinite || escaped) ? 1 : 0;
}
