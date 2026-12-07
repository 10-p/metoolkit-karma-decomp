# `decomp/test/` — every gate and harness, with the command

**One block per script: what it answers, and the exact invocation.** `../HANDOVER.md` §4 has the
nine-gate block you run every time; this file covers all of them, including the ones you only reach
for when something is wrong.

## Two tiers, and the split is not cosmetic

```
test/standalone/   runs from a bare clone. No game, no engine checkout, no
                   environment set; only the toolchains CI installs (gcc-multilib,
                   MinGW-w64, the Android NDK, emsdk at $EMSDK or ~/emsdk), at the
                   versions gates.yml pins. This is the tier CI runs.
test/ut2004/       needs the GAME — a built binary, a run tree, map assets.
                   Fails loudly with the variable it wants; never guesses a path.
```

Two runners drive them: `./test/run-standalone.sh` and `./test/run-ut2004.sh`.

⚠ **A GREEN STANDALONE TIER MEANS THE OBJECTS ARE RIGHT ONE AT A TIME, NOT THAT THE PROGRAM IS.**
Every gate in it is a per-object comparison or an offline scene. `difftest_pair.sh` substitutes the
INTERACTION object and links the GEOMETRY objects from the shipped library, so a broken
`McdSphereGetRadius` is never in the loop and reads byte-identical before and after the repair —
that is a real defect this project shipped, and `../proven.txt` `MCD-GEOM-FLOAT-FIELDS` is the
record. The gate that compares the trajectory the calls ADD UP TO is `ktrace`, and it is in the
ut2004 tier because it needs a running match.

```bash
cd decomp
MT=../metoolkit                 # the shipped SDK
LIB=$MT/lib.rel/linux_single_gcc3.2        # its i386 archives
```

Every harness resolves those itself through `lib/kd-paths.sh`, so the two lines above are for
reading the commands below, not a prerequisite. Override with `METOOLKIT_DIR`, `KD_LAB_DIR`,
`UT2004_ENGINE_DIR`, `UT2004_BUILD_DIR`, `UT2004_ASSETS_DIR`, `UT2004_RUN_DIR`.

`/tmp/kd_out/allobj` is the recovered `.c`, `/tmp/kd_build` the compiled `.o`. **`/tmp` is
volatile.** Copy out anything you want to keep.

⚠ **`KD_OUT` MEANS DIFFERENT THINGS IN DIFFERENT HARNESSES**, and the shim deliberately does not
default it. `lp64_collide.sh` and `lp64_pipeline.sh` default it to `/tmp/kd_lp64`, the post-passed
tree they exist to exercise; `ab_contact.sh`, `bisect_static.sh`, `lp64_run.sh` and
`trace_cylcyl.sh` default it to `/tmp/kd_out`, the raw recovery. `lp64_pipeline.sh` then passes
`KD_OUT` into `lp64_run.sh` on purpose. One default in one place would silently re-point four
harnesses at a tree they were never measuring, and every one would still pass.

> **Read the per-object lines, never the summary.** `substitute_test.sh`'s
> `substituted and ran cleanly : 140` is a CRASH count, not bit-identity — `pass` is incremented in
> all three branches including `[ diverg]`, so the summary cannot go down for a numerical difference
> at all. This file's own project quoted it as bit-identity once and a bisect had to catch it.

---

## The nine gates — run all of them, every time

### `ons_smoke.sh` — does this build survive five minutes of Onslaught?

```bash
./test/ut2004/ons_smoke.sh <binary> <label> [seconds]          # 300 s default
ONS_MAP=ONS-Adara ONS_RENDERER=-OPENGLRENDERER ./test/ut2004/ons_smoke.sh ...
```

Exit 0 = survived, 1 = crashed or died early. A `.exe` runs under `wine`; `KD_WINE` names the loader
(a 32-bit `.exe` needs `/usr/lib/i386-linux-gnu/wine/wine` with a `WINEARCH=win32` prefix — see
`ktrace_run.sh`, ufront 2.58). **ONS is the gametype that spawns VEHICLES**, and
vehicles plus ragdolls are most of what Karma exists for; a DM map exercises almost none of it.
This is the gate that caught `McdGjkFaceQueueInit` writing float bit patterns into
`_McdGjkFace.fi[]` — a fault the 51/51 browser suite could not see, because that suite is almost
entirely DM.

⚠ **The renderer is not the same on every target.** Windows has no GLES; passing the default
`-GL4ESRENDERER` there produces a crash that looks like a physics bug and is not one.

### `ktrace_run.sh` / `ktrace_diff.py` / `ktrace_score.py` / `ktrace_contacts.py` / `ktrace_subst.sh` — does it BEHAVE?

The gate the other twelve could not be. Everything else here compares CALLS — shadow divergences,
per-pair difftests, per-object scene trajectories. This compares the TRAJECTORY THE CALLS ADD UP
TO, on a real map, against the 32-bit control — the same recovered sources at 32-bit, so the
only variable is the pointer width.

```bash
# 1. the gate: a candidate against THE CONTROL — the engine's `native-sse` preset (32-bit, SSE float
#    math, no Pixomatic; ufront 2.58). ⚠ NOT `build-native`: that is x87 and yields 81b06b0cf715,
#    never the reference c31ed77b7323 — this file said `build-native` until 2.58 and it cost a false
#    failure. Run the reference arm first, every session.
KD_FRAMES=40 KD_CONTACTS=1 KD_GAME=Onslaught.ONSOnslaughtGame \
  ./test/ut2004/ktrace_gate.sh $UT2004_ENGINE_DIR/build-native64/Source/SDLLaunch/ut2004.bin \
                               $UT2004_ENGINE_DIR/build-native-sse/Source/SDLLaunch/ut2004.bin
# 2. a candidate on its own
KD_FRAMES=600 KD_GAME=Onslaught.ONSOnslaughtGame \
  ./test/ut2004/ktrace_run.sh $UT2004_ENGINE_DIR/build-native64/Source/SDLLaunch/ut2004.bin cand 120
# 3. read it
python3 test/standalone/ktrace_diff.py  /tmp/ktrace-legacy600.csv /tmp/ktrace-cand.csv   # per body
python3 test/standalone/ktrace_score.py /tmp/ktrace-legacy600.csv /tmp/ktrace-cand.csv   # MATCH / N MISMATCH

# and to LOCALISE — both controls first, then the complement
./test/ut2004/ktrace_subst.sh ctl-all  ALL          # must MATCH   — the mechanic works
./test/ut2004/ktrace_subst.sh ctl-none NONE         # must MISMATCH — the defect is present
./test/ut2004/ktrace_subst.sh keep-mcd ALL '^@Mcd'  # keep OUR Mcd, take the rest from theirs
./test/ut2004/ktrace_subst.sh fwd      NONE McdSphere McdTriangleList
```

**`ktrace_run.sh` knobs added in ufront 2.58.** `KD_RENDERER` overrides the renderer switch (default
`-SOFTWARERENDERER`; `-NULLRENDERER` is the renderer-independence control and the right choice for a
Windows build, which has no GLES). `KD_WINE` names the wine loader for a `.exe` candidate. ⚠ **A 32-bit
`.exe` cannot run under the box's default `wine`** (wow64-only, exit 53 "could not load wow64.dll") —
the 2.54 note "ut2004-pixo.exe does not run under wine" was that loader, not the game. Use the i386
loader with a win32 prefix:

```bash
KD_WINE=/usr/lib/i386-linux-gnu/wine/wine WINEARCH=win32 WINEPREFIX=~/.wine-ut2004-w32 \
WINESERVER=/usr/lib/i386-linux-gnu/wine/wineserver WINEDLLOVERRIDES="mscoree=d;mshtml=d" \
KD_RENDERER=-NULLRENDERER ./test/ut2004/ktrace_run.sh .../build-windows/Source/SDLLaunch/ut2004-pixo.exe w32 300
```

Measured 2026-09-11: the win32 Pixomatic exe traces `test-karma-1` at 600 body rows / K=1396 under that
loader, MATCH 15/15 against the Linux x87 build, first difference 2e-21 (libm).

**The web arm exists too.** `packages/e2e/tools/ktrace-probe.cjs` in the ufront monorepo drives the
shipped wasm through the launcher form with `-KTRACECONSOLE` and writes the same CSV. Measured 2026-09-11
against the shipping `-O3` wasm: 600 / 1396, self-consistent, 13 of 15 bodies bit-identical to the
reference over 40 frames, the two vehicles first differing at frame 13 by < 2e-6 — the reference class.

⚠⚠ **AND NEITHER IS THE VIEWPORT — `ktrace_run.sh` RE-PINS IT BEFORE EVERY RUN.** The engine
**writes `WindowedViewportX/Y` back into `System/UT2004.ini` on exit**, so a single run that came
up with a degenerate window poisons every run after it and the value feeds on itself. Measured
2026-09-01: `/tmp/kd_run64` had drifted to **2×28** and `/tmp/kd_runkt` to **2×1**, and every
native sweep taken that day was reading it. A 2-pixel row makes `UGUITabControl::PreDraw` divide
by a zero button count — an **integer** divide, so `SIGFPE` — and makes the canvas ask for 2.55 GB
of `FCanvasVertex`. Eight gametypes read as "an engine UI bug" until the ini was pinned; then all
eight ran clean. ★★ **And the 32-bit control did not catch it, because both binaries read the
SAME ini.** A control that shares the defect with the thing it is controlling is not a control —
it only isolates what the two do *not* share.

★ **`-FIXEDFPS` IS NOT OPTIONAL AND THE ENGINE ENFORCES IT.** `KTickLevelKarma` derives its
timestep AND its substep count from `DeltaSeconds`, so two runs at different frame rates integrate
different equations. The hook `appErrorf`s rather than write a trace that would be diffed in good
faith. `ktrace_run.sh` passes it; a browser run must too.

**Unequal-length traces compare different INSTANTS, and both tools now handle it themselves.**
`restZ` is the LAST frame of each file, so a 94-frame run against a 35-frame one reads like
catastrophe — measured 2026-08-30, same map and gametype: `8 MISMATCH`, "bodies diverging by up to
53 units", where the whole difference was the reference having fallen a further 59 frames.
Truncated: `MATCH 15/15`.

- `ktrace_score.py` **truncates to the shorter trace by default** and prints that it did.
  `--no-truncate` restores the old reading if you genuinely want final states of unequal runs.
- `ktrace_run.sh` **warns when it captured fewer frames than `KD_FRAMES` asked for**. A short run
  is a weaker measurement, and the usual cause is not a crash: `ULevel::Tick` guards Karma with
  `IsPaused()`, so a match that pauses itself stops the trace dead while the HUD — which ticks on
  the render path, outside that guard — keeps logging. **HUD output is not evidence the level is
  running.**
- ⚠⚠ `ktrace_diff.py` **refuses to give a verdict when one trace is under 90% of the other**
  (2026-08-31). `first` is computed over the frames the two runs SHARE, so a run that CRASHED after
  twelve frames of two hundred and twenty-three compared twelve and read back
  *"The two builds are behaviourally IDENTICAL on this map at this tolerance."* That is exactly
  what happened the first time this was pointed at the LP64 vehicle: it died in
  `IxAggregateLineSegment` at frame 12 and the tool called the two builds identical. The frame
  counts were printed at the top of the report and **the verdict did not consult them.** It now
  says NOT COMPARABLE, names which side stopped early, and prints what percentage of the run the
  rows above actually cover. ★ Same family as `substitute_test.sh`'s "substituted and ran cleanly"
  — a summary line that is true of a measurement nobody made.

`packages/e2e/tools/ktrace-probe.cjs` in the monorepo is the wasm side, driving the launcher FORM
because `?map=` deliberately refuses arbitrary engine switches. Two things cost a run each there:
a console filter containing "Karma" matches every ONS HUD warning on a map called `test-karma-1`
and floods CDP until the trace crawls; and the match PAUSES itself (`ULevel::Tick` guards Karma with
`IsPaused()`), which stops the trace dead at 85 frames while the HUD — which ticks on the render
path, outside that guard — keeps logging every frame. **HUD output is not evidence the level is
running.** 85 frames still answers the question the tool exists for, because the defect it was built
to catch is born at the first ground contact (frame 25) and is over by frame 30.

