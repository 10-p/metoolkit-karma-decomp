/*  scene_car.c — a car as Unreal II XMP drives one: a chassis and four tyres on MdtCarWheel joints, on a plane.
 *
 *  WHY THIS EXISTS
 *  ---------------
 *  UT2004 never instantiates a car-wheel joint (its vehicles are SVehicles), so nothing here had executed
 *  MdtCarWheel or MdtBclAddCarWheel. Unreal II XMP's vehicles are KCars: every wheel is an MdtCarWheel
 *  between the chassis and a tyre body, and the engine sets its suspension, steering, drive and brake every
 *  step. This scene makes the calls the engine makes, in its order, with the Raptor's parameters (the 3239
 *  drop's Raptor.uc / KCar.uc / KCarWheelJoint.uc):
 *
 *    KInitConstraintKarma         MdtCarWheelCreate, MdtConstraintSetBodies, BodySetPositionRel and
 *                                 BodySetAxesRel for both bodies, SetUserData, KUpdateConstraintParams,
 *                                 MdtConstraintEnable; the chassis/tyre pair's collision disabled
 *    KUpdateConstraintParams      MdtCarWheelSetSteeringLock, MdtCarWheelSetSuspension(Kp, Kd, 0, lo, hi, ref)
 *    AKCarWheelJoint::preKarmaStep  brake: SetHingeLimitedForceMotor(0, KBraking); drive: (+-K_U2Rad
 *                                 KMaxSpeed, |KMotorTorque|); the proportional steering controller on
 *                                 MdtCarWheelGetSteeringAngle; MdtBodySetFastSpinAxis on the hinge axis;
 *                                 the wheel height from MdtCarWheelGetPosition and the suspension axis
 *    KPerContactCB's tyre model   contact direction = hinge axis x normal, Friction2D, NormalForce, roll and
 *                                 lateral friction, slip from the tyre's spin, the side of the tyre frictionless
 *    KCar.Tick / ProcessCarInput  the torque curve on the rear wheels' spin, the front/rear split, braking
 *                                 (and engine braking when coasting), Ackermann steering, the handbrake
 *    AActor::preKarmaStep         gravity as a force per body (zone gravity -950 / 50)
 *
 *  through a driver's input over 600 steps at 60 Hz: dropped three metres, landing on its suspension's limit
 *  (measured: the wheels stop at 0.493 of the 0.5 limit, and travel to 0.520 with the limit at 1), parked,
 *  full throttle to the top speed, braking and steering above HandbrakeThresh (the handbrake turn), a turn
 *  either way, braking into reverse, coasting. The world is stepped the way MstUniverseStep does it
 *  (McdSpace, MstBridge, MdtWorldStep), at XMP's world settings (scales 0.95, epsilon 0.001, gamma 6 dt, its
 *  auto-disable thresholds).
 *
 *  OUTPUT: the trajectory CSV the other scenes print (step, then the chassis and the four tyres), plus the
 *  car-wheel getters the engine reads (front steering angles, each wheel's height and hinge rate, the
 *  suspension). stderr: a summary and a verdict, as scene_ragdoll.c does; exit 1 if it blew up.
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
#include <MdtCarWheel.h>
#include <MdtContact.h>
#include <MdtContactParams.h>
#include <McdCTypes.h>
#include <McdFrame.h>
#include <McdModel.h>
#include <McdModelPair.h>
#include <McdPrimitives.h>
#include <McdSphere.h>
#include <McdBox.h>
#include <McdPlane.h>
#include <McdSpace.h>
#include <MstTypes.h>
#include <MstUniverse.h>
#include <MstUtils.h>
#include <MstBridge.h>

#define STEPS 600
#define DT    (1.0f / 60.0f)

/* the engine's unit conversions (Engine.h) */
#define K_U2MEScale ((MeReal)0.02)
#define K_ME2UScale ((MeReal)50)
#define K_U2Rad     ((MeReal)0.000095875262)
#define K_Rad2U     ((MeReal)10430.2192)
#define ZONE_GRAVITY (-950.0f)           /* PhysicsVolume's default, Unreal units */
#define ME_PENOFFSET ((MeReal)0.015)
#define ME_CONTACTSOFT ((MeReal)0.01)
#define ME_EPSILON   ((MeReal)0.001)

