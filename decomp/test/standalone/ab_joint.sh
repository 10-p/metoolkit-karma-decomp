#!/usr/bin/env bash
# ab_joint.sh — the recovered joint solvers against MathEngine's own, call by call, inside XMP's vehicle scenes.
#
#   ./ab_joint.sh                 # the product's MdtBcl.c and MeMath.c, both scenes
#   KD_AB_SRC=<dir> ./ab_joint.sh # MdtBcl.c and MeMath.c from a recover.py tree's allobj/ instead
#
# The scene runs on the SHIPPED i386 library; every call of MdtBclAddCarWheel, MdtBclAddConeLimit,
# MdtBclAddHinge, MdtBclAddBSJoint, MdtBclAddContactGroup, MeQuaternionFromTM and MeQuaternionFiniteRotation is
# run twice, shipped and recovered (the product's object at -m32 -O2, x87, its symbols renamed rec_*), on the
# same input, and every word the two write is compared; the shipped result goes on. ab_joint.c says why.
#
# THE VERDICT, per function: the row bookkeeping identical in every call; every value within VALUE_BOUND (1e-5)
# of the shipped one and, where it is 1e-3 or more, within ULP_BOUND (512) units in the last place. Measured on
# the product (docs/STATE.md, 2026-12-06 (vehicles)): at most 1.2e-7 and 64 ulp, x87 rounding where gcc 3.2 and
# gcc 15 spill at different places. A wrong term is not: MdtBclAddCarWheel with its suspension's high limit
# x1.001 reads 5e-4, with Kd x1.0001 1,128 ulp. The control (KD_SELFTEST=1, the shipped function on both
# sides) must read zero.
set -uo pipefail
. "$(cd "$(dirname "$0")" && pwd)/../../lib/kd-paths.sh"
kd_require_metoolkit || exit 2
W=$(mktemp -d)
[ "${KD_KEEP:-0}" = 1 ] || trap 'rm -rf "$W"' EXIT
VALUE_BOUND="${KD_AB_BOUND:-1e-5}"
ULP_BOUND="${KD_AB_ULP:-512}"

BCL="${KD_AB_SRC:+$KD_AB_SRC/MdtBcl.c}"; BCL="${BCL:-$KD_MD_SRC/MdtBcl/MdtBcl.c}"
MEM="${KD_AB_SRC:+$KD_AB_SRC/MeMath.c}"; MEM="${MEM:-$KD_MD_SRC/MeGlobals/MeMath.c}"
PF="-m32 -O2 -fno-pic -std=gnu99 -fno-strict-aliasing -w -Wno-int-conversion -Wno-incompatible-pointer-types"
PF="$PF -DLINUX=1 -DME_FORCE_CDECL=1 -I$KD_MD_INC $KD_INCS"
HF="-m32 -O2 -fno-pic -std=gnu99 -w -DLINUX -DME_FORCE_CDECL=1 $KD_INCS"
WRAP=""
for f in MdtBclAddCarWheel MdtBclAddConeLimit MdtBclAddHinge MdtBclAddBSJoint MdtBclAddContactGroup \
         MeQuaternionFromTM MeQuaternionFiniteRotation; do
    WRAP="$WRAP -Wl,--wrap=$f"
done

for c in "$BCL" "$MEM"; do
    b=$(basename "$c" .c)
    # shellcheck disable=SC2086
    gcc $PF -c -o "$W/rec_$b.o" "$c" 2>"$W/rec_$b.err" || { echo "  $b did not compile:"; head -3 "$W/rec_$b.err"; exit 2; }
    nm --defined-only "$W/rec_$b.o" | awk '$2 ~ /^[TDBRWV]$/ {print $3, "rec_" $3}' > "$W/rec_$b.map"
    objcopy --redefine-syms="$W/rec_$b.map" "$W/rec_$b.o" || exit 2
done
# shellcheck disable=SC2086
gcc $HF -c -o "$W/ab_joint.o" "$KD_T_STD/ab_joint.c" || exit 2

rc=0
for s in scene_car scene_hinge; do
    # shellcheck disable=SC2086
    gcc $HF -Dmain=kd_scene_main -c -o "$W/$s.o" "$KD_T_STD/$s.c" || exit 2
    # shellcheck disable=SC2086
    gcc -m32 -no-pie -o "$W/ab_$s" "$W/ab_joint.o" "$W/$s.o" "$W"/rec_*.o $WRAP \
        -Wl,--start-group "$KD_MT_LIB"/*.a -Wl,--end-group -lstdc++ -lm 2>"$W/ld_$s.err" \
        || { echo "  $s: link failed"; head -5 "$W/ld_$s.err"; exit 2; }
    echo "== $s"
    KD_SELFTEST=1 "$W/ab_$s" > /dev/null 2> "$W/self_$s.txt"
    "$W/ab_$s" > /dev/null 2> "$W/ab_$s.txt"
    grep '^ab ' "$W/ab_$s.txt" | sed 's/^ab /  /'
    # the control: the shipped function on both sides must read zero, or the snapshot measures itself
    if awk '/^ab / && ($0 ~ /differing +[1-9]/ || $NF+0 > 0) {bad=1} END {exit !bad}' "$W/self_$s.txt"; then
        echo "  !! CONTROL (shipped against shipped) is not zero:"; grep '^ab ' "$W/self_$s.txt"; rc=1
    fi
    python3 - "$W/ab_$s.txt" "$VALUE_BOUND" "$ULP_BOUND" <<'PY' || rc=1
import re, sys
bound, ulp_bound = float(sys.argv[2]), int(sys.argv[3])
bad = 0
for line in open(sys.argv[1]):
    if not line.startswith('ab '):
        continue
    m = re.search(r'max ([0-9.e+-]+)', line)
    bk = re.search(r'bookkeeping (\d+)', line)
    name = line.split()[1]
    if bk and int(bk.group(1)):
        print(f'  !! {name}: the row bookkeeping differs in {bk.group(1)} word(s) — another set of rows')
        bad = 1
    if m and float(m.group(1)) > bound:
        print(f'  !! {name}: a value differs by {m.group(1)}, past {bound:g}')
        bad = 1
    u = re.search(r'\((\d+) ulp\)', line)
    if u and int(u.group(1)) > ulp_bound:
        print(f'  !! {name}: a value of 1e-3 or more differs by {u.group(1)} ulp, past {ulp_bound}')
        bad = 1
sys.exit(bad)
PY
done
echo "  -> $([ $rc = 0 ] && echo PASS || echo FAIL) (bookkeeping exact, values within $VALUE_BOUND and $ULP_BOUND ulp; control zero)"
exit $rc