⚠ **This found what nothing else could, and `difftest_pair.sh` shows why.** That driver substitutes
the Ix* INTERACTION object and links the GEOMETRY objects from the shipped library, so a broken
`McdSphereGetRadius` is never in the loop — it reads byte-identical before and after the repair.
"145 objects pass" is a statement about 145 separate links, not about the program. See
`../proven.txt` `MCD-GEOM-FLOAT-FIELDS`.

### `ktrace_contacts.py` — CONTINUOUS difference, or DISCRETE?

```bash
KD_CONTACTS=1 KD_FRAMES=40 KD_GAME=Onslaught.ONSOnslaughtGame \
  ./test/ut2004/ktrace_run.sh /tmp/kd_b32_sse/.../ut2004-pixo.bin a 60 test-karma-1
KD_CONTACTS=1 ... ./test/ut2004/ktrace_run.sh /tmp/kd_b64/.../ut2004.bin b 60 test-karma-1
python3 test/standalone/ktrace_contacts.py /tmp/ktrace-a.csv /tmp/ktrace-b.csv --frame=9
```

`-KTRACECONTACTS` adds `C` rows (groups and contacts per body per frame) and `K` rows (each
contact's position, normal and penetration). ★ **The B rows structurally cannot answer the question
this does.** State is continuous: two builds whose arithmetic differs in the last bit produce B rows
that differ in the last digit and then diverge without bound, and `ktrace_diff` reports a difference
either way. These rows separate *arithmetic amplifying* from *a decision flipping* — a contact that
one build generates and the other does not.

It found the answer on its first run. `ONSHoverBike3`, SSE-32 against LP64, contact counts equal for
eight frames and then:

```
frame 9   32-bit  groups=1 contacts=3      64-bit  groups=0 contacts=0
          n=(0.00195,-0.707,0.707) pen=0   (three of them, one 45° face)
```

The 1.06 the trace had been reporting for a day is the y-impulse those three contacts carry.

⚠ **Contact ORDER is not meaningful** — a body's constraints hang off an `MeDict` whose order is an
allocation artefact — so contacts are paired by NEAREST POSITION, never row against row. Pairing by
order would manufacture differences out of allocation order, which is the same mistake that made
`MdtWorld`'s `bodyDict` unusable as a trace key.

★ **The `other` column names the MODEL, not the body**, because `MdtContactGroupGetGenerator` is set
only by the nearfield path (`CreateContactGroup`) and the generator *is* the `McdModelPair`. A
contact against level BSP and one against a static mesh actor both have a NULL second body; without
the generator both read `world` and an extra group looked like it came from nowhere for an hour.
Repulsor and wheel groups have no generator and read `attached`.

### `stack_shift.sh` — does the PHYSICS depend on the contents of the stack?

```bash
UT2004_RUN_DIR=/tmp/kd_runkt ./test/ut2004/stack_shift.sh <binary> <label> 60 test-karma-1
```

Runs the same binary at four environment sizes and diffs the traces. The environment sits above the
initial stack pointer, so more of it shifts every frame in the process — and a program that only
reads what it has written cannot notice.

```
32-bit (SSE)   15 of 15 bodies BIT-IDENTICAL at every size
LP64           ONSHoverBike3 moves; the other fourteen bit-identical
```

★ **It is the only gate here that can see a read of uninitialised memory.** The i386 acceptance test
compiles the same source at 32-bit, where the read is in range and the object is byte-identical.
ASan reports out-of-bounds and use-after-free, *not* uninitialised reads — it ran the failing binary
for fifteen frames and reported nothing. A trace against a control reports only that the two widths
differ, which reads as arithmetic.

⚠⚠ **FOUR SIZES, NOT ONE, AND THAT DIFFERENCE IS THE WHOLE POINT.** The first version compared one
shifted run against one unshifted one. A build under investigation PASSED, the pass was taken as
"the defect is in the C locals", an attribution was built on it — and the same binary FAILED the
same test half an hour later. A shift only exposes the read if it happens to change the bytes that
get read; **one sample that agrees is silence, not evidence.**

⚠ A PASS is still necessary and not sufficient, and a FAIL is not automatically Karma's: the engine
has its own uninitialised reads (ASan finds one in `UNameProperty::ImportText` at startup on every
build). The 32-bit run through the same harness is what makes a FAIL attributable to pointer width.

### `gjk_bisect.sh` / `gjk_bisect_complement.sh` — WHICH function of an object is wrong?

```bash
./test/ut2004/gjk_bisect.sh [seconds]              # take F from theirs: does it fix the crash?
./test/ut2004/gjk_bisect_complement.sh [seconds]   # keep F of ours: does it break theirs?
```

The forward form has a blind spot the complement does not: with TWO defective functions, swapping
one still leaves the other, so every single swap reads "no fix" while the whole object reads
"fixed". That is exactly what McdGjkPenetrationDepth did.

⚠ **Read a positive as a lead, not a verdict.** These measure a COMBINATION, and a mixed pair can
fail where either whole pair succeeds — the complement named the driver defective and repairing
`FaceQueueInit` alone took the match to a clean 300 s with the driver untouched.

Both carry a control (the forward one takes nothing from theirs and must still crash; the
complement takes nothing of ours and must survive) and both refuse to run against a build
directory left holding a hybrid.

### `substitute_test.sh` — breadth: does each object crash a scene?

Swaps each recovered object into the link in place of the shipped one and runs a physics scene.
Cheap and broad: catches crashes, hangs, NaNs and wild divergence across many objects at once.

```bash
./test/standalone/substitute_test.sh /tmp/kd_build $LIB test/standalone/scene_chain.c
./test/standalone/substitute_test.sh /tmp/kd_build $LIB test/standalone/scene_boxes_on_plane.c
./test/standalone/substitute_test.sh /tmp/kd_build $LIB test/standalone/scene_ragdoll.c
./test/standalone/substitute_test.sh /tmp/kd_build $LIB test/standalone/scene_car.c     # XMP's car wheels
./test/standalone/substitute_test.sh /tmp/kd_build $LIB test/standalone/scene_hinge.c   # XMP's hinges, cones

grep -c 'trajectory bit-identical' <output>     # the number that means something
grep '^  \[ diverg\]'              <output>     # and the ones that do not
```

Three tiers, not two — `delta == 0` prints `[  ok  ]`, `delta < 1e-3` **also** prints `[  ok  ]`
(a tolerance band), anything else prints `[ diverg]`.

**It prints the FIRST DIFFERING STEP beside the maximum, and on a contact scene that is the column
to read.** A last-bit difference amplifies without bound there, so the maximum stops
discriminating — every object on the path reaches metres. Released objects first differ at `1e-06`
to `1e-08`; `keaLCPSolver` first differed at **3.772e+00**, which is not amplification. Believing
the maximum cost this project a session.

### `difftest_pair.sh` — depth: one interaction, 200k randomised transforms

Runs the shipped intersection function and the recovered one side by side on identical real
`McdModelPair`s and compares the whole `McdIntersectResult`, every contact.

```bash
./test/standalone/difftest_pair.sh /tmp/kd_build $MT                          # all pairs
./test/standalone/difftest_pair.sh /tmp/kd_build $MT McdBoxBoxIntersect
./test/standalone/difftest_pair.sh /tmp/kd_build $MT McdBoxSphereIntersect    # an XMP tyre pair (pair_cases.h)
KD_CORNER=1 ./test/standalone/difftest_pair.sh /tmp/kd_build $MT McdCylinderTriangleListIntersect 30000
KD_GRID=1   ./test/standalone/difftest_pair.sh /tmp/kd_build $MT McdCylinderCylinderIntersect
KD_JITTER=1 ./test/standalone/difftest_pair.sh /tmp/kd_build $MT McdCylinderCylinderIntersect
```

- `KD_CORNER=1` is the cylinder–TriangleList repro the DEFAULT mesh cannot see: the 4×2 patch reads
  0 and this found the live defect at iteration 23624.
- `KD_GRID=1` makes the cylinders **axis-aligned**, which is what the game's are. Without it
  `IxCylinderCylinder` read 0.01% divergence here and 3.8% in a live match.
- `KD_JITTER=1` runs the SHIPPED library against ITSELF on inputs differing by 1e-7 m. **Can the
  original reproduce what you are asking the recovery to reproduce?** For
  `McdCylinderCylinderIntersect`'s `dims` it cannot — it disagrees with itself 7,798 times where our
  recovery disagrees 6,432. Every other pair reads 0, so the probe discriminates.

Verified, 20,000 pairs:

```
McdBoxBoxIntersect: 20000 pairs, 3609 touching (18.0%)
  bit-identical          : 17478 (87.390%)
  DIFFERENT ret/touch    : 0     contact count: 0     contact dims: 0
  -> PASS -- every discrete decision matches
```

**FOUR numbers per pair are asserted against `baselines.sh`, since 2026-12-07: ret/touch, contact count,
contact dims, and VALUES** — the pairs that agree in every decision and still have a contact position, normal
or separation (or the result normal) more than 1e-3 apart (`DIFFERENT values >1e-3`). Until then
`run-standalone.sh` read the count and dims lines only, and the driver dumped a value outlier without counting
it: a defect that flipped only touch decisions, or a term swapped in a contact's position, passed the tier (the
`boxsphere-pos-term` mutant below is exactly that). The runner also checks that every pair in the driver's
table produced a result, so a driver that dies on one pair cannot pass by printing nothing for the rest.

**Unreal II XMP's tyre pairs** (2026-12-07): `McdBoxCylinderIntersect`, `McdBoxSphereIntersect` and
`McdCylinderSphereIntersect`, which UT2004 registers and never calls and XMP's census enters 389, 7,609 and 37
times. Their rows take their cases from `pair_cases.h` (shared with `pair_lp64.sh`), not from `reshape()`: XMP's
shapes in Karma units — chassis, crates and slabs; tyres and Golem's limbs as cylinders; tyres, heads and
boulders as spheres — in six categories by case index modulo six, each reported on its own line:

```
scatter    random orientations and positions across both bounding spheres
resting    model2 on a face (or a cylinder's cap or side) within +-2 contact tolerances: a tyre rolling on a
           crate, lying flat, cambered onto its rim
deep       along a face normal up to 0.8 of the smaller shape, or model2's centre inside model1
near-miss  just beyond the tolerance, and straddling it at (1 + k/1024) tolerances
edge       inside an edge's or a vertex's normal cone: a sphere on a box edge or corner, a rim on an edge
grid       exact ties: axis-aligned, sizes on a 1/32 grid, positions on 1/64, contact on an edge or a corner,
           at a face's centre, a cube with model2 at its centre, a sphere exactly at the tolerance
```

A gap is exact whatever the shapes: model2's support point along -d is put at model1's along d plus g d, so
the plane between them separates them by g. The world frame is near the origin, around XMP-Garden's vehicle
bay (642.8 85.0 -8.8 Karma units, f32 spacing 6e-5) or far out. `KD_GRID`, `KD_ORIGIN`, `KD_SPREAD`,
`KD_FIXEDSHAPE` and `KD_WARM` do not apply to these rows; `KD_SELFTEST` and `KD_JITTER` do. A dump names the
case (`[case box-sphere near-miss #49, construction 0, gap 0.00999999978]`).

```
200,000 cases each, 2026-12-07         ret  count  dims  values   (MathEngine against itself, KD_JITTER 1e-7)
McdBoxCylinderIntersect                 28    199     1       9    175 ret, 641 count, 238 dims, 105 values
McdBoxSphereIntersect                  281      0     0       0     57 ret,                602 dims, 352 values
McdCylinderSphereIntersect               3      0     1       0     75 ret,                446 dims
KD_SELFTEST=1 (the shipped object against itself): 0 on all three, worst delta 0
```