/* Raptor.uc / KCar.uc defaults, 3239 drop */
static const float WheelFrontAlong = -106.26f, WheelFrontAcross = -96.03f;
static const float WheelRearAlong = 139.92f, WheelRearAcross = -96.03f, WheelVert = -82.04f;
static const float MaxSteerAngle = 4400, MaxBrakeTorque = 120, TorqueSplit = 0.4f;
static const float SteerPropGap = 500, SteerTorque = 25000, SteerSpeed = 30000, MaxWheelSpeed = 1310700;
static const float SuspStiffness = 150, SuspDamping = 24.5f, SuspHighLimit = 0.5f, SuspLowLimit = -0.5f, SuspRef = 0;
static const float TireRollFriction = 2.5f, TireLateralFriction = 1.5f, TireRollSlip = 0.06f;
static const float TireLateralSlip = 0.04f, TireMinSlip = 0.001f, TireSlipRate = 0.007f;
static const float TireSoftness = 0, TireAdhesion = 0, TireRestitution = 0;
static const float HandbrakeThresh = 1000, TireHandbrakeSlip = 0.6f, TireHandbrakeFriction = -3.2f;
static const float ChassisMass = 8, TireMass = 1.5f, StopThreshold = 40, ChassisKFriction = 1.6f;
static const int   EngineBraking = 1;
static const float TorqueIn[3] = { 0, 200000, 300000 }, TorqueOut[3] = { 270, 670, 0 };

enum { FL, FR, RL, RR, NW };

typedef struct {
    McdModelID model;
    MdtBodyID body;
    MdtCarWheelID cw;
    /* KCarWheelJoint */
    float KSteerAngle, KProportionalGap, KMaxSteerTorque, KMaxSteerSpeed, KMotorTorque, KMaxSpeed, KBraking;
    float KSuspLowLimit, KSuspHighLimit, KSuspStiffness, KSuspDamping, KSuspRef, KWheelHeight;
    int bKSteeringLocked;
    /* KTire */
    float RollFriction, LateralFriction, RollSlip, LateralSlip, MinSlip, SlipRate, Softness, Adhesion,
          Restitution, SpinSpeed;
    int bTireOnGround;
} Wheel;

static Wheel wheel[NW];
static McdModelID chassisModel;
static MdtBodyID chassis;
static MstUniverseID u;
static const MeVector3 chassis_at = { 0, 0, 5.40f };   /* the actor's Location: the tyres 3.08 above the plane */

/* the car's script state */
static float Throttle, Steering, ForwardVel, OutputTorque, WheelSpinSpeed;
static int Gear = 1, OutputBrake = 1, OutputHandbrakeOn, bIsInverted;

/* `scene_car jitter` drops the chassis from one unit in the last place higher: the same scene, nudged, is how far
   MathEngine's own library departs from itself (vehicle_lp64.sh's envelope) */
static int jitter;

/* FInterpCurve::Eval: linear between the points, held at the ends */
static float torque_curve(float in)
{
    int i;
    if (in <= TorqueIn[0]) return TorqueOut[0];
    for (i = 1; i < 3; i++)
        if (in < TorqueIn[i])
            return TorqueOut[i - 1] + (TorqueOut[i] - TorqueOut[i - 1]) * (in - TorqueIn[i - 1]) / (TorqueIn[i] - TorqueIn[i - 1]);
    return TorqueOut[2];
}

static Wheel *tyre_of(McdModelID m)
{
    int i;
    for (i = 0; i < NW; i++)
        if (wheel[i].model == m) return &wheel[i];
    return 0;
}

