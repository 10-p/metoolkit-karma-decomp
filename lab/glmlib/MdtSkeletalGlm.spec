# MdtSkeletalGlm.o — GlmLib.dll's MdtSkeletal (Unreal II retail, GlmLib.dll 2,833,920 bytes), lifted by
# decomp/tools/extract_dll_revision.py. The functions in MathEngine's MdtSkeletal.obj order; the SDK name each
# address is the revision of is in the comment. Sizes end at the function's last instruction (MSVC pads to 16).
library Mdt                                 # the product library it is laid out in (split_libraries.py)
func 0x101ce580  77 MdtSkeletalGlmCreate                     # MdtSkeletalCreate (the SDK's bytes; bclFunction differs)
func 0x101ce5d0 161 MdtSkeletalGlmReset                      # MdtSkeletalReset
func 0x101ce680   7 MdtSkeletalGlmQuaConstraint              # MdtSkeletalQuaConstraint (folded with every Qua)
func 0x101ce690  24 MdtConstraintDCastSkeletalGlm            # MdtConstraintDCastSkeletal (tag 9, the SDK's bytes)
func 0x101ce6b0  13 MdtSkeletalGlmGetConeOption
func 0x101ce6c0  20 MdtSkeletalGlmGetConePrimaryLimitAngle
func 0x101ce6e0  20 MdtSkeletalGlmGetConeSecondaryLimitAngle
func 0x101ce700  13 MdtSkeletalGlmGetConeStiffness
func 0x101ce710  13 MdtSkeletalGlmGetConeDamping
func 0x101ce720  13 MdtSkeletalGlmGetTwistOption
func 0x101ce730  20 MdtSkeletalGlmGetTwistLimitAngle
func 0x101ce750  13 MdtSkeletalGlmGetTwistStiffness
func 0x101ce760  13 MdtSkeletalGlmGetTwistDamping
func 0x101ceb80  17 MdtSkeletalGlmSetConeOption
func 0x101ceba0  35 MdtSkeletalGlmSetConePrimaryLimitAngle
func 0x101cebd0  35 MdtSkeletalGlmSetConeSecondaryLimitAngle
func 0x101cec00  17 MdtSkeletalGlmSetConeStiffness
func 0x101cec20  17 MdtSkeletalGlmSetConeDamping
func 0x101cec40  17 MdtSkeletalGlmSetTwistOption
func 0x101cec60  35 MdtSkeletalGlmSetTwistLimitAngle
func 0x101cec90  17 MdtSkeletalGlmSetTwistStiffness
func 0x101cecb0  17 MdtSkeletalGlmSetTwistDamping
# what the lifted code calls or stores (analysis of GlmLib.dll's Karma: these addresses are the SDK functions
# byte for byte; _CIasin is the MSVC run time's x87 asin, argument and result on the FPU stack)
import 0x101cd550 BaseConstraintCreate
import 0x101cd590 BaseConstraintReset
import 0x101cd6f0 BaseConstraintSetBodies
import 0x101cd720 BaseConstraintSetAxis
import 0x101cda10 MdtConstraintDisable
import 0x101cda80 MdtConstraintIsEnabled
import 0x101d6f90 MdtBclAddSkeletalGlm
import 0x1017e2ec _CIasin
# prototypes for Ghidra (decomp/tools/gen_revision_protos.py) of what the public headers do not declare; the
# lifted code is MSVC's stdcall, and so are the functions it calls
proto MdtConstraintID __stdcall BaseConstraintCreate(MdtWorldID w);
proto void __stdcall BaseConstraintReset(MdtConstraintID c);
proto void __stdcall BaseConstraintSetBodies(MdtConstraintID c, MdtBodyID b1, MdtBodyID b2);
proto void __stdcall BaseConstraintSetAxis(MdtConstraintID c, MeReal px, MeReal py, MeReal pz);
proto double _CIasin(double x);
