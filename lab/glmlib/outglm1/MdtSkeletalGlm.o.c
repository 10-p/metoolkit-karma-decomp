/* ==== MdtSkeletalGlmCreate ==== */

MdtSkeletalGlmID MdtSkeletalGlmCreate(MdtWorldID w)

{
  MdtSkeletalGlmID j;
  
  j = (MdtSkeletalGlmID)BaseConstraintCreate(w);
  if (j == (MdtSkeletalGlmID)0x0) {
    return (MdtSkeletalGlmID)0x0;
  }
  (j->head).tag = 9;
  (j->head).bclFunction = MdtBclAddSkeletalGlm;
  (j->head).maxRows = 5;
  (j->head).setBodyFunc = BaseConstraintSetBodies;
  (j->head).setAxisFunc = BaseConstraintSetAxis;
  MdtSkeletalGlmReset(j);
  return j;
}


/* ==== MdtSkeletalGlmReset ==== */

void MdtSkeletalGlmReset(MdtSkeletalGlmID j)

{
  MdtConstraintID pMVar1;
  MeBool MVar2;
  float10 fVar3;
  float10 fVar4;
  
  pMVar1 = MdtSkeletalGlmQuaConstraint(j);
  MVar2 = MdtConstraintIsEnabled(pMVar1);
  if (MVar2 != 0) {
    pMVar1 = MdtSkeletalGlmQuaConstraint(j);
    MdtConstraintDisable(pMVar1);
  }
  fVar3 = (float10)fsin((float10)0.39269909262657166);
  j->twistOption = MdtSkeletalTwistOptionFixed;
  j->coneOption = MdtSkeletalConeOptionCone;
  j->combinedLimits = 0;
  j->twist_stiffness = 3.4028235e+38;
  j->cone_stiffness = 3.4028235e+38;
  j->twist_damping = 3.4028235e+38;
  j->cone_damping = 3.4028235e+38;
  j->sin_half_twist_limit_angle = (float)fVar3;
  fVar4 = (float10)fcos((float10)0.39269909262657166);
  j->cos_half_twist_limit_angle = (float)fVar4;
  j->sin_half_cone_limit_angle_1 = (float)fVar3;
  j->cos_half_cone_limit_angle_1 = (float)fVar4;
  j->sin_half_cone_limit_angle_2 = (float)fVar3;
  j->cos_half_cone_limit_angle_2 = (float)fVar4;
  pMVar1 = MdtSkeletalGlmQuaConstraint(j);
  BaseConstraintReset(pMVar1);
  return;
}


/* ==== MdtSkeletalGlmQuaConstraint ==== */

MdtConstraintID MdtSkeletalGlmQuaConstraint(MdtSkeletalGlmID j)

{
  return (MdtConstraintID)j;
}


/* ==== MdtConstraintDCastSkeletalGlm ==== */

MdtSkeletalGlmID MdtConstraintDCastSkeletalGlm(MdtConstraintID c)

{
  return (MdtSkeletalGlmID)((uint)c & ((c->head).tag != 9) - 1);
}


/* ==== MdtSkeletalGlmGetConeOption ==== */

MdtSkeletalConeOption MdtSkeletalGlmGetConeOption(MdtSkeletalGlmID j)

{
  return j->coneOption;
}


/* ==== MdtSkeletalGlmGetConePrimaryLimitAngle ==== */

MeReal MdtSkeletalGlmGetConePrimaryLimitAngle(MdtSkeletalGlmID j)

{
  float10 fVar1;
  
  fVar1 = _CIasin((float10)j->sin_half_cone_limit_angle_1);
  return (MeReal)(fVar1 + fVar1);
}


/* ==== MdtSkeletalGlmGetConeSecondaryLimitAngle ==== */

MeReal MdtSkeletalGlmGetConeSecondaryLimitAngle(MdtSkeletalGlmID j)

{
  float10 fVar1;
  
  fVar1 = _CIasin((float10)j->sin_half_cone_limit_angle_2);
  return (MeReal)(fVar1 + fVar1);
}


/* ==== MdtSkeletalGlmGetConeStiffness ==== */

MeReal MdtSkeletalGlmGetConeStiffness(MdtSkeletalGlmID j)

{
  return j->cone_stiffness;
}


