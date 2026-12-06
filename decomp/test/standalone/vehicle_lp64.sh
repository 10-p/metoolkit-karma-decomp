#!/usr/bin/env bash
# vehicle_lp64.sh — Unreal II XMP's car and its hinges and cone limits (scene_car.c, scene_hinge.c): the
# recovered product against MathEngine's SHIPPED library at i386, at LP64 against its 32-bit control, and at
# wasm32 under node.
#
#   ./vehicle_lp64.sh                                       # the product: metoolkit_decomp/src, both scenes
#   ./vehicle_lp64.sh scene_car                             # one scene
#   KD_VEHICLE_SRC=/tmp/kd_lp64/allobj ./vehicle_lp64.sh    # a post-passed generator tree instead
#   KD_KEEP=1 ./vehicle_lp64.sh                             # keep the binaries and the trajectories
#   KD_WASMFLAGS="-O3 -pthread -DNO_SSE_SUPPORT=1" ./vehicle_lp64.sh   # wasm32 as the shipping web build
#   KD_CC64=$KD_NDK/x86_64-linux-android24-clang KD_LIBS64="-lc++abi -lm" KD_LDFLAGS64=-static ./vehicle_lp64.sh
#
# WHAT IT ANSWERS. UT2004 never instantiates a car-wheel joint and its census never enters MdtHinge, so no other
# gate here executes MdtCarWheel, MdtBclAddCarWheel, MdtConeLimit or the hinge's limit machinery. XMP's vehicles
# and its Golem ragdolls run all of it every step. Do the recovered objects drive those scenes the way
# MathEngine's do, at every width the product ships at?
#
# Five builds of each scene: ref (the SHIPPED i386 archives, x87, as substitute_test.sh's baseline), x87 (the
# product at i386, every object at once), c32 (the product at i386 with SSE math: the 32-bit control), c64 (the
# product at LP64; KD_CC64 for another ABI) and wasm32 (the product as emcc builds it, run under node, where an
# indirect call to a function of another type traps). scene_compare.py reads the trajectories.
set -uo pipefail
. "$(cd "$(dirname "$0")" && pwd)/../../lib/kd-paths.sh"
kd_require_metoolkit || exit 2