/* KPerContactCB: every contact; the tyre model for a tyre on the ground */
static MeBool MEAPI per_contact(McdIntersectResult *result, McdContact *colC, MdtContactID dynC)
{
    McdModelID m1, m2;
    MdtBodyID b1, b2;
    MdtContactParamsID params;
    MeVector3 normal, position, relVel, bVel1, bVel2 = { 0, 0, 0 };
    MeReal pen, d2, totalFriction;
    Wheel *t;
    (void)colC;

    McdModelPairGetModels(result->pair, &m1, &m2);
    pen = MdtContactGetPenetration(dynC) - ME_PENOFFSET;
    if (pen < 0) pen = 0;
    MdtContactSetPenetration(dynC, pen);
    MdtContactGetPosition(dynC, position);
    MdtContactGetNormal(dynC, normal);
    d2 = MeVector3Magnitude(normal);
    if (d2 < 0.98f || d2 > 1.02f) return 0;
    b1 = MdtContactGetBody(dynC, 0);
    b2 = MdtContactGetBody(dynC, 1);

    /* world geometry has the dynamic actor's friction (WORLD_FRICTION_ONE); slip friction (bKStaticFriction off) */
    t = tyre_of(m1) ? tyre_of(m1) : tyre_of(m2);
    totalFriction = t ? 0 : ChassisKFriction;
    params = MdtContactGetParams(dynC);
    if (totalFriction < 0.01f) {
        MdtContactParamsSetType(params, MdtContactTypeFrictionZero);
    } else {
        MdtContactParamsSetType(params, MdtContactTypeFriction2D);
        MdtContactParamsSetFrictionModel(params, MdtFrictionModelBox);
        MdtContactParamsSetFrictionCoeffecient(params, MEINFINITY);
        MdtContactParamsSetFriction(params, MEINFINITY);
        MdtContactParamsSetSlip(params, MeMAX(ME_EPSILON, (1 / totalFriction) - 1));
    }
    MdtContactParamsSetRestitution(params, 0);
    MdtContactParamsSetSoftness(params, ME_CONTACTSOFT);
    MdtContactSetWorldVelocity(dynC, 0, 0, 0);

    MdtBodyGetVelocityAtPoint(b1, position, bVel1);
    if (b2) MdtBodyGetVelocityAtPoint(b2, position, bVel2);
    MeVector3Subtract(relVel, bVel2, bVel1);

    /* the tyre model: a tyre against something that is not a tyre */
    if (t && !(tyre_of(m1) && tyre_of(m2))) {
        MeVector3 haxis, dir, angVel;
        MeReal contactAngle;
        MdtCarWheelGetHingeAxis(t->cw, haxis);
        MeVector3Cross(dir, haxis, normal);
        if (MeVector3MagnitudeSqr(dir) < 0.01f * 0.01f) {
            MeVector3 a, b;
            MeVector3PlaneSpace(normal, a, b);
            MeVector3Copy(dir, a);
        } else
            MeVector3Normalize(dir);
        MdtContactSetDirection(dynC, dir[0], dir[1], dir[2]);

        contactAngle = MeVector3Dot(haxis, normal);
        if (fabsf(contactAngle) > 0.7071f) {
            MdtContactParamsSetType(params, MdtContactTypeFrictionZero);
        } else {
            MeReal spin, priSlip, secSlip, normVelMag;
            MdtContactParamsSetType(params, MdtContactTypeFriction2D);
            MdtContactParamsSetFrictionModel(params, MdtFrictionModelNormalForce);
            MdtContactParamsSetPrimaryFrictionCoeffecient(params, t->RollFriction);
            MdtContactParamsSetSecondaryFrictionCoeffecient(params, t->LateralFriction);
            MdtBodyGetAngularVelocity(t->body, angVel);
            spin = MeFabs(MeVector3Dot(haxis, angVel));
            t->SpinSpeed = K_Rad2U * spin;
            priSlip = MeMIN(t->RollSlip, t->MinSlip + (spin * t->SlipRate));
            secSlip = MeMIN(t->LateralSlip, t->MinSlip + (spin * t->SlipRate));
            MdtContactParamsSetPrimarySlip(params, MeFabs(priSlip));
            MdtContactParamsSetSecondarySlip(params, MeFabs(secSlip));
            MdtContactParamsSetRestitution(params, t->Restitution);
            MdtContactParamsSetMaxAdhesiveForce(params, t->Adhesion);
            MdtContactParamsSetSoftness(params, t->Softness);
            t->bTireOnGround = 1;
            normVelMag = MeVector3Dot(relVel, normal);
            MeVector3MultiplyAdd(relVel, -normVelMag, normal);
        }
    }
    return 1;
}

