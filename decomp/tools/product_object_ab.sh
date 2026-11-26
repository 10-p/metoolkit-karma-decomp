#!/usr/bin/env bash
# product_object_ab.sh — every product object of two trees, compiled the way the product is, compared byte for byte.
#
#   decomp/tools/product_object_ab.sh <base-repo> [<candidate-repo>]     # candidate: this repository
#
# A change that must not move existing code — a header that only gains declarations, a generator rule that only
# fires on new input — is measured here rather than argued: each source of the BASE tree's library-map.txt is
# compiled against the base tree's headers and against the candidate's (the candidate's own copy of that source
# if it has one), at i386 and x86-64 with gcc and at wasm32 with emcc, under the product's flags
# (metoolkit_decomp/CMakeLists.txt MD_C_FLAGS + LINUX=1 ME_FORCE_CDECL=1, -O2 -g0; wasm32 also the shipping
# -O3 -g0 -pthread -DNO_SSE_SUPPORT=1). Paths are mapped away (-ffile-prefix-map), so a tree's location is not a
# difference. Prints one line per object that differs and a count per width; sources only the candidate has are
# listed, not compared (they have no base). Exit 1 on any difference.
set -uo pipefail
export LC_ALL=C
. "$(cd "$(dirname "${BASH_SOURCE[0]}")/../lib" && pwd)/kd-paths.sh"
BASE=$(cd "${1:?usage: product_object_ab.sh <base-repo> [<candidate-repo>]}" && pwd)
CAND=$(cd "${2:-$KD_REPO}" && pwd)
kd_require_emsdk || exit 2
W=$(mktemp -d)
[ "${KD_KEEP:-0}" = 1 ] || trap 'rm -rf "$W"' EXIT
F="-std=gnu99 -fno-strict-aliasing -w -Wno-int-conversion -Wno-incompatible-pointer-types -DLINUX=1 -DME_FORCE_CDECL=1"
incs() {   # <repo>
    local r="$1" m="$1/metoolkit/include"
    printf -- '-I%s ' "$r/metoolkit_decomp/include" "$m" "$m/MdtBcl" "$m/MdtKea" "$m/McdCommon" "$m/McdPrimitives" \
        "$m/McdFrame" "$m/Mst" "$m/MeGlobals" "$m/MeApp"
}
IB=$(incs "$BASE"); IC=$(incs "$CAND")
WIDTHS=("i386:gcc -m32 -O2 -g0" "lp64:gcc -m64 -O2 -g0" "wasm32:$KD_EMCC -O2 -g0"
        "wasm32-ship:$KD_EMCC -O3 -g0 -pthread -DNO_SSE_SUPPORT=1")
grep -vE '^\s*(#|$)' "$BASE/metoolkit_decomp/library-map.txt" > "$W/base.map"
grep -vE '^\s*(#|$)' "$CAND/metoolkit_decomp/library-map.txt" > "$W/cand.map"
new=$(awk '{print $2}' "$W/cand.map" | sort | comm -13 <(awk '{print $2}' "$W/base.map" | sort) -)
echo "  base $BASE: $(wc -l < "$W/base.map") source(s); candidate $CAND: $(wc -l < "$W/cand.map")"
[ -n "$new" ] && echo "  only in the candidate (not compared): $(echo $new)"
bad=0
for wd in "${WIDTHS[@]}"; do
    tag=${wd%%:*}; cc=${wd#*:}
    mkdir -p "$W/$tag/b" "$W/$tag/c"
    # shellcheck disable=SC2016
    awk '{print $1, $2}' "$W/base.map" | xargs -P "${KD_JOBS:-4}" -n 2 sh -c '
        lib=$1 f=$2 o=$(basename "$f" .c).o
        src_c="'"$CAND"'/metoolkit_decomp/src/$lib/$f"; [ -f "$src_c" ] || src_c="'"$BASE"'/metoolkit_decomp/src/$lib/$f"
        '"$cc $F $IB"' -ffile-prefix-map='"$BASE"'=. -c -o "'"$W/$tag"'/b/$o" "'"$BASE"'/metoolkit_decomp/src/$lib/$f" 2>/dev/null || echo "  $lib/$f: base did not compile"
        '"$cc $F $IC"' -ffile-prefix-map='"$CAND"'=. -ffile-prefix-map='"$BASE"'=. -c -o "'"$W/$tag"'/c/$o" "$src_c" 2>/dev/null || echo "  $lib/$f: candidate did not compile"
    ' _
    n=0; d=0
    for b in "$W/$tag"/b/*.o; do
        n=$((n+1)); o=$(basename "$b")
        if ! cmp -s "$b" "$W/$tag/c/$o"; then echo "  [$tag] DIFFERS $o"; d=$((d+1)); fi
    done
    echo "  $tag: $n object(s), $d differ"
    bad=$((bad+d))
done
[ "$bad" = 0 ] && echo "  -> every base object byte-identical at every width" || echo "  -> $bad difference(s)"
[ "$bad" = 0 ]
