#!/usr/bin/env bash
# pair_lp64.sh — Unreal II XMP's three vehicle collision pairs (Box x Cylinder, Box x Sphere, Cylinder x Sphere) at
# i386, LP64 and wasm32, against MathEngine's SHIPPED library and against the product's own 32-bit control.
#
#   ./pair_lp64.sh                                     # the product: metoolkit_decomp/src
#   KD_PAIR_SRC=/tmp/kd_lp64/allobj ./pair_lp64.sh     # a post-passed generator tree instead
#   KD_PAIR_N=500 ./pair_lp64.sh                       # cases per category per pair (2000)
#   KD_KEEP=1 ./pair_lp64.sh                           # keep the binaries and the four outputs
#   KD_PAIR_NUDGE=16 ./pair_lp64.sh                    # the knife edges' input moves, in ulps (4)
#   KD_WASMFLAGS="-O3 -pthread -DNO_SSE_SUPPORT=1" ./pair_lp64.sh   # wasm32 as the shipping web build
#   KD_CC64=$KD_NDK/x86_64-linux-android24-clang KD_LIBS64="-lc++abi -lm" KD_LDFLAGS64=-static ./pair_lp64.sh
#
# WHAT IT ANSWERS. UT2004 registers these three interactions and never calls them; XMP's tyres call them every
# step they touch a chassis, a crate or another tyre (its census: 389, 7,609 and 37 calls). difftest_pair.sh
# compares each recovered interaction with the shipped one at i386, linking the shipped geometry objects. Does the
# whole PRODUCT give the shipped answers when XMP's engine calls these through the interaction table, at every
# width it ships at?
#
# Four builds of pair_lp64.c over one case set (pair_cases.h): ref (the SHIPPED i386 archives), c32 (the product at
# i386 with SSE math: the 32-bit control), c64 (the product at LP64; KD_CC64 for another ABI) and wasm32 (the product
# as emcc builds it, run under node, where an indirect call to a function of another type traps). pair_compare.py
# reads them: c64 and wasm32 BIT-IDENTICAL to c32, the definedness of every field included; c32 against ref every
# decision the same except where the reference's own answer moves when its inputs move 4 ulps (a knife edge,
# measured per case), every value within 1e-3, and what is left pinned in baselines.sh KD_BASE_PAIR (the recovered
# source's own, at every width).
set -uo pipefail
. "$(cd "$(dirname "$0")" && pwd)/../../lib/kd-paths.sh"
kd_require_metoolkit || exit 2

N="${KD_PAIR_N:-2000}"
NUDGE="${KD_PAIR_NUDGE:-4}"
CC64="${KD_CC64:-gcc}"
RUN64="${KD_RUN64:-}"
W=$(mktemp -d)
[ "${KD_KEEP:-0}" = 1 ] || trap 'rm -rf "$W"' EXIT

# A generator tree (KD_PAIR_SRC) has the SDK's objects; the hull replacement and the GlmLib revision (a tree of
# their own) come from the product and are named.
srcs=()
fromproduct=""
while read -r lib file; do
    case "$lib" in ''|\#*) continue ;; esac
    if [ -n "${KD_PAIR_SRC:-}" ] && [ "$lib" != McdConvexCreateHull ] && [ -f "$KD_PAIR_SRC/$file" ]; then
        srcs+=("$KD_PAIR_SRC/$file")
    else
        srcs+=("$KD_MD_SRC/$lib/$file")
        [ -n "${KD_PAIR_SRC:-}" ] && fromproduct="$fromproduct $file"
    fi
done < "$KD_MD/library-map.txt"
for c in "${srcs[@]}"; do [ -f "$c" ] || { echo "  no such source: $c"; exit 2; }; done
echo "  candidate: ${#srcs[@]} source(s) from ${KD_PAIR_SRC:-$KD_MD_SRC}${fromproduct:+; from the product:$fromproduct}"
echo "  $N case(s) per category per pair"

