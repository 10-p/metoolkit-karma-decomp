# metoolkit-karma-decomp — agent guide

**What this is:** MathEngine's **Karma 1.2** physics SDK as UT2004 shipped it, plus a
source-level recovery of it. Karma shipped as binary-only 32-bit x86 archives, which is why
UT2004's web and Android ports had no vehicles and no ragdolls. `metoolkit_decomp/` is 145 of
those objects recovered to portable C.

---

## ✅ THE PORT IS COMPLETE FOR UT2004 — 2026-09-02

**If you are here to find out the state of Karma: it is done for UT2004.** Every code path the
game exercises is recovered, repaired and measured; every target it ships on runs on the rebuilt
physics; and MathEngine's original object code can no longer be linked at all, because that build
path was removed rather than merely switched off.

```
web (wasm32) ships 55/55 · linux 32 + 64 · windows x64 · android arm64 + armv7 — all PLAY
i386 acceptance 145/145, 0 byte differences   ·   run-standalone 12/12
LP64 trajectory byte-identical to the 32-bit control (c31ed77b7323, K=1396), self-consistent
execution census: 660 functions entered, 111 of 147 objects — open defects in that set: ZERO

2026-11-16: 64-bit ragdoll traces repaired (IxSphylLineSegment, LP64-LINESEG-REGISTRATION)
2026-11-17: float sentinels compared as floats at every width, web included (FLOAT-SENTINEL-COMPARISONS):
            a missed ragdoll bone is a miss again · run-standalone 14 gates with float-sentinel
2026-11-26: a second game (Unreal II) enters McdSpace, MdtWorldStep and Mst's handlers, which UT2004 never
            does; five defects there repaired in the generator (STRUCTOR-VARIANTS, ALLOCA-SHIFT-LIVE-RANGE,
            LP64-CXSMALLSORT-RECORDS, LP64-SLOT-STORE-WIDTH) · run-standalone 15 gates with mcdspace-lp64
2026-11-26: and three wasm32 traps there: calls through Ghidra's `code` take their callee's type
            (STRUCTOR-THIS-ALONE, WASM-CODE-CALLS) · mcdspace-lp64 runs its cases under node as well
2026-11-26: a Karma revision no archive carries: Unreal II's GlmLib.dll skeletal joint (sin and cos of the half
            limit angles), lifted from the DLL (lab/glmlib) and recovered BESIDE the SDK's as MdtSkeletalGlm;
            UT2004's objects untouched (SKELETAL-GLM-REVISION) · run-standalone 16 gates with glm-skeletal
2026-12-06: the convex hull replacement on game meshes: it failed all 133 of Unreal II XMP's hulls (flat faces flat
            only to float rounding). Visibility exact on a grid, qhull's own float tolerances; the probe's tiers gain
            four game meshes (proven.txt, libMcdConvexCreateHull, 2026-12-06) · UT2004 tier PASS; over 50 ONS maps it
            builds every hull the stock game builds, 150 of which on stock maps the old file had silently dropped
2026-12-06: Unreal II XMP's car wheels, hinges and cone limits, code UT2004 never enters: two scenes made as XMP
            makes them, against the shipped library at i386 and call by call, and at LP64 and wasm32 against the
            32-bit control; no defect (XMP-VEHICLE-GATES) · run-standalone 20 gates with vehicle-lp64 and ab-joint
2026-12-07: XMP's tyre pairs (Box x Cylinder, Box x Sphere, Cylinder x Sphere), which UT2004 registers and never
            calls: 200,000 cases each against the shipped objects, and through the interaction table at LP64 and
            wasm32 bit-identical to the 32-bit control; no defect, the i386 residue x87 rounding (XMP-PAIR-GATES).
            difftest now asserts ret/touch and values too · run-standalone 21 gates with pair-lp64
```

⚠ **"COMPLETE FOR UT2004" IS A PRECISE CLAIM, NOT A VAGUE ONE, AND THE DIFFERENCE MATTERS.** This
is a **UT2004 physics backend**, not a validated general-purpose Karma. What is still open is
listed in `decomp/STATUS-EXEC.md` and every item is beyond this game: **36 recovered objects the
game never enters** (five constraint types it never instantiates, the XML writer, the profiler,
debug draw, `MdtLOD`) which compile and have never executed (but for the car wheel, hinge and cone
limit XMP runs, gated since 2026-12-06); **`MdtLOD`'s two known 64-bit
defects**, unreachable only because `maxMatrixSize` is `0x7ffffffc` and a breakpoint fires zero
times in a 235 s match; **three objects that do not compile** whose symbols the engine dead-strips;
and **a convex hull that is a replacement rather than a recovery**. ★ Do not let any of those be
read as "Karma is unfinished" — and do not let "Karma is done" be read as covering them.

Completion was decided by measuring which code the game **enters** (`KD_CENSUS` +
`-finstrument-functions`) and closing that set, not by counting objects.

---

