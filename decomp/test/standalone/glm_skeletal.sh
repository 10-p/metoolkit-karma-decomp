#!/usr/bin/env bash
# glm_skeletal.sh — the recovered MdtSkeletalGlm (GlmLib.dll's skeletal joint) against the code it came from.
#
#   ./glm_skeletal.sh                  # the product's sources; KD_GLM_SRC=<dir> takes the two revision
#                                      # sources from there instead (a recover.py tree's allobj/)
#
# WHY A GATE OF ITS OWN. Every other object here is recovered from MathEngine's gcc archives, and the i386
# acceptance test can hold it to the bytes the recovery compiles to. The revision Unreal II's GlmLib.dll links
# (sin and cos of each half limit angle) exists only as MSVC code inside that DLL, so no gcc object is its
# yardstick. Its yardstick is the DLL's code ITSELF: lab/glmlib/allobj/*.o are those bytes, lifted with their
# relocations by tools/extract_dll_revision.py and round-tripped against the DLL, and they RUN here — stdcall,
# x87, beside the recovered product — on the same inputs as the recovered C. glm_skeletal.c says what each arm
# compares. The verdicts that make it a gate:
#
#   api, recovered, self   0 differences (bit for bit: every field, every getter, every row of every call)
#   trajectory             bit-identical bodies, the shipped solver driving against the recovered one
#   sdk                    MUST differ: the SDK's cos-only MdtBclAddSkeletal on a joint set up the same way.
#                          If it did not, this gate could not tell the two revisions apart.
#
# i386 only, by construction (the oracle is 32-bit code); x87 with MSVC's control word (0x027f). The arms
# that compare are deterministic, so one run is a result.
set -uo pipefail
. "$(cd "$(dirname "$0")" && pwd)/../../lib/kd-paths.sh"
kd_require_metoolkit || exit 2
W=$(mktemp -d)
[ "${KD_KEEP:-0}" = 1 ] || trap 'rm -rf "$W"' EXIT
LIFTED="$KD_LAB_DIR/glmlib/allobj"
for o in MdtSkeletalGlm MdtBclSkeletalGlm; do
    [ -f "$LIFTED/$o.o" ] || { echo "  no lifted object $LIFTED/$o.o"; exit 2; }
done

srcs=()
while read -r lib file; do
    case "$lib" in ''|\#*) continue ;; esac
    case "$file" in
        MdtSkeletalGlm.c|MdtBclSkeletalGlm.c) [ -n "${KD_GLM_SRC:-}" ] && { srcs+=("$KD_GLM_SRC/$file"); continue; } ;;
    esac
    srcs+=("$KD_MD_SRC/$lib/$file")
done < "$KD_MD/library-map.txt"
if [ -n "${KD_GLM_SRC:-}" ] && ! printf '%s\n' "${srcs[@]}" | grep -q 'MdtSkeletalGlm\.c$'; then
    srcs+=("$KD_GLM_SRC/MdtSkeletalGlm.c" "$KD_GLM_SRC/MdtBclSkeletalGlm.c")   # a product without them yet
fi
for c in "${srcs[@]}"; do [ -f "$c" ] || { echo "  no such source: $c"; exit 2; }; done
printf '%s\n' "${srcs[@]}" | grep -q 'MdtBclSkeletalGlm\.c$' || { echo "  the product has no MdtSkeletalGlm (library-map.txt); set KD_GLM_SRC"; exit 2; }
echo "  candidate: ${#srcs[@]} source(s), the revision's from ${KD_GLM_SRC:-$KD_MD_SRC}"

# The product's flags (metoolkit_decomp/CMakeLists.txt MD_C_FLAGS), i386 x87.
PF="-std=gnu99 -fno-strict-aliasing -w -Wno-int-conversion -Wno-incompatible-pointer-types"
PF="$PF -DLINUX=1 -DME_FORCE_CDECL=1 -I$KD_MD_INC $KD_INCS -O2 -m32 -mfpmath=387 -fno-pic"
mkdir -p "$W/c32"
# shellcheck disable=SC2016,SC2086
printf '%s\n' "${srcs[@]}" | xargs -P "${KD_JOBS:-4}" -I{} sh -c '
    d=$1 c=$2; shift 2
    o="$d/$(basename "$c" .c).o"
    "$@" -c -o "$o" "$c" 2>"${o%.o}.err" || { echo "  did not compile: $c"; exit 255; }