# The harness: SSE scalar arithmetic at every width, no contraction, so its inputs are bit-identical. The product:
# metoolkit_decomp/CMakeLists.txt's MD_C_FLAGS and definitions, -O2.
HF="-std=gnu99 -O1 -ffp-contract=off -fno-strict-aliasing -w -DLINUX -DME_FORCE_CDECL=1 $KD_INCS"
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
mkdir -p "$W/ref"
gcc -m32 -msse2 -mfpmath=sse $HF -no-pie -o "$W/ref/run" "$KD_T_STD/pair_lp64.c" \
    -Wl,--start-group "$KD_MT_LIB"/*.a -Wl,--end-group -lstdc++ -lm 2>"$W/ref.err" \
    || { echo "  the reference did not link:"; head -5 "$W/ref.err"; exit 2; }
build_product "$W/c32" gcc -m32 -msse2 -mfpmath=sse -ffp-contract=off -fPIC || exit 2
gcc -m32 -msse2 -mfpmath=sse $HF -o "$W/c32/run" "$KD_T_STD/pair_lp64.c" "$W/c32"/*.o \
    -lstdc++ -lm 2>"$W/c32.err" || { echo "  c32 did not link:"; head -5 "$W/c32.err"; exit 2; }
PIC64=-fPIC; case "$CC64" in *mingw*) PIC64= ;; esac
# shellcheck disable=SC2086
build_product "$W/c64" "$CC64" $PIC64 -ffp-contract=off ${KD_CFLAGS64:-} || exit 2
# shellcheck disable=SC2086
"$CC64" $HF ${KD_CFLAGS64:-} -o "$W/c64/run" "$KD_T_STD/pair_lp64.c" "$W/c64"/*.o ${KD_LIBS64:--lstdc++ -lm} \
    ${KD_LDFLAGS64:-} 2>"$W/c64.err" || { echo "  c64 did not link:"; head -5 "$W/c64.err"; exit 2; }
EXE64="$W/c64/run"; [ -f "$EXE64" ] || EXE64="$W/c64/run.exe"

# wasm32: the product as emcc builds it for the web (the product's flags, -O2; KD_WASMFLAGS after them on every
# compile and the link), all cases in one node process: a trap ends the module, and the cases after it are missing.
kd_require_emsdk || exit 2
NODE="${KD_NODE:-$(ls -1d "$KD_EMSDK"/node/*/bin/node 2>/dev/null | tail -1)}"
[ -x "$NODE" ] || NODE="$(command -v node || true)"
[ -x "$NODE" ] || { echo "  no node: looked in $KD_EMSDK/node and PATH (set KD_NODE)"; exit 2; }
EMXX="${KD_EMCC%/emcc}/em++"
WF="${KD_WASMFLAGS:-}"
# shellcheck disable=SC2086
PF="$PF $WF" build_product "$W/cw" "$KD_EMCC" || exit 2
# shellcheck disable=SC2086
"$KD_EMCC" $HF $WF -c -o "$W/cw-driver.o" "$KD_T_STD/pair_lp64.c" 2>"$W/cw.err" \
    || { echo "  the wasm32 driver did not compile:"; head -5 "$W/cw.err"; exit 2; }
# shellcheck disable=SC2086
"$EMXX" -O1 $WF -o "$W/cw-run.js" "$W/cw-driver.o" "$W/cw"/*.o \
    -sENVIRONMENT=node -sEXIT_RUNTIME=1 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 --profiling-funcs 2>>"$W/cw.err" \
    || { echo "  the wasm32 candidate did not link:"; tail -5 "$W/cw.err"; exit 2; }

echo "== running =="
rc=0
for b in ref c32; do
    timeout 900 "$W/$b/run" "$N" "$NUDGE" > "$W/$b.txt" 2> "$W/$b.log" || { echo "  $b exited $?"; rc=1; }
done
# shellcheck disable=SC2086
timeout 900 $RUN64 "$EXE64" "$N" "$NUDGE" 2> "$W/c64.log" | tr -d '\r' > "$W/c64.txt"
r64=${PIPESTATUS[0]}; [ "$r64" = 0 ] || { echo "  c64 exited $r64"; rc=1; }
timeout 1800 "$NODE" "$W/cw-run.js" "$N" "$NUDGE" 2> "$W/cw.log" | tr -d '\r' > "$W/cw.txt"
rw=${PIPESTATUS[0]}
if [ "$rw" != 0 ]; then
    # a trap: the runtime's message and the frame it fired in (--profiling-funcs keeps the names)
    echo "  wasm32 exited $rw: $(grep -m1 -E 'RuntimeError|Aborted|error' "$W/cw.log" | cut -c1-90)" \
         "in $(sed -n 's/^ *at [^ ]*\.wasm\.\(.*\) (wasm:.*/\1/p' "$W/cw.log" | head -1)"
    rc=1
fi
echo "  $(grep -vc '^#' "$W/ref.txt") case(s); pointer widths: ref $(sed -n 's/.*pointer=\([0-9]*\).*/\1/p' "$W/ref.txt"), c32 $(sed -n 's/.*pointer=\([0-9]*\).*/\1/p' "$W/c32.txt"), c64 $(sed -n 's/.*pointer=\([0-9]*\).*/\1/p' "$W/c64.txt"), wasm32 $(sed -n 's/.*pointer=\([0-9]*\).*/\1/p' "$W/cw.txt")"

echo "== c32 against the shipped library; c64 and wasm32 against c32 =="
# the differences the recovery has at EVERY width are pinned there, not here
. "$KD_ROOT/test/baselines.sh"
KD_BASE_PAIR="$KD_BASE_PAIR" python3 "$KD_T_STD/pair_compare.py" "$W/ref.txt" "$W/c32.txt" "$W/c64.txt" "$W/cw.txt" \
    || rc=1
[ "${KD_KEEP:-0}" = 1 ] && echo "  (KD_KEEP: kept in $W)"
echo "  -> $([ $rc = 0 ] && echo PASS || echo FAIL)"
exit $rc