/* AKCarWheelJoint::KUpdateConstraintParams */
static void update_params(Wheel *w)
{
    MdtCarWheelSetSteeringLock(w->cw, w->bKSteeringLocked ? 1 : 0);
    MdtCarWheelSetSuspension(w->cw, w->KSuspStiffness, w->KSuspDamping, 0,
                             w->KSuspLowLimit, w->KSuspHighLimit, w->KSuspRef);
}

/* AKCarWheelJoint::preKarmaStep */
static void wheel_pre_step(Wheel *w)
{
    MdtConstraintID mdtC = MdtCarWheelQuaConstraint(w->cw);
    MdtCarWheelID cw = MdtConstraintDCastCarWheel(mdtC);
    MdtBodyID cBody, tBody;
    MeVector3 haxis, jPos, wPos, relPos, saxisDir;
    if (!cw) return;
    cBody = MdtCarWheelGetBody(cw, 0);
    tBody = MdtCarWheelGetBody(cw, 1);
    MdtCarWheelGetHingeAxis(cw, haxis);
    if (!MdtBodyIsEnabled(cBody) && !MdtBodyIsEnabled(tBody)) return;
    if (!MdtBodyIsEnabled(cBody)) MdtBodyEnable(cBody);
    if (!MdtBodyIsEnabled(tBody)) MdtBodyEnable(tBody);

    if (w->KBraking > 0.01f)
        MdtCarWheelSetHingeLimitedForceMotor(cw, 0, w->KBraking);
    else if (w->KMotorTorque > 0.01f)
        MdtCarWheelSetHingeLimitedForceMotor(cw, K_U2Rad * w->KMaxSpeed, w->KMotorTorque);
    else if (w->KMotorTorque < -0.01f)
        MdtCarWheelSetHingeLimitedForceMotor(cw, -K_U2Rad * w->KMaxSpeed, -w->KMotorTorque);
    else
        MdtCarWheelSetHingeLimitedForceMotor(cw, 0, 0);

    if (!w->bKSteeringLocked) {
        MeReal radPGap = w->KProportionalGap * K_U2Rad;
        MeReal radError = K_U2Rad * w->KSteerAngle - MdtCarWheelGetSteeringAngle(cw);
        if (radError < -radPGap)
            MdtCarWheelSetSteeringLimitedForceMotor(cw, K_U2Rad * w->KMaxSteerSpeed, w->KMaxSteerTorque);
        else if (radError > radPGap)
            MdtCarWheelSetSteeringLimitedForceMotor(cw, -K_U2Rad * w->KMaxSteerSpeed, w->KMaxSteerTorque);
        else {
            MeReal vel = (K_U2Rad * w->KMaxSteerSpeed / radPGap) * -radError;
            MdtCarWheelSetSteeringLimitedForceMotor(cw, vel, w->KMaxSteerTorque);
        }
    }

    MdtBodySetFastSpinAxis(tBody, haxis[0], haxis[1], haxis[2]);

    MdtCarWheelGetPosition(cw, jPos);
    MdtBodyGetPosition(tBody, wPos);
    MdtConvertVector(cBody, cw->head.ref1[0], 0, saxisDir);
    MeVector3Subtract(relPos, wPos, jPos);
    w->KWheelHeight = K_ME2UScale * MeVector3Dot(relPos, saxisDir);
}

/* AActor::preKarmaStep: gravity, as a force; KWorldStepSafeTime calls it for the bodies it evolves */
static void gravity(MdtBodyID b)
{
    if (MdtBodyIsEnabled(b))
        MdtBodyAddForce(b, 0, 0, MdtBodyGetMass(b) * ZONE_GRAVITY * K_U2MEScale);
}