Every one of those is x87 rounding at a knife edge, localised function by function against the shipped copies
(`../proven.txt` XMP-PAIR-GATES): Box x Sphere's are at a sphere EXACTLY at the contact tolerance (280; the
281st 4e-5 beyond it, at the bay's 6e-5 float spacing), and the
object is bit-identical to the shipped one on all 200,000 once its static `McdVanillaOverlapOBBSphere` is kept
out of line as gcc 3.2 kept it (gcc 15 inlines it, and the x87 then compares the relative position at 80 bits
where the shipped code had stored it as floats); Box x Cylinder's are its segment-clip static
(`McdVanillaSegmentCylinderIntersect`: 28 ret, 195 count) and `OverlapOBBCyl`'s own body (4 count, 1 dims, 8
values); Cylinder x Sphere's are `OverlapCylSphere`'s. gcov over the case set: every line of the three
intersect paths but two that cannot be reached (a sign whose dot product is -|t⊥| by construction, a parallel
clip pre-empted by an earlier test) and the `contactMaxCount < 1` branch; the SafeTime functions, which XMP
never calls, are not driven.

> **`../HANDOVER.md` §4 still tells you to stage the quarantined `IxBoxTriList` into a COPY of the
> build dir or this will not link. That is obsolete.** `IxBoxTriList` was released in the eighth
> session and is one of the 145 — the command above links straight against `/tmp/kd_build`. The
> underlying rule has not changed, though: if you ever compile a HELD object, put it in a copy, or
> the other gates start reporting on an object the detectors are deliberately holding back.

### `wasm_check.sh` — portability: does the recovered set build for wasm32?

Compiles everything for wasm32 and diffs the exported symbols against the native build. §12 item 6.

```bash
./test/standalone/wasm_check.sh /tmp/kd_out/allobj /tmp/kd_build $MT
EMSDK=/path/to/emsdk ./test/standalone/wasm_check.sh /tmp/kd_out/allobj /tmp/kd_build $MT
```

emcc and emsdk's `llvm-nm` come from `lib/kd-paths.sh`: `$EMSDK` first, then `~/emsdk`. With
neither it **fails** and names both; `run-standalone.sh` runs it unconditionally. It does not skip
the way `ptrwidth` does on a missing NDK, because `lp64_pipeline.sh` cannot build the tree this
tier gates without emcc in the first place.

### `ptrwidth_check.sh` — the pointer-width gate, no arm64 hardware needed

Truncation is a compile-time diagnostic, so this needs nothing to execute. ~13 s.

```bash
./test/standalone/ptrwidth_check.sh /tmp/kd_out/allobj /tmp/kd_build $MT
```

Measured on the ninth session's pipeline output, all 145 objects:

```
  armv7a                                0 truncation warning(s) across  0 object(s)
  aarch64                            7714 truncation warning(s) across 95 object(s)
     worst: MdtBcl:2390 MdtLOD:609 IxSphylPrimitives:600 MstUtils:371 MeProfile:308
```

armv7 must read **0** — it is a 32-bit-pointer target, so the recovery's core assumption holds and a
non-zero there would mean the diagnostic is firing on something other than pointer width. arm64's
number falls to ~435 across 48 once `tools/fix_ptrwidth.py` has run, and **that remainder is a
layout defect, not truncation**; `tools/layout_check.py` is its gate.

> `../HANDOVER.md` quotes 6,981/89 in §4 and 7,771/89 in §12 for this same raw number. Neither
> matches; 7,714 across 95 is what the gate prints today. Re-measure rather than quote.

> **A file clang REJECTS emits no warnings**, so this used to report "0 truncations across 0
> objects" for armv7 while two objects were not being compiled at all (`MeDict` on `ulong`,
> `MeSimpleFile_linux` on `__off_t`). It now prints a DID NOT COMPILE line and exits 1. That branch
> is easy to confirm — append `this is not C;` to one source in a scratch directory and the line
> appears.

### `scene_census.sh` — did the code under test even RUN?

Counts every function entry through `-finstrument-functions`, file-local functions included, with no
sampling and no mutation of the code under test. This is what separates "the recovery is exact" from
"the object never executed" — `substitute_test.sh` prints the same line for both.

```bash
KD_CENSUS_VALIDATED=/tmp/kd_build \
  ./test/standalone/scene_census.sh /tmp/kd_out/allobj $LIB test/standalone/scene_chain.c
```

**`KD_CENSUS_VALIDATED` is not optional.** Without it this sweeps in the quarantined objects too, and
`MdtPartition` alone segfaults the scene before any census is written. A gate that cannot pass is not
a gate — and this one could not, for a while, and read exactly like a regression in whatever you had
just touched.

### `gate_sensitivity.sh` — could the gate have SEEN a wrong answer?

Rebuilds the object with float intermediates forced to storage precision and reports how far the
trajectory then moves — roughly the smallest error the scene could have caught.

```bash
./test/standalone/gate_sensitivity.sh /tmp/kd_out/allobj $LIB test/standalone/scene_ragdoll.c
```

**Read it as a ONE-SIDED test.** Non-zero proves the gate can see the object. **Zero proves
nothing:** `keaCalcAcceleration_vanilla` reads zero under every rounding probe and is emphatically
not irrelevant — forcing its outputs to 7777 moves `scene_chain` by 8.8e5 m. Its arithmetic is
exact, so no rounding probe can reach it. Settle a zero by mutating that object's outputs by hand.

### `vptr_ab.sh` — does the repaired vtable dispatch reach what it claims?

Six static checks stand behind `fix_vptr_store`, and every one is about the object file. None
observes the dispatch *running*. This devirtualises it and diffs, with a rotated slot and a +12
address point as controls the scene MUST notice.

```bash
./test/standalone/vptr_ab.sh /tmp/kd_out/allobj /tmp/kd_build $LIB keaLCPSolver \
    test/standalone/scene_chain.c test/standalone/scene_ragdoll.c test/standalone/scene_boxes_on_plane.c
```

⚠ **IT DOES NOT MEASURE ANYTHING ON THE CURRENT TREE, and says so.** Measured 2026-11-26 at 69ec365: it
stopped at `HERE: unbound variable` (a name the 2.44 path shim replaced; it is `KD_ROOT` now), and with that
repaired it prints "the store was repaired but no dispatch uses it — nothing to A/B": `keaLCPSolver.c`
carries 14 repaired vptr stores, and the dispatch spelling this script devirtualises is no longer the one
the tree has. Until the pattern is brought up to date the vtable dispatch is gated by the scenes alone.

### `make_dropin_metoolkit.sh` — CHECK 2, the deliverable

A metoolkit tree with **no shipped member in it**: the hull archive swapped wholesale, all 145
recovered objects substituted, and then every member still MathEngine's `ar d`'d out.

```bash
./test/standalone/make_dropin_metoolkit.sh /tmp/kd_build $MT $UT2004_RUN_DIR/dropin-metoolkit
ar t $UT2004_RUN_DIR/dropin-metoolkit/lib.rel/linux_single_gcc3.2/*.a | sort   # zero shipped
cmake -B $UT2004_ENGINE_DIR/build-dropin-karma --preset native-karma \
      -DMETOOLKIT_DIR=$UT2004_RUN_DIR/dropin-metoolkit
```

Then play it (§6). Success is "reached `START MATCH`" and ran to the timeout, **against a stock
control on the same map in the same run**.

### The per-function A/Bs

Sharper than any scene, because they name the FIELD that differs instead of the step. Each has a
deliberate wrong-variant control recorded in `../proven.txt`, and the control is what makes the clean
reading evidence.

> ⚠ **`ab_lod.sh` and `scene_ragdoll_lod.c` were RETIRED on 2026-09-02**, and the reason is the
> scope rule rather than a fault in them: `MdtLODLastPartition` is the only symbol the engine
> imports from `MdtLOD`, and the engine's one call site is guarded by
> `rowCount > params->maxMatrixSize` with `maxMatrixSize = 0x7ffffffc` and nothing anywhere
> lowering it — a breakpoint fires **zero** times in a 235 s match. The harness made that guard
> true through the public API and proved the object bit-identical over 7,200 calls, which was
> worth doing once and is not worth carrying: it is `-m32` only, so it cannot see the two LP64
> defects that function does contain, and it gated code the engine never enters. Those two
> defects are recorded as OUT OF SCOPE in `../docs/census-verdicts.md` for the same reason.

---

## The 64-bit harness

### `lp64_run.sh` — RUN the recovered library at 64-bit pointer width

x86-64 is the same LP64 data model as arm64, so every struct that moves there moves here. This is
the arm64 defect executing on hardware you have — every document in this project said that could not
be done, and the premise ("nothing here can execute arm64") was true and irrelevant.

```bash
./test/standalone/lp64_run.sh                                   # all three scenes
./test/standalone/lp64_run.sh test/standalone/scene_chain.c
KD_OUT=/tmp/kd_lp64 ./test/standalone/lp64_run.sh               # after the tools/ post-passes
KD_KEEP=1 ./test/standalone/lp64_run.sh                         # keep the objects and the ASan reports
KD_ASAN_TIMEOUT=120 ./test/standalone/lp64_run.sh               # the sanitized scenes can SPIN; see below
```

Builds all 145 objects for x86-64 and drives the scenes under AddressSanitizer, **with an i386
control that must read zero** — and then builds and runs the same scenes with **no sanitizer**,
against a **plain i386 control** of their own. Those last two are the pointer-width verdict; the
sanitized rows are a memory-safety check and are the wrong reference for the numbers.

⚠ **`KD_KEEP=1` EXISTS BECAUSE THE SUMMARY IS A LIST OF SITES AND DIAGNOSING ONE NEEDS THE
REPORT.** The work directory was deleted on exit, so the addresses, the allocation and the
registers — the only things that identify a *truncated pointer* as opposed to a wrong offset —
went with it. A **dirty i386 control** prints its first report in full before it stops, because
that stop is the one a CI runner hits with no way to rerun under `KD_KEEP`.

⚠ **A CLEAN SANITIZER IS NOT A PASS, AND THIS GATE USED TO SAY IT WAS.** Every scene returns
non-zero when its OWN verdict fails: `scene_ragdoll` exits 1 on "BLOWN UP", bodies past 1e3.
A pointer that is wrong but still IN BOUNDS is invisible to ASan and perfectly visible to the
scene — measured, the identical sources at i386 read "plausible". The exit status now counts.

First run, first statement of the first scene:

```
MdtWorld.c:98  heap-buffer-overflow, WRITE of size 4, 48 bytes past a
564-byte region from (MeMemoryAPI.create)(0x234)
```

`0x234` is 564 is `sizeof(MdtWorld)` on i386; at 64-bit it is 880. The i386 control ran 900 steps
with **zero** errors on the same sources and sanitizer, which is what makes those pointer width
rather than the recovery.

### `lp64_pipeline.sh` — the post-passes, the acceptance test and the harness, in order

`lp64_run.sh` runs whatever is in `$KD_OUT`, and `tools/`'s two post-passes are what make that
LP64-correct — on a COPY, because they edit in place. Doing it by hand is four commands with two
ways to get the order wrong and one easy way to forget the copy and overwrite `/tmp/kd_out`.

```bash
./test/standalone/lp64_pipeline.sh                      # all three scenes
./test/standalone/lp64_pipeline.sh test/standalone/scene_chain.c
```

It **stops before the harness** if the i386 acceptance test is not clean, because a post-pass that
changed the shipped target is a bug in the post-pass, and every LP64 row after it would be measuring
that instead of pointer width.

Where it stands as of 2026-08-29 — **`lp64_pipeline.sh` PASSES**:

| | first thing it hits |
|---|---|
| start of the LP64 work | `MdtWorld.c:98` — the FIRST STATEMENT of the first scene |
| start of this session | `MdtBcl.c:519` (chain, ragdoll) and `MstUtils` (boxes) |
| after the collision chain | no memory error on any scene; the PLAIN build still SIGSEGV on two |
| now | **all three plain scenes clean, and every trajectory first differs at the float floor** |

