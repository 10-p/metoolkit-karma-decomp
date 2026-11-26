#!/usr/bin/env bash
# mcdspace_lp64.sh — McdSpace and its axis-sort broadphase (CxSmallSort), every entry point a game that keeps its
# own space calls, at LP64 and at i386, against MathEngine's SHIPPED library.
#
#   ./mcdspace_lp64.sh                                      # the product: metoolkit_decomp/src
#   KD_MCDSPACE_SRC=/tmp/kd_lp64/allobj ./mcdspace_lp64.sh  # a post-passed generator tree instead
#   KD_KEEP=1 ./mcdspace_lp64.sh                            # keep the binaries and the outputs
#
# Another 64-bit ABI for the candidate, built and run as lineseg_lp64.sh does it, e.g. the NDK's clang (a static
# bionic executable; x86_64 runs on the host), which is where CxSmallSort::New's free records first faulted:
#   KD_CC64=$KD_NDK/x86_64-linux-android24-clang KD_LIBS64="-lc++abi -lm" KD_LDFLAGS64=-static ./mcdspace_lp64.sh
#
# WHAT IT ANSWERS. UT2004 never enters McdSpace (0 of its 34 functions in the execution census), so nothing else
# in this tier creates, fills, queries or destroys one. Does each entry point give the shipped answer — the pairs
# reported, removal, freezing, the line-segment queries, the model iterator — and does a space survive its own
# McdSpaceDestroy, at every width?
#
# Three builds of mcdspace_lp64.c (ref: shipped -m32; c32: product -m32 SSE; c64: product at LP64), compared by
# float_sentinel_compare.py, the same comparator and the same rules: ret exactly, every value the reference
# defines within 1e-3, c64 against c32 bit-identical. Each case runs in a child process, so a case that faults
# reads `ret -1000-signal` and the others still run.
set -uo pipefail
. "$(cd "$(dirname "$0")" && pwd)/../../lib/kd-paths.sh"
kd_require_metoolkit || exit 2

CC64="${KD_CC64:-gcc}"
RUN64="${KD_RUN64:-}"
W=$(mktemp -d)
[ "${KD_KEEP:-0}" = 1 ] || trap 'rm -rf "$W"' EXIT

srcs=()
while read -r lib file; do
    case "$lib" in ''|\#*) continue ;; esac
    if [ -n "${KD_MCDSPACE_SRC:-}" ] && [ "$lib" != McdConvexCreateHull ]; then
        srcs+=("$KD_MCDSPACE_SRC/$file")
    else
        srcs+=("$KD_MD_SRC/$lib/$file")
    fi
done < "$KD_MD/library-map.txt"
for c in "${srcs[@]}"; do [ -f "$c" ] || { echo "  no such source: $c"; exit 2; }; done
echo "  candidate: ${#srcs[@]} source(s) from ${KD_MCDSPACE_SRC:-$KD_MD_SRC}"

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
gcc -m32 -msse2 -mfpmath=sse $HF -no-pie -o "$W/ref/run" "$KD_T_STD/mcdspace_lp64.c" \
    -Wl,--start-group "$KD_MT_LIB"/*.a -Wl,--end-group -lstdc++ -lm 2>"$W/ref.err" \
    || { echo "  the reference did not link:"; head -5 "$W/ref.err"; exit 2; }
build_product "$W/c32" gcc -m32 -msse2 -mfpmath=sse -fPIC || exit 2
gcc -m32 -msse2 -mfpmath=sse $HF -o "$W/c32/run" "$KD_T_STD/mcdspace_lp64.c" "$W/c32"/*.o \
    -lstdc++ -lm 2>"$W/c32.err" || { echo "  c32 did not link:"; head -5 "$W/c32.err"; exit 2; }
PIC64=-fPIC; case "$CC64" in *mingw*) PIC64= ;; esac
# shellcheck disable=SC2086
build_product "$W/c64" "$CC64" $PIC64 ${KD_CFLAGS64:-} || exit 2
"$CC64" $HF ${KD_CFLAGS64:-} -o "$W/c64/run" "$KD_T_STD/mcdspace_lp64.c" "$W/c64"/*.o ${KD_LIBS64:--lstdc++ -lm} \
    ${KD_LDFLAGS64:-} 2>"$W/c64.err" || { echo "  c64 did not link:"; head -5 "$W/c64.err"; exit 2; }
EXE64="$W/c64/run"; [ -f "$EXE64" ] || EXE64="$W/c64/run.exe"

echo "== running =="
for b in ref c32; do
    timeout 120 "$W/$b/run" > "$W/$b.txt" || { echo "  $b exited $?"; exit 2; }
done
# shellcheck disable=SC2086
timeout 600 $RUN64 "$EXE64" | tr -d '\r' > "$W/c64.txt" || { echo "  c64 exited $?"; exit 2; }

echo "== c32 and c64 against the shipped library =="
python3 "$KD_T_STD/float_sentinel_compare.py" "$W/ref.txt" "$W/c32.txt" "$W/c64.txt"
rc=$?
[ "${KD_KEEP:-0}" = 1 ] && echo "  (KD_KEEP: kept in $W)"
exit $rc
