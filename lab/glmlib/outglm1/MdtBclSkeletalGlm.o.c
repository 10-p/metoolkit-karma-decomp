/* ==== MdtBclAddSkeletalGlm ==== */

void MdtBclAddSkeletalGlm
               (MdtKeaConstraints *clist,MdtSkeletalGlm *constraint,MdtKeaTransformation *tlist,
               MdtKeaBody **blist,MdtBclSolverParameters *params)

{
  float fVar1;
  float fVar2;
  float fVar3;
  MdtSkeletalConeOption MVar4;
  float fVar5;
  float fVar6;
  float fVar7;
  float fVar8;
  MeReal *pMVar9;
  uint uVar10;
  MeReal *pMVar11;
  MeReal *pMVar12;
  MeReal *pMVar13;
  uint uVar14;
  MeReal *pMVar15;
  float *pfVar16;
  float *pfVar17;
  uint uVar18;
  uint uVar19;
  int iVar20;
  int iVar21;
  int iVar22;
  uint uVar23;
  int local_160;
  float local_148 [3];
  MeReal *local_13c;
  MeReal *local_138;
  MeReal *local_134;
  MeReal *local_130;
  float local_12c;
  float local_128;
  float local_11c [4];
  float local_10c;
  float local_108;
  float local_104;
  float local_100;
  float local_fc;
  float local_f8;
  float local_f4;
  float local_f0;
  float local_ec;
  float local_e8;
  float local_e4;
  float local_e0;
  MeReal local_dc [4];
  MeReal local_cc;
  MeReal local_c8;
  MeReal local_c4;
  MeReal local_c0;
  MeReal local_bc;
  MeReal local_b8;
  MeReal local_b4;
  MeReal local_b0;
  MeReal local_ac;
  MeReal local_a8;
  MeReal local_a4;
  MeReal local_a0;
  float local_9c [6];
  float local_84;
  float local_78;
  float afStack_6c [15];
  MeReal local_30 [3];
  float fStack_24;
  MeReal local_20 [4];
  MeReal local_10 [4];
  
  iVar20 = clist->num_rows_exc_padding;
  pMVar11 = clist->xi + iVar20;
  local_130 = clist->lo + iVar20;
  local_134 = clist->hi + iVar20;
  pMVar12 = clist->slipfactor + iVar20;
  local_138 = clist->c + iVar20;
  pMVar13 = clist->xgamma + iVar20;
  iVar20 = 0;
  do {
    uVar23 = clist->num_rows_inc_padding;
    uVar14 = uVar23 & 0x80000003;
    if ((int)uVar14 < 0) {
      uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
    }
    clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][0].col[iVar20][uVar14] = 0.0;
    uVar23 = clist->num_rows_inc_padding;
    uVar14 = uVar23 & 0x80000003;
    if ((int)uVar14 < 0) {
      uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
    }
    iVar22 = iVar20 + 1;
    clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][1].col[iVar20][uVar14] = 0.0;
    iVar20 = iVar22;
  } while (iVar22 != 6);
  *pMVar11 = 0.0;
  *pMVar12 = 0.0;
  *local_138 = 0.0;
  *pMVar13 = 0.0;
  iVar20 = 0;
  do {
    uVar23 = clist->num_rows_inc_padding + 1;
    uVar14 = uVar23 & 0x80000003;
    if ((int)uVar14 < 0) {
      uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
    }
    clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][0].col[iVar20][uVar14] = 0.0;
    uVar23 = clist->num_rows_inc_padding + 1;
    uVar14 = uVar23 & 0x80000003;
    if ((int)uVar14 < 0) {
      uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
    }
    iVar22 = iVar20 + 1;
    clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][1].col[iVar20][uVar14] = 0.0;
    iVar20 = iVar22;
  } while (iVar22 != 6);
  pMVar11[1] = 0.0;
  pMVar12[1] = 0.0;
  local_138[1] = 0.0;
  pMVar13[1] = 0.0;
  iVar20 = 0;
  do {
    uVar23 = clist->num_rows_inc_padding + 2;
    uVar14 = uVar23 & 0x80000003;
    if ((int)uVar14 < 0) {
      uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
    }
    clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][0].col[iVar20][uVar14] = 0.0;
    uVar23 = clist->num_rows_inc_padding + 2;
    uVar14 = uVar23 & 0x80000003;
    if ((int)uVar14 < 0) {
      uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
    }
    iVar22 = iVar20 + 1;
    clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][1].col[iVar20][uVar14] = 0.0;
    iVar20 = iVar22;
  } while (iVar22 != 6);
  pMVar11[2] = 0.0;
  pMVar12[2] = 0.0;
  local_138[2] = 0.0;
  pMVar13[2] = 0.0;
  clist->Jbody[clist->num_constraints][0] = (constraint->head).bodyindex[0];
  clist->Jbody[clist->num_constraints][1] = (constraint->head).bodyindex[1];
  iVar20 = (constraint->head).bodyindex[0];
  uVar23 = 3;
  pfVar16 = afStack_6c + 3;
  pMVar15 = (constraint->head).ref1[0] + 2;
  local_160 = 4;
  do {
    iVar22 = 4;
    pMVar9 = tlist[iVar20].R2;
    pfVar17 = pfVar16;
    do {
      pfVar16 = pfVar17 + 1;
      iVar22 = iVar22 + -1;
      *pfVar17 = *pMVar9 * *pMVar15 +
                 pMVar9[4] * pMVar15[1] +
                 pMVar9[-4] * pMVar15[-1] +
                 ((MdtKeaTransformation *)(pMVar9 + -8))->R0[0] * (*(MeVector4 *)(pMVar15 + -2))[0];
      pMVar9 = pMVar9 + 1;
      pfVar17 = pfVar16;
    } while (iVar22 != 0);
    pMVar15 = pMVar15 + 4;
    local_160 = local_160 + -1;
  } while (local_160 != 0);
  iVar22 = (constraint->head).bodyindex[1];
  if (iVar22 == -1) {
    local_dc[0] = (constraint->head).ref2[0][0];
    local_dc[1] = (constraint->head).ref2[0][1];
    local_dc[2] = (constraint->head).ref2[0][2];
    local_dc[3] = (constraint->head).ref2[0][3];
    local_cc = (constraint->head).ref2[1][0];
    local_c8 = (constraint->head).ref2[1][1];
    local_c4 = (constraint->head).ref2[1][2];
    local_c0 = (constraint->head).ref2[1][3];
    local_bc = (constraint->head).ref2[2][0];
    local_b8 = (constraint->head).ref2[2][1];
    local_b4 = (constraint->head).ref2[2][2];
    local_b0 = (constraint->head).ref2[2][3];
    local_ac = (constraint->head).ref2[3][0];
    local_a8 = (constraint->head).ref2[3][1];
    local_a4 = (constraint->head).ref2[3][2];
    local_a0 = (constraint->head).ref2[3][3];
  }
  else {
    local_13c = tlist[iVar22].R2;
    pfVar16 = local_dc;
    pMVar15 = (constraint->head).ref2[0] + 2;
    local_160 = 4;
    do {
      iVar21 = 4;
      pMVar9 = local_13c;
      pfVar17 = pfVar16;
      do {
        pfVar16 = pfVar17 + 1;
        iVar21 = iVar21 + -1;
        *pfVar17 = *pMVar9 * *pMVar15 +
                   pMVar9[-4] * pMVar15[-1] +
                   ((MdtKeaTransformation *)(pMVar9 + -8))->R0[0] *
                   (*(MeVector4 *)(pMVar15 + -2))[0] + pMVar9[4] * pMVar15[1];
        pMVar9 = pMVar9 + 1;
        pfVar17 = pfVar16;
      } while (iVar21 != 0);
      pMVar15 = pMVar15 + 4;
      local_160 = local_160 + -1;
    } while (local_160 != 0);
  }
  _Z27MdtBclAddSphericalRowsWorldP17MdtKeaConstraintsPKfS2_S2_S2_iS2_S2_
            (clist,tlist[iVar20].pos,tlist[iVar22].pos,local_30,&local_ac,(uint)(iVar22 != -1),
             (constraint->head).worldLinVel,(constraint->head).worldAngVel);
  MeQuaternionFromTM(local_10,afStack_6c + 3);
  MeQuaternionFromTM(local_20,local_dc);
  uVar14 = 0;
  pfVar16 = local_11c;
  do {
    fVar1 = local_10[uVar14];
    uVar10 = 0;
    pfVar17 = pfVar16;
    do {
      uVar10 = uVar10 + 1;
      pfVar16 = pfVar17 + 1;
      *pfVar17 = fVar1 * (&fStack_24)[uVar10];
      pfVar17 = pfVar16;
    } while (uVar10 < 4);
    uVar14 = uVar14 + 1;
  } while (uVar14 < 4);
  local_12c = local_e0 + local_f4 + local_108 + local_11c[0];
  local_128 = ((local_e4 - local_10c) + local_11c[1]) - local_f0;
  fVar1 = (local_100 - (local_e8 + local_fc)) + local_11c[2];
  fVar2 = ((local_f8 - local_ec) - local_104) + local_11c[3];
  local_9c[3] = ((local_12c * local_12c + local_128 * local_128) - fVar1 * fVar1) - fVar2 * fVar2;
  local_84 = (local_128 + local_128) * fVar1 - (local_12c + local_12c) * fVar2;
  local_78 = (local_12c + local_12c) * fVar1 + (local_128 + local_128) * fVar2;
  if (constraint->twistOption != MdtSkeletalTwistOptionFree) {
    local_148[0] = (((local_108 + local_11c[0]) - local_e0) - local_f4) * 0.5;
    local_148[1] = (local_11c[3] + local_104 + local_f8 + local_ec) * 0.5;
    local_148[2] = (((local_100 - local_11c[2]) + local_e8) - local_fc) * 0.5;
    if (constraint->twistOption == MdtSkeletalTwistOptionFixed) {
      iVar20 = 0;
      do {
        uVar23 = clist->num_rows_inc_padding + 3;
        uVar14 = uVar23 & 0x80000003;
        if ((int)uVar14 < 0) {
          uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
        }
        clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][0].col[iVar20][uVar14] = 0.0;
        uVar23 = clist->num_rows_inc_padding + 3;
        uVar14 = uVar23 & 0x80000003;
        if ((int)uVar14 < 0) {
          uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
        }
        iVar22 = iVar20 + 1;
        clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][1].col[iVar20][uVar14] = 0.0;
        iVar20 = iVar22;
      } while (iVar22 != 6);
      pMVar11[3] = 0.0;
      pMVar12[3] = 0.0;
      local_138[3] = 0.0;
      pMVar13[3] = 0.0;
      uVar23 = 0;
      do {
        uVar14 = clist->num_rows_inc_padding + 3;
        uVar10 = uVar14 & 0x80000003;
        if ((int)uVar10 < 0) {
          uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
        }
        clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][0].col[uVar23][uVar10] = 0.0;
        uVar14 = clist->num_rows_inc_padding + 3;
        uVar10 = uVar14 & 0x80000003;
        if ((int)uVar10 < 0) {
          uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
        }
        uVar18 = uVar23 + 1;
        clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][0].col[uVar23 + 3][uVar10] =
             local_148[uVar23];
        uVar23 = uVar18;
      } while (uVar18 < 3);
      if ((constraint->head).bodyindex[1] != -1) {
        uVar23 = 0;
        do {
          uVar14 = clist->num_rows_inc_padding + 3;
          uVar10 = uVar14 & 0x80000003;
          if ((int)uVar10 < 0) {
            uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
          }
          fVar1 = local_148[uVar23];
          clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][1].col[uVar23][uVar10] =
               0.0;
          uVar14 = clist->num_rows_inc_padding + 3;
          uVar10 = uVar14 & 0x80000003;
          if ((int)uVar10 < 0) {
            uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
          }
          uVar18 = uVar23 + 1;
          clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][1].col[uVar23 + 3][uVar10]
               = -fVar1;
          uVar23 = uVar18;
        } while (uVar18 < 3);
      }
      local_130[3] = -3.4028235e+38;
      local_134[3] = 3.4028235e+38;
      pMVar11[3] = -local_128;
      uVar23 = 4;
    }
    else {
      fVar1 = constraint->sin_half_twist_limit_angle * constraint->sin_half_twist_limit_angle;
      local_13c = (MeReal *)(1.0 - fVar1);
      fVar2 = (float)local_13c * local_128 * local_128 - fVar1 * local_12c * local_12c;
      if (0.0 < fVar2) {
        iVar20 = 0;
        do {
          uVar23 = clist->num_rows_inc_padding + 3;
          uVar14 = uVar23 & 0x80000003;
          if ((int)uVar14 < 0) {
            uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
          }
          clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][0].col[iVar20][uVar14] =
               0.0;
          uVar23 = clist->num_rows_inc_padding + 3;
          uVar14 = uVar23 & 0x80000003;
          if ((int)uVar14 < 0) {
            uVar14 = (uVar14 - 1 | 0xfffffffc) + 1;
          }
          iVar22 = iVar20 + 1;
          clist->Jstore[(int)(uVar23 + ((int)uVar23 >> 0x1f & 3U)) >> 2][1].col[iVar20][uVar14] =
               0.0;
          iVar20 = iVar22;
        } while (iVar22 != 6);
        pMVar11[3] = 0.0;
        pMVar12[3] = 0.0;
        local_138[3] = 0.0;
        pMVar13[3] = 0.0;
        local_9c[0] = (((local_10c - local_11c[1]) - local_f0) + local_e4) * 0.5;
        local_9c[1] = (((local_100 - local_11c[2]) + local_fc) - local_e8) * 0.5;
        local_9c[2] = ((local_f8 - (local_11c[3] + local_104)) + local_ec) * 0.5;
        uVar23 = 0;
        do {
          uVar14 = clist->num_rows_inc_padding + 3;
          uVar10 = uVar14 & 0x80000003;
          if ((int)uVar10 < 0) {
            uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
          }
          fVar3 = local_9c[uVar23];
          clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][0].col[uVar23][uVar10] =
               0.0;
          fVar3 = fVar1 * fVar3 * local_12c;
          uVar14 = clist->num_rows_inc_padding + 3;
          uVar10 = uVar14 & 0x80000003;
          fVar5 = (float)local_13c * local_148[uVar23] * local_128;
          fVar3 = (fVar3 + fVar3) - (fVar5 + fVar5);
          afStack_6c[uVar23] = fVar3;
          if ((int)uVar10 < 0) {
            uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
          }
          uVar18 = uVar23 + 1;
          clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][0].col[uVar23 + 3][uVar10]
               = fVar3;
          uVar23 = uVar18;
        } while (uVar18 < 3);
        if ((constraint->head).bodyindex[1] != -1) {
          uVar23 = 0;
          do {
            uVar14 = clist->num_rows_inc_padding + 3;
            uVar10 = uVar14 & 0x80000003;
            if ((int)uVar10 < 0) {
              uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
            }
            fVar1 = afStack_6c[uVar23];
            clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][1].col[uVar23][uVar10] =
                 0.0;
            uVar14 = clist->num_rows_inc_padding + 3;
            uVar10 = uVar14 & 0x80000003;
            if ((int)uVar10 < 0) {
              uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
            }
            uVar18 = uVar23 + 1;
            clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][1].col[uVar23 + 3]
            [uVar10] = -fVar1;
            uVar23 = uVar18;
          } while (uVar18 < 3);
        }
        local_130[3] = -3.4028235e+38;
        local_134[3] = 0.0;
        pMVar11[3] = fVar2;
        uVar23 = 4;
      }
    }
  }
  MVar4 = constraint->coneOption;
  if (((MVar4 != MdtSkeletalConeOptionFree) && (MVar4 != MdtSkeletalConeOptionSlot)) &&
     (MVar4 == MdtSkeletalConeOptionCone)) {
    fVar1 = constraint->sin_half_cone_limit_angle_1 * constraint->sin_half_cone_limit_angle_1;
    fVar3 = constraint->sin_half_cone_limit_angle_2 * constraint->sin_half_cone_limit_angle_2;
    fVar2 = 1.0 / SQRT(fVar3 + fVar1);
    fVar1 = local_78 * fVar1;
    fVar3 = local_84 * fVar3;
    fVar5 = SQRT((local_78 * fVar1 + local_84 * fVar3) / (local_9c[3] + 1.0 + local_9c[3] + 1.0));
    local_13c = (MeReal *)
                ((fVar5 - constraint->sin_half_cone_limit_angle_2 *
                          constraint->sin_half_cone_limit_angle_1) * fVar2);
    if (0.0 < (float)local_13c) {
      fVar8 = 1.0 / fVar5;
      fVar5 = fVar5 + fVar5;
      fVar7 = ((local_bc * fVar1 + local_cc * fVar3) * fVar8 - local_dc[0] * fVar5) * fVar2;
      fVar6 = ((local_b8 * fVar1 + local_c8 * fVar3) * fVar8 - local_dc[1] * fVar5) * fVar2;
      fVar2 = ((local_b4 * fVar1 + local_c4 * fVar3) * fVar8 - local_dc[2] * fVar5) * fVar2;
      local_148[0] = afStack_6c[5] * fVar6 - afStack_6c[4] * fVar2;
      local_148[1] = fVar2 * afStack_6c[3] - afStack_6c[5] * fVar7;
      local_148[2] = afStack_6c[4] * fVar7 - fVar6 * afStack_6c[3];
      iVar20 = 0;
      do {
        uVar14 = clist->num_rows_inc_padding + uVar23;
        uVar10 = uVar14 & 0x80000003;
        if ((int)uVar10 < 0) {
          uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
        }
        clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][0].col[iVar20][uVar10] = 0.0;
        uVar14 = clist->num_rows_inc_padding + uVar23;
        uVar10 = uVar14 & 0x80000003;
        if ((int)uVar10 < 0) {
          uVar10 = (uVar10 - 1 | 0xfffffffc) + 1;
        }
        iVar22 = iVar20 + 1;
        clist->Jstore[(int)(uVar14 + ((int)uVar14 >> 0x1f & 3U)) >> 2][1].col[iVar20][uVar10] = 0.0;
        iVar20 = iVar22;
      } while (iVar22 != 6);
      pMVar11[uVar23] = 0.0;
      pMVar12[uVar23] = 0.0;
      local_138[uVar23] = 0.0;
      pMVar13[uVar23] = 0.0;
      uVar14 = 0;
      do {
        uVar10 = clist->num_rows_inc_padding + uVar23;
        uVar18 = uVar10 & 0x80000003;
        if ((int)uVar18 < 0) {
          uVar18 = (uVar18 - 1 | 0xfffffffc) + 1;
        }
        clist->Jstore[(int)(uVar10 + ((int)uVar10 >> 0x1f & 3U)) >> 2][0].col[uVar14][uVar18] = 0.0;
        uVar10 = clist->num_rows_inc_padding + uVar23;
        uVar18 = uVar10 & 0x80000003;
        if ((int)uVar18 < 0) {
          uVar18 = (uVar18 - 1 | 0xfffffffc) + 1;
        }
        uVar19 = uVar14 + 1;
        clist->Jstore[(int)(uVar10 + ((int)uVar10 >> 0x1f & 3U)) >> 2][0].col[uVar14 + 3][uVar18] =
             local_148[uVar14];
        uVar14 = uVar19;
      } while (uVar19 < 3);
      if ((constraint->head).bodyindex[1] != -1) {
        uVar14 = 0;
        do {
          uVar10 = clist->num_rows_inc_padding + uVar23;
          uVar18 = uVar10 & 0x80000003;
          if ((int)uVar18 < 0) {
            uVar18 = (uVar18 - 1 | 0xfffffffc) + 1;
          }
          fVar1 = local_148[uVar14];
          clist->Jstore[(int)(uVar10 + ((int)uVar10 >> 0x1f & 3U)) >> 2][1].col[uVar14][uVar18] =
               0.0;
          uVar10 = clist->num_rows_inc_padding + uVar23;
          uVar18 = uVar10 & 0x80000003;
          if ((int)uVar18 < 0) {
            uVar18 = (uVar18 - 1 | 0xfffffffc) + 1;
          }
          uVar19 = uVar14 + 1;
          clist->Jstore[(int)(uVar10 + ((int)uVar10 >> 0x1f & 3U)) >> 2][1].col[uVar14 + 3][uVar18]
               = -fVar1;
          uVar14 = uVar19;
        } while (uVar19 < 3);
      }
      pMVar11[uVar23] = -(float)local_13c;
      local_130[uVar23] = 0.0;
      local_134[uVar23] = 3.4028235e+38;
      fVar1 = constraint->cone_stiffness;
      fVar2 = params->stepsize;
      fVar3 = constraint->cone_damping;
      if (pMVar12[uVar23] < 0.0) {
        pMVar12[uVar23] = 0.0;
      }
      pMVar13[uVar23] =
           (1.0 / (fVar1 * fVar2 + fVar3)) * constraint->cone_stiffness * params->stepsize;
      MdtBclEndConstraint(clist,uVar23 + 1);
      return;
    }
  }
  MdtBclEndConstraint(clist,uVar23);
  return;
}