/* ==== MdtSkeletalGlmGetConeDamping ==== */

MeReal MdtSkeletalGlmGetConeDamping(MdtSkeletalGlmID j)

{
  return j->cone_damping;
}


/* ==== MdtSkeletalGlmGetTwistOption ==== */

MdtSkeletalTwistOption MdtSkeletalGlmGetTwistOption(MdtSkeletalGlmID j)

{
  return j->twistOption;
}


/* ==== MdtSkeletalGlmGetTwistLimitAngle ==== */

MeReal MdtSkeletalGlmGetTwistLimitAngle(MdtSkeletalGlmID j)

{
  float10 fVar1;
  
  fVar1 = _CIasin((float10)j->sin_half_twist_limit_angle);
  return (MeReal)(fVar1 + fVar1);
}


/* ==== MdtSkeletalGlmGetTwistStiffness ==== */

MeReal MdtSkeletalGlmGetTwistStiffness(MdtSkeletalGlmID j)

{
  return j->twist_stiffness;
}


/* ==== MdtSkeletalGlmGetTwistDamping ==== */

MeReal MdtSkeletalGlmGetTwistDamping(MdtSkeletalGlmID j)

{
  return j->twist_damping;
}


/* ==== MdtSkeletalGlmSetConeOption ==== */

void MdtSkeletalGlmSetConeOption(MdtSkeletalGlmID j,MdtSkeletalConeOption co)

{
  j->coneOption = co;
  return;
}


/* ==== MdtSkeletalGlmSetConePrimaryLimitAngle ==== */

void MdtSkeletalGlmSetConePrimaryLimitAngle(MdtSkeletalGlmID j,MeReal theta)

{
  float10 fVar1;
  
  fVar1 = (float10)fsin((float10)theta * (float10)0.5);
  j->sin_half_cone_limit_angle_1 = (float)fVar1;
  fVar1 = (float10)fcos((float10)theta * (float10)0.5);
  j->cos_half_cone_limit_angle_1 = (float)fVar1;
  return;
}


/* ==== MdtSkeletalGlmSetConeSecondaryLimitAngle ==== */

void MdtSkeletalGlmSetConeSecondaryLimitAngle(MdtSkeletalGlmID j,MeReal theta)

{
  float10 fVar1;
  
  fVar1 = (float10)fsin((float10)theta * (float10)0.5);
  j->sin_half_cone_limit_angle_2 = (float)fVar1;
  fVar1 = (float10)fcos((float10)theta * (float10)0.5);
  j->cos_half_cone_limit_angle_2 = (float)fVar1;
  return;
}


/* ==== MdtSkeletalGlmSetConeStiffness ==== */

void MdtSkeletalGlmSetConeStiffness(MdtSkeletalGlmID j,MeReal kp)

{
  j->cone_stiffness = kp;
  return;
}


/* ==== MdtSkeletalGlmSetConeDamping ==== */

void MdtSkeletalGlmSetConeDamping(MdtSkeletalGlmID j,MeReal kd)

{
  j->cone_damping = kd;
  return;
}


/* ==== MdtSkeletalGlmSetTwistOption ==== */

void MdtSkeletalGlmSetTwistOption(MdtSkeletalGlmID j,MdtSkeletalTwistOption to)

{
  j->twistOption = to;
  return;
}


/* ==== MdtSkeletalGlmSetTwistLimitAngle ==== */

void MdtSkeletalGlmSetTwistLimitAngle(MdtSkeletalGlmID j,MeReal theta)

{
  float10 fVar1;
  
  fVar1 = (float10)fsin((float10)theta * (float10)0.5);
  j->sin_half_twist_limit_angle = (float)fVar1;
  fVar1 = (float10)fcos((float10)theta * (float10)0.5);
  j->cos_half_twist_limit_angle = (float)fVar1;
  return;
}


/* ==== MdtSkeletalGlmSetTwistStiffness ==== */

void MdtSkeletalGlmSetTwistStiffness(MdtSkeletalGlmID j,MeReal kp)

{
  j->twist_stiffness = kp;
  return;
}


/* ==== MdtSkeletalGlmSetTwistDamping ==== */

void MdtSkeletalGlmSetTwistDamping(MdtSkeletalGlmID j,MeReal kd)

{
  j->twist_damping = kd;
  return;
}