CC64="${KD_CC64:-gcc}"
RUN64="${KD_RUN64:-}"
W=$(mktemp -d)
[ "${KD_KEEP:-0}" = 1 ] || trap 'rm -rf "$W"' EXIT
SCENES=("$@")
[ ${#SCENES[@]} -eq 0 ] && SCENES=(scene_car scene_hinge)

# A generator tree (KD_VEHICLE_SRC) has the SDK's objects; the hull replacement, and the GlmLib revision a tree of
# its own carries (recover.py --revision), come from the product and are named.
srcs=()
fromproduct=""
while read -r lib file; do
    case "$lib" in ''|\#*) continue ;; esac
    if [ -n "${KD_VEHICLE_SRC:-}" ] && [ "$lib" != McdConvexCreateHull ] && [ -f "$KD_VEHICLE_SRC/$file" ]; then
        srcs+=("$KD_VEHICLE_SRC/$file")
    else
        srcs+=("$KD_MD_SRC/$lib/$file")
        [ -n "${KD_VEHICLE_SRC:-}" ] && fromproduct="$fromproduct $file"
    fi
done < "$KD_MD/library-map.txt"
for c in "${srcs[@]}"; do [ -f "$c" ] || { echo "  no such source: $c"; exit 2; }; done
echo "  candidate: ${#srcs[@]} source(s) from ${KD_VEHICLE_SRC:-$KD_MD_SRC}${fromproduct:+; from the product:$fromproduct}"

# the scenes' own flags, as substitute_test.sh builds them; the product's (metoolkit_decomp/CMakeLists.txt)
HF="-std=gnu99 -O2 -w -DLINUX -DME_FORCE_CDECL=1 $KD_INCS"
PF="-std=gnu99 -fno-strict-aliasing -w -Wno-int-conversion -Wno-incompatible-pointer-types"
PF="$PF -DLINUX=1 -DME_FORCE_CDECL=1 -I$KD_MD_INC $KD_INCS -O2"

build_product() {   # <dir> <compiler> [flags...]
    local dir="$1"; shift
    mkdir -p "$dir"
    # shellcheck disable=SC2016,SC2086
    printf '%s\n' "${srcs[@]}" | xargs -P "${KD_JOBS:-4}" -I{} sh -c '
        d=$1 c=$2; shift 2
        o="$d/$(basename "$c" .c).o"
        "$@" -c -o "$o" "$c" 2>"${o%.o}.err" || { echo "  did not compile: $c"; exit 255; }
    ' _ "$dir" {} "$@" $PF
}

echo "== building =="
build_product "$W/x87" gcc -m32 -fno-pic || exit 2
build_product "$W/c32" gcc -m32 -msse2 -mfpmath=sse -ffp-contract=off -fPIC || exit 2
PIC64=-fPIC; case "$CC64" in *mingw*) PIC64= ;; esac
# shellcheck disable=SC2086
build_product "$W/c64" "$CC64" $PIC64 -ffp-contract=off ${KD_CFLAGS64:-} || exit 2
kd_require_emsdk || exit 2
NODE="${KD_NODE:-$(ls -1d "$KD_EMSDK"/node/*/bin/node 2>/dev/null | tail -1)}"
[ -x "$NODE" ] || NODE="$(command -v node || true)"
[ -x "$NODE" ] || { echo "  no node: looked in $KD_EMSDK/node and PATH (set KD_NODE)"; exit 2; }
EMXX="${KD_EMCC%/emcc}/em++"
WF="${KD_WASMFLAGS:-}"
# shellcheck disable=SC2086
PF="$PF $WF" build_product "$W/cw" "$KD_EMCC" || exit 2

for s in "${SCENES[@]}"; do
    src="$KD_T_STD/$s.c"
    [ -f "$src" ] || { echo "  no scene $src"; exit 2; }
    # shellcheck disable=SC2086
    gcc -m32 $HF -no-pie -o "$W/ref_$s" "$src" -Wl,--start-group "$KD_MT_LIB"/*.a -Wl,--end-group \
        -lstdc++ -lm 2>"$W/ref_$s.err" || { echo "  $s: the reference did not link"; head -5 "$W/ref_$s.err"; exit 2; }
    # shellcheck disable=SC2086
    gcc -m32 $HF -no-pie -o "$W/x87_$s" "$src" "$W/x87"/*.o -lstdc++ -lm 2>"$W/x87_$s.err" \
        || { echo "  $s: x87 did not link"; head -5 "$W/x87_$s.err"; exit 2; }
    # shellcheck disable=SC2086
    gcc -m32 -msse2 -mfpmath=sse -ffp-contract=off $HF -o "$W/c32_$s" "$src" "$W/c32"/*.o -lstdc++ -lm \
        2>"$W/c32_$s.err" || { echo "  $s: c32 did not link"; head -5 "$W/c32_$s.err"; exit 2; }
    # shellcheck disable=SC2086
    "$CC64" -ffp-contract=off ${KD_CFLAGS64:-} $HF -o "$W/c64_$s" "$src" "$W/c64"/*.o ${KD_LIBS64:--lstdc++ -lm} \
        ${KD_LDFLAGS64:-} 2>"$W/c64_$s.err" || { echo "  $s: c64 did not link"; head -5 "$W/c64_$s.err"; exit 2; }
    # shellcheck disable=SC2086
    "$KD_EMCC" $HF $WF -c -o "$W/cw_$s.o" "$src" 2>"$W/cw_$s.err" \
        || { echo "  $s: the wasm32 driver did not compile"; head -5 "$W/cw_$s.err"; exit 2; }
    # shellcheck disable=SC2086
    "$EMXX" -O2 $WF -o "$W/cw_$s.js" "$W/cw_$s.o" "$W/cw"/*.o -sENVIRONMENT=node -sEXIT_RUNTIME=1 \
        -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 --profiling-funcs 2>>"$W/cw_$s.err" \
        || { echo "  $s: the wasm32 candidate did not link"; tail -5 "$W/cw_$s.err"; exit 2; }
done

echo "== running =="
rc=0
for s in "${SCENES[@]}"; do
    for b in ref x87 c32; do
        timeout 300 "$W/${b}_$s" > "$W/$b.$s.csv" 2> "$W/$b.$s.log"; echo "$?" > "$W/$b.$s.rc"
    done
    # MathEngine's own library with every island's initial conditions one unit in the last place apart
    timeout 300 "$W/ref_$s" jitter > "$W/jit.$s.csv" 2> "$W/jit.$s.log"; echo "$?" > "$W/jit.$s.rc"
    # shellcheck disable=SC2086
    timeout 600 $RUN64 "$W/c64_$s" 2> "$W/c64.$s.log" | tr -d '\r' > "$W/c64.$s.csv"; echo "${PIPESTATUS[0]}" > "$W/c64.$s.rc"
    timeout 600 "$NODE" "$W/cw_$s.js" 2> "$W/cw.$s.log" | tr -d '\r' > "$W/cw.$s.csv"; echo "${PIPESTATUS[0]}" > "$W/cw.$s.rc"
    for b in ref jit x87 c32 c64 cw; do
        r=$(cat "$W/$b.$s.rc")
        printf '  %-12s %-6s exit %-3s %s\n' "$s" "$b" "$r" "$(grep -m1 'VERDICT' "$W/$b.$s.log")"
        # a scene exits 1 when its own verdict fails (non-finite or escaped bodies), on a signal 128+n, and a
        # wasm32 trap ends node with the runtime's message and the frame it fired in (--profiling-funcs)
        if [ "$r" != 0 ]; then
            rc=1
            [ "$b" = cw ] && echo "      wasm32: $(grep -m1 -E 'RuntimeError|Aborted|error' "$W/cw.$s.log" | cut -c1-90)" \
                "in $(sed -n 's/^ *at [^ ]*\.wasm\.\(.*\) (wasm:.*/\1/p' "$W/cw.$s.log" | head -1)"
        fi
    done
done

# THE VERDICTS, each a measurement made before it was a rule (docs/STATE.md, 2026-12-06 (vehicles)):
#   x87, c32 against MathEngine's library, two conditions (scene_compare.py):
#     - the largest difference on the first differing step within 1e-5, lp64_pipeline.sh's floor (measured:
#       both scenes first differ at the float floor, 1e-19 .. 1e-8);
#     - every column within 10x MathEngine's OWN departure from itself when the scene's initial conditions
#       move one unit in the last place (the `jitter` run). The first difference alone is blind to a wrong
#       coefficient that grows from zero: Kp and Kd swapped in MdtCarWheelSetSuspension first differ by
#       4.8e-7, at the landing, and end 23.7 apart. A fixed bound over the run cannot tell a defect from
#       Golem's elbow, whose stiff stops make MathEngine itself 0.39 apart one ulp away.
#   c64 against c32, wasm32 against c32: BIT-IDENTICAL. Only the pointer width differs (c64), or the compiler
#     and its libm (wasm32: f32 arithmetic as SSE's, `longdouble` a double as at i386); both measured
#     identical over every row of both scenes.
echo "== trajectories =="
for s in "${SCENES[@]}"; do
    python3 "$KD_T_STD/scene_compare.py" --floor 1e-5 --envelope "$W/jit.$s.csv" --name "$s x87 vs ref   " \
        "$W/ref.$s.csv" "$W/x87.$s.csv" || rc=1
    python3 "$KD_T_STD/scene_compare.py" --floor 1e-5 --envelope "$W/jit.$s.csv" --name "$s c32 vs ref   " \
        "$W/ref.$s.csv" "$W/c32.$s.csv" || rc=1
    python3 "$KD_T_STD/scene_compare.py" --name "$s c64 vs c32   " "$W/c32.$s.csv" "$W/c64.$s.csv" || rc=1
    python3 "$KD_T_STD/scene_compare.py" --name "$s wasm32 vs c32" "$W/c32.$s.csv" "$W/cw.$s.csv" || rc=1
done
[ "${KD_KEEP:-0}" = 1 ] && echo "  (KD_KEEP: kept in $W)"
echo "  -> $([ $rc = 0 ] && echo PASS || echo FAIL)"
exit $rc
