#!/usr/bin/env bash
# revision_passes.sh — the LP64 post-passes and the i386 acceptance for the revision tree (lab/glmlib).
#
#   KD_OUT_SRC=<SDK raw tree> KD_BUILD=<SDK build> KD_OUT_SRC_REV=<revision raw tree> KD_BUILD_REV=<revision build> \
#   KD_LP64_REV=<out> ./revision_passes.sh
#
# The post-passes are written for the corpus: several check themselves against it (fix_vtable_offsets refuses a
# tree with no vtable address point, fix_arena_carve counts MdtWorld's carve-ups), so a tree of two objects is not
# one they can run on. The revision objects therefore go through lp64_pipeline.sh (KD_PASSES_ONLY=1) TOGETHER with
# the SDK's raw recovery, on a merged copy, and the result is kept at KD_LP64_REV — the revision's files are what
# split_libraries.py --revision takes from it (its build directory names them). The SDK's files of the same run
# are compared with the SDK tree's own post-passed copy (KD_LP64) when that exists: the revision must not move a
# pass's answer for any other object.
set -uo pipefail
. "$(cd "$(dirname "$0")" && pwd)/../../lib/kd-paths.sh"
OUT="${KD_LP64_REV:-/tmp/kd_lp64_rev}"
for d in "$KD_OUT_SRC/allobj" "$KD_BUILD" "$KD_OUT_SRC_REV/allobj" "$KD_BUILD_REV"; do
    [ -d "$d" ] || { echo "  revision_passes: no $d (recover.py, then recover.py --revision)"; exit 2; }
done
W=$(mktemp -d)
[ "${KD_KEEP:-0}" = 1 ] || trap 'rm -rf "$W"' EXIT
mkdir -p "$W/raw/allobj" "$W/build"
cp -a "$KD_OUT_SRC/allobj/." "$W/raw/allobj/"
cp -a "$KD_OUT_SRC_REV/allobj/." "$W/raw/allobj/"
cp -a "$KD_BUILD/." "$W/build/"
cp -a "$KD_BUILD_REV/." "$W/build/"
echo "  merged: $(ls "$W/build"/*.o | wc -l) objects ($(ls "$KD_BUILD_REV"/*.o | wc -l) of them the revision's)"
KD_OUT_SRC="$W/raw" KD_OUT="$OUT" KD_BUILD="$W/build" KD_PASSES_ONLY=1 \
    KD_PASSLOG="${KD_PASSLOG_REV:-$OUT.passes.log}" "$KD_T_STD/lp64_pipeline.sh" || exit $?
LP64="${KD_LP64:-/tmp/kd_lp64}/allobj"
if [ -d "$LP64" ]; then
    bad=0
    for o in "$KD_BUILD"/*.o; do
        b=$(basename "$o" .o)
        cmp -s "$LP64/$b.c" "$OUT/allobj/$b.c" || { echo "  DIFFERS from the SDK tree's own run: $b.c"; bad=$((bad+1)); }
    done
    echo "  the SDK's $(ls "$KD_BUILD"/*.o | wc -l) sources: $bad differ from $LP64"
    [ "$bad" = 0 ] || exit 1
fi
