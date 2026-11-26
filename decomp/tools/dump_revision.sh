#!/usr/bin/env bash
# dump_revision.sh — the whole front end of a Karma revision lifted out of a game DLL, in order.
#
#   KD_GLMLIB_DLL=<Unreal II's System/GlmLib.dll> GHIDRA_HOME=<ghidra_12.1.3> decomp/tools/dump_revision.sh
#
# The SDK's objects reach the generator as Ghidra dumps of MathEngine's gcc archives (lab/out14, HANDOVER.md §5).
# A revision no archive carries reaches it the same way, from the DLL that links it:
#
#   1. extract_dll_revision.py  <spec> <dll> -> lab/glmlib/allobj/<obj>.o   the code bytes verbatim, their
#                                                                          relocations recovered, round-tripped
#   2. gen_revision_protos.py   specs        -> lab/glmlib/kd_protos_glm1.h the TYPES Ghidra names fields with
#                                                                          (no DWARF in an MSVC release build)
#   3. Ghidra headless, x86 32-bit with the WINDOWS compiler spec (the lifted code is MSVC's: stdcall callees
#      pop their arguments, which the gcc spec cannot say and every frame access after a call goes wrong),
#      ParseKarmaHeaders + KarmaX87Intrinsics as preScripts, DumpDecomp as postScript
#                                            -> lab/glmlib/outglm1/<obj>.o.{c,locals}
#
# Then recover.py reads it like out14: --dump-dir lab/glmlib/outglm1 --obj-dir lab/glmlib/allobj, into the SAME
# --out-dir/--build-dir as the SDK's run (lp64_pipeline.sh and split_libraries.py then see one tree).
# Without KD_GLMLIB_DLL steps 1-2 are skipped and the committed objects are dumped: the DLL is the game's
# file and not in this repository; the objects lifted from it are, as the SDK's archives are.
set -euo pipefail
. "$(cd "$(dirname "${BASH_SOURCE[0]}")/../lib" && pwd)/kd-paths.sh"
G="$KD_LAB_DIR/glmlib"
SPECS=("$G/MdtSkeletalGlm.spec" "$G/MdtBclSkeletalGlm.spec")
if [ -n "${KD_GLMLIB_DLL:-}" ]; then
    for s in "${SPECS[@]}"; do
        python3 "$KD_ROOT/tools/extract_dll_revision.py" "$s" "$KD_GLMLIB_DLL" -o "$G/allobj/$(basename "$s" .spec).o"
    done
    python3 "$KD_ROOT/tools/gen_revision_protos.py" "${SPECS[@]}" -o "$G/kd_protos_glm1.h"
fi
[ -x "${GHIDRA_HOME:-}/support/analyzeHeadless" ] || { echo "dump_revision: set GHIDRA_HOME (Ghidra 12.1.3)" >&2; exit 2; }
# Ghidra refuses a project path with a dot-element in it; the project is deleted at the end.
PROJ="$KD_LAB_DIR/gproj_revision"
rm -rf "$G/outglm1" "$PROJ"; mkdir -p "$G/outglm1" "$PROJ"
KARMA_PROTOS="$G/kd_protos_glm1.h" KARMA_OUTDIR="$G/outglm1" \
"$GHIDRA_HOME/support/analyzeHeadless" "$PROJ" Revision -import "$G/allobj" \
    -processor x86:LE:32:default -cspec windows \
    -scriptPath "$KD_ROOT/tools/gscripts" \
    -preScript ParseKarmaHeaders.java -preScript KarmaX87Intrinsics.java \
    -postScript DumpDecomp.java -deleteProject > "$G/outglm1/headless.log" 2>&1
rmdir "$PROJ" 2>/dev/null || true
grep -E 'KARMAHDR|KARMAX87|DONE' "$G/outglm1/headless.log"
rm -f "$G/outglm1/headless.log"
# The dump must be free of what no rule downstream may guess at: an unaccounted register or stack slot.
if grep -nE 'unaff_|in_stack_|stack0x|in_ST[0-9]|extraout_' "$G"/outglm1/*.o.c; then
    echo "dump_revision: the dump reads registers or stack slots Ghidra could not account for (above)" >&2
    exit 1
fi
ls "$G/outglm1"