```
== LP64, no sanitizer ==
  scene_chain            exit 0  901 rows   vs PLAIN i386: first difference step 4  (9.0e-10)
  scene_boxes_on_plane   exit 0  901 rows   vs PLAIN i386: first difference step 52 (1.9e-09)
  scene_ragdoll          exit 0  901 rows   vs PLAIN i386: first difference step 0  (2.2e-07)
```

★ **READ THE FIRST DIFFERING STEP, NOT THE MAXIMUM** — on a contact scene a last-bit difference
amplifies without bound and all three reach metres by step 900. `scene_boxes_on_plane` went
1.5e-01 at step 45 (the geometry AABB family) → 1.5e-03 at step 52 (the `McdHello` swap) →
1.9e-09, level with the collision-free scene. Nothing first differs above the float floor now.

★ **AND THE FIRST-DIFFERENCE FLOOR IS THE GATE, not a note.** The plain trajectory comparison
used to print and never fail, so a trajectory regression could not fail the run — which is exactly
what this harness exists to catch. It fails above **1e-05** on the first differing step: two orders
above the measured noise (9e-10 / 1.9e-09 / 2.2e-07) and two below the smallest real defect seen
(1.5e-03). Confirmed both ways — reverting the `McdHello` swap repair takes boxes to 1.5e-03 and
ragdoll to 4.9e+00 and the run to FAIL, and restoring it returns PASS.

⚠ **AND THE GATE USED TO FLIP ON A COIN TOSS.** `scene_ragdoll`'s own verdict under ASan is
unstable — measured five runs each with zero sanitizer errors, i386 reads BLOWN UP **5/5** and
LP64 **3/5** — because the scene sits on its `escaped > 1e3` threshold and ASan's layout tips it.
The harness kept the ASan control's own exit code now and does not blame pointer width for a
verdict the control fails too; it says so on the line instead.

★★ **THE REFERENCE HAD BEEN THE WRONG BUILD.** The control was built WITH AddressSanitizer and
the plain scenes were run against no reference at all. ASan changes the numbers, so the plain
rows need a **plain i386 control** — which the harness now builds, and which is what makes the
first-differing-step reading mean anything.

⚠ **`0.00e+00 over 901 rows` was an artefact of the comparator**: `nan > x` is False, so every
non-finite sample failed the divergence test *and* left the worst delta at zero. It read
"matches the control over all 901 rows" on a trace that was 8,100 NaNs. They are counted now.

⚠⚠ **AND A CONCLUSION WAS DRAWN THROUGH THAT BROKEN INSTRUMENT.** On the strength of that
`0.00e+00` this file recorded that the sanitized ragdoll blew up "at both widths" from an
uninitialised read. Repairing the `McdHello` swap removed the NaNs *and* the spinning entirely —
the NaN storm was downstream of a real LP64 defect. What is true, measured over five runs: the
ragdoll's own verdict under ASan is **unstable at i386 too** (BLOWN UP 5/5 there against 3/5 at
LP64, zero sanitizer errors either way). The scene sits on its `escaped > 1e3` threshold and
ASan's layout tips it, so an ASan ragdoll verdict is not a pointer-width signal in either
direction. **The plain rows are.**

⚠ **AND THE CONTROL FOUND A DEFECT IN THE SCENES THEMSELVES ON ITS FIRST RUN.** `scene_ragdoll`
handed `MstFixedModelCreate` a loop-iteration `MeMatrix4`, and that call keeps the POINTER — so
every obstacle transform was dead stack for the whole run, at every pointer width, for as long as
the scene has existed. 24 sanitizer reports, all in `McdSphylBoxIntersect`. It was missed because
the control was built for the FIRST SCENE ONLY, and the first scene creates no collision models.
See `../proven.txt` `SCENE-RAGDOLL-DANGLING`.

★ **NECESSARY, NOT SUFFICIENT, and the header of `lp64_run.sh` says why.** x86-64 tolerates
unaligned access where arm64 **faults**; these are OFFLINE SCENES; and nothing at 64-bit has yet
exercised a real match, the drop-in link or the `.ka` asset path. A clean run here is the gate
that had to be passed before an arm64 build was worth attempting, not evidence that one will work.

★ **The six defects this leg closed were each invisible until the one before it was repaired**,
and two of them were rules that already existed and had **stopped matching** because an earlier
pass rewrites the spelling they keyed on — `fix_frame_slots`' trailing addend on `(int)` vs
`(kd_iptr)`, and `fix_vtable_offsets`' slot read on `char **` vs `undefined4 **`. Neither printed
a decline, because a pattern that does not fire has nothing to report. The largest was an entire
type family missing from `fix_literal_offsets`' offset map — the SDK's geometries are *anonymous*
struct typedefs. See `../proven.txt` `LP64-THREE-CLEAN`.

⚠ **FIVE RUNS IS THE MEASUREMENT, NOT ONE.** Three separate times this session a single run read
"clean" and the next read three errors, on sources that had not changed: ASLR moves what an
out-of-bounds write lands on, and `-fsanitize-recover` means how far a scene gets changes what it
reports. **Take five, and read the site list.**

See `../proven.txt` `LP64-ONE-REMAIN` for the full accounting, and the `LP64-*` entries for each
class closed.

### `lineseg_lp64.sh` — every line-segment intersection, at LP64, against the SHIPPED library

```bash
./test/standalone/lineseg_lp64.sh                                     # the product tree, ~1 min
KD_LINESEG_SRC=/tmp/kd_lp64/allobj ./test/standalone/lineseg_lp64.sh  # a post-passed generator tree
KD_LINESEG_N=10000 ./test/standalone/lineseg_lp64.sh                  # cases per category (2500)
KD_LINESEG_OPT=-O0 ./test/standalone/lineseg_lp64.sh                  # the candidate at the native pin
KD_KEEP=1 ./test/standalone/lineseg_lp64.sh                           # keep the three outputs
# another 64-bit ABI: the reference and the i386 control are always built here
KD_CC64=x86_64-w64-mingw32-gcc KD_RUN64=wine KD_LDFLAGS64=-static KD_LIBS64="-lstdc++ -lm -lws2_32" \
  ./test/standalone/lineseg_lp64.sh                                 # WINEPREFIX/HOME of your choosing
KD_CC64=aarch64-linux-gnu-gcc KD_RUN64="qemu-aarch64 -L /usr/aarch64-linux-gnu" ./test/standalone/lineseg_lp64.sh
# Android: the NDK's own clang, a static bionic executable (x86_64 runs on the host, arm64 under qemu)
KD_CC64=$NDK_BIN/aarch64-linux-android24-clang KD_LIBS64="-lc++abi -lm" KD_LDFLAGS64=-static \
  KD_RUN64=qemu-aarch64 ./test/standalone/lineseg_lp64.sh
KD_CFLAGS64=-ffp-contract=off ...    # extra candidate flags: no FMA contraction on arm64, so the
                                     # i386 control comparison stays exact there too
```

`USkeletalMesh::LineCheck` answers every zero-extent trace against a ragdoll — every shot at a corpse —
by asking each bone's geometry for its line-segment function and calling it. **Nothing else here calls
those functions at LP64**: the scenes collide bodies and never trace them, `difftest_pair.sh` drives
PAIR interactions at i386, `ktrace` follows bodies, and the i386 acceptance test is blind to layout by
construction. `IxSphylLineSegment` read the capsule's radius and half-height at their i386 offsets
`0x10/0x14` — the low halves of `_McdGeometry`'s `prev`/`next` pointers at LP64 — through all of them.
See `../proven.txt` `LP64-LINESEG-REGISTRATION`.

`lineseg_lp64.c` drives all seven registered line-segment functions (sphere, box, plane, cylinder,
sphyl, convex mesh, aggregate) through the engine's own call — `McdGeometryGetLineSegIntersectFnPtr`,
then `fn(model, start, end, &res)` — over 2,500 seeded cases in each of seven categories: `random`,
`start-inside`, `end-inside`, `through`, `grazing` (1/64 and 1/1024 of the local scale either side of a
support plane), `axis-parallel` (the model turned by a signed permutation, so the segment is EXACTLY
axis-parallel in the local frame, zero components and all) and `degenerate` (zero length outside and
inside, 1e-3 of the bound, and 100× the bound — a shot from across a room). Three builds:

```
ref   -m32, linked against lib.rel/linux_single_gcc3.2      MathEngine's shipped library: the reference
c64   the product at LP64, the product's flags, -O2          the candidate
c32   the product at -m32 -msse2 -mfpmath=sse, same flags    the pointer-width control
```

`lineseg_compare.py` gives the verdict, by three rules:

- **c64 against ref, with a tolerance.** The shipped code is x87 from gcc 3.2, rounded to float only
  where that compiler spilled; the candidate rounds every operation (SSE). Position and distance within
  **1e-3 Karma units** (0.05 Unreal units), each normal component within **1e-2**. Measured on every
  passing case: position ≤ 5.1e-4, distance ≤ 5.6e-4, normal ≤ 4.4e-3, except on the aggregate's
  100-unit segments, where x87 and SSE part in the cancellation of the capsule caps' line-sphere solve
  and reach 8.9e-4 / 1.0e-3 / 8.5e-3 — at the tolerance, which is why 73 distances there just cross it
  (below). ⚠ That this is noise and not a defect is MEASURED: the recovered sources rebuilt for i386 with
  x87 and the acceptance flags still differ from the shipped archives in the last bits on 9–70 % of
  cases per geometry, so no float model makes ref bit-reproducible. Hit/miss must agree on every case
  except a **knife edge**: a segment whose deepest penetration into the TRUE shape is within 1e-4 of
  zero. The harness computes that depth itself, in double precision, from the geometry it created —
  never from Karma — so a broken capsule (wrong at depths of the order of its radius) cannot hide there.
- **A difference the i386 control reproduces is not this gate's.** It is the recovery at every width,
  wasm32 included, and `../test/baselines.sh` `KD_BASE_LINESEG` pins it per geometry and category at
  the default case count, in both directions. A difference the control does NOT reproduce is pointer
  width and always fails.
- **c64 against c32, exactly.** The same source with the same SSE arithmetic: only the pointer width is
  left, so every field the function writes must be bit-identical, and so must which fields it writes.

★ **A FIELD THE FUNCTION DOES NOT WRITE IS NOT COMPARED, AND THE HARNESS MEASURES WHICH ONES THOSE ARE.**
Each case runs twice with the result struct and the stack beneath the call filled with two different
patterns; a field that differs depends on memory the function never wrote. Shipped Karma's sphyl
start-inside path copies an uninitialised local into `distance` and `normal`, and the box leaves
`normal` alone when the start is inside — 2,176 distances and 11,154 normals in the default case set.
A candidate that leaves undefined a field the REFERENCE writes fails: that is what reading a field at
the wrong offset looks like.

Measured on the tree before the generator learnt the line-segment registry, then after (x86-64). The
"before" counts are one run's: the broken capsule's radius is an address, and another run of the same
tree read 17,076 / aggregate 5,088 + sphyl 12,323. The "after" counts do not move.

```
before   25,515 cases off the shipped library where the i386 control is not — every sphyl category,
         and the aggregates (each has a sphyl child)
         c64 vs c32: aggregate 16,763 + sphyl 15,593 differ; box/convex/cylinder/plane/sphere 0 —
                     the control names the two geometries and nothing else
after    0 off the shipped library where the control is not; shared 4,667 = the baseline then
         c64 vs c32: BIT-IDENTICAL in every defined field, all 122,500 cases
         the same on aarch64 (-ffp-contract=off, qemu-aarch64) and Win64 (mingw, wine)
then the float-sentinel repair (the aggregate's return value):
         shared 4,667 -> 77 (aggregate random 2,419 -> 0, axis-parallel 1,219 -> 0, degenerate
         1,026 -> 74); everything else unchanged, c64 still bit-identical to c32
```

