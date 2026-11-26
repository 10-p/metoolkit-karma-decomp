# MdtBclSkeletalGlm.o — GlmLib.dll's MdtBclAddSkeletal, the solver function of MdtSkeletalGlm's joints (stored
# in the constraint's bclFunction by MdtSkeletalGlmCreate), lifted by decomp/tools/extract_dll_revision.py.
library MdtBcl                                 # the product library it is laid out in (split_libraries.py)
func 0x101d6f90 3362 MdtBclAddSkeletalGlm                    # MdtBclAddSkeletal (SDK 4509 bytes)
import 0x101d22c0 MdtBclEndConstraint
import 0x101d24c0 _Z27MdtBclAddSphericalRowsWorldP17MdtKeaConstraintsPKfS2_S2_S2_iS2_S2_
import 0x101e36a0 MeQuaternionFromTM
proto void __stdcall _Z27MdtBclAddSphericalRowsWorldP17MdtKeaConstraintsPKfS2_S2_S2_iS2_S2_(MdtKeaConstraints *clist, const MeReal *a, const MeReal *b, const MeReal *c, const MeReal *d, int e, const MeReal *f, const MeReal *g);
# (MeMath.h declares it with MeVector4/MeMatrix4 parameters: C decays them to pointers, Ghidra's parser passes
# them by value, 80 bytes of stack, and every frame access after the call is wrong. This one replaces it.)
proto void __stdcall MeQuaternionFromTM(MeReal *q, const void *tm);
# The solver function's own prototype (MdtBclAddConstraintFn, the SDK's order) with the constraint typed as what
# the function reads it as — without DWARF the type is what names the fields.
proto void __stdcall MdtBclAddSkeletalGlm(MdtKeaConstraints *clist, MdtSkeletalGlm *constraint, MdtKeaTransformation *tlist, MdtKeaBody **blist, MdtBclSolverParameters *params);