' _ "$W/c32" {} gcc $PF || exit 2

# The oracle: GlmLib.dll's bytes with every symbol prefixed, so they sit beside the recovered names. Its two
# DATA references to the constraint framework (stored in the joint, called later by the recovered world, cdecl)
# go back to the plain names; its CALLS go through the stdcall thunks in glm_skeletal.c.
for o in MdtSkeletalGlm MdtBclSkeletalGlm; do
    objcopy --prefix-symbols=glm_ "$LIFTED/$o.o" "$W/glm_$o.o"
done
objcopy --redefine-sym glm_BaseConstraintSetBodies=BaseConstraintSetBodies \
        --redefine-sym glm_BaseConstraintSetAxis=BaseConstraintSetAxis "$W/glm_MdtSkeletalGlm.o"
# shellcheck disable=SC2086
gcc -m32 -mfpmath=387 -O1 -std=gnu99 -w -DLINUX -DME_FORCE_CDECL=1 -I"$KD_MD_INC" $KD_INCS -no-pie -fno-pic \
    -o "$W/run" "$KD_T_STD/glm_skeletal.c" "$W"/glm_*.o "$W"/c32/*.o -lstdc++ -lm || exit 2
"$W/run" "$@"; st=$?
[ $# = 0 ] || [ "$1" = lp64 ] || exit $st

# The LP64 leg: the recovered revision alone (no oracle: it is 32-bit code), the same four scenes built at i386
# SSE and at x86-64 from the same product, the trajectory hashes compared — bit-identical, as the project holds
# every 64-bit build to its 32-bit control (lp64_pipeline.sh). A 32-bit layout left in the revision (a pointer
# slot read as four bytes, an offset baked at i386) moves the 64-bit trajectory; the API arm cannot see that.
SF="-std=gnu99 -fno-strict-aliasing -w -Wno-int-conversion -Wno-incompatible-pointer-types -DLINUX=1"
SF="$SF -DME_FORCE_CDECL=1 -I$KD_MD_INC $KD_INCS -O2 -ffp-contract=off -fno-pic"
for wd in "s32:-m32 -msse2 -mfpmath=sse" "s64:-m64"; do
    tag=${wd%%:*}; mf=${wd#*:}
    mkdir -p "$W/$tag"
    # shellcheck disable=SC2016,SC2086
    printf '%s\n' "${srcs[@]}" | xargs -P "${KD_JOBS:-4}" -I{} sh -c '
        d=$1 c=$2; shift 2
        o="$d/$(basename "$c" .c).o"
        "$@" -c -o "$o" "$c" 2>"${o%.o}.err" || { echo "  did not compile: $c"; exit 255; }
    ' _ "$W/$tag" {} gcc $mf $SF || exit 2
    # shellcheck disable=SC2086
    gcc $mf -O1 -ffp-contract=off -std=gnu99 -w -DLINUX -DME_FORCE_CDECL=1 -DKD_GLM_NO_ORACLE -I"$KD_MD_INC" $KD_INCS -no-pie -fno-pic \
        -o "$W/$tag/run" "$KD_T_STD/glm_skeletal.c" "$W/$tag"/*.o -lstdc++ -lm || exit 2
    "$W/$tag/run" plain | grep 'plain seed' > "$W/$tag.out" || { echo "  $tag: the scene did not run"; exit 1; }
done
if cmp -s "$W/s32.out" "$W/s64.out"; then
    echo "  lp64      4 scene(s), x86-64 trajectory BIT-IDENTICAL to i386 SSE ($(awk '{print $4}' "$W/s64.out" | tr '\n' ' '))"
else
    echo "  lp64      DIFFERS from i386 SSE:"; paste "$W/s32.out" "$W/s64.out"; exit 1
fi
exit $st