/* the driver: throttle and steering over the run */
static void input(int s)
{
    if (s < 60)       { Throttle = 0;    Steering = 0;    }   /* the drop, then parked: the brakes on */
    else if (s < 220) { Throttle = 1;    Steering = 0;    }   /* away, to the top speed */
    else if (s < 280) { Throttle = -1;   Steering = 0.8f; }   /* braking and steering above HandbrakeThresh */
    else if (s < 400) { Throttle = 1;    Steering = 0.6f; }   /* a turn */
    else if (s < 460) { Throttle = 0.5f; Steering = -1;   }   /* the other way */
    else if (s < 550) { Throttle = -1;   Steering = 0;    }   /* braking to a stop, then reverse */
    else              { Throttle = 0;    Steering = 0;    }   /* coasting: engine braking */
}

/* KCar.ProcessCarInput and KCar.Engine */
static void process_car_input(void)
{
    MeMatrix4Ptr tm = MdtBodyGetTransformPtr(chassis);
    MeVector3 v;
    float worldUpZ = tm[2][2];
    MdtBodyGetLinearVelocity(chassis, v);
    /* worldForward = (-1,0,0) >> Rotation, the chassis' -x axis; Velocity in Unreal units */
    ForwardVel = -K_ME2UScale * (v[0] * tm[0][0] + v[1] * tm[0][1] + v[2] * tm[0][2]);
    bIsInverted = worldUpZ < 0.2f;
    if (bIsInverted) ForwardVel = 2 * StopThreshold;

    if (Throttle > 0.01f) {
        if (ForwardVel < -StopThreshold && Gear != 1) { Gear = 0; OutputBrake = 1; }
        else { Gear = 1; OutputBrake = 0; }
        MdtBodyEnable(chassis);                                   /* KWake */
    } else if (Throttle < -0.01f) {
        if (ForwardVel > StopThreshold && Gear != -1) { Gear = 0; OutputBrake = 1; }
        else { Gear = -1; OutputBrake = 0; }
        MdtBodyEnable(chassis);
    } else {
        if (fabsf(ForwardVel) < StopThreshold) { Gear = 0; OutputBrake = 1; OutputHandbrakeOn = 0; }
        else { Gear = 0; OutputBrake = 0; }
    }
    if ((ForwardVel > HandbrakeThresh || OutputHandbrakeOn) && fabsf(Steering) > 0.01f && OutputBrake)
        OutputHandbrakeOn = 1;
    else
        OutputHandbrakeOn = 0;
    OutputTorque = -1 * (fabsf(Throttle) * Gear * torque_curve(WheelSpinSpeed));
}

/* KCar.Tick */
static void car_tick(void)
{
    float tana, sFactor, split = Gear > -1 ? TorqueSplit : 1 - TorqueSplit;
    int i;
    WheelSpinSpeed = (wheel[RL].SpinSpeed + wheel[RR].SpinSpeed) / 2;
    process_car_input();
    wheel[FL].KMotorTorque = wheel[FR].KMotorTorque = 0.5f * OutputTorque * (1 - split);
    wheel[RL].KMotorTorque = wheel[RR].KMotorTorque = 0.5f * OutputTorque * split;
    for (i = 0; i < NW; i++)
        wheel[i].KBraking = (OutputBrake || (Gear == 0 && EngineBraking)) ? MaxBrakeTorque : 0;
    tana = tanf(6.283f / 65536 * Steering * MaxSteerAngle);
    sFactor = 0.5f * tana * (2 * WheelFrontAcross) / fabsf(WheelFrontAlong - WheelRearAlong);
    wheel[FL].KSteerAngle = 65536 / 6.283f * atan2f(tana, 1 - sFactor);
    wheel[FR].KSteerAngle = 65536 / 6.283f * atan2f(tana, 1 + sFactor);
    for (i = RL; i <= RR; i++) {
        wheel[i].LateralFriction = TireLateralFriction + (OutputHandbrakeOn ? TireHandbrakeFriction : 0);
        wheel[i].LateralSlip = TireLateralSlip + (OutputHandbrakeOn ? TireHandbrakeSlip : 0);
    }
}