⚠⚠ **THE SHARED DIFFERENCES ARE 75, AND `baselines.sh` SAYS WHICH CASE IS WHICH.** 74 aggregate cases
are x87 against SSE on the 100-unit shots plus one (`degenerate #2291`) where MathEngine's aggregate
drops a hit its own sphyl child reports. There were two convex cases more until the hull replacement
(`kd_convexhull.c`) was rewritten on 2026-12-06: random #1164 and #2027 hit where the shipped qhull
and the true shape miss by 0.004; all 17,500 convex cases now agree. Until the float-sentinel repair
there were 4,665: `IxAggregateLineSegment` ended
`distance != 3.4028235e+38`, a DOUBLE literal where MathEngine compares the float against the FLOAT
constant `0x7f7fffff`, and reported a hit at distance FLT_MAX for every aggregate that hits nothing —
at every width, the web included. The baseline now holds zero aggregate hit/miss cases outside those,
so that defect coming back fails this gate. See `../docs/STATE.md`.

⚠ **AND THE BROKEN BUILD WAS NOT EVEN WRONG CONSISTENTLY.** The capsule's radius was an address, so one
build hit all 2,500 `random` cases and the next none. One run of anything that traces capsules says
nothing about this class; the control comparison does, every time.

⚠ **HOW TO READ ANOTHER COMPILER.** The control is gcc; "pointer width" holds for a gcc candidate
without FMA. Two other effects look like it and are not:

- **FMA.** aarch64 gcc and the NDK contract `a*b+c` by default. On the aggregate's 100-unit segments,
  already at the tolerance, 19 distances move across it and the shared count moves with them. Run the
  same ABI with `KD_CFLAGS64=-ffp-contract=off`: aarch64 then PASSES, bit-identical to the control.
  An x86-64 candidate with FMA does the same: `KD_CFLAGS64=-march=x86-64-v3` reads 19 cases off the
  shipped library, the aggregate's shared count 988 against 1026, and 46,426 last-bit differences from
  the control across every geometry; adding `-ffp-contract=off` reads PASS, bit-identical. The
  `ubuntu-26.04` runner image installs Ubuntu's amd64v3 builds, its gcc defaults to `-march=x86-64-v3`,
  and it read exactly that, so CI sets
  `KD_CFLAGS64=-ffp-contract=off` for the standalone tier. The gate prints `FMA available: c64 … c32 …`
  under `== building ==`, and `lp64_pipeline.sh` prints gcc's default `-march`.