```
metoolkit/              the v3369 SDK drop, verbatim — the ORACLE, never edit
metoolkit_decomp/       the product: include/ + src/<Lib>/ + a CMake package
metoolkit_decomp_dummy/ empty placeholders, for building with physics off
decomp/                 the recovery toolchain, its gates, and its written record
lab/                    the Ghidra dumps + the 153 shipped objects the tools read
```

## Start here (the standard loop)

1. Read this file → it points at `decomp/`.
2. **`decomp/docs/STATE.md` first** — where the work is, what is decided, what is a trap.
   Then `decomp/HANDOVER.md` (§4 is the nine-gate block) and `decomp/proven.txt`.
3. Make the change **and its docs together**.
4. Run the gates: `decomp/test/run-standalone.sh`. Anything touching `metoolkit_decomp/`
   needs the consumer re-validated too — see "The web is downstream" below.
5. Update `decomp/docs/STATE.md`.

## The rules

- **Never hand-edit `metoolkit_decomp/src/`.** Those are generated. Every fix goes into the
  generator (`decomp/tools/ghidra_clean.py`) and the tree is regenerated. Every object recovered
  in this project came from fixing the generator and re-running, never from editing output —
  and a hand edit is silently lost on the next regeneration with no gate to notice.
- **Never edit `metoolkit/`.** It is the yardstick. The one existing modification
  (`MeCall.h`'s `ME_FORCE_CDECL` guard) is documented in `metoolkit/README.md`.
- **`proven.txt` is the ledger, and its format is load-bearing.** The first word of any
  NON-COMMENT line RELEASES an object from quarantine. Prose must be commented. The count
  must stay at 30: `grep -vcE '^\s*#|^\s*$' decomp/proven.txt`.
- **Paths come from the shim, never from `..` arithmetic.** Shell sources
  `decomp/lib/kd-paths.sh`; Python imports `decomp/tools/kd_paths.py`. Both find the root by
  walking up for a marker, so a file can move without breaking. Anything needing UT2004 calls
  `kd_require_ut2004` and fails loudly rather than guessing. emcc and emsdk's llvm-nm come from
  the shim too (`$EMSDK`, then `~/emsdk`), and a wasm gate without them fails, never skips.
- **A harness that needs the game lives in `decomp/test/ut2004/`, everything else in
  `decomp/test/standalone/`.** The standalone tier must run from a bare clone with no
  environment set; that is what CI checks.

## The traps that break SILENTLY

These have each cost this project real time. They are not hypothetical.

- **Byte-identity cannot validate a TYPE or a pointer-width cast.** `kd_uptr` *is*
  `unsigned int` at i386 and `sizeof(T)` folds to the same literal, so a wrongly-chosen type
  compiles byte-identically. Seven had shipped before a gate existed that could see them.
  145/145 is necessary and never sufficient; `lp64_pipeline.sh` is the other half.
- **The i386 acceptance test needs the file to keep its NAME.** gcc records the source basename
  in an `STT_FILE` symbol, so compiling identical text from `/tmp/t.c` yields a different object.
- **Split from `/tmp/kd_lp64`, not `/tmp/kd_out`.** The raw recovery encodes i386 struct
  *layouts*. Using it is not a visible mistake: it builds, every 32-bit target is byte-identical,
  every i386 gate passes, and only the 64-bit ABIs are wrong.
- **The tree is a function of the TOOLCHAIN, not only of the generator.** The post-passes accept
  each repair by byte-identity under the local gcc and widen what the NDK's clang diagnoses, so
  another gcc or NDK builds another tree from the same recovery: gcc 13 repairs 187 derived fields
  where gcc 15 repairs 189, and its tree passes every i386 gate and segfaults at LP64. The product
  is generated with gcc 15.2, NDK r28c, MinGW-w64 13.2 and emsdk 5.0.7; `lp64_pipeline.sh` prints
  all four and `gates.yml` pins them.
- **`--build-dir` is not optional.** It defaults to `/tmp/kd_build`, which is the baseline the
  acceptance test compares against — a run that forgets it overwrites what it was about to be
  measured against.
- **`out14` and `kd_protos11.h` are a PAIR.** Mixing generations gets `McdSpace` wrong in
  *opposite* directions.
- **`KD_OUT` means different trees in different harnesses** — `/tmp/kd_lp64` in the ones that
  exercise the post-passes, `/tmp/kd_out` in the ones that read the raw recovery. The shim
  deliberately does not default it. See the comment in `decomp/lib/kd-paths.sh`.
- **`scene_ragdoll`'s ASan verdict is measured-unstable** — BLOWN UP 3 of 5 at LP64 and 5 of 5
  at i386, with zero sanitizer errors either way; the scene sits on its `escaped > 1e3`
  threshold and ASan's layout tips it. A single `-> FAIL` from `lp64_pipeline.sh` is not a
  result. Re-run, and read the no-sanitizer section. `proven.txt` `LP64-THREE-CLEAN`.
- **Read the per-object lines, never a summary.** `substitute_test.sh`'s
  "substituted and ran cleanly : 140" is a CRASH count, not bit-identity — `pass` increments in
  all three branches including `[ diverg]`. This project quoted it as bit-identity once and a
  bisect had to catch it.
- **A pass's DECLINE is a finding, not a no-op.** `fix_literal_offsets` printed "IxSphylLineSegment:
  pvVar9 reads as _McdGeometry but 2 of its 2 offsets do not land — declined" on every run, and every
  64-bit build shipped ragdoll capsules whose radius was an address until a gate that TRACES measured
  it (`lineseg_lp64.sh`; `proven.txt` `LP64-LINESEG-REGISTRATION`). Read the decline list in
  `KD_PASSLOG` when a pass's count moves.
- **Ghidra prints a FLOAT constant as a DOUBLE literal.** `float_x != 3.4028235e+38` promotes to double
  and FLT_MAX never equals it, so `IxAggregateLineSegment` reported a hit on every miss — at every width,
  web included — and McdSpace's line-segment queries did the same with `1e+25`. `ghidra_clean`'s
  `type_float_sentinel_comparisons` now spells a comparison against a constant the same function STORES
  as the float the shipped instruction reads (13 sites); `test/standalone/float_sentinel.sh` drives them
  at the sentinel. ⚠ It deliberately leaves the THRESHOLD comparisons (a constant compared, never stored:
  212) and every arithmetic use reading as doubles: there the double moves a comparison's boundary off
  one float value, or a product's last bit, and a change would touch the web artefact of every object
  that has one. A stored sentinel the shipped code holds both ways stops the regeneration; read it.
- **One demangled name can be three functions.** gcc emits a destructor as D0/D1/D2 (deleting, complete,
  base) and c++filt calls all three `Foo::~Foo`. The generator once kept one body per name and put the
  DELETING destructor in the vtable's complete-object slot: every `McdSpaceDestroy` freed the space twice,
  at every width, through 145/145 byte-identical, because UT2004 never destroys a space. A gate that only a
  game you have not run would fail is not a gate for that code. `proven.txt` STRUCTOR-VARIANTS.
- **A call through Ghidra's `code` is inert at every native width and a trap on wasm32.** `typedef int code();`
  asks for an `int` and takes its arity from the call; i386 cdecl ignores both, a wasm `call_indirect` checks
  both. `CxSmallSort::Delete`'s slot call, `McdBatchIntersectBucket`'s four-argument `intersectFn` (two alignment
  pushes read as arguments) and `MePoolMallocPutStruct` passed every i386 and LP64 gate and trapped in Unreal
  II's web build. `code_call_check.py` counts them; `mcdspace_lp64.sh`'s wasm32 leg executes them.
  `proven.txt` STRUCTOR-THIS-ALONE, WASM-CODE-CALLS.
- **Per-object gates are blind to integration defects.** `difftest_pair.sh` substitutes the
  interaction object and links the GEOMETRY objects from the shipped library, so a broken
  `McdSphereGetRadius` is never in the loop. "145 objects pass" is a statement about 145
  separate links, not about the program. `ktrace` is the gate that compares the trajectory the
  calls add up to.

## The web is downstream

`metoolkit_decomp/` is what `engine-ut2004` compiles for its wasm build, which ships. A change
here is a change to the browser artifact even when every i386 object is byte-identical —
`sizeof(void *)` is 4 on wasm32 so rewritten expressions fold back to the constants they
replaced, but that is an argument, not a measurement. The standing rule is that a shared or
web-facing change needs the browser E2E re-run and re-stamped before it is called safe.

`engine-ut2004` consumes this repository via FetchContent at `main`, unpinned.

⚠ **A wasm32 A/B MUST use the flags the product uses** — `-std=gnu99 -fno-strict-aliasing`
(`metoolkit_decomp/CMakeLists.txt`'s `MD_C_FLAGS`), plus `-O2 -g0` so DWARF line numbers cannot
be what differs. The recovery reinterprets storage the way the original machine code did, so a
**strict-aliasing** probe is not compiling the thing that ships: it reported `McdAggregate.c` as
one byte difference on a change that is byte-identical under the real flags.

## Build / test

```bash
# the whole recovery, from a bare clone, no environment needed
python3 decomp/tools/recover.py --out-dir /tmp/kd_out --build-dir /tmp/kd_build   # ~95 s
./decomp/test/standalone/lp64_pipeline.sh       # post-passes + gates; needs emsdk at $EMSDK or ~/emsdk
python3 decomp/tools/split_libraries.py /tmp/kd_lp64/allobj                       # refresh the product

./decomp/test/run-standalone.sh          # every gate that needs nothing but this repo
./decomp/test/run-ut2004.sh              # the rest; needs UT2004_* set
```

`decomp/tools/README.md` and `decomp/test/README.md` document every tool and harness with a
*run* command. `decomp/docs/STATE.md` is the running record.