static void make_wheel(Wheel *w, McdFrameworkID fw, MdtWorldID world, MstMaterialID tyreMat,
                       float along, float across, int steered)
{
    MeMatrix3 I = { { 1.8f * TireMass, 0, 0 }, { 0, 1.8f * TireMass, 0 }, { 0, 0, 1.8f * TireMass } };
    MdtConstraintID c;
    float lx = along * K_U2MEScale, ly = across * K_U2MEScale, lz = WheelVert * K_U2MEScale;

    memset(w, 0, sizeof *w);
    /* KTire: a sphere of the tyre's collision radius, its KarmaParamsRBFull */
    w->model = MstModelAndBodyCreate(u, (McdGeometryID)McdSphereCreate(fw, 34 * K_U2MEScale), 1.0f);
    w->body = McdModelGetBody(w->model);
    McdModelSetMaterial(w->model, tyreMat);
    MdtBodySetPosition(w->body, chassis_at[0] + lx, chassis_at[1] + ly, chassis_at[2] + lz);
    MdtBodySetInertiaTensor(w->body, I);
    MdtBodySetMass(w->body, TireMass);
    MdtBodyDisableNonSphericalInertia(w->body);
    MdtBodySetAngularVelocityDamping(w->body, 0);
    MdtBodySetLinearVelocityDamping(w->body, 0);
    MdtBodyEnable(w->body);
    w->RollFriction = TireRollFriction;  w->LateralFriction = TireLateralFriction;
    w->RollSlip = TireRollSlip;          w->LateralSlip = TireLateralSlip;
    w->MinSlip = TireMinSlip;            w->SlipRate = TireSlipRate;
    w->Softness = TireSoftness;          w->Adhesion = TireAdhesion;   w->Restitution = TireRestitution;

    /* KCarWheelJoint's defaults (KCarWheelJoint.uc), then KInitConstraintKarma */
    w->KProportionalGap = 8200; w->KMaxSteerTorque = 1000; w->KMaxSteerSpeed = 2600;
    w->bKSteeringLocked = 1;    w->KMaxSpeed = 1310700;
    w->KSuspLowLimit = -1; w->KSuspHighLimit = 1; w->KSuspStiffness = 50; w->KSuspDamping = 5; w->KSuspRef = 0;
    w->cw = MdtCarWheelCreate(world);
    c = MdtCarWheelQuaConstraint(w->cw);
    MdtConstraintSetBodies(c, chassis, w->body);
    MdtConstraintBodySetPositionRel(c, 0, lx, ly, lz);
    MdtConstraintBodySetAxesRel(c, 0, 0, 0, 1, 0, 1, 0);
    MdtConstraintBodySetPositionRel(c, 1, 0, 0, 0);
    MdtConstraintBodySetAxesRel(c, 1, 0, 0, 1, 0, 1, 0);
    MdtConstraintSetUserData(c, w);
    update_params(w);
    MdtConstraintEnable(c);
    McdSpaceDisablePair(chassisModel, w->model);       /* bKDisableCollision */

    /* KCar.KVehicleUpdateParams */
    w->bKSteeringLocked = !steered;
    if (steered) {
        w->KProportionalGap = SteerPropGap; w->KMaxSteerTorque = SteerTorque; w->KMaxSteerSpeed = SteerSpeed;
    }
    w->KSuspHighLimit = SuspHighLimit; w->KSuspLowLimit = SuspLowLimit;
    w->KSuspStiffness = SuspStiffness; w->KSuspDamping = SuspDamping; w->KMaxSpeed = MaxWheelSpeed;
    update_params(w);
}