- **clang and MathEngine's uninitialised reads.** The NDK's clang turns the sphyl's uninitialised
  start-inside `distance`/`normal` into a stable register value that no stack poison can reveal, and
  inside an aggregate that value picks the winning child. Measured on the NDK legs: EVERY difference
  from the control is on a segment that starts inside (Android x86_64 491 of 491, arm64 without FMA
  4,944 of 4,944, by category or by Karma's own start-inside answer); not one segment that starts
  outside differs. The same compiler at 32 bits shows the same class — Android armv7, run as the
  candidate (`KD_RUN64=qemu-arm`, in a pid namespace: 32-bit bionic aborts above pid 65535), has 165
  such cases with 4-byte pointers. That is the shipped UB, not layout.

### `float_sentinel.sh` — the float-sentinel comparisons, driven at the sentinel, against the SHIPPED library

```bash
./test/standalone/float_sentinel.sh                                       # the product tree, ~1 min
KD_SENTINEL_SRC=/tmp/kd_lp64/allobj ./test/standalone/float_sentinel.sh   # a post-passed generator tree
KD_MD=<another checkout>/metoolkit_decomp ./test/standalone/float_sentinel.sh   # another product tree
KD_KEEP=1 ./test/standalone/float_sentinel.sh                             # keep the binaries and outputs
# another 64-bit ABI for the candidate, exactly as lineseg_lp64.sh takes it
KD_CC64=x86_64-w64-mingw32-gcc KD_RUN64=wine KD_LDFLAGS64=-static KD_LIBS64="-lstdc++ -lm -lws2_32" \
  ./test/standalone/float_sentinel.sh
```

Ghidra prints a float constant as an unsuffixed decimal, and C reads that as a DOUBLE: MEINFINITY
comes out as `3.4028235e+38`, promoted FLT_MAX never equals it, and a test for "still the sentinel"
is never true. `ghidra_clean.type_float_sentinel_comparisons` spells those comparisons as floats
(`../tools/README.md`); this gate drives each entry point whose RESULT rests on one, with the operand
at exactly the sentinel, and compares what the caller sees with MathEngine's archives. Same three
builds and the same two-pattern poisoning as `lineseg_lp64.sh` (`ref` shipped -m32, `c32` product
-m32 SSE, `c64` product LP64); `float_sentinel_compare.py` wants `ret` exact, every value the
reference defines within 1e-3, and c64 bit-identical to c32. An optional fourth file (`mcdspace_lp64.sh`'s
wasm32 candidate) is held to the first two rules only: another compiler and another libm.

```
case                      the comparison                         what the defect looked like
aggregate-miss/-hit       IxAggregateLineSegment  != MEINFINITY   a miss returned 1 (a hit at FLT_MAX)
space-first-*             McdSpace  distance < 1e25f              a miss returned 1
space-enabled-*           the same, with an enable callback       a miss, or a rejected hit, returned 1
simplify-all-infinite     McdContactSimplify  MEINFINITY <= sep   3 contacts at FLT_MAX returned 2, not 0
safetime-*                MdtPartitionGetSafeTime                 none: both readings return FLT_MAX
boxbox-giant              McdVanillaOverlapOBBs  <= -MEINFINITY   the contact normal's axis
sphylbox-giant            McdSphylBoxIntersect  -MEINFINITY <     the contact normal's sign
```

The two `-giant` cases give a box half-extents of FLT_MAX through `McdBoxGetRadii` — the shipped
library's own pointer to them, since `McdBoxCreate` halves a full length and cannot reach FLT_MAX.
Absurd geometry, chosen because an axis separation of exactly -FLT_MAX is the only input that reaches
those comparisons' sentinel. `safetime-*` is the control: a comparison that differs at the sentinel
whose function returns the same value either way, so it passes on both trees.

★ **THE `space-*` CASES RUN AT LP64 SINCE 2026-11-26.** Until then the driver skipped them there and
the comparator printed `NOT RUN`: McdSpace's line-segment queries stepped the space's `CxSmallSortRep`
list at its i386 size (`0x98`) and faulted at 64-bit. `fix_member_base_walk` repairs those walks
(`../proven.txt` LP64-CXSMALLSORT-RECORDS) and `mcdspace_lp64.sh` below gates the space itself. A driver
that skips a case still prints `<case> skip-lp64`, and the comparator still reads it as NOT RUN.

Measured on the tree before the generator typed the sentinels, then after: before **FAIL**, 11
differences — aggregate-miss (c32, c64), the four McdSpace misses (c32), simplify-all-infinite (c32,
c64), boxbox-giant and sphylbox-giant (c32, c64); after **PASS**, 0 differences, the five McdSpace
cases at LP64 reported as not run.

### `glm_skeletal.sh` — GlmLib.dll's skeletal joint against the DLL's own code (i386)

```bash
./test/standalone/glm_skeletal.sh                                     # the product tree, ~2 min
KD_GLM_SRC=$KD_OUT_SRC_REV/allobj ./test/standalone/glm_skeletal.sh   # the revision from a recover.py tree
./test/standalone/glm_skeletal.sh api|recovered|self|sdk|trajectory|lp64   # one arm; KD_GLM_STEPS=, KD_GLM_CW=
KD_GLM_VERBOSE=20 ./test/standalone/glm_skeletal.sh recovered         # the first differing words
```

The revision Unreal II's GlmLib.dll links (`MdtSkeletalGlm`, `../tools/README.md` "A REVISION") has no gcc
object to be byte-identical to, so its yardstick is the DLL's code: `lab/glmlib/allobj/*.o` are those bytes,
prefixed `glm_` here, called `__attribute__((stdcall))`, their imports given stdcall thunks onto the recovered
cdecl functions (the stack realigned to 16), MSVC's x87 control word (0x027f) for every arm. Verdicts:

```
api         every API function, 2000 random joints: the revision's fields, the header fields Create sets, every
            getter's result — 0 differences, BIT FOR BIT
recovered   10 joints of every cone/twist option, hard and soft limits, 4 scenes x 600 steps; each bclFunction a
            shadow running GlmLib's solver and the recovered one on the same list, GlmLib's rows kept. The row
            bookkeeping (counters, Jsize/Jofs/Jbody, the partition counts) exact, the values within VALUE_BOUND
self        the control: GlmLib's solver against itself through the same shadow — 0
sdk         the NEGATIVE control: the SDK's cos-only MdtBclAddSkeletal on SDK joints set up the same way — must
            exceed the bound, or the gate could not see the revision
trajectory  informative: each solver alone over the run, against GlmLib's (the SDK's for scale)
lp64        no oracle (32-bit code): the recovered revision alone, built at x86-64 and at i386 SSE from the same
            product, the four scenes' trajectory hashes BIT-IDENTICAL. Its negative control: the frame with the
            pointer locals left at their i386 offsets crashes the 64-bit scene
```

⚠ The values are not bit-identical and cannot be: MSVC keeps 53-bit intermediates in x87 registers where the
recovered C, compiled by gcc, rounds them (and kd_compat.h's `SQRT` is `sqrtf`, where MSVC's `fsqrt` stayed in the
register). Measured 2026-11-26: 9,616 of the words written differ, by at most 4.8e-7 on entries of order 1, none
of them in the bookkeeping; the SDK's solver is off by 1.73 on the same joints. A chain is chaotic, so over 600
steps the recovered solver's trajectory ends 0.04 from GlmLib's and the SDK's 0.85.

### `revision_passes.sh` — the revision tree's post-passes, run with the corpus they were written for

```bash
KD_OUT_SRC_REV=... KD_BUILD_REV=... KD_LP64_REV=... ./test/standalone/revision_passes.sh   # + the SDK's KD_OUT_SRC, KD_BUILD, KD_LP64
```

The two revision objects (recover.py --revision) and the SDK's raw recovery, merged on a copy, through
`lp64_pipeline.sh` with `KD_PASSES_ONLY=1`: every post-pass, the i386 acceptance over all 147, no scenes. Several
passes check themselves against the corpus (fix_vtable_offsets refuses a tree with no vtable address point), so a
tree of two objects is not one they can run on. The SDK's sources of that run must equal the SDK tree's own run
(`KD_LP64`): the revision may not move a pass's answer for any other object.

### `mcdspace_lp64.sh` — McdSpace's whole life, at LP64 and i386, against the SHIPPED library

```bash
./test/standalone/mcdspace_lp64.sh                                        # the product tree, ~1 min
KD_MCDSPACE_SRC=/tmp/kd_lp64/allobj ./test/standalone/mcdspace_lp64.sh    # a post-passed generator tree
KD_KEEP=1 ./test/standalone/mcdspace_lp64.sh                              # keep the binaries and outputs
# the NDK's clang as the candidate (a static bionic executable; x86_64 runs on the host) — where
# CxSmallSort::New's free records first faulted, in an Android build of Unreal II
KD_CC64=$KD_NDK/x86_64-linux-android24-clang KD_LIBS64="-lc++abi -lm" KD_LDFLAGS64=-static \
  ./test/standalone/mcdspace_lp64.sh
# the wasm32 candidate as the shipping web build compiles it (the default is the product's -O2)
KD_WASMFLAGS="-O3 -pthread -DNO_SSE_SUPPORT=1" ./test/standalone/mcdspace_lp64.sh
```

UT2004 has its own broadphase and enters none of McdSpace's 34 functions, so until this gate nothing here
created, filled, queried or destroyed a space at any width. Unreal II's engine and its Golem ragdolls do
all of it every level (`McdSpaceAxisSortCreate`, Insert, Update, Freeze, Remove, Destroy, and
`MstBridgeUpdateContacts`' pair walk every step), and found four defects in that code, each a fault.
`mcdspace_lp64.c` drives the space the way such a game does, with four spheres on the x axis (two
overlapping pairs; a set of pairs is one exact float mask), through eleven cases: the pairs reported
(hello, then staying), removing the lower and the higher model of an overlapping pair (Remove's two
loops), freezing a model, the three line-segment queries, the model iterator, disabling and enabling a
pair, and `McdSpaceDestroy` emptied and full. Two more drive what such a game's step calls:
`universe-life` (an `MstUniverse` — space, bridge, world handlers — with two spheres falling on a plane for
60 steps, one removed the way Unreal II tears a model down, 10 more steps, then `MstUniverseDestroy`: every
step goes `MstBridgeUpdateContacts` -> `MstHandleCollisions` -> `McdBatchIntersectEach` ->
`McdBatchIntersectBucket`'s `intersectFn`) and `pool-malloc` (`MePoolMallocAPI`, whose `putStruct` frees
through `MeMemoryAPI`). Same poisoning and comparator as `float_sentinel.sh` (`float_sentinel_compare.py`),
and four builds: the three there plus **wasm32**, the product as emcc builds it, run under node (emsdk's
own, or `KD_NODE`), held to the reference. ★ Each native case runs in a CHILD PROCESS, so one that faults
reads `ret -1000-signal` (`-1006` an abort, `-1011` a segfault) and the rest still run; each wasm32 case is
its own node process (wasm has no fork, a trap ends the module), and a trap reads `ret -2000` with the
runtime's message and the frame it fired in printed above the verdict.

★ **THE wasm32 LEG IS THE ONLY GATE HERE THAT EXECUTES AN INDIRECT CALL WHERE ITS TYPE IS CHECKED.** i386
cdecl ignores an extra argument and an unread result; a wasm `call_indirect` traps on either. A call through
Ghidra's `typedef int code();` to a `void` function, or with arguments its callee does not take, is inert
at every native width and a "function signature mismatch" on the web (`../proven.txt` STRUCTOR-THIS-ALONE,
WASM-CODE-CALLS). ⚠ Under `KD_WASMFLAGS=-O3…` the link's wasm-opt inlines across the module, so the frame
printed can be a caller: at 8690c34 `universe-life` traps "in MstUniverseStep", and the `call_indirect` there
is `McdBatchIntersectBucket`'s four-argument one, inlined.

```
main (69ec365), gcc        c32 space-destroy -1006: glibc stops the double free (the table's slot 0 was
                           the deleting destructor; every width, web included)
                           c64 space-remove-low -1011 (Remove's second loop read the i386 stride);
                           the four lineseg cases -1011, space-iterate the wrong models (the i386 walk)
main, NDK clang x86_64     c64: all eleven -1011 (New marked its free records through mDynamic; clang
                           tests the bool's low bit, the model is never linked, the walk faults)
after the 2026-11-26       PASS, 11 cases, 0 differences, gcc and NDK clang x86_64 alike
generator repairs          (proven.txt STRUCTOR-VARIANTS, LP64-CXSMALLSORT-RECORDS)
8690c34, with the wasm32   native 13/13; wasm32 FAIL, 3 traps, at -O2 and at -O3 -pthread: space-destroy in
leg and the two new cases  CxSmallSort::Delete (slot 0 called (i32)->i32, D1 defined (i32,i32)->nil),
                           universe-life in McdBatchIntersectBucket (intersectFn called with four arguments),
                           pool-malloc in MePoolMallocPutStruct (MeMemoryAPI.destroy called for an int)
after the `code` calls     PASS, 13 cases, 0 differences: gcc, NDK clang x86_64, wasm32 -O2 and -O3 -pthread
were typed (STRUCTOR-THIS-ALONE, WASM-CODE-CALLS)
```

⚠ **WHAT IT DOES NOT COVER.** A model inserted with a culling table (`McdSpaceInsertModelWithCulling`), whose
branch of the marker moves is still read through `Link`-typed indices (`../STATUS-EXEC.md` item 7), and
McdSpace's path updates (`McdSpacePathUpdateAll`). Neither game uses them.

### `vehicle_lp64.sh` — Unreal II XMP's car, hinges and cone limits, at i386, LP64 and wasm32, against the SHIPPED library

```bash
./test/standalone/vehicle_lp64.sh                                       # the product tree, both scenes, ~2 min
./test/standalone/vehicle_lp64.sh scene_car                             # one scene
KD_VEHICLE_SRC=/tmp/kd_lp64/allobj ./test/standalone/vehicle_lp64.sh    # a post-passed generator tree
KD_KEEP=1 ./test/standalone/vehicle_lp64.sh                             # keep the binaries and trajectories
KD_WASMFLAGS="-O3 -pthread -DNO_SSE_SUPPORT=1" ./test/standalone/vehicle_lp64.sh   # the shipping web build
KD_CC64=$KD_NDK/x86_64-linux-android24-clang KD_LIBS64="-lc++abi -lm" KD_LDFLAGS64=-static \
  ./test/standalone/vehicle_lp64.sh                                     # Android's x86_64 ABI as the candidate
```

UT2004 instantiates no car-wheel joint (its vehicles are SVehicles) and its census never enters `MdtHinge`, so
until this gate nothing here executed `MdtCarWheel`, `MdtBclAddCarWheel`, `MdtConeLimit` or a hinge's limit.
Unreal II XMP runs all of it: every KCar wheel is an `MdtCarWheel` whose suspension, steering, drive and brake the
engine sets every step, and its maps' KHinges and KConeLimits and its Golem ragdolls use the hinge and the cone
limit. Two scenes make the calls the engine makes, with the 3239 drop's parameters:

```
scene_car.c    the Raptor (Raptor.uc / KCar.uc / KCarWheelJoint.uc): a chassis (mass 8, inertia (20,30,48) x
               mass, COM offset (0.05,0,-2.7), spherical inertia off) and four sphere tyres (1.5) on
               MdtCarWheel joints made as KInitConstraintKarma makes them; KUpdateConstraintParams (steering lock,
               MdtCarWheelSetSuspension 150/24.5/0/-0.5/0.5/0); AKCarWheelJoint::preKarmaStep every step (brake or
               drive motor, the proportional steering controller on MdtCarWheelGetSteeringAngle, the fast-spin
               axis); KPerContactCB's tyre model (direction = hinge axis x normal, Friction2D, roll/lateral
               friction and slip from the spin); KCar's Tick (torque curve, front/rear split, engine braking,
               Ackermann angles, the handbrake). 600 steps: a 3 m drop onto the suspension's limit (the wheels stop
               at 0.493 of 0.5; at 0.520 with the limit raised), full throttle to 1025 Unreal units/s, braking and
               steering above HandbrakeThresh (60 handbrake steps), a turn each way, braking into reverse, coasting
scene_hinge.c  KHinge HT_Springy (a door), HT_Motor (a fan), HT_Controlled with MdtLimitController and the
               ToggleDesired trigger and its KWake (a drawbridge), HT_Normal (a flap); a KBSJoint and a KConeLimit
               (45 deg, stiffness 50) holding a lamp swung past its cone; Golem's arm (GlmRagdoll.cpp): a ball
               joint and a cone limit made with SetPosition/SetAxis (25 deg, 500, 20) at the shoulder, a limited
               hinge (-5..60 deg, stiffness 1e4, restitution 0.3, ActivateLimits(!IsActive)) at the elbow. 600
               steps, collision-free (MdtWorldStep), every limit reached
both           XMP's world settings (scales 0.95, epsilon 0.001, gamma 6 dt, its auto-disable thresholds), gravity
               a force per body, and the pre-step only for what is about to be evolved (KWorldStepSafeTime's
               CallPreBodyStep: a sleeping body's forces otherwise pile up and the drawbridge leaves at 44 rad/s)
```

Five builds of each: `ref` (the SHIPPED i386 archives, x87, as `substitute_test.sh`'s baseline), `x87` (the product
at i386, every object at once), `c32` (the product at i386 with SSE math, the 32-bit control), `c64` (LP64) and
`wasm32` (emcc, the product's flags, under node), plus `jit`: the reference again with one initial value of each
independent island one unit in the last place away (the scenes' `jitter` mode). `scene_compare.py` reads them:

```
x87, c32 against ref    the largest difference on the first differing step within 1e-5 (lp64_pipeline.sh's floor),
                        and every column within 10x MathEngine's OWN departure from itself (ref against jit)
c64, wasm32 against c32 BIT-IDENTICAL
```

★ **THE FIRST DIFFERENCE ALONE IS BLIND TO A WRONG COEFFICIENT.** With Kp and Kd swapped in
`MdtCarWheelSetSuspension` the car first differs by 4.8e-7, at the landing, and ends 23.7 apart: the floor read
PASS. A bound on the worst difference over the run cannot tell a defect from Golem's elbow either, whose stiff
stops leave MathEngine's own library 0.39 apart from itself one ulp away. The original's own sensitivity, per
column, can: measured, the product departs at most 2.6x as far as MathEngine does from itself.

```
the product, 2026-12-06 (e5d7055's tree)
  scene_car    x87  first step 24 (the landing) 3.5e-17, worst 9.0e-05, 2.6x the envelope
               c32  first step 24 3.9e-10, worst 9.6e-05, 1.8x
  scene_hinge  x87  first step 1 7.0e-10, worst 0.23 (Golem's elbow velocity), 1.4x
               c32  first step 0 4.6e-10, worst 0.32, 1.6x
  c64 and wasm32 BIT-IDENTICAL to c32 on both scenes; so with KD_WASMFLAGS="-O3 -pthread -DNO_SSE_SUPPORT=1"
  and with the NDK r28c x86_64 clang as KD_CC64
the mutation controls, one line of a flattened copy of the product each (KD_VEHICLE_SRC)
  MdtCarWheelGetHingeAxis reads mdtbody[1] at its i386 offset    c64 SIGSEGV                        FAIL
  MdtCarWheelCreate's setBodyFunc a 4-argument int function       wasm32 "null function or function
                                                                  signature mismatch" in
                                                                  MdtConstraintSetBodies             FAIL
  MdtCarWheelSetSuspension Kp and Kd swapped                      380,000x the envelope              FAIL
  MdtCarWheelSetSuspension Kd x1.01                               17,000x                            FAIL
  MdtConeLimitSetStiffness x1.01                                  280x, the lamp's columns           FAIL
```

The existing LP64 harness reads the same scenes too: `KD_OUT=/tmp/kd_lp64 ./test/standalone/lp64_run.sh
test/standalone/scene_car.c test/standalone/scene_hinge.c` — AddressSanitizer at LP64 finds nothing (its i386
control clean), and without it both scenes are BIT-IDENTICAL to i386 with `-ffloat-store` (2026-12-06).

⚠ **NOT COVERED.** The suspension's LOW limit (a hanging wheel rests at its reference, 0, not at -0.5),
`MdtCarWheelReset`, `MdtConeLimitReset`, `MdtHingeReset`, `MdtHingeSetLimit` and the lock and motor-activation
half of `MdtLimit` (19 of 33 functions): XMP's engine and Golem call none of them. And the engine's own stepper
(KWorldStepSafeTime) and farfield are not this repository's; the scenes step with MstUniverseStep / MdtWorldStep.

### `ab_joint.sh` — the joint solvers those scenes reach, call by call, against the SHIPPED ones

```bash
./test/standalone/ab_joint.sh                   # the product's MdtBcl.c and MeMath.c, both scenes, ~30 s
KD_AB_SRC=/tmp/kd_out/allobj ./test/standalone/ab_joint.sh   # a recover.py tree's instead
```

`substitute_test.sh` reads `MdtBcl` and `MeMath` as first differing at the float floor on the two vehicle scenes,
and `bisect_object.sh` narrows each to one function: `MdtBclAddCarWheel` (the car, step 39, 6.5e-7: the landing
on the suspension's limit), `MdtBclAddConeLimit` (the hinges, step 40, 1.4e-8), `MeQuaternionFiniteRotation` (the
tyres' fast-spin integration) and `MeQuaternionFromTM` (`MdtBclAddHinge`'s angle). A trajectory cannot say
whether that is the last bit of an x87 register or a wrong term that starts small. This asks each call: the
scene runs on MathEngine's library, `ld --wrap` routes every call of those functions (and `MdtBclAddHinge`,
`AddBSJoint`, `AddContactGroup` as controls) through a shadow that runs the shipped and the recovered function
(the product's object at -m32 -O2, its symbols renamed `rec_*`) on the same constraint list and compares every
word they write; the shipped rows go on. `glm_skeletal.sh`'s solver arm is the same instrument for GlmLib's joint.

```
verdict    the row bookkeeping identical in every call; every value within 1e-5 and, on values of 1e-3 or
           more, 512 ulp; the control (KD_SELFTEST=1, the shipped function on both sides) zero
measured   MdtBclAddCarWheel 2,400 calls, 19,200 rows: 1,834 values differ, at most 1.19e-07 (9 ulp)
           MdtBclAddConeLimit 1,200 calls: 28 values, 5.96e-08 (64 ulp)
           MdtBclAddHinge 2,588 calls, AddBSJoint 1,800, AddContactGroup 2,189: 0 differences
           MeQuaternionFiniteRotation 273 of 2,400 results, 5.96e-08 (15 ulp); MeQuaternionFromTM 3,028 of
           10,371, 5.96e-08 (2 ulp); bookkeeping 0 everywhere — x87 rounding, gcc 3.2 against gcc 15
controls   MdtBclAddCarWheel's high suspension limit x1.001 in its limit row: 5.0e-04, FAIL; its Kd x1.0001:
           6,626 values, 1,128 ulp, FAIL
```

### `pair_lp64.sh` — XMP's tyre pairs at i386, LP64 and wasm32, against the SHIPPED library

```bash
./test/standalone/pair_lp64.sh                                  # the product, 3 pairs x 6 categories x 2000, ~30 s
KD_PAIR_SRC=/tmp/kd_lp64/allobj ./test/standalone/pair_lp64.sh  # a post-passed generator tree
KD_PAIR_N=500 ./test/standalone/pair_lp64.sh                    # cases per category (the baseline is at 2000)
KD_PAIR_NUDGE=16 ./test/standalone/pair_lp64.sh                 # the knife edges' input moves, in ulps (4)
KD_KEEP=1 ./test/standalone/pair_lp64.sh                        # keep the binaries and the four outputs
KD_WASMFLAGS="-O3 -pthread -DNO_SSE_SUPPORT=1" ./test/standalone/pair_lp64.sh   # the shipping web build
KD_CC64=$KD_NDK/x86_64-linux-android24-clang KD_LIBS64="-lc++abi -lm" KD_LDFLAGS64=-static \
  ./test/standalone/pair_lp64.sh                                # Android's x86_64 ABI as the candidate
```

`McdBoxCylinderIntersect`, `McdBoxSphereIntersect` and `McdCylinderSphereIntersect` — a tyre (a cylinder or a
sphere) against a chassis or a crate (a box) and against another tyre. UT2004 registers them and never calls
them; Unreal II XMP's census enters them 389, 7,609 and 37 times. `difftest_pair.sh` drives each recovered
interaction against the shipped one at i386 with the shipped geometry objects linked; this drives the whole
PRODUCT, at every width it ships at, the way XMP's farfield calls them: XMP's framework (`McdInit(3, 400, 600,
1)` and its registration order, KarmaSupport.cpp) and each pair called through the interaction table
(`McdFrameworkGetInteractions(...)->intersectFn`, KFarfield.cpp `KBatchIntersectBucket`), over `pair_cases.h`'s
case set (its block under `difftest_pair.sh` above). Each case runs twice, the result, the contact array and
the stack beneath the call poisoned with two patterns; a field that differs between the two runs is printed `u`.

Four builds: `ref` (the SHIPPED i386 archives), `c32` (the product at i386 with SSE math: the 32-bit control),
`c64` (LP64; `KD_CC64` for another ABI) and `wasm32` (emcc, the product's flags, all cases in one node process:
an indirect call to a function of another type traps, and the cases after it never run). `pair_compare.py`:

```
c64, wasm32 against c32   BIT-IDENTICAL: every token of every case, the definedness of each field included
c32 against ref           every decision (ret, touch, count, the contacts' dims as a multiset) the same, every
                          value within 1e-3 (contacts matched to the nearest of the same dims), EXCEPT on a knife
                          edge: a case where the SHIPPED library's own answer moves when model2's origin or a row
                          of either model's rotation moves 4 ulps (measured per case in each build; bit 0 a
                          decision moves, bit 1 a value). What is left is pinned in baselines.sh KD_BASE_PAIR
the inputs                identical in every build or NOT COMPARABLE (a digest per case): pair_cases.h draws
                          24-bit integers, uses + - * / and sqrt only, and makes one draw per statement
```

★ **THE KNIFE MUST MOVE THE ROTATION TOO.** With the origin alone nudged, 100 Box x Cylinder cases read as value
differences: a tyre's cap lying flat on a box face (contact normal along the cylinder's axis) gets its polygon's
in-plane axes from a normalised cross product of the rounding noise in the RELATIVE ROTATION, so which points of
the flat contact are reported is decided by rounding — and a translation nudge leaves that noise where it is.

```
the product, 2026-12-07 (36,000 cases)
  c64     BIT-IDENTICAL to c32 in every case; so with the NDK r28c x86_64 clang (static bionic)
  wasm32  BIT-IDENTICAL to c32 in every case; so with KD_WASMFLAGS="-O3 -pthread -DNO_SSE_SUPPORT=1"
  c32     149 knife edges where it differs from the shipped library (allowed); 9 more, pinned: Box x Cylinder
          deep 3 and edge 6, the contact count one apart where the 1%-of-depth contact filter or the segment
          clip is decided by x87 against SSE rounding that no nudge of the inputs reproduces in the shipped
          library (16 ulps leave 3, 64 leave 4, while 27% and 37% of the cases become knife edges); every other
          case the shipped decisions, values within 1e-3 (at most 7.8e-4)
  trees   the generator's post-passed tree (KD_PAIR_SRC=$KD_LP64/allobj): the same. The RAW recovery, before
          the LP64 post-passes: c64 dies in glibc's sysmalloc assertion before its first case — FAIL, as the
          gate must
```

The mutation controls, one line of a flattened copy of the product each (difftest: the object compiled the
recovery's way into a copy of the build dir; this gate: `KD_PAIR_SRC`):

```
mutant                                                          difftest (200k)              pair-lp64
Box x Sphere contact position, pfVar3[6] for [5] (swapped term) VALUES 121,985 only          c32 vs ref    FAIL
Box x Sphere inside-branch dims 0x302 -> 0x301                  dims 28,668                  c32 vs ref    FAIL
Box x Sphere `<=` -> `<` at the tolerance                       RET/TOUCH 295 (281) only     not seen: every
                                                                                             flip is a knife edge
Cyl x Sphere relative y from model1's x (pfVar3[0xc] for [0xd]) ret 109,725, dims 3,406      c32 vs ref    FAIL
Cyl x Sphere rim normal, fVar2 for fVar3 (swapped term)         ret 33,223, dims 1,067 ...   c32 vs ref    FAIL
Cyl x Sphere radius read at its i386 offset (+0x10)             not seen (inert at i386)     c64 != c32 in 6,713
Box x Cyl separating axis along the cylinder, a term swapped    ret 9,266, count 5,160 ...   c32 vs ref    FAIL
Box x Cyl framework mScale read at its i386 offset (+0x80)      not seen (inert at i386)     c64 != c32 in 3,731
Box x Cyl contact filter at 2% of the depth for 1%              count 1,364 (199)            c32 vs ref    FAIL
Box x Sphere registered as a 3-argument function                not seen (cdecl)             wasm32 "function
                                                                                             signature mismatch"
```

The two columns are not redundant: the difftest sees the position and the tolerance mutants only through its
values and ret/touch columns, which run-standalone has asserted since 2026-12-07; the i386-offset and wasm32
mutants are seen by this gate alone. ⚠ **NOT COVERED:** the three `...SafeTime` functions (XMP never calls them), an exact-tie flip at the
tolerance at any width but i386 (above), and the engine's own farfield and batching around the call.

---

## Bisecting — when an object is known to be wrong

### `bisect_object.sh` — which FUNCTION in the object?

`substitute_test.sh` works one object at a time, which is right for a gate and useless once an
object is known wrong: `keaLCPSolver` has fifteen functions and twelve run on the ragdoll. This
drives the same scene with exactly ONE recovered function in the link.

```bash
./test/standalone/bisect_object.sh /tmp/kd_build/keaLCPSolver.o $LIB test/standalone/scene_ragdoll.c
./test/standalone/bisect_object.sh /tmp/kd_build/keaLCPSolver.o $LIB test/standalone/scene_ragdoll.c _ZN12keaLCPSolver8solveLCPEv
```

### `bisect_static.sh` — which FILE-STATIC?

`bisect_object.sh` arbitrates **globals**. `IxBoxTriList` has two, and the defect was in neither.
This measures file-statics through `difftest_pair.sh`.

```bash
./test/standalone/bisect_static.sh IxBoxTriList McdBoxTriangleListIntersect --none
./test/standalone/bisect_static.sh IxBoxTriList McdBoxTriangleListIntersect --all
./test/standalone/bisect_static.sh IxBoxTriList McdBoxTriangleListIntersect McdVanillaBoxTriIntersect 50000
```

Found `IxBoxTriList` in one pass: Ghidra had **deleted two of three reciprocal stores** and pointed
the vector 8 bytes past the end of `lsVec3 axb[3]`. difftest went 1,463/139,961/12,060 → **0/0/0**
over 200,000 pairs.

### `trace_cylcyl.sh` — print both implementations' outputs side by side

For when a divergence has no textual fingerprint and you need the numbers. Uses
`tools/mk_trace_obj.py` rather than `bisect_static.sh`'s mechanism, which produced a `call 0` inside
the shipped code on this object: it carries file-static DATA shared with `EndCapMin` plus a weak
`CylPerpAndPara`, and globalising and renaming all of it changes which code runs.

```bash
./test/standalone/trace_cylcyl.sh 2000
```

The last open pair. **Read `../proven.txt` `CYLCYL-GRIND` before re-opening it** — four candidate
fixes and one wholesale lever were tried and every one measured WORSE or made no change.

### `try_subst.sh` — which SUBSET of objects breaks the engine?

The 108-object substitution segfaulted in `KCreateAssetDB` before a match started. That is early
enough that a 60 s run settles it, which makes bisecting 108 objects affordable at ~2 min a cycle.

```bash
./test/ut2004/try_subst.sh /tmp/kd_build                       # all of them
./test/ut2004/try_subst.sh /tmp/kd_build MeAssetDBXMLIO MeFAsset   # only these
```

Prints RUNS or CRASHES plus the top frame, and leaves the engine log in place.

### `crash_ab.sh` — is it the build, or the weather?

The `KHandleCollisions` SIGSEGV is situational: the same binary and URL have produced a clean match
and an immediate crash on consecutive attempts. Comparing "four runs of A this morning" against
"four runs of B this afternoon" cannot separate the build from the weather, so this interleaves
A,B,A,B and keeps every log at `/tmp/kd_ab_<arm>_<run>.log`.

```bash
./test/ut2004/crash_ab.sh test-karma-1 300 11 \
    stock=$UT2004_ENGINE_DIR/build-native-karma/Source/SDLLaunch/ut2004-karma-pixo.bin \
    subst=$UT2004_ENGINE_DIR/build-subst-karma/Source/SDLLaunch/ut2004-karma-pixo.bin
```

---

## Building metoolkit trees

Three different questions, three different trees. `make_dropin_metoolkit.sh` (above) is the fourth
and the deliverable.

### `make_shadow_metoolkit.sh` — a tree that shadow-tests itself

Renames the shipped function `orig_X` and the recovered one `rec_X`, and defines `X` in
`kd_shadow.c` to call both and compare. Every existing caller — all of UT2004 — therefore calls the
shadow. **Real inputs from a real match**, which is the strongest evidence available here.

```bash
./test/ut2004/make_shadow_metoolkit.sh $MT /tmp/kd_build /tmp/mt_shadow
```

It cannot prove the recovered code is *usable*: the engine consumes the ORIGINAL's answer, so an
error that would compound frame to frame never gets the chance to.

### `make_substituted_metoolkit.sh` — the engine actually RUNS on recovered code

The harder question. Recovered objects replace the shipped ones outright.

```bash
./test/standalone/make_substituted_metoolkit.sh /tmp/kd_build $MT /tmp/mt_subst
./test/standalone/make_substituted_metoolkit.sh /tmp/kd_build $MT /tmp/mt_subst McdBox McdSphere
```

### `make_hull_lib.sh` — swap qhull for the replacement

`libMcdConvexCreateHull.a` is qhull 2.6, 1.4 MB. This builds an archive from
`src/McdConvexCreateHull/kd_convexhull.c` instead, about 15 KB, with an identical exported symbol
set. A whole-archive swap, because this one is a REPLACEMENT rather than a recovery.

```bash
./test/standalone/make_hull_lib.sh $MT /tmp/mt_newhull
```

### `hull_probe.sh` / `hull_ab.sh` — is the replacement hull right?

Tier 1 proves a hull is **valid** — sentinels, Euler characteristic, closed anticlockwise rings,
paired edges, outward normals. Tier 2 proves it is the **same solid**. Equality is not available as
a test: the hull reindexes, so two correct implementations can disagree about every index.

Besides the primitives and the sphere clouds, both tiers run four game meshes (`make_mesh`): a box
with vertices along its edges and across its faces, a prism and a slab, rotated and moved off the
origin, so that their flat faces are flat only to float rounding. A hull that decides which faces a
point sees with tolerances alone fails all four.

```bash
./test/standalone/hull_probe.sh $LIB                                   # the SHIPPED library: ground truth
KD_HULL_IMPL=src/McdConvexCreateHull/kd_convexhull.c ./test/standalone/hull_probe.sh $LIB
./test/standalone/hull_ab.sh src/McdConvexCreateHull/kd_convexhull.c $LIB
```

---

## Running the game

### `run_map.sh` — play a map headless under the shadow harness

```bash
./test/ut2004/run_map.sh test-karma-1 300
./test/ut2004/run_map.sh DM-Rankin 200 "?Game=XGame.xDeathMatch"
```

Runs under Xvfb, so no GPU or display is needed. The harness rewrites its CSV as the match proceeds,
not only at exit, so a timeout or a crash still yields data.

**Gametype matters more than it looks:** ONS vehicle factories only spawn under the Onslaught
gametype, and a map whose only physics comes from bots and vehicles produces no Karma traffic at all
under the wrong one.

**Use `-SOFTWARERENDERER`.** `-GL4ESRENDERER` and `-OPENGLRENDERER` both fault at the first HUD
frame in this environment — **for stock too**.

`KD_SELFTEST=1` runs the harness against itself and must be clean before you believe anything it
says.

---

## The scenes and the C drivers

| file | what it is |
|---|---|
| `scene_chain.c` | 12-body articulated chain on joints, **collision-free** — the authoritative *trajectory* signal. Not solver-free: it drives `keaLCPSolver::solveLCP` 900 times, `MdtKeaAddConstraintForces` 900 and `keaPoolAlloc` 14,400, measured with gdb breakpoint counts on the stock build |
| `scene_boxes_on_plane.c` | boxes tumbling, bouncing, settling. Diverges by design, but exercises the geometry dispatch — it caught the `__regparm` parameter shift after the collision-free scene had passed it |
| `scene_ragdoll.c` | nine capsules on ball-socket joints dropped onto a plane and boxes. Exists because the other two make **not one Sphyl call** between them, and `IxSphylPrimitives` is 463,782 calls of the real game's load |
| `scene_car.c` | Unreal II XMP's Raptor: a chassis and four tyres on `MdtCarWheel` joints driven through 600 steps as XMP's KCar drives one (`vehicle_lp64.sh`). Enters 26 of `MdtCarWheel`'s 27 functions and `MdtBclAddCarWheel` 2,400 times; 410 functions in all |
| `scene_hinge.c` | XMP's KHinge types, a KConeLimit, and Golem's ragdoll hinge and cone limit, collision-free. Enters `MdtConeLimit` 9/10, `MdtHinge` 4/6, `MdtLimit` 14/33, `MdtLimitController`, `MdtBclAddHinge` 2,588 and `MdtBclAddConeLimit` 1,200 times |
| `scene_compare.py` | two trajectories of one scene: byte-identity, the first differing step, the worst, and the per-column envelope against a scene's `jitter` run |
| `ab_joint.c` | the per-call shadow `ab_joint.sh` builds around the shipped library |
| `difftest_pair.c` | the precision-tier driver `difftest_pair.sh` builds; its three XMP rows take their cases from `pair_cases.h` |
| `pair_cases.h` | XMP's tyre pairs' case set (Box x Cylinder, Box x Sphere, Cylinder x Sphere): XMP's shapes, six categories, exact gaps, bit-identical in every build; shared by `difftest_pair.c` and `pair_lp64.c` |
| `pair_lp64.c`, `pair_compare.py` | the driver `pair_lp64.sh` builds four times (through the interaction table, as XMP's farfield calls them) and its verdict |
| `ab_matrix.c`, `ab_integrate.c`, `ab_contact.c` | the per-function A/B drivers |
| `hull_probe.c` | the convex-hull contract, every invariant `McdQHullTypes.h` claims in prose |
| `kd_shadow.c` | the in-game shadow harness — hooks the registration, not the functions |
| `kd_instr.c` | the exact per-function call counter `scene_census.sh` links |
| `kd_recovered_list.h` | generated by `make_shadow_metoolkit.sh`; `kd_shadow.c` includes it. Not hand-edited |

---

## What was actually run when this file was written — 2026-08-27, ninth session

**Every script in this directory was run, including the ones that need a built engine and a live
match.** Because "documented" and "works" are different claims, and this project has been bitten by
the difference more than once.

| harness | result |
|---|---|
| `substitute_test.sh` ×3 scenes | 145/145 ran cleanly, 0 crashes; divergences only the known seven |
| `difftest_pair.sh` all 14 pairs | **reproduces the documented baseline EXACTLY** — IxBoxBox 1 count, IxSphereTriList 137 dims, IxCylinderCylinder 1 count + 20 dims, the other eleven 0/0/0. Exits 1 on that aggregate: **the three FAILs are the known limits, not a regression** |
| `difftest_pair.sh` `KD_CORNER=1` | cylinder×TriList 0/0/0 PASS (was 1,463/139,961/12,060 before the dropped-rounding fix) |
| `difftest_pair.sh` `KD_GRID=1` | IxCylinderCylinder 6,385 dims — the documented axis-aligned figure |
| `difftest_pair.sh` `KD_JITTER=1` | **the SHIPPED library against ITSELF: 64,033 ret, 9,744 count, 975 dims.** Our recovery reads 1 count / 20 dims. The reference is less self-consistent than the replacement |
| `wasm_check.sh` | 145/145, exported symbol sets identical |
| `ptrwidth_check.sh` | armv7 0 across 145; arm64 7,714 across 95. DID-NOT-COMPILE branch confirmed by feeding it a broken source |
| `scene_census.sh` ×3 scenes | 103 / 311 / 312 functions executed |
| `gate_sensitivity.sh` ×3 scenes | matches §4a's table (keaCalcConstraintForces 4.3e-04 chain → 6.8e+01 boxes) |
| `vptr_ab.sh` ×3 scenes | control bit-identical on all three; **both wrong versions CRASH** on ragdoll and boxes — `[blind]` on chain, which is the honest reading |
| `lp64_run.sh` ×3 scenes | **FAILS as designed** — i386 control 0 errors, LP64 5 ASan errors per scene in `MdtWorldCreate`/`MallocCreateAligned`. A clean run here would mean the harness had stopped working |
| `ab_matrix.sh` | 50,000 cases, 0 differ; control (shipped vs shipped) 0 differ |
| `ab_contact.sh` | 50,000 calls bit-identical; `KD_SELFTEST` 100% |
| `ab_integrate.sh` | 90,000 bodies, qrot=0 vel=0 velrot=0 T=0 |
| `bisect_object.sh` | keaLCPSolver, every function `identical` |
| `bisect_static.sh` `--none` / `--all` | both PASS |
| `trace_cylcyl.sh` | 500 calls, 340 diverged (ret 0, dims 0) — the residue §12 check 3 records |
| `hull_probe.sh` shipped + `KD_HULL_IMPL` | both build hulls at every tolerance |
| `hull_ab.sh` | all volumes identical; the diff is last-digit float noise in one normal |
| `make_hull_lib.sh` | 1,416,194 → 10,382 bytes, 15 symbols identical |
| `make_substituted_metoolkit.sh` | 145 substituted, 0 not library members |
| `make_shadow_metoolkit.sh` | 19 objects staged, 24 functions compared |
| `make_dropin_metoolkit.sh` | 146 members — 145 ours + `kd_convexhull.o`, **ZERO MathEngine**, 33 deleted |
| **the drop-in engine** | links (42,813,220 bytes) and **plays 180 s, 0 faults, with a stock control on the same map showing an IDENTICAL Karma warning profile** (4/2/2/2). Check 2, end to end |
| `crash_ab.sh` | stock vs drop-in, 2 runs each interleaved, 120 s — 0 crashes both arms |
| `run_map.sh` + the SHADOW engine | test-karma-1, 240 s: **1,571,707 real calls, 0 ret_diff / 0 count_diff / 0 dims_diff / 0 overrun / 0 nonfinite** |
| `run_map.sh` `KD_SELFTEST=1` | 850,177 calls shipped-vs-shipped, 100% identical, worst delta exactly 0 — which is what makes the row above evidence |
| `try_subst.sh` | all 145 substituted: **RUNS, reached START MATCH** |

### Three operational facts learned by running them

1. **`try_subst.sh` hardcodes `$ROOT/build-subst108` and only *builds* it — it does not configure
   it.** If that directory does not exist the tool fails. Create it first:
   `cmake --preset native-karma -B build-subst108 -DMETOOLKIT_DIR=/tmp/mt_subst`.
2. **`run_map.sh` hardcodes `-GL4ESRENDERER`, and in this environment it works.** `HANDOVER.md`
   §7d and §3c both say to use `-SOFTWARERENDERER` because GL4ES faults at the first HUD frame
   "for stock too". That did not happen in any of the eight matches run this session, stock or
   recovered. The advice may be stale or environment-dependent; the script's default is fine.
3. **Bot-dependent maps produce NO Karma traffic headless here.** `ONS-CBP2-Tropica` (twice, 240 s
   and 360 s) and `DM-BE-Clearing` all loaded, ticked to "Finished precaching textures" and exercised
   **0 of 38** pairs, with 0 faults. `test-karma-1` is reliable precisely because §6 says it needs no
   bots — its Karma load is scripted actors. Use it unless you specifically need another pair.


---

## Before you trust a green result

The checklist that is worth more than the next ten objects (`../HANDOVER.md` §12 has the full form):

- Does the stub the code calls back into actually *depend* on the arguments it is given?
- Is any input fixed for the whole run that the game varies? (Box dimensions were, for the project's
  whole life. Hull vertex counts and triangle counts still are.)
- Does the harness share mutable state with the thing it measures? (It did, through `m_cachedData`,
  for months.)
- **Did the code under test even execute, and could the measurement have seen it if it were wrong?**
  (`scene_census.sh` and `gate_sensitivity.sh`.)
- Does the failure message identify the failure? (Four objects once said "Traceback (most recent
  call last):" and nothing else.)
- Is the test drawing from the distribution the game draws from? (`KD_GRID`.)
- **Can the ORIGINAL reproduce what you are asking the recovery to reproduce?** (`KD_JITTER`.)
- If a SEARCH came back empty, can it find anything at all?
- Does the code path you are calling unreachable actually terminate there?