int main(int argc, char **argv)
{
    MstUniverseSizes sz = MstUniverseDefaultSizes;
    McdFrameworkID fw;
    MdtWorldID world;
    MstBridgeID bridge;
    MstMaterialID tyreMat;
    static MeMatrix4 ground_tm = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } };
    MeMatrix3 I = { { 20 * ChassisMass, 0, 0 }, { 0, 30 * ChassisMass, 0 }, { 0, 0, 48 * ChassisMass } };
    MeVector3 com = { 0.05f, 0.0f, -2.7f };
    int s, i, nonfinite = 0, escaped = 0;
    float maxspeed = 0, handbrake_steps = 0;

    jitter = argc > 1 && strcmp(argv[1], "jitter") == 0;
    sz.dynamicBodiesMaxCount = 16;
    sz.dynamicConstraintsMaxCount = 128;
    sz.lengthScale = 0.95f;                 /* ME_UNIT_LENGTH */
    sz.massScale = 0.95f;                   /* ME_UNIT_MASS */
    u = MstUniverseCreate(&sz);
    if (!u) { fprintf(stderr, "universe create failed\n"); return 1; }
    fw = MstUniverseGetFramework(u);
    McdPrimitivesRegisterTypes(fw);
    McdPrimitivesRegisterInteractions(fw);
    world = MstUniverseGetWorld(u);
    bridge = MstUniverseGetBridge(u);
    MdtWorldSetGravity(world, 0, 0, 0);
    MdtWorldSetAutoDisable(world, 1);
    MdtWorldSetEpsilon(world, ME_EPSILON);
    MdtWorldSetAutoDisableVelocityThreshold(world, 0.1f);
    MdtWorldSetAutoDisableAccelerationThreshold(world, 0.25f);
    MdtWorldSetAutoDisableAngularVelocityThreshold(world, 0.005f);
    MdtWorldSetAutoDisableAngularAccelerationThreshold(world, 0.25f);
    MdtWorldSetGamma(world, MeCLAMP(6 * DT, 0, 0.5f));
    tyreMat = MstBridgeGetNewMaterial(bridge);
    MstBridgeSetPerContactCB(bridge, MstBridgeGetDefaultMaterial(), MstBridgeGetDefaultMaterial(), per_contact);
    MstBridgeSetPerContactCB(bridge, MstBridgeGetDefaultMaterial(), tyreMat, per_contact);

    /* the level: a plane */
    MstFixedModelCreate(u, (McdGeometryID)McdPlaneCreate(fw), ground_tm);

    /* the chassis: its KarmaParamsRBFull (inertia x mass, the COM offset, spherical inertia off) */
    chassisModel = MstModelAndBodyCreate(u, (McdGeometryID)McdBoxCreate(fw, 5.8f, 3.0f, 1.2f), 1.0f);
    chassis = McdModelGetBody(chassisModel);
    MdtBodySetPosition(chassis, chassis_at[0], chassis_at[1],
                       jitter ? nextafterf(chassis_at[2], INFINITY) : chassis_at[2]);
    MdtBodySetCenterOfMassRelativePosition(chassis, com);
    MdtBodySetInertiaTensor(chassis, I);
    MdtBodySetMass(chassis, ChassisMass);
    MdtBodyDisableNonSphericalInertia(chassis);
    MdtBodySetAngularVelocityDamping(chassis, 0);
    MdtBodySetLinearVelocityDamping(chassis, 0);
    MdtBodyEnable(chassis);

    /* KCar.PostNetBeginPlay: the tyres and their joints (lPos = along, across, vert; across mirrored right) */
    make_wheel(&wheel[FL], fw, world, tyreMat, WheelFrontAlong, WheelFrontAcross, 1);
    make_wheel(&wheel[FR], fw, world, tyreMat, WheelFrontAlong, -WheelFrontAcross, 1);
    make_wheel(&wheel[RL], fw, world, tyreMat, WheelRearAlong, WheelRearAcross, 0);
    make_wheel(&wheel[RR], fw, world, tyreMat, WheelRearAlong, -WheelRearAcross, 0);

    printf("step,c_x,c_y,c_z,c_fx,c_fy,c_fz,c_uz");
    for (i = 0; i < NW; i++) printf(",w%d_x,w%d_y,w%d_z,w%d_h,w%d_hr,w%d_sh,w%d_sr", i, i, i, i, i, i, i);
    printf(",fl_steer,fr_steer,fl_sr,fr_sr\n");

    for (s = 0; s < STEPS; s++) {
        MeMatrix4Ptr tm;
        input(s);
        car_tick();
        for (i = 0; i < NW; i++) wheel[i].bTireOnGround = 0;
        gravity(chassis);
        for (i = 0; i < NW; i++) {
            gravity(wheel[i].body);
            wheel_pre_step(&wheel[i]);
        }
        MstUniverseStep(u, DT);

        tm = MdtBodyGetTransformPtr(chassis);
        printf("%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g", s, (double)tm[3][0], (double)tm[3][1], (double)tm[3][2],
               (double)tm[0][0], (double)tm[0][1], (double)tm[0][2], (double)tm[2][2]);
        for (i = 0; i < NW; i++) {
            MdtCarWheelID cw = wheel[i].cw;
            MeMatrix4Ptr wt = MdtBodyGetTransformPtr(wheel[i].body);
            printf(",%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g", (double)wt[3][0], (double)wt[3][1], (double)wt[3][2],
                   (double)wheel[i].KWheelHeight, (double)MdtCarWheelGetHingeAngleRate(cw),
                   (double)MdtCarWheelGetSuspensionHeight(cw), (double)MdtCarWheelGetSuspensionRate(cw));
            if (!isfinite(wt[3][0]) || !isfinite(wt[3][1]) || !isfinite(wt[3][2])) nonfinite++;
            else if (fabs(wt[3][0]) > 1e3 || fabs(wt[3][1]) > 1e3 || fabs(wt[3][2]) > 1e3) escaped++;
        }
        printf(",%.9g,%.9g,%.9g,%.9g\n", (double)MdtCarWheelGetSteeringAngle(wheel[FL].cw),
               (double)MdtCarWheelGetSteeringAngle(wheel[FR].cw),
               (double)MdtCarWheelGetSteeringAngleRate(wheel[FL].cw),
               (double)MdtCarWheelGetSteeringAngleRate(wheel[FR].cw));
        if (!isfinite(tm[3][0]) || !isfinite(tm[3][1]) || !isfinite(tm[3][2])) nonfinite++;
        if (fabsf(ForwardVel) > maxspeed) maxspeed = fabsf(ForwardVel);
        if (OutputHandbrakeOn) handbrake_steps++;
    }

    /* the getters and setters nothing above reads */
    {
        MdtCarWheelID cw = wheel[FL].cw;
        MeVector3 v;
        MdtCarWheelGetSteeringAxis(cw, v);
        fprintf(stderr, "FL steering axis   : %.6f %.6f %.6f, hinge angle %.6f\n", (double)v[0], (double)v[1],
                (double)v[2], (double)MdtCarWheelGetHingeAngle(cw));
        fprintf(stderr, "FL suspension      : Kp %g Kd %g soft %g lo %g hi %g ref %g\n",
                (double)MdtCarWheelGetSuspensionKp(cw), (double)MdtCarWheelGetSuspensionKd(cw),
                (double)MdtCarWheelGetSuspensionLimitSoftness(cw), (double)MdtCarWheelGetSuspensionLowLimit(cw),
                (double)MdtCarWheelGetSuspensionHighLimit(cw), (double)MdtCarWheelGetSuspensionReference(cw));
        fprintf(stderr, "FL motors          : steer %g/%g hinge %g/%g, locked %d (RL %d)\n",
                (double)MdtCarWheelGetSteeringMotorDesiredVelocity(cw), (double)MdtCarWheelGetSteeringMotorMaxForce(cw),
                (double)MdtCarWheelGetHingeMotorDesiredVelocity(cw), (double)MdtCarWheelGetHingeMotorMaxForce(cw),
                (int)MdtCarWheelIsSteeringLocked(cw), (int)MdtCarWheelIsSteeringLocked(wheel[RL].cw));
    }
    fprintf(stderr, "top speed          : %.1f Unreal units/s, handbrake on %d step(s)\n",
            (double)maxspeed, (int)handbrake_steps);
    fprintf(stderr, "non-finite samples : %d\n", nonfinite);
    fprintf(stderr, "escaped (>1e3)     : %d\n", escaped);
    fprintf(stderr, "VERDICT: %s\n", (nonfinite == 0 && escaped == 0) ? "plausible" : "BLOWN UP");
    for (i = 0; i < NW; i++) MdtCarWheelDestroy(wheel[i].cw);
    MstUniverseDestroy(u);
    return (nonfinite || escaped) ? 1 : 0;
}
