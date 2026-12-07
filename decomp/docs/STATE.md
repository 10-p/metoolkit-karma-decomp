# `decomp/docs/STATE.md` — the running record

Where the recovery is, what is decided, and what is a trap. **Newest first.** This is the file to
read before resuming; `../HANDOVER.md` is the depth behind it and `../proven.txt` is the evidence.

## 2026-12-07 — Unreal II XMP's tyre pairs (Box x Cylinder, Box x Sphere, Cylinder x Sphere), gated at every width; no defect

**karma this branch (xmp-vehicles): test/ and docs/ only — no generator, product or header edit, so nothing UT2004 or
its web artefact links changed.** XMP's census enters `McdBoxCylinderIntersect` 389 times, `McdBoxSphereIntersect`
7,609 and `McdCylinderSphereIntersect` 37: its tyres (cylinders, spheres) against chassis and crates (boxes) and
each other. UT2004 registers the three and its census never calls them, and no gate drove them (HANDOVER.md §3's
"clean on the synthetic driver" line names Box x Cylinder and Cylinder x Sphere, which the driver never had). Full
record: `../proven.txt` XMP-PAIR-GATES.

```
the cases    test/standalone/pair_cases.h, shared by difftest_pair.c and pair_lp64.c: XMP's shapes in Karma units
             (chassis, crates, slabs; tyre and Golem-limb cylinders; tyre, head and boulder spheres) in six
             categories — scatter, resting (+-2 contact tolerances), deep, near-miss (and straddling the tolerance),
             edge (edge and vertex cones, rims), grid (exact ties) — gaps exact by support points, world frames near
             the origin, at XMP-Garden's bay (642.8 85.0 -8.8) and far out. gcov: every line of the three intersect
             paths but two unreachable ones and `contactMaxCount < 1`
difftest     NEW rows, 200,000 cases each, ret / count / dims / values: Box x Cylinder 28 / 199 / 1 / 9, Box x
             Sphere 281 / 0 / 0 / 0, Cylinder x Sphere 3 / 0 / 1 / 0. KD_SELFTEST 0, delta 0. MathEngine against
             itself under KD_JITTER 1e-7: 175 / 641 / 238 / 105, 57 / 0 / 602 / 352, 75 / 0 / 446 / 0
localised    every difference x87 rounding at a knife edge (a function forwarded to the shipped copy at a time, both
             controls holding). Box x Sphere: 280 of 281 at a sphere EXACTLY at the tolerance (one 4e-5 beyond it,
             at the bay's 6e-5 float spacing); gcc 15 inlines the static McdVanillaOverlapOBBSphere and the x87
             compares the relative position at 80 bits where the shipped code had stored it as floats — kept out of
             line, the object is BIT-IDENTICAL on all 200,000. Box x Cylinder:
             the static McdVanillaSegmentCylinderIntersect (28 ret, 195 count; a .constprop clone; 1.7 M calls side by
             side: return and tOutMin never differ, tInMax by a few ulps) and OverlapOBBCyl's body (4 / 1 / 8: the
             same equal-depth contacts reordered, or another point of a flat cap, where an axis ties). Cylinder x
             Sphere: OverlapCylSphere (3 ret at gap = eps, 1 side-or-rim tie)
the tier     check_difftest asserts ret/touch, count, dims AND values per pair (it read count and dims only, and the
             driver dumped a value outlier without counting it) and that every pair of the driver's table produced a
             result (a driver dying on one pair printed nothing for the rest and passed). The earlier fourteen: ret 0;
             values McdGjk 2, IxBoxTriList 20 — pinned, not explained here
pair_lp64    NEW, run-standalone's 21st gate: the product through the interaction table on XMP's framework, 36,000
             cases; ref (shipped), c32, c64, wasm32 under node. c64 and wasm32 BIT-IDENTICAL to c32 in every field and
             its definedness — so with the NDK r28c x86_64 clang and with -O3 -pthread -DNO_SSE_SUPPORT=1. c32 against
             the shipped library: 149 knife edges allowed (the shipped answer moves when its inputs move 4 ulps,
             measured per case), 9 Box x Cylinder count +-1 pinned (baselines.sh KD_BASE_PAIR), values within 7.8e-4.
             The generator's post-passed tree: the same; the raw recovery: c64 dies in sysmalloc, FAIL
controls     ten one-line mutants, all caught. difftest the seven arithmetic ones — a swapped term in Box x Sphere's
             contact position by its values column alone, its tolerance `<=` flipped by its ret column alone, neither
             asserted before; pair_lp64 nine — the cylinder's radius and the framework's mScale read at their i386
             offsets (c64 != c32 in 6,713 / 3,731) and the intersect registered as a 3-argument function (wasm32
             "function signature mismatch") by it alone
standalone   run-standalone 21 passed, 0 failed, 0 skipped (20 before: + pair-lp64; difftest with three more rows and
             four columns asserted), 10 min; every other gate at its recorded numbers (substitute as recorded,
             lineseg-lp64 75 shared, the vehicle scenes bit-identical); split_libraries --check: 148 sources, all match
```

★ **THE TIER WAS BLIND TO A DEFECT THAT MOVES ONLY A VALUE OR ONLY A TOUCH.** `check_difftest` compared the contact
count and dims with the baseline and nothing else. A term swapped in Box x Sphere's contact position moves 121,985
positions and no decision; `<=` flipped to `<` at the tolerance changes 14 touches and no count. Both read PASS
until the ret/touch and values columns were asserted.

★ **AN x87 CALL BOUNDARY IS A ROUNDING POINT, AND gcc 15 REMOVES SOME THAT gcc 3.2 KEPT.** A static gcc 15 inlines
or clones (IPA-CP) passes its operands in 80-bit registers where gcc 3.2 stored them as floats. Measured one object
at a time: with `-fno-inline-functions-called-once -fno-inline-small-functions -fno-inline-functions` IxBoxSphere is
BIT-IDENTICAL (281 -> 0); with `-fno-ipa-cp -fno-ipa-cp-clone` added, IxBoxBox's long-standing baseline count
difference goes too (1 -> 0, worst delta 1.5e-5 -> 2.4e-7), but IxSphereTriList moves 137 -> 149 dims and
IxBoxCylinder 28/199 -> 40/225, because the flags also stop what gcc 3.2 DID inline. A repair would keep out of line exactly the
statics the shipped object has out of line, on x87 only (beside KD_F32), object by object under difftest — and it
reaches UT2004-called objects, so it is not made here. Only x87 i386 builds are affected: no 80-bit boundary exists
at SSE, LP64 or wasm32.

★ **A KNIFE-EDGE CRITERION HAS TO MOVE THE ROTATION, NOT ONLY THE ORIGIN.** A tyre's cap lying flat on a box face
gets its polygon's in-plane axes from a normalised cross product of the rounding noise in the relative rotation, so
which points of the flat contact Box x Cylinder reports is decided by rounding. Nudging model2's origin alone left
100 such cases as value differences; nudging each rotation row as well, 9 (count +-1, pinned).

⚠ **NOT COVERED.** The three `...SafeTime` functions (neither game calls them); a tolerance flip at an exact tie at
any width but i386 (pair_lp64's comparison with x87 code cannot tell it from rounding); the engine's own farfield
and batching around the call. ⚠ **NOT DONE HERE:** the UT2004 tier and the browser E2E (nothing UT2004 links
changed); XMP itself on this product.

## 2026-12-06 (vehicles) — Unreal II XMP's car wheels, hinges and cone limits, gated at every width; no defect

**karma this branch (xmp-vehicles, from xmp-hull-coplanar): test/ and docs/ only — no generator, product or header
edit, so nothing UT2004 or its web artefact links changed.** Unreal II XMP's census (a KCar Raptor spawned in
XMP-Garden) enters `MdtCarWheel`, `MdtBSJoint`, `MdtConeLimit` and `MdtHinge`; UT2004 instantiates no car wheel
and never enters `MdtHinge`, and no scene here drove a car wheel or a cone limit. Two scenes now make the calls
XMP's engine makes (engine-xmp KConstraint.cpp, KarmaSupport.cpp's tyre model, KPhysic.cpp; the 3239 drop's
KCar.uc / Raptor.uc / KCarWheelJoint.uc / KHinge.uc / KConeLimit.uc; GlmRagdoll.cpp), and three gates read them.
Full record: `../proven.txt` XMP-VEHICLE-GATES.

```
scene_car.c    the Raptor's chassis and four tyres on MdtCarWheel joints; KUpdateConstraintParams, preKarmaStep
               (brake/drive motors, the steering controller, the fast-spin axis), the tyre model, KCar's Tick.
               600 steps: a 3 m drop onto the suspension's high limit (the wheels stop at 0.493 of 0.5, at 0.520
               with the limit at 1), full throttle to 1025 UU/s, brake + steer above HandbrakeThresh (60 handbrake
               steps), turns, braking into reverse, coasting
scene_hinge.c  KHinge HT_Springy / HT_Motor / HT_Controlled (MdtLimitController, ToggleDesired + KWake) / HT_Normal,
               a KBSJoint + KConeLimit lamp past its 45 deg, Golem's shoulder (ball joint + cone, SetAxis) and
               elbow (stops -5..60 deg, stiffness 1e4, restitution 0.3); collision-free; every limit reached
census         car: MdtCarWheel 26/27, MdtBclAddCarWheel 2,400 calls, 410 functions; hinge: MdtConeLimit 9/10,
               MdtHinge 4/6, MdtLimit 14/33, MdtLimitController 190, MdtBclAddHinge 2,588, MdtBclAddConeLimit 1,200
substitute     142 of 145 bit-identical on each, MdtCarWheel, MdtConeLimit, MdtHinge, MdtLimit, MdtUtils among them;
               car 3 within the 1e-3 band, hinge 3 past it (Golem's elbow); baselines.sh
bisect         MdtBcl -> MdtBclAddCarWheel (car, step 39, 6.5e-7: the landing on the limit) / MdtBclAddConeLimit
               (hinge, step 40, 1.4e-8); MeMath -> MeQuaternionFiniteRotation (the fast-spin integration, step 221,
               1.0e-7) / MeQuaternionFromTM (MdtBclAddHinge's angle, step 1, 7.0e-10)
ab_joint       NEW: those four, and MdtBclAddHinge / AddBSJoint / AddContactGroup as controls, call by call beside
               the shipped functions inside the scenes (ld --wrap): the same rows in all 10,177 solver calls,
               values within 1.19e-7 (64 ulp at most); 0 differences for the three controls; the self control 0
vehicle_lp64   NEW: ref (shipped, x87), x87 and c32 (the product at i386), c64, wasm32 (node):
                 car    x87 first step 24 3.5e-17, worst 9.0e-5, 2.6x the envelope; c32 3.9e-10, 9.6e-5, 1.8x
                 hinge  x87 first step 1 7.0e-10, worst 0.23, 1.4x; c32 4.6e-10, 0.32, 1.6x
                 c64 and wasm32 BIT-IDENTICAL to c32 on both scenes — so with -O3 -pthread -DNO_SSE_SUPPORT=1
                 (the shipping web flags) and with the NDK r28c x86_64 clang as the LP64 candidate
controls       MdtCarWheelGetHingeAxis reading mdtbody[1] at its i386 offset: c64 SIGSEGV; a 4-argument int
               setter in setBodyFunc: wasm32 "function signature mismatch in MdtConstraintSetBodies"; the RAW
               recovery (before the LP64 passes): c64 SIGSEGV on both scenes; Kp/Kd swapped, Kd x1.01, a cone's
               stiffness x1.01: 380,000x / 17,000x / 280x the envelope; inside MdtBclAddCarWheel the limit row's
               high limit x1.001 (5.0e-4) and Kd x1.0001 (1,128 ulp): ab_joint. Every one FAILS
lp64_run       the existing harness on both scenes (KD_OUT=kd_lp64): AddressSanitizer at LP64 0 errors (the i386
               control 0); no sanitizer, both BIT-IDENTICAL to i386 with -ffloat-store; PASS
standalone     run-standalone 20 passed, 0 failed, 0 skipped (16 before: + substitute:scene_car, :scene_hinge at
               their baselines, vehicle-lp64, ab-joint); every other gate's numbers as before (lineseg-lp64 75
               shared, difftest at its baseline); split_libraries --check: 148 sources, all match
```

★ **THE FIRST-DIFFERENCE FLOOR IS BLIND TO A WRONG COEFFICIENT, AND IT WAS THE FIRST VERDICT THIS GATE HAD.**
`lp64_pipeline.sh`'s rule (the first differing step within 1e-5) reads a pointer defect, which starts large. With
Kp and Kd swapped in `MdtCarWheelSetSuspension` the car first differs by 4.8e-7, at the landing, and ends 23.7
apart — the floor read PASS. A bound over the whole run would not do either: Golem's elbow (stiff stops with
restitution) leaves MathEngine's own library 0.39 apart from itself when one initial value moves one ulp. So each
column is held to the ORIGINAL's sensitivity, measured in the same run (`scene_compare.py --envelope`, the scenes'
`jitter` mode): 10x what MathEngine departs from itself, where the product measures 2.6x at most.

⚠ **A SCENE THAT PUSHES A SLEEPING BODY IS NOT XMP'S.** The drawbridge, asleep under XMP's auto-disable for 270
steps with gravity added every step, left at 44 rad/s when its toggle woke it: `MdtBodyAddForce` accumulates on a
disabled body. XMP's KWorldStepSafeTime calls preKarmaStep only for what it is about to evolve, and KHinge's
Trigger wakes the actor (KWake); the scenes do both.

⚠ **NOT COVERED, AND WHY.** The suspension's LOW limit (a hanging wheel rests at its reference, 0, not at -0.5),
the four `Reset`s, `MdtHingeSetLimit`, and `MdtLimit`'s lock and motor-activation half (19 of its 33 functions):
neither XMP's engine nor Golem calls them. The engine's own stepper and farfield (KWorldStepSafeTime,
KUpdateContacts) are not this repository's: the scenes step with MstUniverseStep / MdtWorldStep. ⚠ **NOT DONE
HERE:** the UT2004 tier (nothing UT2004 links changed) and the browser E2E (no web artefact changed); XMP itself
on this product with its vehicles (the consumer's work).

## 2026-12-06 — the convex hull on game meshes: exact visibility, qhull's own tolerances

**karma this branch (xmp-hull-coplanar); engine-ut2004 unchanged until it is merged, and then its web artefact
changes: this file is in it.** Unreal II XMP builds 133 convex hulls at load (static meshes, the Raptor, turrets),
and `kd_convexhull.c` returned 0 for all 133 where the shipped qhull built every one: `McdConvexMeshCreateHull`
yields NULL and KUtils.cpp logs "Could not create Convex geometry", so those objects had no collision. The probe's
shapes are exact (a cube's corners are small integers); a game mesh, rotated into place, is flat only to float
rounding. Full record: `../proven.txt`, the libMcdConvexCreateHull entry, 2026-12-06.

```
defect 1    add_points took a triangle as seen when the point lay more than eps above its plane, each triangle
            alone. A triangle whose plane passes through the point can lie between two it sees: two holes, each
            adding its whole boundary to the horizon (hull-130: 2 seen, a 6-edge horizon where a quad has 4), a
            cone overlapping the hull, and build_hull rejecting the result
defect 2    merge_faces compared plane offsets d, which depends on the origin (3 units out, normals 4e-5 apart have
            offsets 1e-4 apart), against eps = 2e-6 x extent, where qhull's tolerance grows with the coordinates
the hull    visibility EXACT: the points snapped to a grid 2^-26 of the largest coordinate's power of two (finer than
            float precision there; points that snap together are one), orient_sign the 3x3 determinant in two
            64-bit halves, normals from the exact cross product: the shell is exactly convex at every step, the seen
            triangles one patch, the horizon one loop (horizon_is_loop checks it)
tolerances  qhull's own. The shipped qhull is the float build (geom.o/geom2.o: 719 flds, 6 fldl; qh_distround's
            constants 1.01 and 2^-23): DISTround = FLT_EPSILON (3 x 1.01 x min(sqrt3 maxabs, maxsum) + maxabs); 'C-0':
            a point joins beyond 4 DISTround (Width-outside, also the flat simplex's height: the 1e-6/1e-5 cutoff
            still falls between), the furthest point first; triangles merge within 2 DISTround of the largest one's
            plane (centrum premerge), which the face keeps; a vertex on only two faces is dropped (redundant)
XMP's 133   captured in the game (gdb at McdConvexMeshCreateHull's NULL returns, one file of points each): old 0
            built, shipped 133, new 133. V and F equal to the shipped on 125; volumes within 3.5e-5 relative on 129
            (fanning a merged face that is flat only to rounding). The other 4 are one mesh where the SHIPPED hull
            leaves out 4 of its 28 input points, by up to 0.79 units, while its own vertices lie within 1.2e-5 of its
            planes: qhull 2.6's float build loses them. The new hull holds them (2.9% more volume), so that mesh
            collides as its shape, not as the stock game's smaller hull
synthetic   60 boxes in thirds, prisms and slabs, rotated, 0, 3 and 120 units off the origin: old 49, shipped 60,
            new 60, V and F equal to the shipped on all 60, volumes within 3.4e-6
probe       four game meshes in both tiers (make_mesh; the old file fails all four). Tier 1 101,983 checks, 0
            failures; the degenerate cases and the thin-box cutoff as before. Tier 2 974 lines, 22 differing in a
            normal's or an offset's last digit (120 units out a 3e-6 normal moves the offset 4e-4), every volume
            identical
symbols     make_hull_lib.sh: the shipped archive's 15 functions, 15,150 bytes; wasm32 (emcc -O2, the product's
            flags, -Wall -Wextra clean) the same 15
product     metoolkit_decomp/src/McdConvexCreateHull/kd_convexhull.c is split_libraries' verbatim copy of this file
            (HANDWRITTEN), placed by copying it rather than by regenerating every object
standalone  run-standalone (recovery regenerated into a scratch folder): 14 passed, lineseg-lp64 failed, split-libraries
            skipped (no LP64 tree there). lineseg-lp64's shared "convex random" moved 2 -> 0: random #1164 and #2027
            were hits where the shipped qhull and the true shape miss by 0.004 (true depth -0.0043, -0.0041; the
            same gate with the old file in a copy of the product gives the 2 again), so the old hull stood out of the
            true one there and the new one does not. Baseline updated (baselines.sh, test/README.md); re-run PASS, 75
            shared, c64 bit-identical to the i386 control in all 122,500 cases
tier 3      difftest_pair with the new hull on both sides: no convex pair has a ret, count or dims difference (the old
            file: one GJK count difference, its 2026-08 record)
UT2004      engine-ut2004 2d0ffe7: ktrace_gate PASS at c31ed77b7323, K=1396 (== main); 600-frame candidates MATCH
            MathEngine's build (== main); ktrace_subst controls MATCH; stack_shift PASS at both widths; ons_smoke 300 s
            PASS on the 64-bit, 32-bit and drop-in builds; dropin_gap ZERO; census 722 of 2,019 functions, the same 37
            objects never entered as main
UT2004's    captured with gdb (UT2004 never logs a failed hull): 50 ONS maps, 18,127 builds. The new hull never fails
hulls       one the stock game or the old file builds; the old file failed 842 the stock game builds (150 on stock maps)
            and built 234 broken polyhedra. ONS-Torlan's vehicles leave the old file's trajectories at frame 492, reach
            the same rest state, and both MATCH the stock game. Less exact in one place: ONS-Dawn's 6,555-unit pillar,
            a 0.019-wide face merged at that scale's tolerance, up to 0.03 units off
not run     the browser E2E and the Android builds of this file
harnesses   seen while running them, older than this change: run-ut2004.sh's unquoted heredoc executes the backticks in
            its own comments, prints build-native (x87) as the ktrace control where test/README.md says native-sse, and
            its census line lacks -DKD_CENSUS=ON; ktrace_subst.sh reads $ENG without setting it, and its ALL covers the
            13 McdConvex objects only since the split into 14 libraries; ctl-none's "must MISMATCH" reads MATCH on main
            too; census_report.py's default --objdir predates the split (pass a flat directory of every library's .c.o)
```

## 2026-11-26 (GlmLib) — a second revision of the skeletal joint: GlmLib.dll's MdtSkeletal, beside the SDK's

**karma this branch (feat/glmlib-skeletal); engine-ut2004 unchanged and unaffected (measured below); the web
artefact gains two objects no UT2004 symbol reaches.** Unreal II's Golem library (GlmLib.dll) links its own
revision of `MdtSkeletal`: it keeps the SINE AND the cosine of each half limit angle where every SDK build here
keeps the cosine, and its solver function is another function (GlmLib 0x101d6f90, 3362 bytes; the SDK's
`MdtBclAddSkeletal` 4509). Golem's ragdoll joints are made with it, so the native port's ragdolls, solved by the
SDK's revision, left the stock trajectory at the first cone limit (the port's forced replay: tick 1252, v 6.3).
It is recovered beside the SDK's under its own names — `MdtSkeletalGlm*`, `MdtBclAddSkeletalGlm`,
`metoolkit_decomp/include/MdtSkeletalGlm.h` — through the generator, from a front end of its own. Full record:
`../proven.txt` SKELETAL-GLM-REVISION.

```
the revision    GlmLib setters 0x101ceba0.. store sin/cos of half the angle: 0x16c/0x170 twist, 0x174/0x178 cone 1,
                0x17c/0x180 cone 2; stiffness/damping 0x184-0x190; 0x194 bytes (SDK 0x188); getters 2*asin(sin)
                (MSVC's _CIasin); reset sin/cos(pi/8); Create the SDK's bytes but for its bclFunction. Fits the
                world's constraint pool: MdtWorldCreate's element is sizeof(MdtContact), 0x1ec i386 / 0x270 LP64,
                the revision 0x194 / 0x208. Same tag (9), so MdtConstraintDCastSkeletal cannot tell the two apart.
every SDK       cos-only: metoolkit/ win32, xbox, linux gcc 2.95/3.1/3.2, hx x86-64, macos; Unreal II XMP's drop
                the same; the stock Engine.dll links no MdtSkeletal code at all (its MdtSkeletal names are folded
                one-line getters)
front end       extract_dll_revision.py (lab/glmlib/allobj, round trip IDENTICAL), gen_revision_protos.py
                (kd_protos_glm1.h), dump_revision.sh (Ghidra, windows cspec, KarmaX87Intrinsics) -> outglm1: no
                unaccounted register or stack slot
generator       recover.py --revision -> ghidra_clean --whole-frame (materialise_whole_frame: MSVC packs frames by
                lifetime and Ghidra split a MeMatrix4 into pieces gcc laid out apart: a smashed canary on the
                first call); fix_float_as_pointer, last: a float parked in a `MeReal *` slot; kd_compat.h float10 +
                _CIasin; kd_karma.h includes MdtSkeletalGlm.h; gen_prelude _CIasin ignored, declared-names cache
                keyed on every header beside the umbrella. 2 / 2 objects OK
the tree        its own: KD_OUT_SRC_REV / KD_BUILD_REV; test/standalone/revision_passes.sh runs every post-pass and the
                i386 acceptance on a copy merged with the SDK's raw tree (lp64_pipeline.sh KD_PASSES_ONLY=1: the passes
                check themselves against the corpus); split_libraries --revision=<src>:<build> (library from the spec)
```

```
glm_skeletal   NEW (run-standalone's 16th gate), the lifted bytes as the oracle, x87 control word 0x027f:
               api         2000 joints, 28,000 comparisons: 0 differences (fields, header, every getter, bit for bit)
               recovered   4 scenes x 600 steps, 24,000 solver calls, 147,316 rows: bookkeeping 0 differences,
                           9,616 value words differ, at most 4.8e-7 (MSVC's x87 register allocation; bound 1e-5)
               self        0 (the control)
               sdk         the SDK's cos-only solver on the same joints: 1.73, and 4 bookkeeping words (it must exceed)
               trajectory  600 steps from GlmLib's solver: the recovered 0.04, the SDK's 0.85 (informative)
               lp64        x86-64 trajectory BIT-IDENTICAL to i386 SSE, 4 scenes. Its negative control: the frame
                           with pointers left at their i386 offsets (the first --whole-frame) crashes the 64-bit scene
shared?        NO: the SDK's solver and GlmLib's write other rows for the same cone-limited joints (1.73, other
               row counts), so one implementation would move UT2004's ragdolls; measured above, not argued. In a
               10-joint chain the cone options Free/Slot/Fixed come out identical and Cone (2) apart
standalone     run-standalone 16 passed, 0 failed, 0 skipped (glm-skeletal the 16th; split-libraries with --revision)
revision tree  revision_passes.sh, 147 objects merged: i386 acceptance 0 unexpected differences (flattened 3/2), the
               SDK's 145 sources of that run identical to the SDK tree's own; the passes changed the revision in one
               line (MdtConstraintDCastSkeletalGlm's `(uint)c` -> `(kd_uptr)c`)
existing       tools/product_object_ab.sh against 9e2d523, the product's flags: 146 objects, 0 differ at i386,
objects        x86-64, wasm32 -O2 and wasm32 -O3 -pthread -DNO_SSE_SUPPORT=1 (the headers only declare)
SDK tree       regenerated: i386 acceptance 145 objects, 0 unexpected differences, flattened-index 3/2; LP64
               pipeline PASS, chain step 9 (3.7e-09), boxes step 58 (1.2e-07), ragdoll step 1 (2.1e-05),
               -ffloat-store BIT-IDENTICAL on all three (= 8690c34's); split_libraries --check: every SDK source
UT2004 link    engine-ut2004's native64 ut2004.bin relinked (its own link line and Karma flags) with this product's
               archive and with 9e2d523's: both pull the same 135 members, 0 revision members, 0 revision
               symbols, and the two binaries are BYTE-IDENTICAL
unreal ii      the consumer (engine-u2 feat/glm-skeletal, Golem's joints on MdtSkeletalGlm): forced replay of the
               stock ragdoll trace, ticks 1252-1260 v 8.77 -> 0.46, w 22.4 -> 1.83; on the steps whose contact
               callbacks agree with the stock's, 1252-1300 v 0.055, w 0.079 (SSE/64). In game: the ragdoll rests
               at -13496.900,3303.500,907.002 against the stock's -13496.899,3303.842,906.980 (before
               -13497.434,3312.399,896.008), exit 3732; TutA and the level change MATCH the stock bit for bit
```

⚠ **FOUND ON THE WAY: every post-pass wrote its probes to a fixed `/tmp/kd_<pass>`.** Two runs at once — a
second checkout, a second worker — compile each other's probe files and repair from the other's answer. The
directory is `kd_paths.SCRATCH` now (`KD_SCRATCH`, default `/tmp`, so nothing changes for one run alone), in all
25 passes, gen_prelude's caches, check_symbol_bindings and three harness logs.

⚠ **NOT DONE HERE.** The retail DLLs' Karma differs from both SDK drops in about 28 more functions, in Engine.dll
and GlmLib.dll alike (MdtWorldReset's defaults, MdtBclEndConstraint's row padding, MdtKeaAddConstraintForces,
keaLCPSolver::PrincipalSubmatrix/PrincipalPivotTransform, the Sphyl/Cylinder/Box/Sphere TriangleList
intersects, McdBatchIntersectBucket, ...): measured by relocation-resolved byte comparison against both MSVC
SDKs, not recovered; Unreal II's Karma call traces match bit for bit where those run (TutA, a level change,
combat to tick 1810). The browser E2E was not run.

## 2026-11-26 (later) — wasm32: a call through `code` takes its callee's type; three traps repaired

**karma this commit; engine-ut2004 unchanged (it fetches decomp `main` unpinned); the web artefact CHANGES in
three objects (CxSmallSort, McdBatch, MePool), in four functions.** Unreal II's web build trapped leaving its
first level — "function signature mismatch" in `CxSmallSort::Delete` <- `McdSpaceDestroy` <- `KTermLevelKarma`
— and its m01a run at the first Skaarj ragdoll collision, in `McdBatchIntersectBucket` <- `McdBatchIntersectEach`
<- `MstHandleCollisions` <- `MstBridgeUpdateContacts`. wasm checks the type of every `call_indirect`, result and
arity included; i386 cdecl checks neither, so no i386 gate and no UT2004 run (it enters neither function) could
see them. Full record: `../proven.txt` STRUCTOR-THIS-ALONE, WASM-CODE-CALLS.

```
call site at 8690c34                      the callee's type (read, not inferred)       the call            verdict
CxSmallSort.c:317 Delete, slot 0          D1 `(this)`: the shipped D0/D1/D2 read        (i32)->i32 to a     TRAP, fixed
  (**this->_vptr_CxSmallSort)(this)        8(%ebp) alone, Delete pushes `this` alone     (i32,i32)->nil D1
McdBatch.c:493 McdBatchIntersectBucket    McdIntersectFn (pair, result) -> int; all 20  (i32 x4)->i32: two  TRAP, fixed
  (*pcVar2)(r.pair,&r,iVar7,iVar7)         registered intersect functions read two       alignment pushes
MePool.c:262 MePoolMallocPutStruct        MeMemoryFuncPtrDestroy (void *) -> void       (i32)->i32          TRAP, fixed
McdSpace.c:403/454/512, McdInteractions   McdLineSegIntersectFnPtr: 4 pointers -> int   (i32 x4)->i32, no   matches; typed,
  .c:269 (*pcVar)(cm,orig,dest,&r)                                                       float promoted      objects identical
already typed: hello/goodbye/intersect/safetime (McdInteractions, the interactions slot table), the triangle-list
generators (IxBox/IxSphere/IxSphyl/IxConvex: `int (void *,void *,void *,float,int)`, McdTriangleListFnPtr, the
float unpromoted), MstUtils' per-pair (MstPerPairCBPtr, the `code *` one), per-contact and intersect callbacks,
the contact-group destroy callback (MdtContactGroupDestroyCallbackCBPtr); McdSpace's three `code **` lines at
159/302/304 are STORES into CxSmallSort's `McdUpdateAABBFnPtr` field, which matches McdModelUpdatePath[Compatible]
```

```
generator       ghidra_clean: this_alone (a structor variant loses the DWARF's unread `__in_chrg`/`__vtt_parm`);
                type_vptr_field_calls (a vptr-field call is cast to the type of the function the unit's own
                kd_ZTV puts in the slot); type_code_local_calls, after the repair loop (a `code *` local's call
                is cast to the one type all its sources state; arguments past the arity dropped). 3 heads + 1
                call + 6 calls, in 5 files; no `__in_chrg` is left in the recovery
checker         code_call_check: bare `code *` names and `code *` header fields, `*/*.c` read: 8690c34's product
                7 (it read 0 there before, and refused the product's folders), after 0; emcc's
                -Wdeprecated-non-prototype names the same 7 before and 0 after
i386            acceptance 145 objects, 0 compile failures, 0 unexpected differences (flattened-index 3/2); the
                whole lp64_pipeline log identical to 8690c34's run (PASS; -ffloat-store BIT-IDENTICAL on all
                three scenes); split_libraries --check "all match"; product: 5 files, 13 lines in, 13 out. Per
                object at -m32 -O2: 145 of 146 identical, McdBatch in McdBatchIntersectBucket alone
wasm32          per object, the product's flags, -O2 -g0 and -O3 -g0 -pthread -DNO_SSE_SUPPORT=1: 143 of 146
                identical both ways; CxSmallSort (D2/D1/D0 (i32,i32)->nil -> (i32)->nil, Delete's slot call),
                McdBatch (McdBatchIntersectBucket, 318 -> 315 instructions), MePool (MePoolMallocPutStruct)
mcdspace_lp64   + a wasm32 leg (node, one process per case, a trap reads ret -2000 and prints its frame) and two
                cases (universe-life: an MstUniverse's 70 steps and a model's teardown; pool-malloc). 8690c34:
                native 13/13, wasm32 FAIL 3 (space-destroy, universe-life, pool-malloc) at -O2 and -O3 -pthread;
                after: PASS, 13 cases, 0 differences, gcc, NDK clang x86_64, wasm32 -O2 and -O3 -pthread
standalone      run-standalone 15 passed, 0 failed, 0 skipped; every gate's output but mcdspace-lp64's identical
                to 8690c34's run (code-call-check reads 0 on the raw recovery: 148 files)
```

⚠ **NOT DONE HERE.** The browser E2E was not run (the brief said not to); UT2004's web build enters neither
`McdSpaceDestroy` nor `McdBatchIntersectBucket`, and whether it reaches `MePoolMallocPutStruct` is not measured
here (Unreal II installs its own pool handlers and does not). Only a
call through `code` is typed here: a call through a concrete but WRONG prototype is invisible to
`code_call_check` and to this generator rule, and `wasm_indirect_check` sees only types no table function has
— (i32)->i32 and (i32 x4)->i32 both exist in the table, which is why it never flagged these three.

## 2026-11-26 — a second game: Unreal II enters McdSpace, MdtWorldStep and Mst's handlers, and five defects fall out

**karma this commit; engine-ut2004 unchanged (it fetches decomp `main` unpinned); its trace is byte-identical
before and after; the web artefact CHANGES in two objects (CxSmallSort, MdtPartition).** Unreal II's native
port (Linux 32/64, Android x86_64) links this product, and unlike UT2004 its engine and its Golem ragdolls use
MathEngine's own broadphase and stepper: `McdSpaceAxisSortCreate`, Insert/Update/Freeze/Remove/Destroy every
level, `MstBridgeCreate` + `MstSetWorldHandlers`, `MdtWorldStep`. It found five defects, carried them as patches
in its own tree, and they are repaired here in the generator. Full record: `../proven.txt` UNREAL-II-CONSUMER,
STRUCTOR-VARIANTS, ALLOCA-SHIFT-LIVE-RANGE, LP64-CXSMALLSORT-RECORDS, LP64-SLOT-STORE-WIDTH.

```
defect (the port's patch)        width  what it did                                     the generator's defect
0001 CxSmallSort's table          all    slot 0 (complete-object dtor) held the DELETING   ghidra_clean kept one body per
                                         D0: every McdSpaceDestroy freed the space twice   name; gen_vtables one C name
0002 MdtUpdatePartitions          all    cleared an added constraint's flag through a      materialise_alloca_frame took
                                         second alloca of garbage; the constraint stayed   a reused loop index for an
                                         flagged, out of the next partitions               alloca size (no live range)
0003 CxSmallSort::Remove          LP64   handed McdModelPairManagerDeactivate mID's        fix_member_base_walk had no
                                         neighbour on a 152-byte pitch                     `(EXPR->mem + n) + cur` shape
0004 DestroyContactGroupRefs      LP64   cleared a dead group's pointer by 4 of 8 bytes    fix_setter_typed_slot (b)
                                                                                           moved the offset, not the width
0005 CxSmallSort::New             LP64   marked free records through mDynamic, not mID;    fix_member_base_walk read only
                                         clang never linked a model: first freeze faults   `+ K`, only `->` before the member
sibling: McdSpace.c x4 (item 7)   LP64   line-segment queries + model iterator walked the  the same pass: a table loaded
                                         table at 0x98 with mModel at +0xc                 out of its owner by offset
```

★ **WHY UT2004 NEVER SAW ANY OF THEM — measured.** Its engine (engine-ut2004 2d0ffe7) calls no `McdSpace*`
function, no `MdtWorldStep` and no `MstSetWorldHandlers`: it has its own broadphase (KFarfield), stepper
(KDynStep/KBuildPartitions) and contact-group handler (KarmaSupport.cpp:74, installed at :1362). One-shot gdb
breakpoints on its native64 build at 69ec365, ONS-Torlan with bots (240 + 200 s) and DM-Rankin, 12 bots,
InstaGib (240 + 200 + 200 s), `-NULLRENDERER`:

```
never entered   MdtWorldStep, MdtWorldStepSafeTime, MdtUpdatePartitions, MstSetWorldHandlers, MstUtils.c:696
                (Karma's DestroyContactGroupReferences) and :708 (its installation), McdSpaceAxisSortCreate,
                Insert, Remove, Freeze, UpdateAll, Destroy, the three line-segment queries, McdSpaceGetModel,
                CxSmallSort::New / Remove / Delete, MstBridgeUpdateTransitions
entered         KTickLevelKarma, MdtPartInfoReset, MdtPartInfoAddConstraint, MdtPartOutCreateFromChunk,
(the controls)  MdtContactGroupDestroy, the ENGINE's DestroyContactGroupReferences(MdtContactGroup*)
```

`McdSpace.o` is the only importer of `CxSmallSort` in the corpus (`nm -u lab/allobj/*.o`); `MdtWorld.o` the
only importer of `MdtUpdatePartitions` (`proven.txt`'s MdtPartition entry). The shipped `CxSmallSort.o`
(`lab/allobj`, identical to `libMcdCommon.a`'s member, md5 75a302de) defines C2, C1, D2 0x320, D1 0x350, D0
0x380 and `_ZTV11CxSmallSort = { 0, &_ZTI, D1, D0 }`; the recovery exported D0 alone and pointed both slots at
it, and `check_symbol_bindings` tolerated D1/D2 as "nothing imports it" — the table did, by a C name.

★ **WHY THE i386 ACCEPTANCE TEST NEVER SAW 0002.** The stray `alloca` is in the RAW recovery
(`kd_out/allobj/MdtPartition.c:264`, `alloca((size_t)(po->maxBodies) * 4 + 0)`); `fix_baked_sizeof` only
respelled its size. The acceptance test compares the post-passed tree with the raw recovery's objects, so a
defect present in both is byte-identical by construction. What did see it, without a name: `substitute_test`
(MdtPartition diverged on all three scenes from step 1 and FAILED the ragdoll scene, both recorded as known in
`../test/baselines.sh`), the gcc-13 CI tree's ASan (MdtPartition.c:266), and `proven.txt`'s MdtPartition entry
("What is NOT known is why MdtUpdatePartitions diverges").

```
generator       ghidra_clean: structor variants paired and emitted (gen_vtables.structor_variants, one rule
                for both); materialise_alloca_frame's bare rule refuses a site past the size variable's live
                range. fix_member_base_walk: negative K, subscripted chains, the stepped member, the loaded
                table (30 edits in 7 files, was 14 in 5; 0 declined). fix_setter_typed_slot (b): the width.
raw recovery    2 of 145 objects change at i386 (CxSmallSort: D1, D2 emitted, slot 0 -> D1; MdtPartition:264)
product         4 files: CxSmallSort.c, McdSpace.c, MdtPartition.c, MstUtils.c, 48 lines in, 18 out
the patches     0002 identical; 0004 `__typeof__(member)` for `void *`, the same store; 0001 D1 keeps the
                dump's (unused) `__in_chrg` and D2 is emitted too (the shipped object exports it); 0005 and
                0003 anchor-and-correct (`mAABBMarkers + iVar9 + (OFF(mID) - OFF(mAABBMarkers))`, and the
                stepped member + a term that folds to 0 at i386, with the cursor stepping sizeof): the same
                addresses at both widths as the patches' `&mRepList[k].mID` / `mRepList[iVar10].mModel`
i386            acceptance 145 objects, 0 compile failures, 0 unexpected byte differences (flattened-index 3/2),
                before and after; split_libraries --check "all match" before (the committed product) and after
LP64 pipeline   PASS before and after. Plain, after: chain first difference step 9 (3.7e-09; before step 4,
                9.0e-10), boxes step 58 (1.2e-07; before 52, 1.9e-09), ragdoll step 1 (2.1e-05; before 1.3e-04);
                -ffloat-store BIT-IDENTICAL to i386 on all three before and after. ⚠ scene_ragdoll's own
                verdict, BLOWN UP at both widths before (plain and ASan), read CLEAN after in this run — one
                run, so CLAUDE.md's "measured-unstable" trap stands until five runs say otherwise
substitute      MdtPartition BIT-IDENTICAL on all three scenes (was diverging from step 1 and FAILED ragdoll):
                chain 143/1 -> 144/0, boxes 141/3 -> 142/2, ragdoll 144 1 140 4 FAIL -> 145 0 141 4;
                baselines.sh moved in this commit
mcdspace_lp64   NEW (run-standalone's 15th gate). Before: c32 space-destroy SIGABRT (double free); c64
                remove-low SIGSEGV, the four lineseg cases SIGSEGV, iterate the wrong models; with the NDK clang
                x86_64 candidate every c64 case SIGSEGV. After: 11/11, 0 differences, gcc and NDK clang alike
float_sentinel  the five McdSpace cases RUN at LP64 now (the driver's skip removed): 13 cases, 0 differences
standalone      run-standalone 14 passed before; after 12 passed + the 3 substitute baselines moved (above)
wasm32          per object, the product's flags, -O2 -g0 and -O3 -g0 -pthread -DNO_SSE_SUPPORT=1: 144 of 146
                identical; CxSmallSort gains D1 and D2 (17 instructions each) and its table's slot 0; MdtPartition
                changes in MdtUpdatePartitions alone (863 -> 936 instructions). McdSpace and MstUtils identical
                (their respellings fold at 32-bit). ⚠ The browser E2E was NOT re-run — the suite is not part of
                this repository and was not run from the machine that made this commit; UT2004's web build
                enters neither changed function (above), so the browser suite cannot see them either way
ut2004 tier     engine-ut2004 2d0ffe7, native64 vs native-sse, -NULLRENDERER: ktrace c31ed77b7323 (600 rows,
                K=1396) before and after, self-consistent, BYTE-IDENTICAL to the control; ons_smoke 300 s
                PASS before and after (74 vehicle mentions each); dropin_gap 0 shipped members before and after
unreal ii       the consumer, at the port's HEAD with its patches OFF and this product: TutA 6876 and
                M08A2 9310 at both widths; m01a combat + a Golem ragdoll 10832 (native64) and 26087
                (native32, x87: the port's patched 32-bit build reads the same 26087, pictures 0.00 %, the same
                rest position); S5b's ragdoll 3732 at both widths, rest positions the patched builds'; a level
                change (TutA -> m01a: KTermLevelKarma's McdSpaceDestroy) clean at both; saves 31756 at both,
                all four loads 10518 (re-saved 8894648 bytes each). Without the repairs: the native64 ragdoll
                faults in MdtUpdatePartitions <- MdtWorldStep at its first step
```

⚠ **FOUND ON THE WAY, NOT REPAIRED.**

- **`MeAssetDBXMLOutput_1_0`'s `KaFileWriteXML_1_0`** (the .ka asset writer) is mis-recovered by the same
  alloca model: its first block's defining use is taken from `__s = buffer + iVar3` — `iVar3` there is
  `sprintf`'s length, before the size assignment — so the attribute text goes into a stray block, the geometry
  array the callee fills is `&local_42c` (a four-byte local), and `+ iVar11` is dropped from an index because
  the same name is later the third alloca's size. A start bound on the live-range guard fixes the first two and
  not the third, so it is not taken. Neither game writes `.ka` files; no gate exercises the writer.
- **CxSmallSort's culling-table branch** (the marker moves) reads the other record's culling fields through
  `Link`-typed indices that `fix_index_layout` declines ("a traversal, not an object"); only a model inserted
  WITH a culling table reaches it, which neither game does. Not measured here.
- **Two narrow pointer stores in code UT2004 enters, not touched by this commit:** `MdtBclAddContactGroup`
  copies `head.mdtbody[1]` through `undefined4 uVar1` into a four-byte store, and `IxConvexTriList` writes the
  triangle list's `list` pointer into an argument slot with `*(undefined4 *)` and reads it back as `void *`. Both
  are four of eight bytes at LP64; the trace gate is byte-identical, so either the high halves happen to agree
  or the values are not read there. Leads, not findings.
- **`vptr_ab.sh` measures nothing on the current tree**: `HERE: unbound variable` (now `KD_ROOT`), then "no
  dispatch uses it" — its devirtualisation pattern predates the dispatch spelling the tree has.

## 2026-11-17 — float sentinels: the generator takes the constant's width from the shipped instruction

**karma this commit; engine-ut2004 unchanged (it fetches decomp `main` unpinned); the web artefact
CHANGES — nine wasm32 objects, in the rewritten comparisons only.** A trace that misses a ragdoll bone
is a miss again, at every width. Full record: `../proven.txt` `FLOAT-SENTINEL-COMPARISONS`.

```
the cause      Ghidra prints a floating constant as the shortest decimal that reproduces it at its own
               size and never with a suffix: MEINFINITY (0x7f7fffff) is `3.4028235e+38`. ghidra_clean
               copied the text, so C read every such constant as a DOUBLE. Stores are unaffected (the
               conversion rounds back); a comparison promotes the float and the two readings disagree at
               exactly one operand value — the constant. A sentinel is that value by construction.
the defect     IxAggregateLineSegment `return distance != 3.4028235e+38` was always 1: every bone a trace
               missed came back as a hit at FLT_MAX with no position or normal. McdSpace's two
               line-segment queries did the same with `1e+25` (1e25f is 9.9999996e24 < 1e25).
the repair     ghidra_clean.type_float_sentinel_comparisons: a comparison against a literal the float does
               not reproduce, in a function that also STORES that constant, is spelled as the float the
               shipped function holds — its bits read at 4 bytes from .rodata* or moved as a 32-bit
               immediate, the value never read at 8. Both ways or neither raises.
the diff       metoolkit_decomp/src: 9 files, 13 lines, one `f` each:
                 McdAggregate 888 `!=`   McdSpace 470, 529 `< 1e+25`   McdContact 341   MdtMainLoop 1143
                 IxBoxBox 440   IxBoxSphere 254   IxCylinderLineSegment 84   McdGjk 839 `<= 1e-06`
                 IxSphylPrimitives 683, 786, 1370, 2133
               (the 2026-11-16 ten, McdSpace's two, and McdGjk's maxd seed). MeFGeometryFromMesh, which
               does not compile, carries a 14th in the raw recovery.
left as is     212 threshold comparisons (a constant compared, never stored) and every arithmetic use of
               an inexact literal: the shipped code reads most of those constants at 4 bytes too, but the
               double reading only moves a boundary off one float value or a result by its last bit, and
               a change there changes every web object that has one. Not this repair's question.
```

★ **WHY THE ACCEPTANCE TEST NEVER SAW IT.** `lp64_pipeline.sh`'s i386 acceptance compares the post-passed
tree with the RAW recovery, both compiled by the same gcc from the same literal — it certifies that the
post-passes are i386 no-ops and has never compared anything with MathEngine's bytes. No recovered object
is byte-identical to its shipped counterpart, before or after (gcc 15 -O2 against gcc 3.2); what this
changes is the compare's operand, `fldl .rodata.cst8` -> `flds .rodata.cst4`, which is MathEngine's.

```
per site       measured over all 2^32 float operands, the old and new spellings differ at exactly the
               sentinel at 11 sites; at IxSphylPrimitives 683 (`<= FLT_MAX`) and McdGjk 839 (`<= 1e-06`,
               whose float lies just below 1e-06, so `<=` agrees) at no float operand at all.
the new gate   test/standalone/float_sentinel.sh — each entry point whose result rests on one of them,
               with the operand AT the sentinel, against the shipped archives (ref -m32, c32, c64):
                 before FAIL, 11 differences: aggregate-miss ret 1 for 0 (c32, c64); McdSpace first/
                        enabled miss and a rejected hit ret 1 for 0 (c32); McdContactSimplify, three
                        contacts at FLT_MAX, ret 2 for 0 (c32, c64); McdVanillaOverlapOBBs and
                        McdSphylBoxIntersect with a box of half-extent FLT_MAX, the normal's axis / sign
                 after  PASS, 0 differences — x86-64, Win64 (mingw, wine), aarch64 (qemu) and Android
                        arm64 (NDK clang, static bionic, qemu) alike
               MdtPartitionGetSafeTime is the control: it returns FLT_MAX either way, both trees pass.
no case        IxBoxSphere 254 — an output differs only when all six face distances are FLT_MAX, where
                 MathEngine indexes with an uninitialised local (measured: the shipped library faults)
               IxCylinderLineSegment 84 — the branch rewrites s with the FLT_MAX it already holds, and the
                 normal it sets is read only when s < 1, after something else has set it
               IxSphylPrimitives 1370 — needs a squared root distance of exactly FLT_MAX
               IxSphylPrimitives 2133 — needs an edge 1.8e19 units away; x87 and SSE part on the overflow
                 before the comparison
               683, 1143 and McdGjk 839 — no output can differ (above)
what the game  KD_CENSUS, native64, ONS-Torlan (8 bots) + DM-Rankin (12 bots, InstaGib), 240 s each:
enters           IxAggregateLineSegment 1,011 + 6,371 · McdContactSimplify 6.3 M · McdVanillaOverlapOBBs
                 12,071 (ONS) · GenerateTriangleContact 13.8 M · McdGjkMain 50 k entries. Never entered:
                 McdSpace (all 34 functions), MdtPartitionGetSafeTime, McdVanillaOverlapOBBSphere,
                 IxCylinderLineSegment, McdSphylBoxIntersect, McdSphylCylinderIntersect. Of the entered
                 five only the aggregate's sentinel is reachable with UT2004's geometry.
i386           acceptance 145 objects, 0 compile failures, 0 unexpected byte differences before and
               after (flattened-index 3 changed / 2 unchanged, as before). Against the old recovery the
               nine objects change at -O2 and 136 do not; in each the compare's constant goes from
               `fldl .rodata.cst8` to `flds .rodata.cst4`, and the folded `mov $0x1,%eax` of the
               aggregate's and McdSpace's miss paths becomes `xor %eax,%eax`.
wasm32         9 of 146 objects change under -O2 -g0 and under the shipping -O3 -g0 -pthread
               -DNO_SSE_SUPPORT=1 (a control compile of one tree against itself: 146/146 identical).
               In each, the change is the comparison (f64.promote_f32 + f64.const + f64.cmp -> f32.const
               + f32.cmp), a folded constant it no longer allows (`i32.const 1` on the aggregate's and
               McdSpace's miss paths), and the locals and blocks around them; every float arithmetic,
               load, store and call count is unchanged except one more f32.load (the aggregate reads the
               distance it used to fold away).
lineseg_lp64   shared with the i386 control 4,667 -> 77; baselines.sh tightened to 77 (main FAILS it,
               the repair PASSES). One degenerate case (#2291, a 68-unit shot) stays shared: MathEngine's
               aggregate misses a hit its own sphyl child reports when asked alone; the candidate's answer
               is the same before and after. NDK arm64 keeps its documented clang class (4,944 start-
               inside cases, 124 off the library) before and after alike.
lp64_pipeline  PASS before and after; the post-pass logs, the acceptance line and every LP64 row identical
               but one: scene_ragdoll, no sanitizer, against the PLAIN i386 x87 build — first difference
               at step 1, 8.3e-05 before and 1.3e-04 after, each the same in 3 of 3 runs.
               Measured, not argued: the plain x87 LP64 trace and both -ffloat-store traces (i386 and LP64)
               are byte-identical before and after; only the plain i386 x87 build moves, and swapping the
               objects one at a time names IxSphylPrimitives alone. The arithmetic is unchanged; the
               rewritten compares change where gcc's i386 x87 code spills an 80-bit intermediate in that
               object, which is the excess-precision noise this row exists to show (lp64_run.sh header).
standalone     run-standalone 13 passed before (main's own gates), 14 passed after, 0 skipped either
               side (wasm-check and ptrwidth ran); substitute and difftest at the recorded counts on both
ut2004 tier    ktrace c31ed77b7323 (600 rows, K=1396) before and after: self-consistent and byte-identical
               to the native-sse control. ons_smoke 300 s PASS both. dropin_gap 0 both.
in the game    engine-ut2004 (main + the -RAGTRACEDIAG diagnostic, a local branch), DM-Rankin, 12 bots,
               InstaGib, spectating, -NULLRENDERER, 240 s, two runs per arm; every ragdoll trace re-solved
               exactly from the bone shapes. "false" = a hit whose distance is still FLT_MAX:
                                   game traces: false / real hits      probe traces: false
                 native64  before  186 of 308, 203 of 339               29,632 / 27,211
                           after     0 of 330,   0 of 316               0 / 0
                 native-sse before 212 of 335, 351 of 504               17,912 / 18,813
                           after     0 of 385,   0 of 420               0 / 0
                 legacy-karma        0 of 479,   0 of 411               0 / 0    (MathEngine's library)
                 web (wasm-perf, headless Chromium, GPU via ANGLE/Vulkan, the same match, 420 s):
                           before  326 of 496, 284 of 479                7,471 / 6,340
                           after     0 of 682,   0 of 463                0 / 0
               Real hits are the same before and after: in every arm, MathEngine's included, 0-3 traces a
               run disagree with the true geometry on segments 0.0003-0.07 from the surface (legacy-karma's
               probe the farthest), and the hit distances match the truth as before.
the recursion  the Zoom InstaGib repro (DM-1on1-Roughinery, 25 bots), native64 with both Karma fixes, own
               Xvfb, 200 s each: 0 of 10 runs reached "Infinite script recursion"; every run started the
               match and six played it to the frag limit. Informative only: the trigger is Epic's script.
```

⚠ **FOUND ON THE WAY, NOT REPAIRED: McdSpace's line-segment queries FAULT AT LP64.** They walk the space's
`CxSmallSortRep` list with the i386 element size (`local_48 += 0x98`, and `it->it * 0x98` in the iterator)
— four sites in `McdSpace.c`. `float_sentinel.sh` reports its McdSpace cases at LP64 as NOT RUN rather
than passing them. UT2004 never enters McdSpace (above); `../STATUS-EXEC.md` item 7.
## 2026-11-17 — CI is green: the runner had no emsdk, and ran a toolchain that builds another tree

**CI and tooling only. `metoolkit_decomp/` and `metoolkit/` unchanged; the generator's output
unchanged.** `gates.yml` had been red on every `main` push since 2026-09-02, so nothing after
"LP64 pipeline + i386 acceptance" had run in CI since then, `lineseg-lp64` included.

```
the failure    fix_flattened_index: "emcc not found at $HOME/emsdk/..." The runner never
               installed Emscripten, and four tools built ~/emsdk by hand instead of asking the shim.
the repair     gates.yml installs emsdk 5.0.7 (setup-emsdk@v16, as engine-ut2004's web job does);
               kd-paths.sh / kd_paths.py resolve $EMSDK, then ~/emsdk (KD_EMCC, KD_LLVM_NM,
               kd_require_emsdk / EMCC, LLVM_NM, require_emcc, require_llvm_nm); every emcc and
               llvm-nm user takes them from there and exits, naming both places, without them.
behind it, 1   fix_global_array_index and fix_word_indexed_struct DECLINED every site when emcc was
               missing. The runner logged "0 occurrence(s) repaired, 3 declined" and "0 site(s)
               rewritten, 4 declined" where the generator's answer is 3 and 24: a different tree
               behind a clean summary. Both require emcc now, as fix_flattened_index already did, and
               run-standalone runs wasm-check instead of skipping it on a missing ~/emsdk.
behind it, 2   THE TOOLCHAIN IS AN INPUT TO THE TREE. The post-passes accept a repair by byte-identity
               under the gcc that runs them, and widen what the NDK's clang diagnoses. ubuntu-24.04's
               gcc 13 repairs 187 derived fields where gcc 15 repairs 189, and the tree drifts from
               there (fix_typeid_dispatch 66 / 65, fix_index_layout declines 15 / 14 ...), so "the
               product is what the generator produces" could never have passed on that runner. The
               job runs ubuntu-26.04 now — gcc 15.2, MinGW-w64 13.2 and Python 3.14, this box's — and
               installs NDK r28c (28.2.13676358), pinned with KD_NDK over the image's default 27.3.
               lp64_pipeline.sh prints all four tools at the top of its log.
behind it, 3   On ubuntu-26.04 everything up to the standalone tier passed — i386 acceptance 145/145,
               LP64 PASS, the product check "146 sources across 14 libraries, all match" — and
               lineseg-lp64 failed: 46,426 cases off the i386 control in the last bits, in every
               geometry; 19 off the shipped library; the aggregate's shared count 988, not 1026. The
               image installs Ubuntu's amd64v3 builds, and its gcc defaults to -march=x86-64-v3 (i686
               at -m32), which has FMA, so the candidate contracts a*b+c where the control cannot. Reproduced here case for case with
               KD_CFLAGS64=-march=x86-64-v3, and adding -ffp-contract=off reads PASS, bit-identical:
               the gate's own reading for a contracting compiler (test/README.md, "FMA"). CI sets
               KD_CFLAGS64=-ffp-contract=off for the standalone tier; the gate prints whether each
               build has FMA, and lp64_pipeline.sh prints gcc's default -march.
green          run 44172713587 (ubuntu-26.04): every step passes. i386 acceptance 145 objects, 0 byte
               differences; LP64 PASS; product check all match; run-standalone 13 passed, 0 failed,
               0 skipped, ptrwidth and wasm-check included; metoolkit_decomp and its dummy build.
the other      ubuntu-24.04 WITH emsdk (run 44164064867): the gcc 13 tree passes the i386 acceptance
toolchain      145/145 and is broken at LP64. Plain scene_chain and scene_ragdoll SIGSEGV at row 0,
               boxes SIGILL at row 34, ASan names MdtUpdatePartitions (MdtPartition.c:266), and the
               plain i386 control of scene_chain segfaults too. The gate did its job on a tree that is
               not the product; on the pinned toolchain the same pipeline reads PASS.
```

⚠ **THE 2026-09-02 OPEN ITEM BELOW, "the i386 ASan CONTROL is dirty on the runner", DID NOT REPRODUCE.**
The gcc 13 run above reads `CONTROL same sources at i386 + ASan: 0 error(s) on 3 scene(s)`, and so does
the pinned toolchain. The 09-02 tree was a third one (no emcc, so `fix_word_indexed_struct` declined
everything, and no `fix_flattened_index` yet), and its report was never kept. If it comes back,
`lp64_run.sh` now prints the first report of a dirty control in full. gcc-13 is no longer installed on
this box, so the 09-02 advice to reproduce it here no longer applies.

⚠ **WHAT THE gcc 13 TREE DOES NOT SAY.** It is not the product, so its crashes are not a finding about
`metoolkit_decomp/`. They do say the generator cannot be re-run on another compiler and trusted: that
tree compiles, passes every i386 gate, and only the LP64 harness sees it.

## 2026-11-16 — LP64: the framework's second registry, and the first gate here that traces

**karma this commit; engine-ut2004 unchanged (it fetches decomp `main` unpinned); the web artefact is
byte-identical.** Every zero-extent trace against a ragdoll capsule on every 64-bit build — native
x86-64, Win64, Android arm64 and x86_64 — tested a capsule whose radius was an address. Full record:
`../proven.txt` `LP64-LINESEG-REGISTRATION`.

```
what           IxSphylLineSegment read McdSphyl::mRadius / mHalfHeight at +0x10/+0x14, their i386
               offsets: the low halves of _McdGeometry's prev/next POINTERS at LP64. MathEngine's
               amd64 build reads 0x20(%r12) / 0x24(%r12).
who calls it   USkeletalMesh::LineCheck, for each ragdoll bone. Bones are McdAggregates of the .ka
               primitives (151 of 206 are sphyls), so IxAggregateLineSegment -> IxSphylLineSegment:
               every shot at a corpse, every trace that crosses one.
why it stayed  fix_literal_offsets declined it on every run, in its own words, and a decline is
               not a failure. The callee returns the base class; an Ix* object registers no
               geometry; the pair rule reads McdFrameworkSetInteractions only. The framework's
               other registry, McdFrameworkSetLineSegInteraction(frame, id, fn), was read by nothing.
the repair     interaction_types.lineseg_types() + one rule in fix_literal_offsets: all seven
               line-segment functions typed from their registration; 19 sites rewritten, all in
               this function. metoolkit_decomp/src: one file, 18 lines.
i386           acceptance 145 objects, 0 compile failures, 0 unexpected byte differences (before
               and after); the changed object also byte-identical for i386 x87 and SSE at -O0 and
               -O2, Win32 mingw and Android armv7 clang
wasm32         146/146 objects byte-identical before vs after, under -O2 -g0 and under the
               shipping -O3 -g0 -pthread -DNO_SSE_SUPPORT=1
LP64 gates     lp64_pipeline PASS before and after, identical rows; ktrace c31ed77b7323 (600 rows,
               K=1396) before and after, byte-identical to native-sse; ons_smoke 300 s PASS both;
               dropin_gap 0
the new gate   lineseg_lp64.sh, 122,500 cases: before FAIL (25,515 cases off the shipped library
               where the i386 control is not; the control names aggregate and sphyl and nothing
               else); after PASS, bit-identical to the control in every defined field — x86-64,
               aarch64 (-ffp-contract=off, qemu) and Win64 (mingw, wine)
in the game    native64, DM, 12 bots, InstaGib, 240 s, each ragdoll trace re-solved exactly from the
               bone shapes (a local diag branch, not merged). Hit/miss against the true geometry,
               traces from the game / probe traces through every bone, two runs per arm:
                 before          128 of 825      /  470,846 of 850,995    (0 bullets pushed a corpse)
                 after       0 of 704, 0 of 1,039 /  0 of 487,611, 1 of 852,453       (9 and 7 pushed)
                 shipped i386 0 of 717, 0 of 791  /  0 of 554,886, 0 of 732,780       (6 and 9 pushed)
               Hits whose distance is still FLT_MAX are counted apart (the aggregate defect below):
               478 and 749 game traces after the repair, 0 on MathEngine's library. The one
               after-fix probe case (no real hit where the truth enters a bone by 0.018) is
               unexplained; the gate's aggregate cases are bit-identical to i386.
```

★ **THE NEW GATE IS THE FIRST THING HERE THAT TRACES.** `test/standalone/lineseg_lp64.sh` drives every
registered line-segment function the way the engine does, at LP64 against MathEngine's shipped archives
(x87 against SSE: a stated tolerance) and against the same source at i386 (none). It is in
`run-standalone.sh`. On the old tree the i386 control named the sphyl and the aggregate and nothing else.

⚠ **THE BROKEN CAPSULE WAS NOT EVEN WRONG CONSISTENTLY.** The radius was an address: one build hit every
`random` case, the next none. In the game 470,846 of 850,995 probe lines through the bones were wrong
and not one bullet pushed a corpse in 240 s, against 6 and 9 on MathEngine's library. One run of
anything that traces capsules says nothing about this class; the bit-exact control comparison does,
every time.

⚠ **"DECLINED-BUT-UNREPAIRED IN THE ENTERED SET: 0" DID NOT COVER THIS.** The census behind that line
counted the functions two Onslaught matches entered; a DM match with hitscan bots enters
IxSphylLineSegment hundreds of times a minute. A decline in a function the measured matches did not
enter sat outside the set the census closed.

⚠⚠ **OPEN, IN CODE THE GAME ENTERS, AT EVERY WIDTH, WASM INCLUDED — found by the new gate, not fixed
(a fix changes the web artefact, so it needs its own E2E and the owner's word).** Pinned in
`test/baselines.sh` so it cannot move unnoticed:

```
IxAggregateLineSegment   return (uint)(overlap->distance != 3.4028235e+38);
                         Ghidra printed MathEngine's FLOAT constant 0x7f7fffff (fcomps .rodata.cst4)
                         as a DOUBLE literal. FLT_MAX promoted never equals it: every aggregate that
                         hits nothing reports a hit at distance FLT_MAX, position and normal unwritten.
                         In the match above 478 of 704 traces near a corpse came back that way (0 on
                         MathEngine's library). LineCheck then returns the corpse with Time =
                         FLT_MAX/length, and ULevel::SingleLineCheck takes the lowest Time without a
                         Time <= 1 test — so a trace with no other hit returns the corpse.
the same spelling        IxSphylPrimitives.c:2133 (GenerateTriangleContact, `== 3.4028235e+38`, never
(a float sentinel        true), McdContact.c:341, MdtMainLoop.c:1143, IxBoxBox.c:440, IxBoxSphere.c:254,
compared as double)      IxCylinderLineSegment.c:84, IxSphylPrimitives.c:683, 786, 1370 — each differs
                         from MathEngine exactly when the value IS the ±FLT_MAX sentinel.
                         McdPlaneIntersect.c:134 `== -999.0` is exact and fine.
kd_convexhull.c          two of 17,500 convex cases miss qhull's hull by 0.004; with MathEngine's qhull
                         linked into the same recovered build all agree.
```

⚠ **LP64 SWEEP — the same mistake class across the tree, after the repair.** A scan of every literal
offset left in the post-passed tree, attributed to its base (declaration, assignments, callee return
types), with each struct field measured at -m32 and -m64: 267 are float/vector/matrix element offsets,
the rest char/int arrays, Ghidra stack aggregates, float-only private records, or fields that do not
move. What does move, all in code UT2004 never reaches (each offset measured with offsetof at -m32
and -m64; reachability from the engine's call sites and the .ka files):

```
MdtBodyDestroyContacts   constraint `tag` read at 0xb0 (176; 288 at LP64) — no caller, engine or Karma
DrawPartitionContacts    MdtContactGroup::first 356 -> 472, MdtContact::nextContact 476 -> 592 — only
                         from MdtWorldStep's debug draw; the engine steps with its own KDynStep
MdtWorldStepSafeTime     dict walk spelled MdtPartitionOutput::bodies (20/32) for MeDictNode::data
                         (20/40) — a post-pass mis-typing i386 cannot see — and MdtBody::safeTime raw
                         at 568 (696); the engine uses its own KWorldStepSafeTime
.ka primitive record     Handle_GeometryPrimitive_1_0 stores the vertex pointer at +0x10 after the
                         capacity at +0x14: at LP64 the pointer overwrites the capacity, AddVertex_1_0
                         never resizes, the second vertex overruns. Only convex .ka primitives with
                         vertex lists reach it; UT2004's .ka files hold sphyls and spheres only
MeFAssetCreateCopy       a stack region read at the i386 stride; only via MeAssetDBCreateCopy /
                         InsertCopy, which the engine never calls
MdtLOD CompareImportance +0x15c, in MdtLOD's known never-entered set
```

## 2026-09-11 (later) — the UB is LIFTED: `fix_flattened_index.py` lands; the -O0 pin still stays

**karma this commit, engine-ut2004 unchanged (it fetches decomp `main` unpinned), ufront 2.58 addendum.**
The owner asked to lift the undefined behaviour after seeing that it is **not** byte-neutral on native
(only on the web). Landed as `tools/fix_flattened_index.py`, the last post-pass in `lp64_pipeline.sh`.

```
what           the row-0 flattened walk `m1[0][iVar9+k]` respelled `((MeReal *)m1)[iVar9+k]`
where          35 sites in 5 files: kea (10), MdtBcl (12), IxBoxTriList, McdGjk, ReadWriteKeaInputToFile
the web        MANDATORY gate: wasm32/clang object byte-identical (all 5). The existing build-wasm-perf,
               with the 5 repaired sources swapped in, relinks to the EXACT published hash 24fe20ebe450 —
               byte-identical end to end. So the 61/61 ut2004 sweep and the published tree still stand.
the native     the gcc object DELIBERATELY changes at every -O (that IS the fix). Re-validated behaviourally:
               native64 c31ed77b7323 · win64 libm floor · linux32 x87 Pixomatic 3e89814bb10c + 300 s smoke ·
               run-standalone 12/12 · lp64_pipeline i386 acceptance: 145 objects, 0 unexpected byte diffs,
               3 flattened-index files changed the -O2 object + 2 were no-ops there.
the pin        STAYS. Native/Windows still compile the recovered C at -O0 (the change is behaviour-preserving
               there); -O2 Karma still buys nothing measured. Lifting the UB is source hygiene + a landmine
               removed for any future -O2 native build, at the price of the native re-gate above.
```

★ **THE ACCEPTANCE GATE LEARNED A CARVE-OUT, VISIBLY.** Every other pass is an i386 no-op and the
`-O2` acceptance enforces it; this one cannot be (fixing a `-O2` miscompile is a `-O2` codegen change),
so it writes `$DST/.flattened_index_repaired` and the acceptance expects exactly those files to differ.
Two of the five (McdGjk, ReadWrite) turned out byte-identical at `-O2` anyway — the decay was a no-op
there — which the gate reports rather than hides. See `proven.txt` `O2-VRP-FLATTENED-INDEX`.

## 2026-09-11 — ufront 2.58: the `-O2` divergence is DIAGNOSED (one file, one GCC pass); the pin stays

**Karma `8f56c59` + this commit, engine-ut2004 2.58, ufront 2.58.** Full evidence in `../proven.txt`
`O2-VRP-FLATTENED-INDEX`. The short form:

```
what diverged     -O2 on the recovered C: 600 body rows / K=1396 / c31ed77b7323  ->  543 / 1074
where             MdtKea/keaCalcIworldandNonInertialForceandVhmf_vanilla.c, the two 3x3 loops (78-103)
why               m1[0][iVar9 + k] with iVar9 = 0,3,6 on `MeReal m1[3][3]` — a flattened 2-D subscript
                  past the inner array. GCC's VRP cuts each loop to ONE iteration ("iteration 1 invokes
                  undefined behavior", hidden by -w). Rows 2-3 of invIworld are never written.
how it was found  complement bisect over all 146 files with the engine's UT_KARMA_O2_FILES knob, verdict
                  from the Scorpion's frame-1 row (the only constrained body in the first solve)
what fixes it     -O1, -Og, -O2 -fno-tree-vrp; or the 10 subscripts respelled ((MeReal *)m1)[k]:
                  ALL 146 files at -O2 -> c31ed77b7323. The wasm object of the respelling is
                  byte-identical under the shipping -O3 -g0, so the web cannot change.
what does not     -fwrapv, -ftrivial-auto-var-init=zero, -fno-inline, -fno-tree-dse, -ffp-contract=off,
                  -fno-ipa-*, -fno-aggressive-loop-optimizations (the cut is VRP's own), -fno-strict-aliasing
the oracle        lib.chk/win_amd64_whidbey_single/…_vanilla.obj: `cmpl $3` twelve times — 3 iterations
the web           MEASURED for the first time with contacts: the shipped -O3 wasm is 600/1396, self-
                  consistent, 13/15 bodies bit-identical to the reference, vehicles first differ at
                  frame 13 by < 2e-6. Clang does not draw GCC's inference. Never broken.
the benefit       none measurable: ONS-Torlan, 6 bots, 600 fixed frames, NULLRENDERER — 3.6 s (-O2,
                  repaired) vs 3.7 s (pinned -O0)
decision          the engine keeps the -O0 pin (owner). The repair is one post-pass over one pattern
                  (this file 10 sites, MdtBcl.c 9, ReadWriteKeaInputToFile.c 1) whenever it is wanted.
```

★ **Three harness facts, each of which cost a wrong reading this year:** the ktrace control is the
engine's `native-sse` preset and nothing else (`build-native` is x87); a 32-bit `.exe` needs the i386
wine loader (`KD_WINE`) — the default `wine` exits 53 and reads as "does not run"; and the Xvfb
screen must be at least the pinned 1280x720 viewport — on 640x480, wine's GDI dies three frames in
with a native segfault that reads exactly like a renderer bug.

★ **A gate that names this class:** compile at `-O2` with `-Waggressive-loop-optimizations` and
without `-w`, and grep for "invokes undefined behavior". `-w` is what hid the one warning GCC had.

> **Provenance.** Everything below the 2.44 entry was written in the ufront monorepo's
> `docs/migration/STATE.md` between 2026-08-28 and 2026-08-29, while the recovery still lived on
> `engine-ut2004`'s `karma/decompile` branch. It moved here verbatim in stage 2.44 so the project
> carries its own history and the monorepo stops carrying ghost activity. Paths in those entries
> are as they were written: `engine-ut2004/karma-decomp/` is this repository's `decomp/`,
> `Thirdparty/metoolkit` is `../metoolkit`, and `/home/ion/tools/karma-lab` is `../lab`.


---

# ⚠ CI: THREE FAILURES FIXED, ONE OPEN — the i386 ASan CONTROL is dirty on the runner

After the three fixes below, CI runs the whole generator chain and **passes the i386 acceptance
test — `145 object(s), 0 compile failure(s), 0 byte difference(s)`** — which it had never reached.
It then stops here:

```
CONTROL scene_boxes_on_plane: 1 error(s) at i386
  <- THE CONTROL IS DIRTY; nothing below is attributable to pointer width
```

★ **THAT IS THE HARNESS WORKING, NOT A NEW DEFECT.** `lp64_run.sh` refuses to attribute anything to
pointer width when its own i386 control is dirty — the rule this project added after a coin-flip in
`scene_ragdoll` became a FAIL in the headline gate. The control is clean on this box (gcc 15.2) and
dirty on `ubuntu-24.04` (gcc 13), so it is an **environment difference in the ASan arm**, and the
honest reading is that CI covers everything up to and including i386 byte-identity and does not yet
cover the LP64 sanitiser tier.

⚠ **DO NOT "FIX" THIS WITH `KD_SKIP_CONTROL=1`.** That flag exists, it makes the job green, and
skipping the control is precisely the mistake this file already records: it removes the only
evidence that could excuse an unstable scene and turns a coin flip into an unattributable FAIL.
Whatever the runner's ASan is unhappy about, the answer is to find it — start by reproducing under
gcc-13 locally, which is installed.

---


# ⚠⚠⚠ AND THE THIRD CI FAILURE IS THE ONE THAT MATTERED: THE PROBES NEED gcc 14+

`fix_setter_typed_slot`'s SELF-CHECK fired on the runner and not here, and the reason is a
**toolchain assumption nobody had written down**: this box runs **gcc 15.2**, `ubuntu-24.04` runs
**gcc 13**.

Every measurement in this project is taken by the same trick — emit `char kd_probe[N];
int kd_force = &kd_probe;`, let the compiler complain, and read `N` out of `char (*)[N]` in the
diagnostic. **That depends on `-Wint-conversion` being an ERROR, which is GCC 14 behaviour.** Under
gcc 13 it is a warning, four probe helpers passed `-w`, and `-w` beats `-Werror=` — measured:

```
gcc-13  -w                              0 diagnostics   <- probe returns None
gcc-13  -w -Werror=int-conversion       0 diagnostics   <- -w still wins
gcc-13     -Werror=int-conversion       1               <- this is the fix
gcc-15  any of the above                1
```

★★ **AND `None` IS NOT A HARMLESS ANSWER HERE — IT IS "THE ORACLE CANNOT CONFIRM THIS TYPE", WHICH
CHANGES WHICH REPAIRS LAND.** On a gcc-13 machine those four helpers returned `None` for every
measurement, so `fix_setter_typed_slot` and `fix_slot_pointer_walk` would have repaired **nothing**
and `ptrwidth_classify` would have reported a clean census — and the only reason anyone found out
is that one of the two has a self-check. The other did not fail; it would have quietly produced a
different tree.

⚠ **THE FIRST ATTEMPT AT THIS FIX WAS WRONG AND IS WORTH RECORDING.** `-w` also appears in a
module-level `CFLAGS` in eleven of these tools — and there it is the **i386 acceptance compile**,
where `-Wno-int-conversion` is deliberate because the recovered sources are full of exactly that.
Swapping it there would have turned the byte-identity gate into a compile error. Only four tools
passed `-w` to a *probe*; the other seven build their probe command separately and were already
safe. ★ **Grep for the flag, then check what the flag belongs to.**

---


# ⚠⚠ CI HAD NOT RUN A SINGLE GATE IN WEEKS — 2026-09-02, found while closing out

**Every push had been red, and it was the FIRST step, so `Recover`, the LP64 pipeline, the i386
acceptance test, the product check and the whole standalone tier were SKIPPED.** A red CI nobody
can act on is a CI that runs nothing, and "the standalone tier runs on every push" had been false
for the entire LP64 effort.

★ **THE STEP REIMPLEMENTED A GATE INSTEAD OF CALLING IT.** `no-abs-paths` is a staged-file gate, so
the workflow inlined "its whole-tree equivalent" — a flat `grep -rInE '/home/[a-z]'`. It was not
equivalent, in two ways the real gate documents at length:

```
the real gate    .md/.txt: FENCED CODE BLOCKS ONLY. The record legitimately quotes paths that
                 no longer exist, and rewriting history to please a linter is not a fix.
                 Other people's homes are exempt — KARMA-ON-WASM.md quotes
                 `DW_AT_comp_dir: /home/icculus/projects/...` out of MathEngine's own DWARF.
the CI copy      everything, everywhere, including prose and including /home/icculus.
```

Four documentation lines, none of them a defect. ★★ **The gate now takes `--all` and CI calls it.
One definition.** ⚠ `git ls-files`, not a `find` walk, so an untracked scratch file cannot fail a run.

⚠⚠ **AND WITH THAT FIXED, THE PIPELINE FAILED FOR A SECOND, REAL REASON:**
`x86_64-w64-mingw32-gcc` is not on a GitHub runner, and `fix_baked_sizeof` died with a bare
`FileNotFoundError` out of `subprocess` that named the binary and nothing about why the pipeline
wanted it. It uses MinGW to measure **LLP64** sizes and pin a type against the shipped amd64 build —
`long` is 4 bytes there and 8 on Linux, so the two measurements *together* are what identify a
struct. The workflow installs it now.

★★★ **AND `win_elem_size` DOES NOT DEGRADE TO `None`, DELIBERATELY.** `None` already means "the
oracle cannot confirm this type" and **changes which repairs land**. Had a missing compiler also
returned `None`, a runner without MinGW would have quietly produced a **different tree** and every
gate downstream would have passed on it. That is this project's oldest failure mode — a zero from a
search that means nothing — so it exits with an actionable message instead. `ptrwidth_check` is
allowed to SKIP on a missing Android NDK; the difference is that **its result is not an input to a
repair**.

---


# ✅✅ THE KARMA PORT IS COMPLETE FOR UT2004 — 2026-09-02. READ THIS FIRST.

**Every code path UT2004 exercises is recovered, repaired and measured. Every target the game ships
on runs on the rebuilt physics. MathEngine's original object code can no longer be linked at all.**

```
web (wasm32)  ships, 55/55 browser suite      linux 32-bit  the drop-in, every original piece deleted
linux 64-bit  25-min match, 8/8 gametypes     windows x64   plays; physics == the 32-bit control
android arm64 23-min match on a device        android armv7 the same match, 32-bit slice

i386 acceptance   145 objects, 0 compile failures, 0 byte differences
run-standalone    12 passed, 0 failed
ktrace_gate       LP64 byte-identical to the 32-bit control (c31ed77b7323, K=1396),
                  identical across two runs of the same binary; win64 differs only at 1e-17
wasm artefact     sha256 6a380872…, the file the 55/55 suite passed on
```

★★ **HOW COMPLETION WAS DECIDED, because "we fixed everything we found" is not a criterion.** By
measuring which code the game ENTERS (`KD_CENSUS` + `-finstrument-functions`, two Onslaught
matches) and closing that set:

```
660 functions entered · 111 of 147 objects entered · 36 never entered
open defects in the entered set                              0
declined-but-unrepaired sites in the entered set             0
```

⚠⚠ **"COMPLETE FOR UT2004" IS PRECISE AND ITS BOUNDARY IS THE POINT.** This is a UT2004 physics
backend, not a validated general-purpose Karma SDK. Everything still open is BEYOND this game, and
is enumerated in `../STATUS-EXEC.md`:

1. **36 recovered objects the game never enters** — five constraint types it never instantiates,
   the XML asset writer, the profiler, debug draw, `MdtLOD`. They compile, they are byte-identical
   at i386, and **they have never executed**.
2. **`MdtLOD`'s two 64-bit defects** — a 4-byte read of an 8-byte field, and a cursor stepping the
   i386 element size. Unreachable only because `maxMatrixSize` is `0x7ffffffc`; a breakpoint fires
   zero times in a 235 s match. ★ `MdtWorldSetMaxMatrixSize` with a real bound makes both live.
3. **Three objects that do not compile** (`McduDebugDraw`, `MeASELoad`, `MeFGeometryFromMesh`) plus
   five with no usable dump. The engine's references are dead-stripped — the linked binary has no
   `MeASEObject*` symbol at all.
4. **The convex hull is a replacement, not a recovery** — 13 qhull members stood in for by
   `kd_convexhull.c`, correct for what UT2004 asks and not qhull.
5. Nine preludes carry `TODO`s; two census rows are closed as "near-miss" on a whole-function
   limitation the 2026-09-02 live-range guard could now revisit.

★ **Do not let any of those be read as "Karma is unfinished", and do not let "Karma is done" be
read as covering them.** The claim is exactly: *complete for UT2004.*

---


# ✅ BUCKET 2 IS CLOSED, AND THE INSTRUMENT IS AN EXECUTION CENSUS — 2026-09-02 (LATEST)

★ **"VISIBLE" WAS NOT "EXERCISED", AND CONFLATING THEM WOULD HAVE BOUGHT A LOT OF WORK.** The 328
declined sites became visible because `lp64_pipeline.sh` stopped piping every pass through
`head`/`tail` — the counts always existed, the per-site lists were cut. That says nothing whatever
about whether UT2004 runs the code. Measured instead of assumed, with `KD_CENSUS` +
`-finstrument-functions` over two Onslaught matches (`test-karma-1`, and `ONS-Torlan` with bots as
a spectator):

```
660 distinct recovered functions entered
111 of 147 recovered objects entered      36 never entered
```

⚠ `MdtLOD` is in the never-entered 36 — the independent confirmation of the reachability argument
that put its two LP64 defects out of scope. So is `CxSmallSort`, whose 3 census rows and 209
`SUSPECT` sites are the biggest single block in every report this project produces.

**THE TRIAGE, and it collapses:**

```
398  decline lines naming an object
368  …in objects the game ENTERS
262  …of those already carry a MEASURED verdict — "the field is N/M, not a pointer
     that grew" (260) or "already correct at LP64" (2). Not work by construction.
```

★★ **AND THE RESIDUAL LAYOUT EXPOSURE IS NOT EXPOSURE.** `layout_check` reports 105 `SUSPECT`
sites — its own header warns that "legitimate array indexing lives in the same column" — of which
**47 are in objects the game enters**. Every one was checked against the base's DECLARATION:

```
McdContact       22   McdContact *pMVar26;        indexed [1],[2],[3]
MstBridge         9   …                           MeAssetDBXMLInput_1_0  9
McdBatch          3   McdBatchContactPool *pMVar7;
MdtMainLoop       2   MdtKeaConstraints *pMVar3;   MdtPartition 1   McdPlaneIntersect 1
```

Every base is declared a pointer to **exactly the type it indexes**, so the stride is the
compiler's and is right at any pointer width. `McdPlaneIntersect`'s `pMVar6[1].mRefCtAndID` is the
same story arithmetically — 16 at i386 and 32 at LP64, which is where `McdCylinder::mR` is at both.

★ **SO THE EXERCISED OPEN-WORK SET IS EMPTY**, and the ktrace agrees from the other direction: it
is byte-identical to the 32-bit control over a match that enters `McdContact` and `McdBatch`
thousands of times. The 328 was a number about a log, not about the port.

⚠ **AND THE CENSUS TOOL HAD A SILENT MISPARSE, which is why this took two attempts.**
`census_report.py` recognised only `--objdir=DIR`, so the space-separated form ITS OWN DOCSTRING
teaches left the directory in the positional list, `binary = args[-1]` picked up the directory, and
the real binary was read as a census file. It fails with a `UnicodeDecodeError` inside
`load_counts`, which says nothing about the actual mistake. Fixed. **The form the docs teach was
the form that did not work.**

---


# ★★★ THE LAST UNTESTED TARGET IS TESTED, AND THE SECOND KARMA IS GONE — 2026-09-02

**READ THIS BLOCK FIRST.** Four changes, and the theme is that a gate you have to remember is not a
gate and a second implementation you no longer use is not a control.

**1 — WINDOWS x64 WITH KARMA RUNS, AND ITS PHYSICS IS THE CONTROL'S.** It had been "built, never
run" since it first compiled. It is not a smoke result:

```
ons_smoke   ONS-Torlan, 300 s, 0 faults, START MATCH reached
ktrace      test-karma-1, 40 frames, 600 body-rows, 15 bodies, K=1396 — the SAME K as Linux
            two runs of the binary: IDENTICAL to each other
            vs the 32-bit control: 8 rows of 600 differ, ONE body, ONE column
```

⚠ **AND "IT RAN 300 s WITH NO FAULT" WAS NOT ENOUGH, WHICH IS WHY THE TRACE IS THE ANSWER.** The
engine does not log per frame, so the smoke log stopped growing after precache and a hung run and a
playing run look identical. This project already recorded that mistake once, on an Android device
where a 13-minute screenshot was pixel-identical to the one before it.

★ **THE EIGHT DIFFERING ROWS ARE libm, MEASURED, NOT ASSUMED.** `ONSRV0`'s `qx` is
`6.12303177e-17` under mingw and `6.12323426e-17` under glibc — `cos(pi/2)` in the last digits —
for frames 1–7 while the body is at REST, and one `vx` at `-3.16e-18` on frame 8. From frame 9 the
body moves and every column agrees to the last digit for the remaining 32 frames. **It does not
amplify; it disappears.** Positions are byte-identical throughout.
★★ Windows x64 is **LLP64** — `long` is 4 bytes where Linux's is 8, pointers are 8 on both — so it
is the only target exercising that combination, and it now does.

**2 — THE WINDOWS TARGET GOES THROUGH THE SAME HARNESSES, NOT NEW ONES.** `ons_smoke.sh` and
`ktrace_run.sh` take a `.exe` and run it under wine; the match URL, the pass criterion and the
checks are shared. ⚠ Two traps are handled where they are produced, not where they are read: the
trace path must be a `Z:\` Windows path or the file lands inside the wine prefix and the harness
reports "no trace" for a run that worked, and the Windows CRT writes **CRLF**, which alone makes
every line differ and reads exactly like a total divergence. There is now a `windows64` preset —
the build directory had been configured by hand, which is a large part of why "never run" survived
so long: there was nothing to re-run.

**3 — ★★ `ktrace_gate.sh`: THE ONLY GATE THAT HAS EVER CAUGHT ANYTHING NOW RUNS.** `run-ut2004.sh`
PRINTS a runbook — it says so in its own header — so the trajectory comparison was a paragraph you
had to read, remember and type correctly three times before every commit. Everything in
`run-standalone.sh` is per-object, and `145/145 · 0 byte differences` has been green for a crash,
an uncompilable branch, a doubled stride and a heap under-allocation. The gate asserts four things,
each of which has been the real failure at least once: the trace exists, it has contact rows (a
hover bike in free fall agrees with itself perfectly), it matches the control byte for byte, and
**it matches ITSELF across two runs** — non-determinism is this project's signature and a single
run structurally cannot see it.

**4 — `BUILD_KARMA_REF` IS REMOVED FROM `engine-ut2004`.** It linked MathEngine's prebuilt i386
archives as a second implementation of the same API: four presets, a mutual-exclusion
`FATAL_ERROR`, a `-legacykarma` binary suffix, a 40-line link block and `KarmaGlibcCompat.c`. It
existed to be the A/B reference while the recovery was unproven. ★ **That comparison is not lost —
it is where it belongs and it is stronger there**: `test/standalone/difftest_pair.sh` and
`substitute_test.sh` link the SDK archives THIS repository vendors, per object, needing no engine
at all. What the engine kept was a pointer-width control (`/tmp/kd_b32_sse`, the same recovered
sources at 32-bit), which is the variable that actually matters.
⚠ Checked before removing rather than after: `dropin_gap.py` needed a Karma build and its message
named the deleted presets. Measured against `build-native`: 134 recovered members in the closure —
the tool's own definition of a real one. Its message and `cold_triage.py`'s now say so.

**AND TWO THINGS THE AUDIT FOUND IN THE GATES THEMSELVES:**

⚠⚠ **`lp64_pipeline.sh` WAS HIDING ~300 DECLINED SITES.** Every pass was piped into `head`/`tail`
to keep the log readable, and what those filters cut is the per-site decline list. `McdBatch`'s
three `elementTable` reads sat in it for two sessions; finding out *why* they declined took a
separate manual run. Full output now always goes to `/tmp/kd_passes.log` and each pass prints its
decline COUNT, so a number that moves is visible without opening it.

⚠⚠ **`stack_shift.sh` DOCUMENTED ITS OWN TRAP AND STILL WALKED INTO IT.** Its headline result —
"the LP64 physics depends on the contents of the stack" — was ASLR, the correction was written into
the header, and the harness was left unchanged, so it could produce the same wrong answer the same
way. It now pins `setarch --addr-no-randomize` itself. **Documenting a trap is not closing it.**

★ **AND `ab_lod.sh` + `scene_ragdoll_lod.c` ARE RETIRED**, on the scope rule rather than a fault:
`MdtLODLastPartition` is guarded by `maxMatrixSize = 0x7ffffffc` and a breakpoint fires zero times
in a 235 s match — the engine links that code and never enters it. The harness was `-m32`, so it
could not see the two LP64 defects that function does contain; those are now recorded OUT OF SCOPE
rather than open, which empties the open-defect list.

```
i386 145/145 · 0 byte differences · lp64_pipeline EXIT=0 · run-standalone 12/12
ktrace_gate LP64 vs control : self-consistent, BYTE-IDENTICAL (c31ed77b7323, K=1396)
ktrace_gate win64 vs control: self-consistent, differs only at the 1e-17 floor
wasm 6a380872… unchanged after the engine change · sources byte-identical
```

---


# ★★★ THE QUARANTINE IS EMPTY, AND IT WAS HIDING A LIVE HEAP OVERRUN IN TWO OTHER FILES

**2026-09-02 (LATEST). READ THIS BLOCK FIRST.**

`IxSphereTriList.c` had been excluded from `fix_typeid_dispatch` since the ktrace caught it making
the LP64 build non-deterministic. **The quarantine was treating a symptom.** Run with it lifted, the
pass makes TWELVE edits in that file and **SIX ARE WRONG, IN TWO CLASSES — AND NEITHER CLASS IS
SPECIFIC TO THAT FILE, SO BOTH WERE LATENT EVERYWHERE.**

**A — THE BASE HAD BEEN REASSIGNED AWAY FROM THE GEOMETRY.**

```
pvVar21 = McdModelGetGeometry(p->model1);        /* a geometry */
pvVar21 = McdModelGetTransformPtr(p->model1);    /* …and now a 4x4 MATRIX */
local_13c = (float *)((int)pvVar21 + 0x30);      /* byte 48 of the MATRIX */
```

The pass typed it `McdTriangleList` and re-spelled byte 48 as `triangleListGenerator`. ⚠ The earlier
write-up called this *"a displacement match is not a type match"*. That is the symptom. **The cause
is that `pvVar21` is not a geometry at all at that point** — `+0x30` is `mTM[3][0]`, the
translation, and the site reads it as exactly the float it is. `evidence()` is WHOLE-FUNCTION and
Ghidra reuses one local for several unrelated things; nothing was asking whether the base still
*held* a geometry at the site. It is the same limitation `census-verdicts.md` already names for
`MdtPartition` 143 and `keaDebug` 665, and here it was not a near-miss.

**B — THE BASE WAS NOT A GEOMETRY AT ALL. IT WAS A STACK ARRAY.**

```
int aiStackY_180 [5 * (int)(sizeof(void *) / 4)];
*(MeI16 **)((int)aiStackY_180 + 0x10) = &dims;   ->  … + offsetof(McdSphere, mRadius)
```

`OFFSITE` matched it and the whole-function dispatcher supplied `McdSphere`, so byte 16 became a
field that is at **32** at LP64 — moving an ARGUMENT WORD to a different slot. Three sites, and
nobody had named this class before.

★★★ **AND B IS THE "PIPELINE HAZARD" ITSELF — WHICH WAS NOT WHAT THIS PROJECT THOUGHT IT WAS.**
The recorded theory was "a later pass accepts its edits ALL-OR-NOTHING PER FILE, fails byte-identity
on its bundle and drops the whole thing". **Measured: NOT ONE PASS DECLINED ANYTHING.**
`fix_word_indexed_struct` reported `24 site(s) rewritten, 0 declined`. What actually happened is
smaller and much easier to miss:

```
fix_index_layout writes   (*(McdGeometryID *)((char *)trilistgeom + OFFSETOF(McdTriangleList, list))) = alloca(...)
fix_typeid_dispatch writes ((McdTriangleList *)trilistgeom)->list                                     = alloca(...)
```

Same statement, same evidence, same repair — **two spellings**, and `fix_baked_sizeof`'s
field-typed-alloca rule knew only the first. Let the earlier pass type the file and the regex stops
matching, the size stays `0x18`, and **a regex that stops matching has nothing to report.** The
repair therefore depended on WHICH EARLIER PASS GOT THERE FIRST, which is not a property anything
downstream can see. `ALLOCA_INTO_MEMBER` now matches the second spelling too.

★★★ **AND THAT SPELLING GAP WAS COSTING TWO FILES THAT WERE NOT QUARANTINED AT ALL.** Both were
shipping with the triangle list allocated at **half** the size the generator fills:

```
IxBoxTriList.c        alloca(n * 0x18)  ->  alloca(n * sizeof(*(McdUserTriangle *)0))
IxSphylPrimitives.c   alloca(n * 0x18)  ->  alloca(n * sizeof(*(McdUserTriangle *)0))
                      and 3 triangle cursor strides: 0x18 -> sizeof, 0x60 -> 4 * sizeof
```

`sizeof(McdUserTriangle)` is 24 at i386 and **48** at LP64. Box-vs-TriangleList is every vehicle on
level geometry; `McdSphylTriangleListIntersect` is where a ragdoll capsule meets the world. The
quarantine had been protecting the one file where the offsetof spelling happened to survive, while
the same defect sat unremarked in the two beside it.

⚠ **THE GUARDS ARE POSITIVE DISQUALIFICATIONS, NOT TASTE.** `base_disqualified()` declines only two
shapes it can read and knows are wrong — a base *declared as an array*, and a base whose last
assignment before the site is a call the oracle headers declare returns a non-geometry pointer.
Anything unrecognised passes, so they cannot quietly delete a repair that was working. Measured:
71 → 65 repairs, and **the only notes that disappear are the six wrong ones**.

```
i386 acceptance 145/145 · 0 byte differences · lp64_pipeline EXIT=0 · run-standalone 12/12
LP64 ktrace vs the SSE-32 control: c31ed77b7323, K=1396, 3 of 3 runs
wasm 6a380872… unchanged — sizeof(void *) is 4 on wasm32, so the rewritten sizes fold back
fix_typeid_dispatch: ZERO "geometry base" declines; the 40 remaining are all the
  BASE[k].FIELD value shape, and the six that survive to the output are sites whose
  i386 index arithmetic SCALES — measured: g[1].prev is 20/40 and McdAggregate::elementCount
  is 20/40; pMVar6[1].mRefCtAndID is 16/32 and McdCylinder::mR is 16/32
```

---


# ✅ McdInteractions 104 — THE ORACLE DECLINED; THE HEADER ANSWERED. 2026-09-02 (LATER STILL).

★★ **THE ONE SITE THIS PROJECT HAD WRITTEN OFF AS UNRESOLVABLE IS RESOLVED, AND THE EVIDENCE WAS
NEVER IN A BINARY.**

```
undefined4 *puVar4;
puVar4 = McdFrameworkGetInteractions(frame, t1, t2);
if ((code *)*puVar4 != (code *)0x0)                  <- FOUR bytes
    (**(MeBool (**)(McdModelPair *))(puVar4))(p);    <- the SAME word, at EIGHT
```

`McdFrame.h` declares `McdInteractions *MEAPI McdFrameworkGetInteractions(...)`, and `McdCTypes.h`
puts `McdHelloFn helloFn` at offset 0 of that struct. It is 4 bytes at i386 and 8 at LP64, so the
null test reads half of a pointer the call one line down reads whole.

⚠⚠ **WHY THE amd64 BUILD COULD NOT SAY SO, AND WHY THAT WAS NOT A DEAD END.** The previous block
recorded this "unresolved" because the shipped `McdHello` uses **both** `mov (%rax),%rax` and
`mov (%rax),%eax` at displacement 0. Both are correct: the four-byte one is
`((...->mGeometry))->mRefCtAndID`, `McdGeometry`'s first member, a genuine `MeU32` at offset 0 of a
**different object**. ★ **A DISPLACEMENT IS NOT AN OBJECT, AND THE DISASSEMBLY HAS NO WAY TO SAY
WHOSE.** The declaration does. The oracle is one evidence source, not the only one, and "the oracle
declines" is not the same claim as "there is no evidence".

**Rule F** in `fix_narrow_loads` is that source: a narrow local assigned from a call whose oracle
header declares a `T *` return, with the same 4-at-i386 / 8-at-LP64 measurement every other rule
here uses, and the guard that `V` still holds what the call returned (one assignment, no `++`).
Rules A/B are structurally blind — `(code *)*puVar4` dereferences a VARIABLE, so their `*(T *)`
pattern cannot match and the site is counted as "a field or a plain variable"; C and E need an
offsetof, and **offset zero has no offsetof in it**.

⚠ It is SELF-CHECKED both ways. The header walk asserts two known declarations before it is
believed, and the proposed first-member name is CONFIRMED by measuring its offset at both widths, so
a mis-parse declines rather than naming the wrong field. The corpus has three candidates and the
measurement disposes of the other two by itself: `McdGjkNextAvailablePoint` returns `McdGjkPoint *`
whose first member is an `MeVector3` (12/12), and `MdtContactGroupGetGenerator` returns `void *`,
which has no first member to name.

```
i386 acceptance 145/145 · 0 byte differences · run-standalone 12/12
LP64 ktrace vs the SSE-32 control: c31ed77b7323, K=1396, 3 of 3 runs
wasm 6a380872… unchanged
```

---


# ✅ THREE FABRICATED-SLOT SITES — 2026-09-02 (LATER STILL). THE RULE WAS ALREADY RIGHT.

★ **`MdtLOD` 224, `MdtLOD` 517 AND `IxCylinderTriList` 148 ARE ALL ONE RULE'S BLIND SPOTS, NOT
THREE PROBLEMS.** `fix_frame_slots`' slot-member rule — "a frame slot's MEMBER holding a pointer,
given its own `kd_iptr` local" — already had the right idea and the right guards. It missed two of
these on SPELLING and half-applied the third.

**1 — the name.** Ghidra calls a fabricated stack object `auStack_78` when it models it as an array
and `local_6c` when it models it as a struct, and the pattern only knew the first spelling.
`MdtLODLastPartition`'s `local_6c` is an `MdtLODPartitionData` whose `rowCount` holds
`(kd_iptr)(ppMVar18 + 1)` — a stack ADDRESS in a four-byte field named for a count — and is then
dereferenced as `*(MdtBaseConstraint **)`. It is not the real array of that type; `pdataArray`, a
separate `alloca`, is. ⚠ The name is not what makes the rewrite safe and the comment now says so:
the object must not escape, the member must measure FOUR BYTES AT BOTH WIDTHS, and it must be used
as an ADDRESS — which is a thing no genuine `int` field is ever used as. **Measured over the corpus,
broadening the name adds exactly ONE group.**

**2 — the deref with no arithmetic on it.** The use-pattern wanted `*(T *)(NAME.M + k)`, so it could
not see `*(MdtBaseConstraint **)local_6c.rowCount`: there is no `(` in it. One extra spelling, and —
measured — exactly one extra member in the corpus, that one.

**3 — ★★ THE PROMOTION WAS ONLY EVER HALF-APPLIED, AND `IxCylinderTriList` IS THE RULE'S OWN WORKED
EXAMPLE.** It has been shipping like this since the rule landed:

```
kd_iptr kd_slot_MStack_26c_flags;                            <- widened, correct
kd_slot_MStack_26c_flags = (McdTriangleFlags)result->normal; <- FOUR bytes
*(float *)(kd_slot_MStack_26c_flags + 4) = ...               <- reads the wide slot
```

`McdTriangleFlags` is an **enum**: four bytes at both widths. The storage was widened and the value
was still cut in half on the way in. Every gate but the trace is blind to it — at i386 an enum *is*
four bytes and the object is byte-identical. The test is the CAST'S WIDTH, not a guess at the
source: a cast that measures 4/4 provably cannot carry an LP64 pointer, and the slot was promoted
precisely because something puts one there.

⚠ **`MdtLOD` 517 IS NOT A DEFECT AND THE FUNCTION AROUND IT STILL HAS TWO.**
`local_6c.conArray = (MdtBaseConstraint **)local_6c.bodyCount` is a byte cursor carried in a POINTER
field and read straight back — a WIDENING, and the eight-byte slot round-trips it unchanged. But
`MdtLODLastPartition` also does this, and **nothing in the census can see either**:

```
*(int *)((kd_iptr)&pdataArray->bodyArray + cur)   bodyArray is 4 at i386 and 8 at LP64 — truncated
local_6c.bodyCount = (int)(local_6c.bodyCount + 0x14)
                                                  0x14 is sizeof(MdtLODPartitionData) at i386
                                                  and HALF of it at LP64 (40)
```

Neither truncates a cast, so neither is a diagnostic. They are OPEN, with a named reason: the cursor
is a struct MEMBER used as an addend rather than as a base, so the slot rule does not reach it and
`fix_element_stride` has no plain local to key on. The LOD partition path is not exercised by
`test-karma-1`, which is why the trace is silent about them too.

```
i386 acceptance 145/145 · 0 byte differences · lp64_pipeline EXIT=0 · run-standalone 12/12
LP64 ktrace vs the SSE-32 control: c31ed77b7323, K=1396, 3 of 3 runs
wasm 6a380872… unchanged
```

---


# ✅ McdBatch's THREE ELEMENT-TABLE READS ARE CLOSED — 2026-09-02 (LATER). ONE REP.

★ **THE SITE DID NOT NEED A NEW RULE, IT NEEDED A SPELLING THE REST OF THE PIPELINE CAN READ.**
`fix_typeid_dispatch` had already proved the base: it types `pvVar8` as `McdAggregate` in
`McdBatchFlattenAggregate` and repairs `+0x18` to `elementCountMax` in the same function. `+0x10` —
`elementTable` — declined, three times, with **"no spelling reproduced the i386 object (a width
change, not an offset change)"**. That decline is accurate about both offered spellings and wrong
about the conclusion: naming the member changes the expression's type, gcc schedules the load
differently and the object stops matching, so a POINTER field can never take either of them.

The third rep is `fix_literal_offsets`' own output text, which is byte-identical **by construction**
(the offsetof folds to the literal it replaces; nothing's type changes) and which every downstream
pass keys on:

```
((int)pvVar8 + ((int)((char *)&((McdAggregate *)0)->elementTable - (char *)0)))
```

★★ **AND IT CASCADES — ONE EDIT REPAIRED THE WHOLE WALK, INCLUDING TWO DEFECTS NOBODY HAD LISTED.**
Naming `elementTable` lets `fix_literal_offsets`' chain resolve `+0x40` as
`McdAggregateElement::mGeometry`, `fix_narrow_loads` rule E measure both fields as 4/8 and widen
both loads, and `fix_element_stride` recognise `0x44` as the element size:

```
before   *(int *)(*(int *)((int)pvVar8 + 0x10) + 0x40 + local_70)     four bytes, offset 16
         local_70 = local_70 + 0x44                                   68 — i386's stride
after    *(kd_iptr *)(*(kd_iptr *)((kd_iptr)pvVar8 + OFF(McdAggregate, elementTable))
                      + OFF(McdAggregateElement, mGeometry) + local_70)
         local_70 = local_70 + (int)sizeof(McdAggregateElement)
amd64    mov 0x20(%rcx),%rcx           elementTable, EIGHT
         cmpq $0x0,0x40(%rcx,%rax,1)   mGeometry,    EIGHT
         mov 0x40(%rcx,%rax,1),%rax    and again, EIGHT
         imul $0x48,%rax,%rax          stride 72, NOT 68
         mov 0x2c(%rax),%eax           elementCountMax, FOUR — already right
```

Every line of the repair is confirmed instruction-for-instruction by the shipped 64-bit build.

⚠ **THE REP IS LAST IN THE LIST DELIBERATELY.** It re-spells the ADDRESS and leaves the narrow load
in place, so on a field that does not grow it would take a site away from the two tighter spellings
for no gain. Being last means it only ever sees what already declined — measured: the corpus diff
for this change is **`McdBatch.c` and nothing else**, and the other 39 declines (all of them the
`BASE[k].FIELD` shape, which is a value not an address) are untouched.

```
i386 acceptance 145/145 · 0 byte differences · lp64_pipeline EXIT=0 · run-standalone 12/12
LP64 ktrace vs the SSE-32 control: c31ed77b7323, K=1396, 3 of 3 runs
wasm SDLLaunch.wasm sha256 6a380872… — UNCHANGED, so ufront 2.48's 55/55 carries by hash
```

---


# ⚠⚠ THE CENSUS, TRIAGED — 2026-09-02 (LATE NIGHT). READ WITH THE BLOCK BELOW.

★ **THE 30 ARE NOT 30 BUGS, AND SAYING SO PRECISELY IS OVERDUE.** Every census entry is one of
three aarch64 CLANG DIAGNOSTICS (`-Wint-to-pointer-cast`, `-Wpointer-to-int-cast`,
`-Wvoid-pointer-to-int-cast`). None of them is a measured divergence: the LP64 ktrace is
byte-identical to the SSE-32 control over 40 frames **with all 30 present**.

```
provably harmless   ~24   int->pointer is a WIDENING and cannot truncate (CxSmallSort 3,
                          keaLCPSolver, IxConvexTriList, McdPlaneIntersect, MdtConstraint);
                          float bits in the low four bytes on a little-endian target
                          (MeFAsset, McdContact); the identity at offset 0, measured
                          (MdtPartition); a char value and a loop bound (MeXMLParser 4);
                          printf's return in a reused local (keaDebug 2)
real truncations      ~6   McdAggregate 486 · MstModelDynamics 150 · McdInteractions 104 ·
                          MdtLOD 224/517 · IxCylinderTriList 148
```

★★★ **TWO ARE NOW CONFIRMED AGAINST THE SHIPPED 64-BIT BUILD, WITH THE DISASSEMBLY:**

```
McdAggregateGetMassProperties   mov 0x20(%rcx),%rcx          elementTable, 8 bytes
                                mov 0x40(%rcx,%rax,1),%rax   mGeometry -> %rax = EIGHT
   ours: puVar1 = (undefined4 *)(...);  (void *)*puVar1      FOUR — truncates a geometry ptr

transferContactGroups           mov (%rax),%rax              model1 at 0, EIGHT
                                mov 0x8(%rax),%rax           model2 at 8, eight
   ours: otherModel = (McdModelID)*piVar4;  piVar4 is int *  FOUR — truncates a model ptr
```

⚠⚠ **AND THE SECOND ONE EXPOSES A FLAW IN THIS PROJECT'S OWN RULE.** `fix_setter_typed_slot`
clause 5 — "the member must actually MOVE" — is about OFFSETS, and it is why `*piVar4` was left
alone and written up as correct: `model1` is byte 0 at both widths. **The offset does not move and
the WIDTH does.** A field at a fixed offset can still need a wider load, and no rule here was
asking that question. The oracle is what asked it.

⚠ `McdHello` is UNRESOLVED rather than confirmed: the amd64 build uses BOTH `mov (%rax),%rax` and
`mov (%rax),%eax` at that displacement, so the oracle declines to say which this site is.
`MdtLOD` 224/517 and `IxCylinderTriList` 148 are not yet examined.

★ **THE CENSUS IS ALSO THE WRONG SCOREBOARD**, and this session is the proof: the hover bike's box
extents, `McdBatchFlattenAggregate`, `IxBoxTriList`'s slot walk and the `generator` slot were all
real defects and all produced **ZERO** census diagnostics, because nothing is truncated. The
instrument that tracks correctness is the ktrace against the 32-bit control.

---

# ⚠⚠ OPEN ITEMS — 2026-09-02 (NIGHT). READ THIS BLOCK FIRST.

★★★★★ **THE SDK SHIPS A 64-BIT BUILD OF THESE SOURCES AND THIS PROJECT HAD NEVER ASKED IT
ANYTHING.** `decomp/tools/amd64_oracle.py` existed and its API was referenced by
`fix_index_layout.oracle_confirm` — which had been **dead for months**, because that call sat
behind an `except Exception` and the module it wanted was never importable in that context. It is
live now, and it answers the one question `CLAUDE.md` says i386 byte-identity structurally cannot:
**which byte at 64-bit, and how wide the load.**

```
McdBoxMaximumPointNew   ours   *(float *)((kd_iptr)pvVar4 + 0x10)      i386 16/20/24
                        amd64  mulss 0x20 / 0x24 / 0x28                LP64 32/36/40
McdAggregate            amd64  mov 0x2c(%rax),%eax   elementCountMax, FOUR bytes
                        amd64  mov 0x20(%rcx),%rcx   elementTable,    EIGHT bytes
```

`fix_typeid_dispatch` gained it as evidence source (5), plus (0) "the file already casts this base"
and an `if`-dispatcher that tracks the ARGUMENT POSITION. **8 files repaired, i386 145/145,
run-standalone 12/12, stack_shift PASS, and the LP64 ktrace is byte-identical to the SSE-32 control
on 3 of 3 runs (md5 c31ed77b7323, K=1396).** The wasm artefact is `6a380872…` for the fourth time —
unchanged — so ufront 2.48's 55/55 carries by hash.

1. ✅ **`McdBoxMaximumPointNew` IS CLOSED, AND IT IS THE PROOF THE ORACLE WORKS.** It has no caller
   in the corpus and no enclosing type-id branch, so every rule in this pass declined it and the
   previous block recorded it as unrepairable-for-want-of-evidence. The shipped amd64 build simply
   *says* the answer. ⚠ `McdNull`, `McdBox` and `McdCylinder` all put three floats at 16/20/24 and
   all move them to 32/36/40, so several candidates fit; the ADDRESS is not in doubt and only the
   spelling is, and the tie-break is the oracle's own mangled symbol.

2. ⚠⚠⚠ **AND THE ORACLE ALMOST SHIPPED THREE REGRESSIONS. THE ktrace IS WHAT CAUGHT ALL THREE,
   AND `145/145 · 0 byte differences` WAS GREEN FOR EVERY ONE OF THEM.**

   - **A crash in `McdAggregateCreate`.** `reps` spelling (c),
     `*(unsigned int *)&x->elementTable`, reads FOUR bytes — byte-identical at i386 where a pointer
     *is* four bytes, and a truncation at LP64. It had been safe only because nothing had ever made
     it reachable on a POINTER field. ★ Now offered only for a field measured at four bytes at
     **both** widths.
   - **An uncompilable LP64 branch that passed the acceptance gate.** A `#if __SIZEOF_POINTER__ == 4`
     fallback keeps the ORIGINAL text on the i386 side, so byte-identity passes **by construction**
     while the `#else` branch is whatever was proposed — here
     `((McdTriangleList *)t)->list)->mRefCtAndID`, a member that does not exist. ★ Every accepted
     edit is now compiled at `-m64` as well, and that fallback is **gone from this pass**: it is
     line-based, C is not, and it produced an EMPTY i386 branch on a statement spanning lines.
   - **A heap under-allocation, from a pass that never touched the line.**
     `alloca(n * sizeof(*(McdUserTriangle *)0))` came out `n * 0x18` — 24, which is i386's and
     HALF of LP64's. ★★ **This pass does not write that line.** Editing the file at all made a
     LATER pass, which accepts its edits ALL-OR-NOTHING PER FILE, fail byte-identity on its bundle
     and drop the whole thing, taking its good `sizeof` repair with it.

   ★★ **THE GENERAL LESSON: AN EARLY PASS'S EXTRA EDIT CAN SILENTLY DELETE A LATER PASS'S
   REPAIRS.** Nothing reports it. The only instrument that saw any of this is the trace against the
   32-bit control, and the failure signature was the one this project already knows —
   **non-determinism**: two runs of one binary giving md5 a0d45750bf40 (K=1933) and 766866acdb8a
   (K=1351) against the control's c31ed77b7323 (K=1396).

3. ⚠ **`IxSphereTriList.c` IS QUARANTINED IN THIS PASS, WITH THE MEASUREMENT IN THE SOURCE.** It
   carries both of the last two faults above. Bisected file by file: the other eight are
   byte-identical to the control twice over, and adding this one alone reinstates the
   non-determinism. Its second fault also shows a rule limit worth naming — a **displacement match
   is not a TYPE match**: `(float *)(p + 0x30)` is byte 48, which is
   `McdTriangleList::triangleListGenerator`, and the site dereferences it as a float while the
   field is a function pointer. Fixing the pipeline hazard properly means making that later pass's
   acceptance per-EDIT rather than per-FILE.

4. ✅ **THE CENSUS IS BACK TO 30 AND THE TEN NEW SITES ARE CLASSIFIED, NOT EXCUSED.** The repairs
   raised it 30 → 40 because they emit
   `(*(unsigned int *)&((McdCylinder *)g)->mSphereRadius) = KD_FBITS(...)`, which is
   `fbits-to-4byte` with the destination written as a named field rather than `*(MeU32 *)`. The
   rule now recognises that spelling **and measures the field at both widths** rather than
   trusting it.

5. ⚠ **STILL OPEN — 30 census sites and 3 geometry-offset sites**, unchanged in kind from the
   block below: `McdBatch`'s three `elementTable` reads need the LOAD WIDTH changed (the oracle
   says eight bytes; `fix_narrow_loads`' ground), and `IxSphereTriList`'s three are quarantined
   above. ★ Of the 30, the oracle can now speak for **every** file involved — all 21 have an
   amd64 object — so the remaining work is per-site verdicts, not a search for evidence.

---

# ⚠⚠ OPEN ITEMS — 2026-09-02 (LATE). READ THIS BLOCK FIRST.

★★★ **THE CENSUS'S TWO NAMED REAL DEFECTS ARE REPAIRED, AND THE TWO DOC-VS-CODE GAPS ARE CLOSED.**
The block below closed the hover bike; this one closes the list it left behind.

```
truncation census   UNEXPLAINED 38 -> 30      i386 acceptance 145/145
geometry-offset class: 8 known-unrepaired -> 6, and the 6 have named reasons
run-standalone 12/12 · lp64_pipeline PASS · stack_shift PASS
LP64 ktrace still BYTE-IDENTICAL to the SSE-32 control, 3/3 runs (md5 c31ed77b7323)
```

1. ✅ **`IxBoxTriList` — A POINTER PARKED IN A FABRICATED STACK AGGREGATE.** Ghidra models unrelated
   stack slots as one `McdGeometry MStack_24c;` and then walks whatever each slot holds through
   *that* struct's members. `MStack_24c.next` holds `result->normal`:

   ```
   McdGeometry   i386  prev 4   next  8        LP64  prev 8   next 16
   ```

   so `->prev`/`->next` are `normal[1]`/`normal[2]` at i386 and `normal[2]`/**off the end of a
   three-float vector** at LP64 — written EIGHT bytes wide, because the lvalue is pointer-typed.
   Box-vs-TriangleList is every vehicle on level geometry. New pass
   `fix_slot_pointer_walk.py`, 2 sites, i386 byte-identical.

   ★ **AND ITS SIBLING SLOT IS NOT A DEFECT, WHICH IS WHY THE RULE MEASURES.** `MStack_24c.frame`
   is walked the same way, and `McdFramework::geometryRegisteredCount` is byte 4 and `firstModel`
   byte 8 at **both** widths. Rewriting those would have turned two correct statements into
   expressions that merely agree at i386 — `fix_member_base_walk`'s lesson, applied before it cost
   anything this time.

2. ✅ **`MstModelDynamics` / `MstUtils` — A `void *` SLOT WHOSE TYPE ONLY ITS SETTER KNOWS.**
   `MdtContactGroup::generator` is declared `void *`, so no accessor can type it. The evidence is
   the single call that stores into it: `MdtContactGroupSetGenerator(pMVar5, pair)` in `MstUtils.c`,
   inside `createContactGroup(MdtWorldID w, McdModelPairID pair)`.

   ```
   McdModelPair   i386  model1 0  model2 4  …  responseData 24
                  LP64  model1 0  model2 8  …  responseData 48
   ```

   So `piVar4[1]` was the **high half of `model1`**, not `model2`, and `c->generator + 0x18` was
   `request` rather than `responseData`. ★ The first means `McdModelSetBody` silently dropped every
   contact group whose **second** model was the one being re-parented. New pass
   `fix_setter_typed_slot.py`, 3 sites, and it typed a second slot on the way
   (`MeXMLInput::userdata` is an `MeAssetDBXMLInput *`).

   ⚠ **ONE OF THE THREE NEEDED A WIDTH GUARD, AND THAT IS A MEASUREMENT.** No spelling of
   `(McdModelID)piVar4[1] != pMVar1` reproduces the i386 object — member, address, `&`, and operand
   swap were all tried — because the i386 original genuinely performs a **four**-byte load where
   LP64 needs an **eight**-byte one. `fix_block_copy`'s precedent applies: the i386 text is kept
   verbatim under `#if __SIZEOF_POINTER__ == 4`. ★ That is stronger than an argument about the web
   build — `__SIZEOF_POINTER__` is 4 on wasm32 too, so the shipped artefact keeps the original text
   **by construction**.

3. ✅ **`fix_callback_context` NEVER SAW THE COMMONEST CONTEXT SHAPE.** Its registration rule
   required the context argument to be a bare identifier, so
   `MdtBodyForAllConstraints(pMVar1, transferContactGroups, &bp)` — a **stack struct passed by
   address**, which is how most of them are written — was not merely unrepaired, it was never
   reported. With `&VAR` admitted, `transferContactGroups` types its `ccbdata` as `BodyData` and
   takes 10 edits; the pass goes 0 → 50 corpus-wide.

   ```
   BodyData   i386  oldBody 0  newBody 4  model 8  space 12
              LP64  oldBody 0  newBody 8  model 16 space 24
   ```

4. ✅ **THE TWO DOC-VS-CODE GAPS ARE CLOSED — both promised a measurement and implemented a
   pattern match.**

   - **`int-return`** claimed "a function whose recovered prototype returns a non-pointer" and was a
     hardcoded list of eleven names. It now reads the prototype — the file's own prelude first, then
     the SDK headers, stripping `MEAPI`. ⚠ An unresolvable callee stays UNEXPLAINED; `None` is not
     "benign". ★ **And the class's OTHER half — "and nothing dereferences it" — was never checked at
     all.** It is now, with a measured exception: `&VAR->M` where `M` is at offset 0 at both widths
     is the IDENTITY, not a dereference (`MdtPartition`'s `&pMVar9->left`).
   - **`count-to-id`** claimed "a named field whose size is 4 at both widths" and was a regex that
     could not even parse a dotted path, so `->mHull.numFace` never matched. It now resolves the
     destination and asks the compiler for `sizeof` at both widths.

   ⚠ **THE CAST SPELLING WAS SILENTLY GATING THE LOOKUP.** While the rule was a name list,
   restricting `CALL_RHS` to `(void|char|int|…) *` was harmless; once the verdict came from the
   prototype it suppressed it — which is what kept
   `ppMVar7 = (MdtBody **)MdtKeaMemoryRequired(...)` open while `MdtKea.h` declared it `int MEAPI`.

   ★ **AND THE NEAR-MISSES ARE PRINTED NOW.** Three sites are a rule away from benign and say so
   inline (`keaDebug`'s `piVar15` is `printf`'s return here and a real `int *` sixty lines down —
   Ghidra reuses one name for two live ranges, and a whole-function rule cannot separate them).
   A number with reasons attached is triage; a bare 30 is not.

5. **STILL OPEN — 30, and none of them is known to be a defect.** `MdtPartition` 4 and `keaDebug` 2
   are the near-misses above. `MeXMLParser` 4 are a character value and a loop bound in `char *`.
   `MstModelDynamics` 150 is `*piVar4` = `model1`, which is byte 0 at **both** widths — correct, and
   deliberately left alone by the "only rewrite what moves" rule. The rest —
   `CxSmallSort` 3, `IxConvexTriList` 2, `IxCylinderTriList` 2, `MdtLOD` 2, `McdAggregate`,
   `McdContact`, `McdInteractions`, `McdPlaneIntersect`, `MdtConstraint`, `MeFAsset`, `MePool`,
   `keaLCPSolver`, `keaMatrix_tester` 2 — still need a verdict each, one at a time.

6. ✅ **`McdBatch` — THE AGGREGATE'S ELEMENT TABLE AND LOOP BOUND, AT i386 OFFSETS.** The `if`
   dispatcher is a dispatcher too, and the instance is not always the first argument:

   ```
   bVar3 = (byte)ins1_00->mGeometry->mRefCtAndID;
   if (bVar3 == 8) { … kd_McdBatchFlattenAggregate(context, 0, ins1_00, ins2_00, …); }

   McdAggregate  i386  elementTable 16  elementCount 20  elementCountMax 24
                 LP64  elementTable 32  elementCount 40  elementCountMax 44
   ```

   so `+0x10` and `+0x18` were `McdGeometry`'s `next` and `frame` **pointers** at LP64 — an element
   table and a loop bound taken out of two addresses. `fix_typeid_dispatch` grew an `if`-dispatcher
   rule that tracks the ARGUMENT POSITION and maps it to the callee's parameter; **2 of the 5 sites
   repaired** (the `elementCountMax` loop bound), i386 byte-identical.

   ⚠⚠ **THE OTHER 3 ARE STILL OPEN AND NEED A DIFFERENT REPAIR.** `*(int *)(pvVar8 + 0x10)` reads a
   POINTER four bytes wide; fixing the offset alone is not enough, the LOAD WIDTH has to change and
   the value then feeds `*(int *)(<that> + 0x40 + cursor)`. That is `fix_narrow_loads`' territory,
   not an address re-spelling, and no spelling of it reproduces the i386 object — the same wall as
   `piVar4[1]`. ★ The partial repair is strictly less wrong, not more: the loop bound was a
   pointer's low half and is now the real count.

   ⚠ **AND SELF-RECURSION IS EXCLUDED FROM THE "no other caller" TEST BY ASSUMPTION, NOT
   MEASUREMENT.** `McdBatchFlattenAggregate` calls itself through INVERTED guards (`if (bVar5 != 8)`
   with the work in the complement) that the pass deliberately does not read. What is relied on
   instead: the callee dereferences the element table unconditionally, so a non-aggregate reaching
   it would already break the i386 build, which runs. That is empirical and it is stated in the
   pass's docstring rather than buried.

7. ⚠ **STILL OPEN IN THE GEOMETRY-OFFSET CLASS: 3 + 3.** `McdBoxMaximumPointNew`'s three box reads
   (nothing in the corpus calls it and no branch encloses it — it is dead here, and a name-based
   rule was deliberately not invented), and `McdBatch`'s three `elementTable` reads above.

---

# ⚠⚠ OPEN ITEMS — 2026-09-02 (EVENING). READ THIS BLOCK FIRST.

★★★★★ **THE HOVER BIKE IS FIXED, AND THE LP64 TRACE IS NOW BYTE-IDENTICAL TO THE 32-BIT
CONTROL.** Not "behaviourally identical at a tolerance" — the same file, md5 `c31ed77b7323`, on
the SSE-32 build and on three consecutive ASLR-on LP64 runs.

```
SSE-32 control            md5 c31ed77b7323   K=1396      15/15 bodies, STATE and CONTACTS
LP64 + repair, runs 1-3   md5 c31ed77b7323   K=1396      40 frames, test-karma-1, Onslaught
i386 acceptance 145/145 · lp64_pipeline PASS · run-standalone 12/12 · stack_shift PASS
web E2E 55/55, 45.0m, on serve-web SDLLaunch.wasm sha256 6a380872… (ufront 2.48)
```

⚠ **THE WEB HALF IS STAMPED, AND IT NEEDED AN IDLE MACHINE.** Two E2E runs failed the file-browser
spec on a 15 s UI timeout while this session was compiling the engine and re-running the pipeline
on the same box; the third, with the machine idle, is 55/55. Do not run the browser suite and a
build at the same time and then reason about the result.

1. ★★★ **THE DEFECT WAS A CONCRETE GEOMETRY'S OWN FIELDS READ AT i386 OFFSETS — and it is a
   class, not a site.** `offsetof`, measured at both widths rather than argued:

   ```
   McdGeometry   i386 sizeof 16                LP64 sizeof 32
   McdBox.mR     i386 16 / 20 / 24             LP64 32 / 36 / 40
   ```

   `McdGjkMaximumPoint`'s Box arm reads `fVar10 = *(float *)((kd_iptr)pvVar9 + 0x10);`, so **at
   LP64 the box's half-extents come out of `McdGeometry`'s `next` and `frame` pointers.**

   ★ **That is why the build was not merely wrong but not the same twice.** `mR[1]` lands on a
   pointer's **high half** — a tiny denormal that changes with the heap layout. `McdBoxGetSlice`
   carries the same defect spelled `pMVar5[1].prev` / `.next`, and `.next` resolves to LP64 offset
   **48 — past the end of a 48-byte `McdBox`**. Box-vs-ConvexMesh is the only pair in the map that
   reaches either function, which is exactly why one body of fifteen misbehaved and fourteen did
   not.

2. ⚠⚠⚠ **"THE PHYSICS DEPENDS ON THE CONTENTS OF THE STACK" WAS WRONG, AND `stack_shift.sh` WAS
   MEASURING ASLR.** The previous block made stack-dependence a headline finding and a new gate.
   The gate is useful; its stated mechanism was not the one operating.

   ```
   ASLR OFF, environment padded 0 / 4 KB / 20 KB / 64 KB    4 of 4 IDENTICAL
   ASLR ON,  no padding at all, same binary, 4 runs         flips between TWO outcomes
   ```

   The environment size was never the variable — it was a proxy that moved addresses. ★ **And the
   two outcomes are why "frame 9" was frame 9 in one session and frame 1 in the next**: every
   measurement this project took of that body was one toss of a coin, including the `-KTRACECONTACTS`
   run the last block built its headline on. The *kind* of finding (a discrete contact difference)
   survived; the frame number never meant anything.

   ⚠⚠ **AND THE RECORDED MISTAKE REPEATED INSIDE THE HOUR.** `-ftrivial-auto-var-init=zero` and
   `=pattern` produced **byte-identical traces**, which reads cleanly as "no uninitialised
   automatic variable is consumed" — and it was one run each, both landing on the same side of the
   coin. Four repeat runs showed *both* builds flipping between *the same two hashes*.
   **ONE SAMPLE THAT AGREES IS SILENCE, NOT EVIDENCE** — and knowing the rule is not the same as
   applying it.

   ★ The method that actually worked: **`setarch --addr-no-randomize` makes the LP64 build
   deterministic**, which turns a coin toss into a repeatable measurement. Every native A/B in this
   project should be taken under it.

3. ✅ **THE REPAIR IS IN THE GENERATOR, AND IT FOUND MORE THAN IT WAS AIMED AT.**
   `fix_typeid_dispatch.py` gains a second **site shape** and two more **evidence sources**:

   - **the baked-offset site** — `*(T *)((kd_iptr)BASE + K)`. ⚠ `fix_literal_offsets` matches this
     exactly and declines it: the base is a `void *` from an accessor, and its "which struct do all
     this file's offsets land on" inference is ambiguous ({0x10,0x14,0x18} fits dozens). The
     missing ingredient was never the pattern — it was the type.
   - **the type id through an INSTANCE** — `b = McdGeometryInstanceGetGeometry(ins)` beside
     `v = (byte)ins->mGeometry->mRefCtAndID`. ⚠ The existing `TYPEVAR` cannot see that: its
     `(\w+)->mRefCtAndID` captures `mGeometry`, a *field* name, so the site's base never matched
     and every such arm declined silently.
   - **a file-local DISPATCHER** — `switch((char)ins->mGeometry->mRefCtAndID)` whose `case '\x02':`
     calls `kd_McdBoxGetSlice(ins,...)`. The callee's `ins` *is* a box because that is the only way
     control reaches it. ⚠ Any caller of the same name outside a case arm disqualifies it; one
     unguarded caller makes the whole claim false.

   **18 sites repaired, every one i386 byte-identical — including 11 in `McdCylinderGetSlice`**
   that nothing had ever looked at. The repair is an **address re-spelling**, never a member read:
   `fix_callback_context` measured that naming two members of one object lets gcc schedule the
   loads differently and the i386 object stops matching.

   ⚠ **STILL OPEN, AND REPORTED RATHER THAN SKIPPED**: the three box reads in
   `McdBoxMaximumPointNew`, and **five more of the same shape in `McdBatch.c`**. Nothing in the
   corpus calls `McdBoxMaximumPointNew` and no branch encloses it, so there is no evidence and the
   pass declines — deliberately, rather than inventing a name-based rule. ★ Those eight sites are
   *visible* now: the pass reports "geometry base X: no type-id evidence" instead of skipping
   silently, which is how this class stayed invisible for three sessions. `McdBatch`'s are the next
   thing to look at, and a cross-file dispatcher rule is what would resolve them.

4. **WHAT THE PREVIOUS BLOCK GOT RIGHT, AND SHOULD BE KEPT.** The `-KTRACECONTACTS` instrument and
   `ktrace_contacts.py` are what turned "the trajectories differ" into "one width generates a
   contact the other does not", and that framing is what made the geometry offsets worth looking
   at. `KD_IXPROBE` localised it to one interaction out of 733. Both stay.

   ⚠ `ktrace_contacts.py --body NAME` crashed with a `TypeError`: the parser only accepts
   `--body=NAME`, and the space-separated form its own docstring documents became an ignored
   positional. Fixed, because a tool that silently compares *all* bodies when asked for one is
   worse than a tool that crashes.

5. **STILL OPEN, UNCHANGED FROM THE BLOCK BELOW** — the truncation census (item 6 there):
   `IxBoxTriList` 2 and `MstModelDynamics` 3 both have evidence gathered and are REAL; then
   `CxSmallSort` 3, `IxCylinderTriList` 148, `MdtLOD` 2, `McdAggregate`, `McdInteractions`,
   `MePool`, `keaLCPSolver`, `keaMatrix_tester` 2. Plus the two doc-vs-code gaps, `count-to-id` and
   `int-return`, which promise a measurement and implement a regex.

---

# ⚠⚠ OPEN ITEMS — 2026-09-02 (SUPERSEDED by the block above; kept for its measurements)

> ★ Items 1 and 2 of this block are the ones the evening block corrects: frame 9 is **fixed**, and
> the "stack dependence" it reports was **ASLR**. The measurements are real; the mechanism named
> for them was not. Item 3's two repairs stand and remain byte-identical.

★★★ **THE HOVER BIKE IS NOW A LOCATED DEFECT RATHER THAN A NUMBER, AND THERE IS A SECOND ONE
UNDERNEATH IT THAT NOTHING IN THIS PROJECT COULD PREVIOUSLY SEE.** Two generator repairs landed,
both i386-byte-identical, 145/145 and `lp64_pipeline.sh` PASS. **Neither of them fixes frame 9, and
this block says so in the same breath as reporting them, because the last five sessions each began
by believing a repair on the right code path was the repair.**

```
1  frame 9 is a DISCRETE difference, not arithmetic   ktrace_contacts.py, new
       ONSHoverBike3 vs StaticMeshActor2, Box vs ConvexMesh, McdGjkCgIntersect
       32-bit  touch=1 n=3        64-bit  touch=0 n=0        inputs BIT-IDENTICAL
2  LP64 physics DEPENDS ON THE STACK                  stack_shift.sh, new
       32-bit  15/15 bit-identical at four env sizes
       LP64    ONSHoverBike3 moves; the other fourteen bit-identical
3  Windows x64 BUILDS AND PLAYS                       2651 frames, then a Karma fault
4  libsamplerate fragility REMOVED                    no /tmp, no root, in-tree
```

1. ★★ **FRAME 9 IS A CONTACT THAT ONE WIDTH GENERATES AND THE OTHER DOES NOT — MEASURED, NOT
   INFERRED.** The named open item from the previous block asked for contacts per body per frame at
   both widths. The engine now has `-KTRACECONTACTS` (`C` rows = groups/contacts per body,
   `K` rows = each contact's position, normal, penetration) and `ktrace_contacts.py` reads them.
   It answered on the first run:

   ```
   frame 8   32-bit groups=0 contacts=0     64-bit groups=0 contacts=0
   frame 9   32-bit groups=1 contacts=3     64-bit groups=0 contacts=0    <- the defect
             world  n=(0.00195408,-0.707112,0.707099) pen=0   x3, one 45° face
   ```

   ★ **And the 1.06 this file has quoted for two days is those contacts' y-impulse**: at frame 9 the
   32-bit bike takes `vy = -1.06071818` and the 64-bit one stays at `vy = 0`. Not a float floor, not
   a tolerance verdict — an impulse that one build applies and the other does not.

   **Localised to one interaction and no further, with the engine ruled out.** A sequence probe on
   `KIntersect` (every nearfield pair, its geometry types, `touch` and `contactCount`) is
   **identical for 733 lines** and first differs at exactly this pair:

   ```
   -  IX ONSHoverBike3(t2) StaticMeshActor2(t7) touch=1 n=3      (32-bit)
   +  IX ONSHoverBike3(t2) StaticMeshActor2(t7) touch=0 n=0      (LP64)
   ```

   `t2` is Box and `t7` is ConvexMesh, so the function is `McdGjkCgIntersect` — and this is the
   **only** Box-vs-ConvexMesh pair in the map (29 calls, 5 of which touch at 32-bit and 0 at LP64).
   The engine's own two contact-group paths, repulsor and wheel, log **identical sequences at both
   widths**, and the triangle-list generator returns `ntri=0` for this body on both. So the wrong
   answer is computed inside the recovered GJK, from inputs that are bit-identical up to it.

2. ⚠⚠ **THE LP64 BUILD'S PHYSICS DEPENDS ON THE CONTENTS OF THE STACK, AND THE 32-BIT BUILD'S DOES
   NOT.** Run the same binary with 20 KB more environment — nothing else changed — and:

   ```
   32-bit (SSE)   15 of 15 bodies BIT-IDENTICAL, at four environment sizes
   LP64           ONSHoverBike3 diverges; the other fourteen BIT-IDENTICAL
   ```

   ★ **No instrument this project had could see this.** The i386 acceptance test compiles the same
   text at 32-bit, where the read is in range and the object is byte-identical. `ktrace` against a
   control reports only *that* the widths differ, which reads as arithmetic. And **ASan is blind to
   it by construction** — it reports out-of-bounds and use-after-free, not reads of uninitialised
   memory; it ran the failing binary for fifteen frames and reported nothing. `stack_shift.sh` is
   the gate that can, and it belongs in the standing set.

   ⚠⚠ **AND THE FIRST ATTRIBUTION FROM IT WAS WRONG, IN THIS PROJECT'S OWN RECORDED WAY.** A build
   with `-ftrivial-auto-var-init=zero` on **C only** PASSED, which pointed straight at an
   uninitialised local in the recovery — the engine is C++ and would have been untouched. That was
   one run. The same binary FAILED the same test half an hour later, and swapping **all 146** Karma
   objects from that build into the plain one still failed. **A single passing run is silence, not
   evidence**; the harness now samples four environment sizes and requires all of them to agree.
   What is established is the measurement, not the attribution: something on the physics path reads
   memory it did not write, it is one body, and it is not present at 32-bit.

3. ✅ **TWO GENERATOR REPAIRS, AND NEITHER IS THE FRAME-9 CAUSE.**

   **(a) `fix_typeid_dispatch.py` (NEW) — GJK's convex-mesh margin.** `fix_derived_fields` declines
   a **polymorphic** function because its per-file type inference has no answer there:
   `McdGjkMaximumPoint.c  4 site(s): 38 concrete type(s) fit [16, 44]`. But `McdGjkFatness` branches
   on the type id and the source therefore *states* the type. Reading the branch instead of
   inferring:

   ```
   McdConvexMesh   i386   mHull 16   mFatness 44   mBSRadius 48   mBSCenter 52
                   LP64   mHull 32   mFatness 80   mBSRadius 84   mBSCenter 88
   pMVar3[2].frame ->     i386 byte 44 = mFatness      LP64 byte 88 = mBSCenter[0]
   ```

   GJK was shrinking every convex mesh by a bounding-sphere coordinate. Verified in the artefact:
   `cmpb $0x7` → `add $0x50,%rax`. ⚠⚠ **AND IT DOES NOT MOVE FRAME 9.** On this map the hull's
   fatness and its bounding-sphere centre X are both ≈ 0, so the wrong read returns the right
   number. It was found on exactly the right code path, in exactly the right function, and it is a
   different defect. **Bisect before believing — five for five now.**

   **(b) `fix_narrow_pointers` — a local whose address escapes to a callee that writes it narrow.**

   ```c
   int start;                                             /* the RAW recovery */
   McdConvexMeshMaximumPointLocal(conv,norm,0,dp,&start); /* int *outIndex — FOUR bytes */
   MeSetAdd(&set,(void *)start);                          /* the cast rule A keyed on */
   pMVar14 = pMVar3 + (kd_iptr)pvVar9;                    /* index a vertex array by the key */
   ```

   Rule A widened `int` to `kd_iptr` on the strength of the cast, but the only thing that *writes*
   `start` is the callee, and it writes four bytes. At LP64 the top half is stack garbage and the
   set key carries it. ★ **This is the Windows x64 crash, digit for digit**: `EXCEPTION_ACCESS_
   VIOLATION`, *"Tried to READ address 0xffffffff"*, in `McdConvexMeshPlaneCut`
   (`McdPlaneIntersect.c:213`) — which is the line above. The pass now resolves the callee's
   parameter type and declines; blast radius 39 rule-A widenings → 37. A static sweep for the same
   shape across the corpus finds **0 remaining**.

4. ✅ **WINDOWS x64 IS BUILT AND PLAYS A MATCH — THE LAST UNTESTED TARGET.** ⚠ The artefact this
   file previously called "the Windows 64-bit binary, built with Karma, never run" was **PE32
   i386**; there was no x64 build. There is now (`build-windows64`, `MINGW_TARGET_ARCH=x86_64`,
   `UT_ALLOW_64BIT=ON`, `USE_KARMA_DECOMP=ON`), and getting it to compile took three engine fixes,
   **none of which is about pointer width in the way it first reads**:

   - **`PTRINT` was four bytes with eight-byte pointers.** MinGW targets **LLP64**, where `long` is
     4 and a pointer is 8 — the one data model this tree had never built for. `<windows.h>`'s
     `DWORD` is `unsigned long` too, so PTRINT and DWORD became the *same type* and `UnArc.cpp`
     failed with *"redefinition of `operator<<(FArchive&, PTRINT&)`"*, which says nothing about
     width. ⚠ Widening it to `uintptr_t` everywhere is the obvious fix and would have **broken web
     and i386 Linux**, where `uintptr_t` IS `unsigned int` IS `DWORD`. Only LLP64 moves.
   - **`UT_MSVC_NO_MMX`** — three inner loops were guarded on `_WIN64` when the real question is
     *"is this MSVC?"*. MSVC's x64 compiler dropped the MMX intrinsics; GCC did not. MinGW defines
     `_WIN64` and is GCC, so it took MSVC's branch and failed on `m128i_u32` while the helper the
     other branch needs had been `#ifdef`'d away by the same test.
   - **the crash handler printed 32-bit addresses.** `%08x` truncated the image base, so the base
     read `0x40000000` where the PE's is `0x140000000`, and every rva it printed symbolised to
     `?? ??:0`. Seven candidate frames, seven nothings.

   **The run, and frame advance is verified in the DATA, not the log:** ONS-Torlan, Onslaught, 6
   bots, spectator, `-OPENGLRENDERER`, `-FIXEDFPS=30 -KTRACE`. **2651 physics frames** — 88 s of
   simulated time — with Manta, Hover Bike, PRV and RV all moving between frames 1000 and 2600, and
   66481 contact rows. Then the fault in item 3(b). ⚠ **`-OPENGLRENDERER` is not optional**: Windows
   has no GLES and the `-GL4ESRENDERER` default produces a crash that reads exactly like a physics
   bug (`proven.txt` records it producing a confident wrong conclusion in both directions at once).

5. ✅ **`-L/tmp/kd_lib64` IS GONE.** SDL2 finds the *architecture-independent* `samplerate.h` from
   `libsamplerate0-dev:i386`, appends a bare `-lsamplerate`, and the 64-bit link dies with
   `cannot find -lsamplerate` — a message that names nothing. The workaround was a hand-made symlink
   in a directory that does not survive a reboot. `ut_provide_samplerate_linker_name()` in the
   engine's `CMakeLists.txt` now probes with the compiler, and provides the linker name from the
   runtime SONAME inside the build tree — no root, no apt, nothing outside `${CMAKE_BINARY_DIR}`.
   If the runtime library is missing too it disables SDL's use of it and says which package to
   install. Verified on a fresh configure with no `-L` anywhere.

6. **THE TRUNCATION CENSUS — 85 / 38 OPEN (was 83 / 44), AND THE TRIAGE FOUND THE WINDOWS CRASH.** ⚠ The number is
   still a bound on nothing (`MePoolx` was the vehicle crash and produces zero diagnostics), but
   working through it was not academic: **`McdPlaneIntersect` is the largest single object on the
   list — 16 sites, declined by every pass — and it is where Windows x64 died.** Verdicts so far,
   with the reason rather than a label:

   ⚠ **The total went UP, 83 → 85, and that is the `start` repair working**: restoring
   `int start;` restores the diagnostics that the wrong widening had silenced. A census that only
   ever falls is measuring the wrong thing.

   **Two new MECHANICAL classes, so the verdicts live in the tool and not in this paragraph**
   (`ptrwidth_classify.py`, 44 → 38 open):

   - **`fbits-in-local`** (7: `McdBox` 4, `McdCylinder` 3) — `(Ptr)KD_FBITS(float)` into a BARE
     LOCAL whose every other use is `*(float *)&VAR`. An `int`→pointer cast **widens** and cannot
     truncate; `KD_FBITS` returns `unsigned int`, so the bits sit in the low four bytes, which is
     where `*(float *)&` looks on a little-endian target — and every target here is little-endian.
   - **`int-in-local`** — the same shape with an integer instead of a float. ★ The rule asks the
     DIAGNOSTIC which direction it is (`-Wint-to-pointer-cast` is a widening) rather than
     inspecting the right-hand side for things that look like addresses; the first version tested
     for `&`, `->` and `[` and rejected the commonest shape of the class, where `->` is a member
     *read*.

   ⚠⚠ **AND BOTH RULES DELIBERATELY LET `IxBoxTriList` THROUGH.** It uses the very same `KD_FBITS`
   macro and IS a defect, so the "every use" test is what separates them: a local that is
   dereferenced, indexed through, or handed to a call as a pointer does not qualify. Verified as a
   unit test on both sites.

   - **benign, still classified by hand**: `MeFAsset` 1 and `McdContact` 1 (same `fbits` shape but
     into a struct-slot member, which the rule does not cover); `MdtPartition` 4 — integers in
     pointer locals, and the one use that looks like a dereference, `(kd_iptr)&pMVar9->left`, is
     the **identity**: `left` is `MeDictNode`'s FIRST member, measured, so the offset is 0 at every
     width. `MeXMLParser` 4 are a character value and a loop bound carried in `char *`.
     `McdConvexMesh` 4 are `int`→ID→`int` round trips into 4-byte members — the existing
     `count-to-id` class, which does not match because the destination is a DOTTED path
     (`->mHull.numFace`) and whose rule is a regex rather than the size check its docstring claims.
     `MdtWorld` 2 are `MdtKeaMemoryRequired`, a size-returning call parked in a pointer local —
     `int-return`, whose rule is a hardcoded name list rather than the prototype lookup its
     docstring claims. ★ **Those last two are doc-vs-code gaps worth closing**: both classes
     promise a measurement and implement a pattern match.
   - ★ **REAL, and still open**: `IxBoxTriList` 2 — `MStack_24c.next` holds `result->normal`
     (a `MeReal *`) and `->prev`/`->next` are `normal[1]`/`normal[2]` at i386 but byte 8 and byte
     **16** at LP64, written eight bytes wide, off the end of a three-float vector. On the
     Box-vs-TriangleList path, i.e. every vehicle on level geometry.
   - ★ **REAL, and still open**: `MstModelDynamics` 3 — `transferContactGroups` reads the contact
     group's generator as `int *`, so `*piVar4` and `piVar4[1]` are a truncated `model1` and the
     wrong field at LP64; and its `ccbdata` is a `BodyData *` read at i386 offsets (`+4`, `+8`,
     `+0xc` are `newBody`/`model`/`space` here and `oldBody`-high/`newBody`/`newBody`-high there).
     Reachable: `McdModelSetBody` is called from `KarmaSupport.cpp` and `KSkeletal.cpp`.
   - **not yet resolved**: `CxSmallSort` 3, `IxCylinderTriList` 2, `MdtLOD` 2, `McdAggregate` 1,
     `McdInteractions` 1, `MdtConstraint` 1, `MePool` 1, `keaLCPSolver` 1, `keaMatrix_tester` 2.
     ⚠ `IxCylinderTriList` 296 was checked and IS benign — `triangleData` is a union used as a byte
     OFFSET cursor seeded from `(void *)0x0`, so `.tag` holds the whole value — which is the kind of
     answer the other nine still need, one at a time.

---

# OPEN ITEMS — 2026-09-01 (SUPERSEDED by the block above; kept for its measurements)

> ⚠ Items 4 and 6 of this block are the ones the 2026-09-02 block acts on: the hover bike
> is now located rather than open-ended, and the truncation census has verdicts. Item 3's
> "the Windows 64-bit binary is built with Karma and has never been run" was **wrong** —
> that artefact was PE32 i386 and no x64 build existed. There is one now.

★★★ **THE x86-64 SWEEP IS 8 OF 8, WITH NO KARMA FRAME IN IT.** The named open item from the
previous block is closed, and closing it uncovered five more, each of which was the next crash.
See the entry below. ⚠ **The four "engine UI" failures this block reported for most of the day
were a poisoned run-tree ini in the harness — see item 1**; with the viewport pinned they are
gone.

```
DM-Rankin  DM-DE-Ironic  CTF-FaceClassic  BR-Anubis
ONS-Torlan  ONS-Primeval  VCTF-BE-Dystopia  AS-Convoy
    8 of 8, 150 s each, 0 signals, viewport=1280x720
```

1. ✅ **THE SWEEP IS 8 OF 8, AND THE "ENGINE UI BUG" WAS MY OWN POISONED RUN TREE.** ⚠⚠ This item
   said three different things before it was right, and the first two are worth keeping as the
   lesson: *"the engine's 2D UI under Xvfb"*, then *"not Xvfb — renderer-independent,
   display-independent, width-independent, intermittent"*. Both were descriptions of a symptom
   nobody had found the cause of, and **the cause was in the harness, not the engine**:

   ```
   /tmp/kd_run64/System/UT2004.ini   [SDL2Drv.SDL2Client]
       WindowedViewportX=2
       WindowedViewportY=28          <- and /tmp/kd_runkt had 2x1
   ```

   ★ **The engine WRITES the viewport back on exit**, so one run that came up with a degenerate
   window poisoned every run after it, and the value drifted (`2x1` → `2x28`) as it fed on itself.
   Every native measurement I took today was reading it.

   **The two crash families are both consequences of a 2-pixel-wide window, and both are ordinary
   engine code behaving correctly on absurd input:**

   - `UGUITabControl::PreDraw` `SIGFPE` — `UnGUI.cpp`, `ExtraPerButton = … (BorderOffsets[0] +
     BorderOffsets[2]) / Count`. `BorderOffsets` is `INT` and `Count` is the buttons-placed-in-this-row
     counter, so this is an **integer** divide — `idivl -0x8c(%rbp)` in the disassembly. At a
     RowWidth of 2 **no tab fits in a row**, the row is flushed with `Count == 0`, and the divide
     traps. ★ Not a float exception, so nothing Karma computes can reach it.
   - `FCanvasVertex` after `REALLOC FAILED: NewSize=2554592016` — 2.55 GB, and
     `2554592016 / 24 == 106441334` exactly, i.e. 106 M `FCanvasVertex` of 24 bytes each appended to
     `FCanvasUtil::Vertices` by `DrawTile`.

   **Re-measured with `WindowedViewportX/Y` pinned to 1280×720, and the whole class is gone:**

   ```
   DM-Rankin  DM-DE-Ironic  CTF-FaceClassic  BR-Anubis
   ONS-Torlan  ONS-Primeval  VCTF-BE-Dystopia  AS-Convoy
       8 of 8, 150 s each, 0 signals, viewport=1280x720
   ```

   ⚠ **`sweep64.sh` now re-pins the ini before every map**, because the engine will write it back
   again on the next degenerate exit. ★ And this is why the 32-bit control looked like it
   "confirmed" an engine bug: both binaries read the *same poisoned ini*. **A control that shares
   the defect with the thing it is controlling is not a control.**

2. **KARMA IS NOW THE DEFAULT ON EVERY TARGET, INCLUDING ANDROID** (engine-ut2004, 2026-09-01).
   `Android/app/build.gradle` used to force `-DUSE_KARMA_DECOMP=OFF` unless you passed
   `-PwithKarma`, so every ordinary APK shipped with **no vehicles and no ragdolls**. It is
   `-PnoKarma` now, and that is the opt-OUT. The stale *"Android at 64-bit still crashes with Karma
   on"* notes in `CMakeLists.txt` and `BUILD.md` are corrected with the measurements below.

3. **x86_64 IS IN THE APK AND HAS STILL NEVER BEEN RUN.** ✅ arm64 is measured (23 minutes) and
   ✅ **armeabi-v7a is too** — `adb install --abi armeabi-v7a` puts the 32-bit slice on the same
   OnePlus 6 (`primaryCpuAbi=armeabi-v7a`), and it played the same spectator ONS-Dria match for
   **508 s, 0 signals, frame advance verified**. ★ That is the attribution control: arm64 is not
   passing because 64-bit is lenient — **both widths play**.

4. ⚠⚠ **`ONSHoverBike3` DIVERGES AT FRAME 9 AND IT IS NOT THE FLOAT FLOOR — THIS IS THE ONE REAL
   OPEN DEFECT LEFT.** `ktrace` has produced two comparisons: `test-karma-1` (8 bodies) is a MATCH,
   and `ONS-Torlan` (15 bodies, five hover bikes, an RV, a Scorpion) is `1 MISMATCH`. This file
   first called that MISMATCH a tolerance verdict; **that was tested and disproven** — see the
   entry below. With a 32-bit engine built `-mfpmath=sse` so both sides use the same FP model,
   14 of 15 bodies are **bit-identical over all 89 frames** and `ONSHoverBike3` is bit-identical
   for 8 frames and then steps by **1.06**. Exact agreement followed by a step change of order one
   is not arithmetic. ⚠ It is also **not** `IxConvexLineSegment` (repaired below; the trace is
   bit-for-bit unchanged). ★ **Next measurement: contacts per body per frame at both widths.**
   `-KTRACE` records bodies only, so the engine needs a hook it does not have.

5. **WHAT A "TRUNCATION" IS, BECAUSE THE NUMBER GETS QUOTED WITHOUT IT.** It is one of exactly
   three clang diagnostics — `-Wint-to-pointer-cast`, `-Wpointer-to-int-cast`,
   `-Wvoid-pointer-to-int-cast` — raised when the recovered sources are compiled **for aarch64**.
   The recovery puns pointers through integer slots constantly, because Ghidra recovers a stack
   slot as `undefined4` and the code stores a pointer in it. At 32-bit pointer width that is
   lossless; at 64-bit it drops the top half.

   ★ **So it is a 64-bit-only concern, and armv7 measures 0** — the same sources through the same
   compiler at 32-bit pointer width are clean, which is what makes the arm64 number mean anything.
   Every shipping target (wasm32, i686, armv7, i386 Windows) is unaffected by construction.

   ⚠ **"UNEXPLAINED" DOES NOT MEAN "CRASHES".** It means `ptrwidth_classify.py` has four named
   benign classes and 48 sites fit none of them, so it cannot certify them either way. It is a
   **static** count, not a crash list — e.g. `MdtPartition`'s 4 are `int -> MeDictNode * -> int`
   round trips through a reused local, value-preserving at both widths.

   ⚠⚠ **AND IT IS A BOUND ON NOTHING.** `MePoolx` *was* the vehicle crash this session and produces
   **zero** of these diagnostics, because nothing there is truncated and no cast is narrowed. A
   clean census is a statement about one shape of one class. **Playing the game is the stronger
   evidence, and that is why the long runs below are the headline and this number is not.**

6. **THE TRUNCATION CENSUS IS 83 / 44 OPEN** (was 91 / 52 this morning): the `MStack_26c.flags`
   repair took `IxCylinderTriList` — the worst single object, 6 of 6 — off the list, and the
   accessor-typed repairs took `IxConvexLineSegment` (3 of 3) and `MdtWorld` (3 of 3) with it. ⚠ **But that
   number is not a measure of how much is left.** `MePoolx` was the vehicle crash and is on NEITHER
   list: nothing there is truncated and no cast is narrowed. `ptrwidth_classify` counts one shape of
   one class. Worst remaining: `McdBox` 4, `McdConvexMesh` 4, `MdtPartition` 4, `MeXMLParser` 4,
   `CxSmallSort` 3, `IxConvexLineSegment` 3.

7. ✅ **THE WEB IS 55/55 AND AS-Convoy BOOTS** — `yarn e2e --target ut2004`, 55 passed, 0 failed,
   44.9 m, and `PROBE_MAP=AS-Convoy` reaches `Bringing Level AS-Convoy.myLevel up for play` and
   runs the full 150 s window with 0 abort / 0 `GetFontSizeIndex`. Recorded in the monorepo,
   `docs/migration/STATE.md` 2.46. ⚠ The AS-Convoy verdict is a BOOT, not a match.

8. ⚠ **THE WEB ARTEFACT CHANGED — BUT NOT BECAUSE OF KARMA.** Every Karma repair in this session
   is still wasm32-**byte-identical** (both of the last two were compiled at wasm32 before and
   after and compared). What moved `SDLLaunch.wasm` from `12d70e6c…` to `26f3411e…` is the
   **engine-side viewport clamp** in `SDL2Drv/Src/SDL2Viewport.cpp`, which is compiled into the web
   build like any other engine file. That earns a re-stamp on its own account.

9. **THE ORIGINAL WEB ENGINE ARTEFACT CLAIM, FOR THE KARMA HALF.**
   `targets/ut2004/file-manifest.json` was regenerated against the tree as it now is and verified
   entry by entry: **6167 entries, 0 missing, 0 size mismatches**, 174 files on disk correctly
   excluded (executables, logs, user `.ini`s). And `SDLLaunch.wasm` is **byte-identical** through
   all six repairs — `sha256 12d70e6c…` before and after, measured under **clang**. So the browser
   suite tests the manifest fix, not a new engine.

---


★★★ **NEWEST: 2026-09-01 — THE x86-64 SWEEP HAS NO KARMA FRAME LEFT IN IT, AND arm64 PLAYS AN
ONSLAUGHT MATCH FOR AS LONG AS IT IS LEFT RUNNING.** The named open item —
`McdSphylTriangleListIntersect` → `GenerateTriangleContact`, 6 of 8 gametypes and the device at
140 s — is closed. Closing it uncovered five more, each of which was the next crash, and all six
are repaired. **Every remaining sweep failure reproduces identically on the shipping 32-bit
build.**

```
ALL EIGHT GAMETYPES          150 s each, 0 signals, viewport=1280x720
   DM-Rankin  DM-DE-Ironic  CTF-FaceClassic  BR-Anubis
   ONS-Torlan  ONS-Primeval  VCTF-BE-Dystopia  AS-Convoy
arm64 device   ONS-Dria Onslaught, bots + vehicles + ragdolls, spectator
               140 s  ->  1397 s (23 MINUTES), 0 signals, still running
armv7 device   the SAME match on the 32-bit slice: 508 s, 0 signals
linux x86-64   ONS-Torlan Onslaught, 1500 s (25 MINUTES), 0 signals, 0 Critical
               Error, 0 REALLOC FAILED — as a SPECTATOR *and* as a PLAYER
ktrace         i386 vs LP64, 200 frames, 8 bodies:  rest 8/8  sleep 8/8  MATCH
web            yarn e2e --target ut2004: 55 passed, 0 failed, 44.9m
```

★★ **"START A MATCH AND LEAVE IT RUNNING" IS THE CRITERION, AND THREE OF THE FOUR TARGETS MEET
IT.** Android arm64 23 min, Android armv7 8.5 min, Linux x86-64 25 min — all Onslaught, all with
vehicles and ragdolls, all 0 signals. ⚠ **The Windows 64-bit binary is built with Karma and has
still never been run.**

★ **AND THE LINUX RUN IS CLEAN AS A PLAYER TOO, WHICH IT WAS NOT AN HOUR EARLIER.** The first
attempt died at **17 m 45 s** with `SIGFPE` in `UGUITabControl::PreDraw` ← `PreDrawControls` ←
`UGameEngine::Draw` ← `USDL2Viewport::Repaint`, zero Karma frames — and that was the poisoned
viewport of item 1, not the GUI's fault. Re-run with the ini pinned: **1500 s, 0 signals,
0 Critical Error, 0 REALLOC FAILED**, player-controlled. So the spectator flag is a convenience on
Linux, not a requirement; on the *device* it is still what stops the mid-game map GUI pausing the
level, which is a different problem.

★★ **arm64 PLAYS FOR AS LONG AS IT IS LEFT RUNNING — 1397 s, 0 signals, frame advance verified
every 60 s.** ⚠⚠ **AND THE FIRST ATTEMPT AT THAT NUMBER WAS WRONG IN THIS PROJECT'S OWN RECORDED
WAY.** A player run reached "9+ minutes signal-free" and the screenshot at 13 minutes was
**pixel-identical** to the one before it: the player had died, the Onslaught map GUI had opened,
and `ULevel::Tick` guards Karma with `IsPaused()`. The log kept growing the whole time. **HUD
output is not evidence the level is running** — `test/README.md` says so about `ktrace_run.sh`, and
it is just as true of a device run. The measurement above is a **spectator** (`?SpectatorOnly=1`,
so nothing can open that GUI) with a two-screenshot frame-advance check at every sample.

★★ **AND `ktrace` HAS FINALLY COMPARED THE TWO WIDTHS — the first time this project has had a
64-bit-vs-32-bit trajectory at all.** `test-karma-1`, no bots, 200 frames, 8 bodies, **100 %
overlap**:

```
7 of 8 bodies never differ by more than 0.0001 in position or orientation
KBox_Light   first differs at frame 82;  rest Z  0.884 (i386) vs 0.879 (LP64)
ktrace_score  rest 8/8  sleep 8/8  gone 0  ->  MATCH
```

★★★ **AND A SECOND ktrace, ON ONS-Torlan WITH VEHICLES — 15 bodies INCLUDING FIVE HOVER BIKES, AN
RV AND A SCORPION. ⚠⚠ ITS ONE MISMATCH IS AN OPEN DEFECT, AND THIS FILE CALLED IT THE FLOAT FLOOR
FIRST, WHICH WAS WRONG.**

```
32-bit vs 32-bit   15 of 15 identical      64-bit vs 64-bit   15 of 15 identical
x87-32  vs  SSE-64   12/15 identical; ONSHoverBike3 first differs at FRAME 9
SSE-32  vs  SSE-64   14/15 BIT-IDENTICAL over all 89 frames;
                     ONSHoverBike3 BIT-IDENTICAL to frame 8, then |diff| 1.06 at frame 9
```

★ **THE FLOAT-FLOOR READING WAS TESTED AND DISPROVEN.** The first reading was that x87's 80-bit
intermediates on i386 versus SSE at LP64 seeded a difference that a balanced vehicle amplified —
and the arithmetic supported it: the frame-1 seed was `wz` differing by `1.54e-9`, **0.21 of one
float32 ULP** of the smallest quantity feeding it. So a 32-bit engine was built with
`-mfpmath=sse -msse2` to remove the variable (verified in the artefact: `MdtBclAddAngular3` goes
from **623 x87 / 0 SSE** to **1 x87 / 224 SSE**).

**It half-worked, and the half that failed is the finding.** With the FP model held fixed the
frame-1 seed vanishes — SSE-32 and SSE-64 are **bit-identical, all 13 state columns, for 8
frames** — and then `ONSHoverBike3` jumps by **1.06** at frame 9. **A float floor amplifying looks
like a small difference growing; this is exact agreement followed by a step change of order one.**
14 of the 15 bodies stay bit-identical over all 89 frames, including the RV, the Scorpion, four
other hover bikes and every box.

⚠ **AND IT IS NOT `IxConvexLineSegment` EITHER**, which was the obvious suspect: a hover bike is
held up by repulsor **line checks**, and that object had `3 of 3` unexplained truncations reading
`McdConvexHull` at i386 offsets (`+4` is `face` here and the **high half of `vertex`** at LP64;
`+0x14` is `numFace` here and the high half of `edge` there — measured). It is repaired below, and
the trace afterwards is **bit-for-bit the same**: still frame 9, still 1.061. Not on this bike's
path.

**What is left is a tightly bounded lead rather than an explanation:** one body, one frame, with
the arithmetic proven identical up to it. It is either a discrete decision flipping (a contact
that exists at one width and not the other) or the first entry into code whose rounding differs at
the two widths — and the trace cannot separate those, because `-KTRACE` records bodies, not
contacts. ★ Counting contacts per body per frame at both widths is the next measurement, and it
needs a hook the engine does not have yet.

⚠ **The 5 mm on `KBox_Light` is the same thing on `test-karma-1`, and the reason is the one
`lp64_run.sh` documents**: the shipping 32-bit build computes in x87 with excess
precision and the LP64 build in SSE. The offline scenes already establish BIT-identity once the
arithmetic is held fixed with `-ffloat-store`; here it is not held fixed, so a divergence after
82 frames is expected. ⚠ **And the FIRST attempt at 600 frames could not be compared at all** —
the **32-bit** side stopped at 223 (37 %), in `FCanvasVertex` under Xvfb, and `ktrace_diff.py`
correctly refused a verdict below 90 % overlap. That is the same renderer crash the sweep is
attributing, arriving from a third direction. ★ Note which side is short: the LP64 run captured
all 600.

**THE SIX REPAIRS.** Each bought the next; none was reachable from the one before.

| | | |
|---|---|---|
| 1 | the outgoing argument area BELOW an `alloca`, through a cursor | `fix_frame_slots`, 4th spelling |
| 2 | the same function's triangle stride, `local_5c + 0x18` | `fix_element_stride`, new evidence |
| 3 | `McdContact::element2` at `contacts->normal + 0x18` | `fix_member_base_walk.py` (NEW) |
| 4 | `MePoolx` read at i386 offsets through a `void *` | `fix_callback_context.py` (NEW) |
| 5 | a frame slot's MEMBER holding a pointer; a slot stored narrower than read | `fix_frame_slots`, 5th + 6th |
| 6 | an `alloca`'d array of POINTERS, and `qsort`'s element size | `fix_alloca_elem.py` (NEW) |

★★ **(1) THE STORAGE WAS THE HARD HALF, AND THE `alloca` IS WHERE IT COMES FROM.** The area is
nine four-byte words at `puVar12 + -4 … -0x24`, below a block whose base is where the allocation
*starts* — so scaling the offsets alone doubles it to 72 bytes of nobody's memory. The allocation
grows by the scaled area and the base walks up past it, on one statement:

```
alloca(SIZE)  ->  alloca(SIZE + PAD) + PAD
PAD = (int)(sizeof(void *) / 8) * (9 * (int)sizeof(void *))
```

`4 / 8` is **zero** in integer arithmetic, so `PAD` is 0 at i386 *and on wasm32* and the statement
folds back to `alloca(SIZE) + 0` on every shipping target. In the artefact: `add $0x48,%rax`,
twice. ⚠ And the type group has to admit its own `*`s — written `[\w ]*?` the site pattern matches
`*(int *)` and **not** `*(McdUserTriangle **)`, so the pass saw the four-byte stores, missed every
pointer load, concluded no slot carried a pointer and widened nothing. Zero sites, **no decline**:
a group that never forms has nothing to decline.

⚠⚠ **(2) THE EVIDENCE LICENCES EXACTLY ONE RULE, AND THAT IS A MEASUREMENT.**
`fix_element_stride` could not see `IxSphylPrimitives` — it walks its triangles through byte
cursors, so `fix_word_indexed_struct` has nothing to type in it. The file *does* carry
`alloca(n * (int)sizeof(*(McdUserTriangle *)0))`, which `fix_baked_sizeof --field-allocas-only`
wrote only because the field the block is stored into is declared `McdUserTriangle *`. Run without
restricting that evidence to rule C, the table/cursor fixpoint flooded to **fifty names** and rules
B and D rewrote **twelve reads of a transform matrix**:

```c
*(float *)((kd_iptr)pvVar7 + 0x30)   /* McdModelGetTransformPtr, translation row */
    ->  *(float *)((kd_iptr)pvVar7 + 2 * (int)sizeof(McdUserTriangle))
```

`0x30` is 48 is `2 * 24`, so it survives "whole elements only"; at LP64 it becomes 96 and reads off
the end of the transform. ★ **All sixteen sites passed the i386 byte-identity gate**, because
`2 * sizeof(E)` *is* `0x30` there. **Fifth time** 32-bit byte-identity could not see a semantic
change at 64 — a rule is only ever as wide as its evidence, and the gate cannot narrow it for you.

★★ **(3) ONE DEFECT, SIX GAMETYPES, ONE ADDRESS.** With (1) repaired, all six remaining maps died
at `KPerContactCB+0x57c` ← `KHandleCollisions` ← `KUpdateContacts` — the engine reading the
contacts Karma had just produced, which (1) made it produce for the first time.

```
McdContact   i386  sizeof 40   normal 12  separation 24  element1 32  element2 36
             LP64  sizeof 48   normal 12  separation 24  element1 32  element2 40
```

gcc keeps the array in a register pointing at the first element's `normal`, so `+ 0x18` is byte 36
— `element2` here, the **high half of `element1`** there — and the write is eight bytes wide, so it
lands across two fields. ⚠⚠ **The obvious decomposition is wrong in a way i386 cannot show you**:
`fix_element_stride`'s rule D reads `L` as `q*sizeof(E) + offsetof(member at L % sizeof(E))`, and
byte 24 of `McdContact` is `separation` — a *real* member, at 24 at **both** widths. That compiles
to the same 24 it replaced, passes the gate, and is still four bytes short. The remainder has to be
taken from `b + L`, where `b` is the member the chain is rooted at. ★ **Only 4 of the 8 offset
sites move**: `+ 0xc` (`separation`) and `+ 0x14` (`element1`) are already right, and `McdBatch.c`
writes `+ 0x14` and `+ 0x18` four lines apart. ⚠ And the literal is optional — `McdGjk` and
`McdPlaneIntersect` have no offset that moves at all; their only defect is `cur = cur + 0x28`,
walking 40 bytes over 48-byte elements, and `McdPlaneIntersect` advances its cursor inside the
loop's own **condition**.

★★★ **(4) NO STATIC GATE IN THIS PROJECT CAN SEE THE CLASS THAT WAS CRASHING THE VEHICLES.**
`MePoolxDictNodeAllocate(void *pool)` has no type for its context, so every field is a baked byte
offset:

```
MePoolx   i386  mem 0  isize 4  numrec 8   numfree 12  ifree 16   sizeof 20
          LP64  mem 0  isize 8  numrec 12  numfree 16  ifree 20   sizeof 24
```

`0xc` is `numrec` there, `0x10` is `numfree`, and `4` is the **high half of `mem`**. Nothing is
truncated and no cast is narrowed: **`MePoolx` is on neither the 91 aarch64 diagnostics nor the 52
open ones.** Only running the game found it. ★ And the tombstone is the defect field by field —
gdb at the `SIGSEGV` in `MeDictInsert` ← `MeSetAdd` ← `McdConvexMeshPlaneCut`, a convex mesh being
sliced, i.e. a **vehicle**:

```
nodemem      = 0x7ffffffc66d0                      (MeDictNode[200], 8-aligned)
set.nodepool = { mem = 0x7ffffffc66d0, isize = 12,
                 numrec = 196, numfree = 32767, ifree = -235024 }
```

`numrec` should be 200 and is 196 — decremented four times by the code that means `numfree`.
`numfree` should be 200 and is **32767**, the high half of a stack address, because
`*(MeDictNode **)(pool + 0x10)` stores eight bytes into a four-byte index. The node handed back is
`0x…cc`, which a `MeDictNode` can never be. ⚠ **A bigger stack is not the fix** — `ulimit -s
262144` moved ONS-Torlan past it and AS-Convoy still faulted in `MeSetAdd`, which is what ruled
out the `SEGV_ACCERR` explanation from the previous session.

The type is declared **in the registration** — `MeDictSetAllocator(d, alloc, free, p)` — and ⚠
there are two candidates and position does not say which; the tie-break is a measurement (every
offset must land on a top-level member start at i386, and `MeDict` has none at 4). ⚠⚠ **And the
member spelling is NOT byte-identical, which is why this re-spells the address instead**:
`->numfree` alone is identical, `->ifree` alone is identical, and the two *together* are not — gcc
schedules the member form differently once both loads are visible as fields of one object, and a
typed local does not rescue it. ⚠ The greedy return type ate the name **again**: `static void
MePoolxDictNodeDeallocate(` read as a function called **`e`**, so one callback was typed and the
other silently was not, with no decline printed. Same family as `aiStack_9cb0` → `iStack_9cb0`.

★ **(5) THE REPAIR IS STORAGE, NOT A RE-SPELLING, AND THAT WAS MEASURED.**
`MStack_26c.flags = (McdTriangleFlags)result->normal` — four bytes at *both* widths, so the address
is cut in half. It is `ptrwidth_classify`'s worst single object (`IxCylinderTriList` 6 of 6
UNEXPLAINED) and it is on the ragdoll-vs-**world** path. Rewriting the reads as `result->normal[1]`
is exact — the line above them already does — and is **not** byte-identical, with or without the
now-dead store; its own `kd_iptr` local **is**. ⚠ And for the sixth rule, grouping by address would
be wrong: an argument slot is *reused*, so the same address carries an `int` for one call and a
pointer for the next. The pairing is a store and the **next** read with no store in between.

⚠ **(6) `fix_baked_sizeof` DECLINED THIS BY NAME AND WAS RIGHT TO.** Its `qsort` rule needs a plain
identifier as the base and `MdtLOD`'s travels in an argslot — `void` has no size. The missing piece
was never a better guess at the cast, it was the **element type**, and the oracle has it:
`MeFAssetGetPartsSortedByName(const MeFAsset *const, MeFAssetPart **)`. ⚠⚠ **An argslot is not
evidence**: `kd_argslot_ffffffa8` is cast to `MeHash **`, `MeFJoint **`, `char **`, `void **` *and*
`MeFAssetPart **` inside one function, and taking the first cast off it chose `MeAssetFactory *`.
⚠ And `(\w+)\s*\(([^();]*)\)` cannot see these calls at all — every argument is itself
parenthesised — so the oracle evidence never fired and the pass fell through to Ghidra's guess
**with no decline printed**, twice.

★★ **THE WEB ARTEFACT IS BYTE-IDENTICAL THROUGH ALL SIX, MEASURED UNDER CLANG RATHER THAN ARGUED.**
`SDLLaunch.wasm` is `sha256 12d70e6c44d951af73d8acc407db15db95ebbcdbeaeb3642448ad2448444da07`
before and after: `sizeof(void *) / 8` is 0 at wasm32, `-(k * sizeof(void *))` folds to the
constant it replaced, `kd_iptr` **is** `int`, and every `sizeof(E)` folds to its literal. The
existing web stamp still covers the engine; the only web change this session is the manifest.

⚠⚠⚠ **AND A RED SWEEP IS STILL NOT EVIDENCE UNTIL THE BASELINE IS CHECKED — BUT A BASELINE THAT
SHARES THE DEFECT IS NOT A BASELINE.** For most of this day four maps died in `FCanvasVertex` or
`UGUITabControl::PreDraw`, **the shipping 32-bit build died in the same two functions on the same
maps**, and that agreement was read as "the engine, not us". It was not. Both binaries were
reading the same **poisoned `UT2004.ini`** out of the scratch run tree —
`WindowedViewportX=2, WindowedViewportY=28`, which the engine had written back itself after an
earlier degenerate run. With the viewport pinned the sweep is **8 of 8**. ★ The 32-bit control
only isolates what the two builds do NOT share; it says nothing about what they do. ⚠ **The asset tree also moved under this
measurement**: a JB2004 map pack plus ChaosUT2 / BallisticWeapons / AlienSwarm were installed on
2026-08-31, so "7 gametypes clean" and this run are not measurements of the same game. The 32-bit
control is the only comparable baseline, and it is what says which failures are ours.

```
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
-ffloat-store     chain · boxes · ragdoll — ALL THREE BIT-IDENTICAL, 901 rows each
frame bounds      0 out-of-range reference(s)
lp64_pipeline.sh  -> PASS
wasm              SDLLaunch.wasm sha256 UNCHANGED (12d70e6c…), compared not argued
manifest          6167 entries, 0 missing, 0 size mismatch, 174 correctly excluded
```

Evidence: `../proven.txt` `LP64-VEHICLE-CLEAN`.

---

★★★ **NEWEST: 2026-08-31 (evening) — ARM64 PLAYS AN ONSLAUGHT MATCH, AND PLAYING IT FOUND EIGHT
MORE LP64 DEFECTS IN ONE SESSION.** The device loads `ONS-Dria`, starts the match, spawns vehicles
and bots, and survives 40 s → 80 s → **120 s** across the repairs below before dying in the next
one. It is not signal-free yet; the remaining chain is fully diagnosed and is item 1 of the block
above.

**THE INSTRUMENT CAME FIRST, AND IT IS THE REASON ANY OF THIS WAS FINDABLE.** `GameActivity` now
forwards a `com.ut2004.android.ARGS` string extra onto the engine's command line (engine-ut2004,
ufront 2.45), so one `adb` command starts a match:

```bash
adb shell setprop debug.ut2004.nofault 1
adb shell am start -n com.ut2004.android/.MainActivity --es com.ut2004.android.ARGS \
  'ONS-Dria?Game=Onslaught.ONSOnslaughtGame?bAutoNumBots=True?QuickStart=True?bPlayerMustBeReady=False'
```

The launcher's ten-second countdown does the rest. Before it the activity could only ever reach the
menu, so *"does arm64 PLAY?"* was not a question anyone could ask in a scripted run — which is
exactly why every crash below had gone unseen. ⚠ **The URL must be `argv[1]`.** `UGameEngine::Init`
takes the FIRST token as the travel URL and, since ufront 2.38, rejects a global option in that slot
and falls straight back to `DefaultLocalMap` **without looking at the next token** — so
`CPUSPEED=3000 ONS-Dria?…` reaches the main menu. Measured on the device before the order was
swapped.

**THE EIGHT DEFECTS.** Each one bought the next; none was reachable from the one before.

| | | |
|---|---|---|
| 1 | `McdGjkBinarySubset + 0x3c` | **the owner's reported ONS crash**, `fix_global_array_index.py` (NEW) |
| 2 | `IxBoxTriList`'s triangle walk | declined since LP64-TWO-COMPILERS; the fix is a TYPE |
| 3 | `qsort(partArray, n, 4, …)` | the ragdoll asset loader, ×4 in `MeFAsset.c` |
| 4 | an INLINE narrow load of a grown field | `fix_narrow_loads` rule E, 10 sites |
| 5 | `MEAPI` read as a return type | 8 accessors; `McdGeometryInstance::child` |
| 6 | a second `GetTypeId` read as a conflict | the entire ConvexMesh interaction family |
| 7 | the triangle `alloca` in `IxSphylPrimitives` | typed from the field it is stored into |
| 8 | `MePoolxInit(pool, mem, 0x18, n)` | `sizeof(MeDictNode)`, 24 here and **48** there |

…and a ninth that is **not a recovery defect at all**: the SDL thread's **1 MB default stack**.
Karma sizes several arrays on the stack from a run-time count — `MeDictNode nodemem[200]` in
`McdConvexMeshPlaneCut`, an `alloca` of `triangleMaxCount` `McdUserTriangle`s in every `Ix*TriList`
— and at LP64 **every one of them doubles**. ★ `SIGSEGV` with `code 2 (SEGV_ACCERR)` rather than
`SEGV_MAPERR` is what names it: a guard page is mapped `PROT_NONE`, so hitting it is a PERMISSION
fault, and that distinguishes stack exhaustion from a wild pointer. `SDLActivity` now asks for
16 MB. Confirmed by the crash CLASS changing, not by argument: `MeSetAdd`/ACCERR disappeared and the
device moved on to `McdSphylTriangleListIntersect`/MAPERR — the site x86-64 was already stuck at.

★★ **(1) IS THE ONE THE OWNER SAW, AND THE TOMBSTONE IS THE DEFECT DIGIT FOR DIGIT.**
`extern const int *McdGjkBinarySubset[16]` is an array of POINTERS, so `0x3c` is element 15 at i386
and **nothing at all** at LP64 — an eight-byte load at byte 60 splices the low half of `element[8]`
onto the high half of `element[7]`. `libUT2004.so` maps around `0x75_00000000`, so an entry reads
`0x00000075_0040546a`, and `fault addr 0x40546a00000075` is those two words exchanged. Both halves
are real addresses, so **nothing is truncated and `ptrwidth_check` cannot see this class at all.**

★ **AND MATHENGINE'S OWN 64-BIT BUILD CONFIRMS THE REPAIR RATHER THAN THE REPAIR BEING ARGUED.**
`metoolkit/lib.rel/win_amd64_single/McdConvex.lib` reads `mov rax, QWORD PTR [rip+0x78]` at **both**
references — `0x78` is `15 * 8` against our `0x3c` = `15 * 4` — in `McdGjkFaceQueueInit` and in
`McdGjkPenetrationDepth`, which are exactly the two sites the pass repairs. Two for two.

⚠ **THE SHAPE ALONE WOULD HAVE BEEN A DISASTER.** `MeProfile_linux.c` carries six sites of the same
spelling and **all six are correct**: `frameTime` is a struct of six `MeI32`s and `clockSpeed + 4`
is its own high word. The rule keys on the DECLARATION being an array of pointers, and reports the
six as out of scope. The third repaired occurrence is `CxSmallSort`'s vtable address point, which
`fix_vtable_offsets` cannot see because it is a macro over the vtable symbol rather than a local.

★★ **(2) `IxBoxTriList` — THE ANSWER WAS A TYPE, NOT A SPELLING.** Bisected site by site: 4 of the
7 rewrites are byte-identical under emcc and 3 are not, and the 3 are exactly those where the repair
turns an **integer** load into a **pointer** one. `p[1]` yields `undefined4` cast to `float *`;
`->vertices[1]` yields `MeVector3 *` directly; same address, same width, same value — and clang tees
one extra local three bytes away on a statement four lines off. Every member spelling tried failed
(`->vertices[1]`, `((MeVector3 **)p)[1]`, `*(MeVector3 **)&…`, `(kd_uptr)…->vertices[1]`).
`((kd_uptr *)p)[1]` is `unsigned int` at i386 **and** wasm32 — exactly what `undefined4` was — so
the conversion that follows is the one that was always there, and nothing downstream moves. **17 →
24 sites, 1 decline → 0.** The fallback is guarded by three measurements (offset `4k` here, `8k`
there, `sizeof` 4/8), so `McdUserTriangle::flags` correctly keeps the member spelling.

★★ **(3) IS WHY THE x86-64 SWEEP LOOKS WORSE THAN IT DID, AND THAT IS PROGRESS.**
`qsort(partArray, asset->partCount, 4, cmp)` sorts an array of POINTERS with the i386 element size,
so the comparator is handed spliced addresses — `fault addr 0x6390f87800000073` under `local_qsort`,
from `MeFAssetGetPartsSortedByName` ← `KInitSkeletonKarma` ← `AActor::setPhysics`. Four sites, all
on ragdoll creation. **Until this landed, no ragdoll was ever built**, so the whole
`USkeletalMesh::LineCheck` → `IxAggregateLineSegment` → `McdSphylTriangleListIntersect` chain was
unreachable and the recorded "7 gametypes clean" was measuring a game with no ragdolls in it.

⚠⚠ **AND "ONLY REWRITE WHAT MOVES" WAS BROKEN BY THIS PROJECT'S OWN `STT_FILE` TRAP.** With no type
to compare, the new test compiles the file at `-m64` before and after; written as `a_<fn>` and
`b_<fn>` the two objects differ **on the source name alone**, so it returned True for everything and
silently stopped testing. It passed `McdPolygonSort`, which sorts `MeVector3` — twelve bytes at
every pointer width and already correct. Two directories, one name.

★★ **(4) RULE E, AND THE HARNESS EARNED ITS KEEP AGAIN.** Rule C's "the destination is declared
pointer-width" was only ever a PROXY for the measurement; an inline load has no destination.
`IxAggregateLineSegment+304` on the device:

```
a0ab30: ldr w8, [x8, #0x20]     <- elementTable, at its CORRECT LP64 offset 32
a0ab3c: ldr x8, [x8, w9, sxtw]  <- FAULT, fault addr 0xffffffffd3b89558
```

The address is right and the width is four bytes of eight, sign-extended into the address the
tombstone reports. ⚠⚠ **The first version of the rule matched both sides of `=`** and turned
`*(undefined4 *)(…mdtbody[1]) = uVar1` into an EIGHT-byte store of a four-byte local, zeroing the
high half of a pointer that had been valid. **i386 stayed 145/145 and the three scenes stayed
BIT-IDENTICAL**; the LP64 harness went red with an ASan error in `MdtBodyGetCenterOfMassPosition`
and trajectories that stopped at row 52 and row 0. ★ **The LP64 harness is the only gate that sees
this — the third time this project has been told so.**

★★ **(5) AND (6) ARE THE SAME LESSON: A PATTERN THAT MATCHES THE WRONG THING REPORTS NOTHING.**

`fix_literal_offsets` read metoolkit's two-line declarations wrong:

```c
MEPUBLIC
McdGeometryInstanceID
                  MEAPI McdModelGetGeometryInstance(McdModelID cm);
```

The one-line pattern matched the SECOND line and recorded the return type as **`MEAPI`**, which
resolves to no struct — so the accessor read as "returns something untypeable" rather than as
unmatched, and nothing said so. Eight accessors. One of them is a ragdoll crash:
`IxAggregateLineSegment` reads `pvVar7 + 0x30`, which is `McdGeometryInstance::child` at i386 and
**72** at LP64, so the child instance came back NULL and the struct copy two lines later faulted on
address 0. Its sibling `+ 4` is `mTM`, 4 here and 8 there. Both confirmed against the amd64 build
(`mov 0x48(%rdi),%rbp`, `mov 0x8(%rcx),%rdx`).

`interaction_types` did the same to a whole family. `McdConvexMesh.c` exports **two** `GetTypeId`
accessors — `McdConvexMeshGetTypeId` and `McdConvexMeshMeshGetTypeId` — and both return 7. The
"a type id claimed by two tags is evidence about neither" rule read that as a conflict and **id 7
left the table entirely**, so `McdSphylConvexMeshIntersect` and seven siblings were never typed and
every geometry offset in `IxConvexPrimitives.c` stayed at its i386 value:

```c
ConvexHullNSegment((McdConvexHull *)((kd_iptr)pvVar4 + 0x10), pos, axis, …)
```

`McdConvexMesh::mHull` is at **16 here and 32 there**, so the hull pointer was sixteen bytes short
and `ConvexHullVoronoiRegion` faulted on the face table. ★ The tie-break is the **type database**:
a tag that names a struct the oracle declares is a type, one that does not is an accessor whose name
happens to end that way. 26 → 28 functions typed. ⚠ A latent crash came with it — `out[fn] = None`
is the dropped marker and a THIRD registration then indexed `None[0]`; nothing had ever been
registered three times until the ConvexMesh family started being typed.

★ **(7) AND (8) ARE BOTH "THE TYPE IS DECLARED, SO DO NOT INFER IT".** The triangle `alloca` in
`IxSphylPrimitives` is stored into `McdTriangleList::list`, declared `McdUserTriangle *`; the
`MePoolxInit` in `MeSet` is handed `MeDictNode *nodemem`. Both literals were the i386 `sizeof`.
⚠ (7) needs a **second, late invocation** of `fix_baked_sizeof` (`--field-allocas-only`), because in
the raw recovery the target reads `pMVar9[3].prev = …` and the field has no NAME until
`fix_literal_offsets` and `fix_index_layout` have run. ⚠ And (8)'s sibling call must be **left
alone**: `McdGjkPenetrationDepth` passes `0x2c`, and `McdGjkFace` is 44 bytes at both widths. Two
calls in the corpus, one moves and one does not — which is what the `-m64` measurement is for.

**THE TRUNCATIONS ARE CLASSIFIED, WHICH THEY NEVER WERE.** `tools/ptrwidth_classify.py` is new.
98 → **91**, of which **39** are in four named benign classes (`KD_FBITS` into a four-byte slot 10,
`MeDict`'s own `void *` key 15, a discarded `int` return 11, a count through an ID typedef 3) and
**52 are UNEXPLAINED and open**. ⚠ **`KD_FBITS` is not a class**: `IxBoxTriList` 279/280 use the
same macro to write **eight** bytes at byte 16 of a three-float vector.

```
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
-ffloat-store     chain · boxes · ragdoll — ALL THREE BIT-IDENTICAL, 901 rows each
frame bounds      0 out-of-range reference(s)
wasm32            145 compiled, 0 failures, 145 exported symbol sets identical
lp64_pipeline.sh  -> PASS      run-standalone  12 passed, 0 failed
aarch64           98 -> 91 diagnostics; 39 classified benign, 52 open
arm64 device      ONS-Dria, Karma ON, match running: 40 s -> 80 s -> 120 s
x86-64 sweep      8 gametypes; see OPEN ITEMS 2 for why this number moved
```

✅ **THE WEB IS RE-STAMPED.** `UnUnix.cpp`'s `UT_NO_FAULT_HANDLER` block is in the wasm build and
takes the `getenv()` branch, so the engine artifact changed and had never been checked.
⚠ **AND THE KARMA HALF OF IT IS A MEASURED NO-OP, NOT AN ARGUED ONE**: the `.wasm` built from the
tree with defects (1)–(7) in it is **byte-identical** to the one built before them —
`sha256 12d70e6c…` both times — because every rewrite folds back to the constant it replaced at
`sizeof(void *) == 4`. That is the claim this project has made since 2026-08-30, compiled and
compared rather than reasoned about.

Evidence: `../proven.txt` `LP64-ARM64-PLAYS`.

---

★★★ **PREVIOUS: 2026-08-31 (arm64, closed) — ✅ ANDROID arm64 REACHES THE MAIN MENU WITH KARMA
ON.** `UT2k4MainMenu.Opened()`, 2043 log lines, **zero signals**, still running — against 2039
for the Karma-OFF control. The open item below is closed.

**Two repairs, and the second is the one that mattered.**

**(1) The `struct` keyword, narrowly.** `IxSphereTriList` writes
`((struct McdTriangleList *)0)->list`, one keyword away from the anchor — and simply allowing the
keyword had already been *measured* as unsafe (63 → 147 rewrites, `scene_ragdoll` nondeterministic
and differing from i386). It is now accepted only behind the same evidence as the direct spelling,
plus one more restriction:

⚠ **A gated spelling gets whole elements only.** "The remainder lands on a member start" is a
strong test for a 68-byte struct with two members and a **vacuous** one for an 8-byte struct with
two — every 4-aligned value passes. `MeAssetDBXMLIO` reaches `PElement::childHead → PElementNode`
(sizeof 8) carrying seventeen bare `8`s with nothing to do with any table. Result: **+2 sites**,
exactly the alloca and the cursor — and `MeAssetDBXMLIO` was declined by the byte-identity gate
on top of that.

**(2) ★★ A frame slot that is a SCALAR, not an array — and this is what was actually crashing.**
`fix_frame_slots` scales the fabricated argument areas, and it **declined these by its own rule**
("the name must appear nowhere except inside a frame-slot cast"):

```c
float fStackY_160;                                  /* four bytes  */
*(MeReal (**) [3])((kd_iptr)&fStackY_160) = edge;   /* eight bytes */
```

At LP64 that store runs **four bytes past a four-byte local**, into whatever the compiler put
next — which was the outgoing `McdUserTriangle ct`. The tombstone landed two calls later in
`McdVanillaOverlapSphereTri`, dereferencing an `inTri->vertices[0]` of `0x7200000072`.

⚠ **`check_frame_bounds` cannot see it** — it reads *array* bounds, and this slot is a scalar. It
reported 0 throughout.

The decline rule was right that widening changes what a bare read means; but if **every** other
use is the bare scalar, `var[0]` means exactly what `var` meant, so those are rewritten with it.
6 slots across 6 files.

```
Karma OFF   2039 lines, UT2k4MainMenu.Opened()
Karma ON    1037 -> 1147 -> 2043 lines, SAME MILESTONE, 0 signals, alive
i386 145/145 · three scenes BIT-IDENTICAL · 0 ASan · frame bounds 0 · wasm32 146/146
pipeline PASS · run-standalone 12/12 · gates 6/6
```

Evidence: `../proven.txt` `LP64-ARM64-MENU`.

---

★★★ **PREVIOUS: 2026-08-31 (arm64) — THE FIRST ANDROID KARMA BACKTRACE THIS PROJECT HAS EVER
HAD**, and the vehicle was not the x86-64 build in the end — it was a two-line switch.

`UT_NO_FAULT_HANDLER` (engine `b4cd9eb`; on Android `adb shell setprop debug.ut2004.nofault 1`)
leaves the six hardware-fault signals at their default disposition so `debuggerd` runs. Without
it the engine catches SIGSEGV, writes **one line** and exits — no tombstone, no backtrace. ⚠
Android has no way to set an env var for an app, which is why the variable that works everywhere
else is unreachable exactly where it was needed.

```
Fatal signal 11 (SIGSEGV), fault addr 0x7a   (SDLThread)
#00 McdCylinderTriangleListIntersect+1796
#01 KIntersect  #05 KHandleCollisions  #06 KUpdateContacts  #07 KTickLevelKarma
```

★ **And the static count had been pointing at it all along** — `ptrwidth_check.sh` listed
`IxCylinderTriList` second-worst (10 truncations). It is the ragdoll-vs-**world** path, which
`scene_ragdoll` cannot reach: that scene is capsules on a *plane*, with no triangle list in it.

**The defect:** `0x18` is `sizeof(McdUserTriangle)` at i386 and **48** at LP64, in *both* the
alloca that sizes the triangle array and the cursor that walks it — so the buffer is half what it
needs and every element after the first is read from the middle of the one before. Two new
shapes: a direct-member anchor (`triList->list`, not the offsetof spelling) and a cursor living
in a **union member** rather than a local.

⚠⚠ **THE ANCHOR HAD TO BE EVIDENCE-GATED, TWICE, BECAUSE BROADENING IT BREAKS LP64 WHILE i386
STAYS PERFECT:**

| broadening | rewrites | LP64 result |
|---|--:|---|
| accept `VAR->F` unconditionally | 56 → **262** | 4 ASan errors vs a clean i386 control; divergence at step 111 |
| also accept the `struct` keyword | 63 → **147** | `scene_ragdoll` **nondeterministic** and **differs from i386** |

**i386 was 145/145 byte-identical through both.** The direct spelling is now accepted only where
`fix_word_indexed_struct` has already typed an access in that file as `((E *)v)->` — which is why
that pass now runs **first**.

⚠ **So the `struct` variant is still open, and so is the crash it reaches.** `IxSphereTriList`
writes `((struct McdTriangleList *)0)->list` and keeps its three `0x18` sites; the device now
faults in `McdSphereTriangleListIntersect+2228`, fault addr `0x7200000072` — a spliced value, the
same class one file on. It needs a narrower key than "allow the keyword".

**arm64 progress, on a OnePlus 6 (arm64-v8a, Android 15):**

```
Karma OFF   2039 lines, reaches UT2k4MainMenu.Opened(), still running
Karma ON    1037 -> 1147 lines after this repair
```

Both from the same `-PwithKarma` build, verified by **symbol count in the arm64 .so** rather than
by the gradle log — it reports "up-to-date" far too readily.

```
i386 145/145 · three scenes BIT-IDENTICAL · wasm32 146/146 · lp64_pipeline.sh PASS
```

Evidence: `../proven.txt` `LP64-ANDROID-ARM64`.

---

★★★ **PREVIOUS: 2026-08-31 (final) — SEVEN GAMETYPES CLEAN, AND ⚠⚠ THE i386 GATE CANNOT SPEAK
FOR wasm32.**

**i386 is compiled by GCC and wasm32 by CLANG**, so "byte identical" has always been a statement
about *one* code generator — and nothing in this project said so until now. The triangle-list
repair below is byte-identical under gcc at `-m32` and **not** under emcc: same address, same
width, different instruction selection. The web artifact **ships**, so a repair only gcc
certifies is not certified. `fix_word_indexed_struct` now runs emcc over the source it replaces
and the candidate and requires those to match too. It declined `IxBoxTriList` and kept
`IxSphereTriList` — the *same* repair, and only one of them survives clang.

**The second anchor**, which is what needed the gate. `IxBoxTriList`/`IxSphereTriList` walk the
triangle list through an `undefined4 *`; `McdUserTriangle` is
`{MeVector3 *vertices[3]; MeVector3 *normal; ...}`, so those four words are four **pointers** —
byte 4 here and **eight** there. The type is declared: `McdUserTriangle *list;` in the oracle.
★ The cursor is right at both widths **by coincidence** (`&p[1].next` is 24 here and 48 there,
and so is `sizeof`), so nothing about the stride reveals it. ⚠ And the offline scenes cannot
reach this at all — `scene_ragdoll` is capsules on a *plane*; there is no triangle list in it.

⚠ **Three mistakes on the way, all the same family**, and each presented as `0 rewritten,
0 declined` — a clean zero that reads exactly like "there was nothing to do":

- `if not pools: continue` skipped the whole **file**, and the second anchor needs no pool;
- the site regex matched the **declaration** `undefined4 *puVar31;`, whose rewrite is a syntax
  error, which reads back as "not byte-identical" and declined the five correct sites with it;
- `flo` keys structs by **tag** (`_McdUserTriangle`) and the code names the **typedef**, so
  asking once returned an empty map and `vertices` came back as the array *name*.

⚠ **AS-Convoy is not ours, and that is measured now**: the 32-bit build fails **identically**,
same runaway loop in `Engine.HUD.GetFontSizeIndex`.

```
STRESS   16 runs · 8 maps × 2 · Difficulty 7 · 8–10 bots · 150 s each   ALL CLEAN
SWEEP    DM-Rankin DM-DE-Ironic CTF-FaceClassic BR-Anubis ONS-Torlan
         ONS-Primeval VCTF-BE-Dystopia                                  ALL OK
aarch64  truncations 134 -> 98; of the remainder 21 are KD_FBITS float
         bit-puns and 13 an MeI32 sortKey through a void * parameter
i386 145/145 · three scenes BIT-IDENTICAL · wasm32 146/146 · gates 6/6
```

Evidence: `../proven.txt` `LP64-TWO-COMPILERS`.

---

★★★ **PREVIOUS: 2026-08-31 (last) — SIX GAMETYPES CLEAN, AND ⚠⚠ A GATE THAT COULD NOT FAIL.**

**`lp64_pipeline.sh` reported PASS while a pass was crashing.** Every pass is piped into
`head`/`tail` to keep the log readable, and `|| exit 2` then tests the exit status of **`tail`**,
which is always 0. A Python `IndexError` went straight through it: the acceptance test ran on a
tree the pass had not finished editing and printed 145/145, three scenes bit-identical, PASS.
The only symptom was a summary line missing from the log. `set -o pipefail` is now the second
line of the script. ★ **The gate that cannot fail is the one to check first.**

**Rule D**, and it is why BR-Anubis now survives its own teardown.
`McdBatchContextDestroy` frees the last of every four contact pools through `(void *)*puVar1`,
where `puVar1` is an `undefined4 *` pointing **at** a `contacts` pointer. The other three in the
same loop use `*(void **)(...)` and are fine; this one read four bytes of an eight-byte pointer
and handed the half to `free()`. Rule A cannot see it — it dereferences a *variable*, not a
`*(T *)` cast — so the repair types the **pointer** instead of the load: `void **`, the same
four-byte access at i386.

⚠ **And a member name is not a type.** Four structs here declare a pointer called `contacts`, so
the first version matched on the name and correctly declined as ambiguous. `resolve_member`
follows the **expression**: `context` is declared `McdBatchContext *`, its `pools` is an
`McdBatchContactPool *`, and `[3]` of that is where `.contacts` lives. Every hop is read from the
oracle; an unresolvable hop declines the site.

```
DM-Rankin  DM-DE-Ironic  CTF-FaceClassic  BR-Anubis  ONS-Torlan  VCTF-BE-Dystopia   ALL OK
ONS-Primeval  still faults, now deeper — McdGjkFaceQueueInit
AS-Convoy     ENGINE-side, not Karma
```

Evidence: `../proven.txt` `LP64-PIPEFAIL`.

---

★★★ **PREVIOUS: 2026-08-31 (later) — FIVE GAMETYPES CLEAN. A MAP SWEEP IS A BETTER DETECTOR
THAN ANY SCENE.** Eight map/gametype combinations, 120 s each:

```
DM-Rankin   DM-DE-Ironic   CTF-FaceClassic   ONS-Torlan   ONS-Primeval    ALL OK
BR-Anubis   runs the full 120 s; SIGSEGV in the SHUTDOWN free path
AS-Convoy   ENGINE-side, not Karma — a runaway loop in Engine.HUD.GetFontSizeIndex
```

**Three more repairs.** Rule **G** — a *typed pointer* stepped by a whole element
(`piVar1 = piVar1 + 0x11`, 17 ints = 68 = the i386 element size); `fix_strides`' self-advancing
rule keys on `&p->field`, so a plain `p + K` is invisible to it.

⚠ **R0 was the one that mattered, and it was a single statement.** A variable stored *into* the
field is the table too. `McdAggregateCreate` keeps the fresh allocation in a bare `void *pvVar2`
and zeroes the **first slot** through it, before any load of the field exists to anchor on.
Every other slot was repaired; slot 0 kept a four-byte clear, so its high half held whatever the
previous tenant left.

★ **A WATCHPOINT NAMED THE TENANT.** `tri_push`, in the convex-hull builder, writing
`0x7fff00000000` into memory that later became the element table — exactly the value
`McdGeometryIncrementReferenceCount` then dereferenced on CTF-Face, BR-Anubis *and* AS-Convoy.
One unfixed statement out of fifty-six broke three gametypes. When a value is inexplicable, stop
reading and set a watchpoint.

**`fix_word_indexed_struct.py` is new.** `McdCache` comes out of a pool as a `void *`, Ghidra
types the local `undefined4 *`, and every field is addressed by word index. Its leading floats
keep their offsets at both widths; the two **pointers** at the end move 52→56 and 56→64 and are
eight bytes wide, so `puVar3[0xd] = ptr` wrote half a pointer. That is the Onslaught crash:
`McdGjkFatness (ins = 0xfffcf878)` — the low half of the stack address `0x7ffffffcf878`. The
type comes from the **pool**: `m_cachedData` is declared `void *` in the oracle and the rest is
a comment, so `init(pool, 100, sizeof(*(McdCache *)0), 16)` is the only place it is written down.

⚠ **Only rewrite what moves.** Re-spelling all twelve indices was *not* byte-identical — five
are `MeReal` fields, and `puVar3[9] = fVar5` through `undefined4` is an **integer** store where
`->fat1 = fVar5` is a float one. Measuring offset and width first leaves three sites, which are
the three the crash is about.

⚠ **And `flo.offsets_of` cannot see either pointer**: its member regex does not parse a
comma-separated declarator, and `McdCache` ends `McdGeometryInstanceID ins1, ins2;`. The type
database has them but without array expansion. Neither source alone resolves this struct.

```
i386 145/145 · three scenes BIT-IDENTICAL · wasm32 146/146 · pipeline PASS
run-standalone 12/12 · .gates 6/6
```

Evidence: `../proven.txt` `LP64-SWEEP`.

---

★★★ **PREVIOUS: 2026-08-31 — UT2004 RUNS AT 64-BIT.** A four-bot `DM-Rankin` and a **six-bot
`ONS-Torlan` with vehicles** each ran 200 seconds to the timeout with **zero signals**.
Onslaught is the strong test: its vehicles *are* Karma rigid bodies, and the stack reached
`KWorldStepSafeTime → MdtPackPartition → MdtBclAddAngular3` — the constraint solver stepping,
not initialising.

**Three more defects, and one of them was in a gate.**

**(6) The element SIZE, not the offsets.** `McdAggregateElement` is
`{MeMatrix4 mRelTM; McdGeometryID mGeometry;}` — 68 bytes here, 72 there, with `mGeometry` at
**64 in both**, because sixteen floats do not grow. Every offset check passes and every stride
is wrong. `fix_element_stride.py` is new.

⚠ **And it was not only `i * 0x44`.** `McdAggregateCreate` zeroes the table with gcc's
four-at-a-time unrolling and every offset in it is baked — `0x40, 0x84, 200, 0x10c`, step
`0x110`, which is `64 + k·68` and `4·68`. At LP64 the slots are at 64, 136, 208, 280, so the
loop was zeroing the middle of the matrices and leaving **every** `mGeometry` holding malloc
garbage. ★ **And the width was wrong too** — `undefined4` clears four bytes of an eight-byte
pointer. Fixing the stride alone still ships a dangling pointer, which is why the first attempt
*moved* the crash instead of removing it.

**(7) ⚠⚠ A GATE THAT COULD NOT EXPRESS THE ANSWER — the most interesting failure of the day.**
`flo.accept_edits` bisects a position-ordered list, so it can only ever accept a subset that is
contiguous in position. gcc common-subexpression-eliminates the two loads of
`g[1].mRefCtAndID` in `McdAggregateDestroy`:

```
first only   byte-identical = False
second only  byte-identical = False
both         byte-identical = True
```

Four `g[1].prev` edits sit between them, so **every subset the bisect tried contained one
without the other.** It declined all six, and the table pointer went on being read four bytes
wide. The tool had the right answer and no way to say it. `accept_by_field` makes the atom a
**field** rather than a position — sites naming the same field are exactly the ones gcc folds
together. 63 → 65 re-spelled.

**(8) Rule C, widened.** `MdtBcl3`'s solver holds an `MdtBody *` in `iVar15`, an `int` Ghidra
also uses as a row index three statements earlier, so `fix_narrow_pointers` will not widen it
and rule C's "destination is already pointer-width" test skipped it. `kd_iptr` **is** `int` at
32-bit pointer width, so promoting the declaration is a no-op on every shipping target by
construction. 2 → 7 sites.

⚠ **Signedness survives the promotion.** `uint → kd_iptr` is a *sign change*, not a widening,
and it cost `MdtBcl` its byte-identity on three declarations that had nothing else wrong with
them — the same lesson as the access type in `fix_element_stride`, learned twice in one session.

```
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
-ffloat-store     all three scenes BIT-IDENTICAL
wasm32            146/146 byte-identical at the product's own flags
lp64_pipeline.sh  -> PASS   run-standalone 12/12   .gates 6/6
DM-Rankin  4 bots            200 s, 0 signals
ONS-Torlan 6 bots + vehicles 200 s, 0 signals
```

Evidence: `../proven.txt` `LP64-PLAYS`.

---

★★★ **PREVIOUS: 2026-08-31 (later) — FRAME (5) FIXED. A PASS THAT FIXED HALF A ROUND TRIP MADE
THE OTHER HALF INVISIBLE.** `fix_narrow_loads` rules A and B fire on clang's
`-Wint-to-pointer-cast`, so they need the loaded value to be cast to a **pointer**. Once
`fix_narrow_pointers` has widened the destination local to `kd_iptr`, the assignment is
integer-to-integer and **clang says nothing at all**:

```c
kd_iptr iVar8;                                    /* already widened */
iVar8 = *(int *)((kd_iptr)pvVar6 + KD_OFFSET(McdAggregate, elementTable));
```

The address is right and the local is wide; the **load** still takes four bytes of an eight-byte
pointer. Rule C is therefore **measured, not diagnosed**: it fires only when the address is an
offsetof naming a real field, the destination is declared pointer-width, and `sizeof(T::F)` is
**4 at i386 and 8 at LP64**. Two sites qualify, both `McdAggregate::elementTable`, both the
crash. The other 32 narrow loads into widened locals do not name a field and are left alone —
widening a load of a genuine `int` field would read four bytes past it, so the measurement is
the gate and not the shape.

```
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
-ffloat-store     all three scenes STILL BIT-IDENTICAL
wasm32            146/146 byte-identical at the product's own flags
lp64_pipeline.sh  -> PASS   run-standalone 12/12
```

⚠ **FRAME (6) IS OPEN, FULLY DIAGNOSED, AND ITS REPAIR IS DERIVABLE — it is the next thing to
do.** `McdGeometryIncrementReferenceCount` received `g = 0x3f800000596203b0`: a **spliced**
pointer whose low half is a plausible address and whose high half is `0x3f800000`, which is
**1.0f**. A matrix diagonal is sitting in the top of a pointer.

```
McdAggregateElement { MeMatrix4 mRelTM; McdGeometryID mGeometry; }
    i386  sizeof 68 (0x44)   mGeometry at 64 (0x40)
    LP64  sizeof 72          mGeometry at 64
```

The **offset** `0x40` is right at both widths; the **stride** `i * 0x44` is not. There are 21
occurrences of `0x44` in `McdAggregate.c`, all of them this element stride. The repair is
declared rather than inferred — the oracle says `McdAggregateElement *elementTable;`, so any
stride on an address rooted at `KD_OFFSET(McdAggregate, elementTable)` **must** be
`sizeof(McdAggregateElement)`. `i * 0x44` → `i * (int)sizeof(McdAggregateElement)` folds to 68
at i386 and is byte-identical there by construction. That is **`fix_baked_sizeof`'s class**, not
`fix_narrow_loads`'.

Evidence: `../proven.txt` `LP64-NARROW-LOAD-C`.

---

★★★ **PREVIOUS: 2026-08-31 — FRAMES (3) AND (4) ARE FIXED, AND THE LEVEL COMES UP.** Boot now
reaches `Bringing Level NvidiaLogo.myLevel up for play` and the crash has moved into
`McdModelUpdate` — physics **running**, not initialising. Both frames came from one hole in
`fix_index_layout`: its `same` short-circuit compared only the **offset**.

⚠ **AND MY FIRST REPORT OF FRAME (3) WAS WRONG.** The entry below says `fix_index_layout`
"already reports this site by name, nine times". **It does not.** Those nine lines are its
*repairs* of `geom[1].next -> elementCountMax`; a grep for `declin` had matched the
declined-count **header** and then printed every `McdAggregate` line under it. The sites that
actually survived were the `.mRefCtAndID` ones, which the pass never mentioned at all — it
silently counted them as *already correct*. **Read a tool's output by section, not by grep.**

**AN INDEX CAN LAND ON THE RIGHT ADDRESS AND STILL BE A DEFECT.** `mRefCtAndID` is the first
member of `McdGeometry`, so `geom[1].mRefCtAndID` is the byte just past the base:

```
                       i386        LP64
geom[1].mRefCtAndID    16 + 0 = 16  32 + 0 = 32
McdAggregate::elementTable      16          32     <- the offset AGREES at both widths
sizeof mRefCtAndID               4           4
sizeof elementTable              4           8     <- the WIDTH does not
```

So the store kept the low half of a pointer, and `0x5961f910` showed up in the register file
where every live pointer was `0x5555_5xxxxxxx`.

⚠ **THE FIRST VERSION OF THE REPAIR WAS WORSE THAN THE DEFECT, AND EVERY GATE WAS GREEN.** A
field can resolve to a **struct** that begins at the same address — `McdConvexMesh::mHull` does
— and a struct has no access width, so `w` was its whole *size* and the access type fell
through to `MeU32`. It wrote four bytes of an eight-byte pointer *while widening the matching
read* to `kd_uptr`: one truncating store became a truncating store plus a widened read of it.
i386 was 145/145, all three scenes were bit-identical, `lp64_pipeline.sh` passed. **Only running
the game caught it** — the crash simply moved to `MeBoundingSphereCalc2` with
`points = 0x59620c50`.

`descend_to_scalar` is the honest version: it narrows a struct-typed field to the member that
*begins* at that address (`mHull` → `mHull.vertex`, width 8), and the caller **verifies the
offset did not move at either width** before using it. Store and read now both say `kd_uptr`.
Anything it cannot narrow is skipped, which leaves the site exactly as it was.

⚠ **A METHOD CORRECTION THAT CHANGED A RESULT.** The wasm32 A/B has to compile with the flags
the **product** uses — `-std=gnu99 -fno-strict-aliasing`, `metoolkit_decomp`'s `MD_C_FLAGS`.
Without them `McdAggregate.c` came back as one byte difference; with them it is identical. The
recovery reinterprets storage, so a strict-aliasing probe is not measuring what ships.

```
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
-ffloat-store     chain · boxes · ragdoll — ALL THREE STILL BIT-IDENTICAL
wasm32            146/146 byte-identical, at the product's own flags
lp64_pipeline.sh  -> PASS   run-standalone 12/12   .gates 6/6
```

⚠ **FRAME (5) IS OPEN, and it belongs to a different pass.** `McdAggregateUpdateAABB` holds the
element table in an `int` local and reads it with `*(int *)` — the address is right, the **load**
is four bytes. That is `fix_narrow_loads` / `fix_narrow_pointers` territory, not this one.

Evidence: `../proven.txt` `LP64-INDEX-WIDTH`.

---

★★★ **PREVIOUS: 2026-08-30 (later still) — THE GAME RUNS AT 64-BIT FURTHER THAN IT EVER HAS,
AND THE OFFLINE SCENES WERE NEVER GOING TO GET IT THERE.** The entry below is still true —
all three scenes are byte-identical at both widths — and UT2004 still died at 64-bit before
its first frame. Three crashes, each found by RUNNING the game, two of them fixed here.

⚠ **FIRST, THE VEHICLE DID NOT DO WHAT IT SAID.** `-DUT_ALLOW_64BIT=ON` skips the `-m32`
demotion block, and then **four other places in `engine-ut2004` put `-m32` straight back**: a
bare `add_compile_options(-m32)`, the exe link options in `SDLLaunch` and `UCC`, and — the
worst of them — a `set(CMAKE_C_FLAGS "... -m32" CACHE STRING "" FORCE)` for gl4es that
rewrote the flags **for the whole project**, taking zlib, ogg, vorbis and Speex with it. The
configure printed `Pointer width: 8 bytes` while `file` said `ELF 32-bit LSB relocatable,
Intel i386`. All four are now gated on `UT_PTR_BYTES`, which is the variable that already
existed to be the width the build actually produces.

Two more, found on the way and both real:

| | |
|---|---|
| SDL2's i386 X11 forcing | a documented `-m32` cross-compile workaround, applied unconditionally. At 64-bit the probes link x86-64 objects against i386 libs, every check fails silently, `SDL_VIDEO_DRIVER_X11_SUPPORTS_GENERIC_EVENTS` goes undefined, and SDL emits a fallback `XGenericEventCookie` that collides with the real Xlib one — 6 TUs, 10 hard errors. It is the **mirror image** of the bug the demotion block's own comment warns about |
| `USE_PIXOMATIC=ON` | **impossible at 64-bit and now says so at configure time.** `pixomatic_linux.a` is a prebuilt i386 archive with no source — the same shape of problem Karma itself was. It failed at the last link step after a full 200-TU build |

**THE THREE FRAMES.** Each fix bought the next one; none was reachable from the one before.

```
(1) __strcmp_avx2  <- MeXMLElementProcess <- Handle_GeometryPrimitive_1_0
    strcmp against a NULL name: the handler table never held its sentinel   -> FIXED
(2) KaFileCreate_1_0, e = 0x58cabf90 beside parent = 0x555558ce4030
    every pointer here is 0x5555_5xxxxxxx, so that is a measured truncation -> FIXED
(3) McdAggregateCreate  *(undefined4 *)(pMVar1[1].mRefCtAndID + 0x40 + iVar5)
    ⚠ this line first said "NOT NEW — already reported by name" — IT WAS WRONG,
    see the newest entry. Fixed 2026-08-31 by LP64-INDEX-WIDTH.  -> FIXED
```

Boot moved from *XML parse* to *asset DB built* to **`UGameEngine::LoadMap` doing per-actor
collision**. The remaining defect is in map load, not in start-up.

**WHAT LANDED.**

| | |
|---|---|
| `tools/fix_block_copy.py` | NEW. A whole-struct copy Ghidra rendered as a word loop — `rep movsd` walked one field at a time with the cursor stepped by `&p->secondField`, 4 bytes here and 8 there. **15 repaired, 1 already correct, 0 declined** |
| `tools/fix_list_walk.py` | NEW. A linked list walked through `undefined4 *`, so the link is read at byte 4 when LP64 put it at 8. The node type is **declared, not inferred** — read out of the oracle header. **1 repaired, 2 declined by name** |

⚠ **`MdtBclContactParams` MATCHES THE PATTERN PERFECTLY AND MUST BE LEFT ALONE.** It holds no
pointers, so its size and step are the same at both widths and the loop is already right.
That one row is why the pass measures every site instead of trusting the shape.

★ **THE GUARD, AND WHY IT IS A PROOF RATHER THAN A CONCESSION.** `fix_block_copy` is the
first pass in this chain that does **not** re-spell arithmetic into one width-correct
expression. That was tried first and **measured**: the per-field expansion compiles to a
different i386 object (22800 → 22824 bytes), and no single spelling can work, because at LP64
the rodata template has **eight slots per handler** while the destination has **six words**.
So the i386 text is kept verbatim under `#if __SIZEOF_POINTER__ == 4`. `__SIZEOF_POINTER__`
is 4 on **wasm32** too, so the web artifact cannot have changed — and that was compiled and
compared, not argued: **146/146 byte-identical**. `fix_list_walk` needs no guard, and the
difference is the lesson: `((PElementNode *)p)->next` *is* `p[1]` at i386. Reach for a guard
only when a measurement says no single spelling exists.

```
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
-ffloat-store     chain · boxes · ragdoll — ALL THREE STILL BIT-IDENTICAL, 901 rows each
wasm32            146 source(s), 0 compile failure(s), 0 byte difference(s)
lp64_pipeline.sh  -> PASS      run-standalone  12 passed, 0 failed
```

Evidence: `../proven.txt` `LP64-RUNS-THE-GAME`, `LP64-BLOCK-COPY`, `LP64-LIST-WALK`.

---

★★★ **PREVIOUS: 2026-08-30 (last) — ALL THREE SCENES ARE BYTE-IDENTICAL AT i386 AND LP64.**
`LP64-CONTACT-ORDER` closed the same day it was filed, and the gate's one-scene allowlist went
with it.

`scene_boxes_on_plane` matched for 94 steps and then diverged. The cause was `McdContactSimplify`
walking the contact array with a local Ghidra had put in the **wrong stack slot** — it merged an
`McdContact *` into an unrelated `McdContactLink` local and used its `next` field as the cursor:

```c
MStack_9c.next = (_McdContactLink *)(inContacts + cNum);
... *(float *)&((&(MStack_9c.next)->contact)[2]) ...
MStack_9c.next = (_McdContactLink *)((kd_iptr)MStack_9c.next + 0x28);
```

`0x28` is 40 is `sizeof(McdContact)` — **on i386**. At LP64 it is 48, because the contact's two
`element` unions hold pointers, so the cursor walked 40 bytes at a time over 48-byte elements. And
the index `[2]` steps in units of `sizeof(McdContact *)` — four bytes here, **eight** there — while
what it dereferences is a four-byte float.

★ **THE INSTRUMENT NAMED IT, NOT A READING.** It presented as two contacts with *equal separation*
arriving in the opposite order, and four calls later as a simplify returning 3 contacts where i386
returned 4. Dumping the IN and OUT arrays of every `McdContactSimplify` call at both widths
localised it in one run: the inputs were identical and only the output differed.

**The repair** is `fix_strides.py`'s third shape — the element type comes from what the cursor was
*assigned from* before it started stepping, and the literal must equal that type's i386 size or the
site is declined. Six other self-advancing cursors in the corpus are declined by that test,
correctly: `poly1 + 4` over an `MeVector3` is one float, not one element.

```
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
-ffloat-store     chain · boxes · ragdoll — ALL THREE BYTE-IDENTICAL, 901 rows each
lp64_pipeline.sh  -> PASS, with no allowlist in it
```

⚠ **The allowlist is gone.** `lp64_run.sh` carried that scene by name for exactly one commit. An
exception that outlives its defect is a place for the next one to hide.

Evidence: `../proven.txt` `LP64-CONTACT-ORDER`.

---

★★★ **PREVIOUS: 2026-08-30 (later still) — THE LP64 PORT IS DONE, and "done" now means
something the old gate could not express: with the arithmetic held fixed, `scene_chain` and
`scene_ragdoll` are BYTE-IDENTICAL at i386 and LP64 over all 901 rows.**

**The located defect was real and it was not the cause.** The entry above named
`trilistgeom[3].mRefCtAndID` and specified its repair. Both stand — the repair is written and
landed. But `scene_ragdoll` is capsules on a **plane**; there is no triangle list in it, so that
site never runs there. Fixing it moved the run-to-run variance from 4 distinct outcomes in 10 to
9 in 40 and no further. What a census of the scene's own path found instead:

```c
McdSphylPlaneIntersect                     /* 7,298 calls a run */
  pvVar9 = McdModelGetGeometry(p->model1);
  fVar2  = -*(float *)((kd_iptr)pvVar9 + 0x14);
```

`McdSphyl::mRadius` and `mHalfHeight` are 0x10 and 0x14 here and **32 and 36** at LP64, so at
64-bit the capsule's radius comes out of the middle of its own base class — bytes 16..19 of
`_McdGeometry`, the low half of the `prev` **pointer**. An address, read as a float, straight into
the contact solver.

⚠ **And it had been reported for months**, in a line nobody costed: `fix_literal_offsets`' own
note, *"44 declined — an `Ix*` function handles TWO geometries, so per-file inference cannot
work"*. Those 44 were not a tail.

**What landed.**

| | |
|---|---|
| `tools/interaction_types.py` | NEW, evidence only. The type is written down in the REGISTRATION: `McdSphylGetTypeId()` returns 5, `McdPlaneGetTypeId()` 3, and `McdSphylPlaneRegisterInteraction` installs `intersectFn` then calls `SetInteractions(frame, 5, 3)`. 26 interaction functions typed with nothing inferred |
| `fix_literal_offsets.py` | consumes it, and grew one more site shape — `(base + iVar12 * 4 + 0x10)`, an indexed array MEMBER the old pattern could not see. That one is `McdBox::mR[i]`, and at LP64 it made `McdSphylBoxIntersect` produce **two fewer contacts** than i386. 835 → 936 rewrites |
| `tools/fix_index_layout.py` | NEW — the residue `fix_derived_fields` cannot type, per VARIABLE rather than per file, with a FRAME test and a measurement of whether the index is wrong before touching it. 38 re-spelled, **33 measured as already correct**, 13 declined |
| `tools/fix_narrow_loads.py` | applied at last, 44 sites in 9 objects, wired in last on purpose |

★ **THE MEASUREMENT THAT REPLACED THE GATE.** `-mfpmath=387` was believed to make the two widths
compute the same numbers — `lp64_run.sh`'s header said so. **It does not.** It equalises the
FORMAT, not the EXCESS PRECISION, and an 80-bit x87 register is spilled at different points by the
two ABIs. The old 1e-5 floor was absorbing that: the same sources at the **same width** differing
only in `-mfpmath` first differ at 2.0e-07 and reach a worst of **1.97e+02** — the identical worst
the i386/LP64 pair reached. With `-ffloat-store` at both widths the arithmetic is identical and the
comparison becomes a bit comparison with no tolerance at all.

**Proven, on the tree this landed with:**

```
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
determinism       100 runs of the plain -m64 ragdoll -> ONE distinct output;
                  setarch -R gives the same one
-ffloat-store     chain BYTE-IDENTICAL 901 rows · ragdoll BYTE-IDENTICAL 901 rows
                  boxes differs at line 96  <- LP64-CONTACT-ORDER, pre-existing
wasm32            all 146 shipped sources compile BYTE-IDENTICALLY before and after
amd64 oracle      22 of 22 rewritten offsets confirmed against MathEngine's own build
truncations       181 -> 134 at aarch64, 0 at armv7a
lp64_pipeline.sh  -> PASS
```

✅ **The web build is measurably unchanged**, not argued to be: `sizeof(void *)` is 4 on wasm32 and
every rewritten expression folds back to the constant it replaced, and this time that was compiled
and compared rather than reasoned about. No re-stamp needed.

⚠ **What is NOT closed.** `scene_boxes_on_plane` is byte-identical for 94 steps and then differs by
2.0e-04 — an **order**, not a value: the same two contacts arrive swapped at the two widths. It
predates every pass in this pipeline (the same comparison on the previous tree differs at the same
line) and is pinned by name in `lp64_run.sh`, so its presence does not fail the gate and any change
to it does. `proven.txt` `LP64-CONTACT-ORDER`. And `ptrwidth_check` still counts 134 truncations —
none of them moves any scene, which is a measurement over three scenes, not a proof over the corpus.

Evidence: `../proven.txt` `LP64-CLOSED` and `LP64-CONTACT-ORDER`.

---

★★★ **PREVIOUS: 2026-08-30 (later) — THE LP64 DEFECT IS LOCATED.** ⚠ Its closing claim — "the
LP64 port is not done" — was right, and its implied claim that THIS site explained the
nondeterminism was not. See the entry above.
This contradicts what this file and `HANDOVER.md` have implied since 2026-08-29.

**The site, in the shipped sources:**

```c
IxBoxTriList.c:140   pcVar4 = (code *)trilistgeom[3].mRefCtAndID;
                     count  = (*(int (*)(...))pcVar4)(...);
```

`trilistgeom` is an `McdGeometry *`; the object behind it is an `McdTriangleList`, and byte 48 of
that object is the triangle-generator **callback**. Ghidra rendered `[base + 48]` as an index through
the type *it* chose. Measured with a probe over the shipped `kd_types.h`:

```
sizeof(struct _McdGeometry)   i386 16    LP64 32
trilistgeom[3] starts at      i386 48    LP64 96
```

So at 64-bit the call target is read from byte 96 — a different field, whose contents depend on what
the allocator put there. **That is the address dependence**, and it is on the ragdoll's own path
(`IxSphylPrimitives:1527`, `IxSphereTriList:129` read the same way).

⚠ **This is the example `layout_check.py`'s own header uses, verbatim**, and that tool still ends its
report with *"What is NOT in doubt: at least one site is measurably wrong on arm64 and nothing in the
toolchain says so."* It was right. `lp64_pipeline.sh` printed `-> PASS` over the top of it because
nothing it ran could see a wrong VALUE that did not also crash.

**The repair is mechanical and is not yet written.** `NAME[k].field`, where `k` is non-zero and
`sizeof(T)` differs between widths, must become `*(FT *)((char *)NAME + K)` with
`K = k*sizeof_i386(T) + offsetof_i386(field)` — a no-op at i386 by construction, correct at LP64.
`layout_check.py` already locates the sites and measures both sizes, so the pass has its inputs;
per this project's own standard each `K` should be confirmed against `amd64_oracle.py` rather than
computed and trusted.

**What was done, and what it did not achieve.** `tools/fix_narrow_loads.py` is new: it widens the
LOAD rather than only the address arithmetic (`(T *)(*(int *)addr)` → `*(kd_iptr *)addr`), 44 sites
in 9 objects. Those are real defects — and `fix_ptrwidth.py`'s header was wrong to predict the
remainder would be literal addresses; of the 151 remaining diagnostics **not one is a literal.**
⚠ **It did not fix the nondeterminism** (8 runs after applying it: still 5 distinct outcomes), so the
pass is **not applied to the shipped tree** — it belongs in the same landing as the index repair.

✅ **NOTHING SHIPPING IS AFFECTED.** Every target that ships Karma today is 32-bit — wasm32, i686
native, i386 Windows — and armeabi-v7a reports 0 truncations. Android's two 64-bit ABIs default to
NO_KARMA. All 145 objects are still byte-identical at `-m32`; the browser suite is still 55/55.

Evidence: `../proven.txt` `LP64-INDEX-LAYOUT` and `LP64-ADDRESS-DEPENDENT`.

---

★★★ **PREVIOUS: 2026-08-30 (after the 2.44 move) — THE LP64 BUILD IS NONDETERMINISTIC, and
that is a real open defect, not a flaky gate.**

Chasing why `lp64_pipeline.sh` reports FAIL intermittently produced a much worse answer than
"unstable threshold". Measured on `scene_ragdoll`, plain `-m64 -O0`, **no sanitizer**, the flags the
library ships with, running **the same binary** each time:

```
-m64, ASLR on , 8 runs : escaped 450 (x4) · non-finite 8100 (x1) · escaped 0 with
                         "motion in last 1 s" = 1158.250897 / 1068.705962 / 1158.250756
-m64, ASLR off, 3 runs : escaped 8100, motion 1.56e15 — identical every time
-m32,           11 runs: escaped 7, motion 1327.174694 — IDENTICAL 11 of 11, ASLR on and off
```

A fixed-input rigid-body simulation is a pure function; two runs differing means it read something
that varies, and with the inputs fixed the only variable is the **address space**. Disabling ASLR
makes it deterministic — that is the confirmation. **The recovered Karma has an address-dependent
read at 64-bit pointer width, and does not at 32-bit.**

**The suspect is named and counted.** `ptrwidth_check.sh` still reports **181 truncation warnings
across 37 objects at aarch64** (armv7a: 0), worst `McdAggregate` 26, `MdtWorld` 12,
`IxConvexTriList` 11, `McdTriangleList` 10, `IxCylinderTriList` 10. The ragdoll is capsules on a
triangle-list floor, so those TriList objects are **on its path** — which refutes the standing claim,
in `HANDOVER.md` §6b and in the engine's CMake note, that "none is on a path the scenes reach".

★ **WHY EVERY GATE MISSED IT** — the reusable part. The plain section only asked "did it exit 0";
the trajectory diff compared ONE 64-bit run against ONE 32-bit run, so run-to-run variance presented
as a small float difference and was read as the float floor; the ASan ragdoll verdict WAS failing and
was written off as a threshold; and i386 byte-identity cannot see it by construction, because the
defect does not exist at 32-bit. `lp64_run.sh` now runs each plain scene **twice and diffs** — four
lines, and it fails immediately.

⚠ **This is the prime suspect for the Android SIGSEGV.** Both Android 64-bit ABIs carry the same
read, and Android's address space is not Linux's: a truncated pointer that perturbs a float here can
be an unmapped address there. Not yet proven.

✅ **No 32-bit target is affected.** wasm32, i686 and armeabi-v7a are untouched — all 145 objects are
still byte-identical at `-m32` and the browser suite is still 55/55. **The web build was never at
risk from this**, and the LP64 post-passes remain no-ops there by measurement.

Full evidence: `../proven.txt` `LP64-ADDRESS-DEPENDENT`.

---

★★★ **PREVIOUS: 2026-08-30 (stage 2.44) — the recovery LEFT engine-ut2004 and is its own repository.**
`10-p/metoolkit-karma-decomp`. Nothing about the recovered code changed: all 145 objects are
byte-identical to what `engine-ut2004`'s `karma/decompile` carried, and the LP64 gate reproduces the
same first-difference magnitudes it did there.

**Why.** The decomp was never engine code. It had grown to 292 commits and 250 files inside the
engine repo, and had pushed six legs of narrative into the ufront monorepo's migration state as well
— so two repositories were carrying a third project's history. It also could not be run by anyone
else: 230 absolute `/home/ion/...` paths across 166 files, a 96 MB Ghidra lab in no repository at
all, and a pipeline that resolved the SDK differently depending on which directory a script lived in.

**What moved, and how.**

| | |
|---|---|
| history | `git subtree split --prefix=karma-decomp` → 292 commits, re-prefixed to `decomp/` with `git filter-repo`. The subtree's HEAD tree is byte-identical to `karma-decomp/` at `7028ede` |
| the SDK | `engine-ut2004/Thirdparty/metoolkit` → `metoolkit/`, all nine configurations, 96 MB. `engine-ut2004` will FetchContent it |
| the lab | `/home/ion/tools/karma-lab` → `lab/`, 77 MB tracked. It was in NO repository and the pipeline cannot run without it |
| the product | `generated/allobj/*.c` → `metoolkit_decomp/src/<Lib>/*.c`, split by the archive each object shipped in, with a CMake package |
| the headers | `decomp/include/kd_*.h` → `metoolkit_decomp/include/` — they ship with the product, every recovered source includes them |
| this record | the six karma/LP64 legs out of the monorepo's `STATE.md` into `decomp/docs/STATE.md` |

★ **THE SPLIT IS READ OFF THE SDK, NOT GUESSED.** `ar t` over
`metoolkit/lib.rel/linux_single_gcc3.2/*.a` says which library each object shipped in; all 145 map to
exactly one. Two things that surfaced doing it, both of which would have shipped silently:

1. **`version.o` is in EVERY archive** — MathEngine compiled a per-library version stamp — so
   "member in more than one archive" is a normal fact about the SDK. It is only an error for an
   object being laid out, which is where the check now lives.
2. **The build directory is the authority on what ships, not the source directory.** `recover.py`
   writes a `.c` for every object it attempts, including the three that do not compile
   (`MeASELoad`, `MeFGeometryFromMesh`, `McduDebugDraw`). The first split laid out 149 sources. The
   split SUCCEEDS either way; the failure lands in the consumer's compile.

★★ **THE HEADLINE GATE WAS FAILING FOR A REASON IT COULD NOT ATTRIBUTE, and that is fixed.**
`lp64_pipeline.sh` set `KD_SKIP_CONTROL=1`, skipping the i386 control — while `lp64_run.sh`'s own
header says "without it none of the rows below mean anything". `scene_ragdoll`'s ASan verdict is
measured-unstable (`proven.txt` `LP64-THREE-CLEAN`: BLOWN UP 3 of 5 at LP64, 5 of 5 at i386, zero
sanitizer errors either way), and the control is the only evidence that can excuse it. Without one,
a coin flip in the scene became `-> FAIL` in the headline gate.

**Measured here, five runs on unchanged sources:** with the control ON, `lp64_run.sh` read **PASS
5 of 5** — the ragdoll blew up in 2 of those 5 and was correctly excused both times, and the
no-sanitizer LP64 run was clean at 901 rows in all five. The default is now control-ON.
⚠ This means the FAIL seen at the start of this session was never a regression, and the "ends
`-> PASS`" recorded on 2026-08-29 was one of the runs where the coin landed the other way.

★ **THE MOVE WAS PROVEN BY BYTE-IDENTITY, NOT BY ARGUMENT.** After the relocation, a full
`recover.py` + `lp64_pipeline.sh` from the new repository with **zero flags and zero environment**:

```
recovery          136 ok + 9 TODO = 145 compiled, 3 fail, 5 skip   (98.0%)  — the baseline exactly
i386 acceptance   145 object(s), 0 compile failure(s), 0 byte difference(s)
frame bounds      0 out-of-range reference(s)
LP64 vs i386      chain 9.0e-10 @4 · boxes 1.9e-09 @52 · ragdoll 2.2e-07 @0   — the float floor
                  -> PASS
```

and every one of the 145 generated sources is **byte-identical to the tree `karma/decompile`
carried**, except two deliberately-changed lines: the provenance header now reads
`decomp/tools/ghidra_clean.py` and `lab/allobj/X.o` instead of one developer's home directory.

⚠ **TWO REGRESSIONS WERE INTRODUCED AND CAUGHT DURING THE MOVE, and the way they were caught is
the reusable part.** Moving the three `kd_*.h` into `metoolkit_decomp/include/` broke every tool
that builds a probe against them:

- `fix_baked_sizeof.py` **caught itself**: `SELF-CHECK FAILED — sizeof(*(MdtWorldID)0) measured
  None, want 564. The size probe is not measuring anything.` That is what those self-checks exist
  for and it stopped the pipeline dead.
- `ghidra_clean.py` had **three more** references that no self-check covered, and the only symptom
  was the recovery quietly dropping from 145 compiled to 131 — `did not compile 3 → 17`. A count
  in a summary was the entire evidence. If the run had not been compared against a known baseline
  it would have read as a plausible result.

**Heads:** `metoolkit-karma-decomp` `main` — pushed. engine-ut2004 `karma/decompile @ 7028ede`
still present and untouched; it is deleted only after the engine is rewired and re-stamped
(stage 2.44 Phase 4–6).

---

★★★ **PREVIOUS: 2026-08-29 (sixth leg) — `generated/` is LP64-correct and checked in; Android
still crashes with Karma on, and those are two different things.** engine-ut2004
`karma/decompile`; the monorepo is untouched except this file.

**Done.** `karma-decomp/generated/allobj` now carries the LP64 post-passes — it used to be the raw
`recover.py` output, which is why every 64-bit target was gated off. All 145 objects still compile
**byte-identical at -m32**, so wasm32, i686 and armeabi-v7a get exactly the object code they had;
`lp64_pipeline.sh` ends `-> PASS`. The CMake `UT_PTR_BYTES` hard-error is a STATUS line now, and
the arm64 APK builds, links and carries the repair visibly — `McdHello` at arm64 does
`mov x8, #0x20`, which is `swap` at its LP64 offset of 32 rather than the i386 16.

★ **THE WEB IS RE-STAMPED (2026-08-30): ut2004 55/55 in 40.5m on the RTX 3090.** `generated/` is
what the wasm presets compile, so the browser build's source changed even though the i386 objects
are identical; `sizeof(void *)` is 4 on wasm32 so every rewritten expression folds back to the
constant it replaced — that was the argument, and this run is the measurement. serve-web is built
from `build-wasm-perf` at engine `7028ede`, wasm `sha256-c8033b9b…` (a genuinely different binary
from the `sha256-63ea3a60…` that last passed, which is why no carry was available). ut99, unreal1
and ut99-436-compat do not link Karma and their artifacts are byte-untouched, so their 39/39,
31/31 and 37/37 stand.

⚠ **One test is now marked FLAKY and retried, and that is a debt.**
`config: a setting the ENGINE writes survives a full reload` intermittently reads back a null
IndexedDB row after a `persistNow()` that reported files harvested. The first full sweep this
session was 54/55 on it and was **not** stamped — the cause was chased first. It is not the
2026-08-28 `persistNow` race (fixed) and **not this change**: the artifact that passed 51/51 at
`f8058ea` was rebuilt byte-identical and fails it too, the same artifact both failed and passed on
consecutive isolated runs, and there are zero commits under `packages/` since that stamp. Owner's
call: mark it clearly, fix it later. The 55/55 was achieved without the retry firing; put the
retry back to zero when the cause is found.

**Not done: Karma on Android SIGSEGVs at startup.** Measured on the API-34 x86_64 emulator, both
arms verified by symbol count in `libUT2004.so` rather than by which flag was passed:

```
Karma ON   SIGSEGV on the engine thread the moment "Initializing GL4ESDrv..." returns   243 lines
Karma OFF  same APK, same ini, same map: reaches UT2k4MainMenu.Opened()                1713 lines
```

⚠ The obvious suspect is in **both** logs and is not the cause: `Package not found: SDL2Drv` /
`GL4ESDrv` appears five times in the run that reaches the menu. I read the first failure as a
renderer problem on that evidence and was wrong — only the control said otherwise.

⚠ **Whether it is LP64 or Android-integration is not known**, and Karma has never been enabled on
Android at *any* pointer width, so a 32-bit ABI separates the two. Neither is reachable here: the
API-34 image refuses x86 ("ABI x86 not supported on this device") and the x86_64 emulator cannot
execute ARM, so armeabi-v7a needs the **OnePlus 6, which was not attached**. That is the next
measurement and it is one command on a connected device.

⚠ The engine installs its own SIGSEGV handler, so there is no tombstone and no backtrace yet.
⚠ And the gradle/CMake cache reported "BUILD SUCCESSFUL in 1s, 32 up-to-date" while shipping the
*previous* physics — twice. `rm -rf app/build/intermediates/cxx` is what reconfigures; every arm
above was checked with `llvm-nm | grep -c McdBoxPlaneIntersect` before it was believed.

**The Android default stays NO_KARMA** — an APK without vehicles beats one that does not start.
`./gradlew assembleDebug -PwithKarma` reproduces the crash.

★★★ **PREVIOUS: 2026-08-29 (fifth leg) — the LP64 pipeline PASSES.** All three scenes run clean at
64-bit pointer width on the plain build (901 rows each, five runs of five), and every trajectory
now first differs at the float floor. All in `engine-ut2004/karma-decomp` (`karma/decompile`); the
monorepo is untouched except this file, and `generated/allobj` is byte-for-byte what it was, so
nothing the browser executes changed.

```
plain LP64 vs plain i386, first differing step / magnitude
  scene_chain            step   4    9.0e-10   noise, amplifying
  scene_boxes_on_plane   step  52    1.9e-09   noise, amplifying
  scene_ragdoll          step   0    2.2e-07   noise, amplifying
```

i386 acceptance **145/145 byte-identical** throughout, `check_frame_bounds` 0. Eight more defects
came out this leg, each invisible until the one before it was repaired — seventeen in the chain.

★ **READ THE FIRST DIFFERING STEP, NOT THE MAXIMUM.** On a contact scene a last-bit difference
amplifies without bound and all three reach metres by step 900. `scene_boxes_on_plane` went
1.5e-01 at step 45 → 1.5e-03 at step 52 → **1.9e-09**, level with the collision-free scene.

★ **AND THE HARNESS NOW GATES WHAT IT MEASURES.** The plain trajectory comparison used to print
and never fail; it fails above **1e-05** on the first differing step — two orders above the noise
and two below the smallest real defect seen. Confirmed both ways: reverting the `McdHello` repair
takes boxes to 1.5e-03 and ragdoll to 4.9e+00 and the run to FAIL, restoring it returns PASS.
⚠ And the gate used to flip on a coin toss, because `scene_ragdoll`'s own ASan verdict is unstable
— i386 BLOWN UP 5/5 against LP64 3/5, zero sanitizer errors either way. The harness keeps the
control's exit code now and refuses to blame pointer width for a verdict the control fails too.

★★ **THE ONE THAT CLOSED IT: a struct addressed as an array of 4-byte words.**

```c
undefined4 *puVar4 = McdFrameworkGetInteractions(frame, type1, type2);
if (puVar4[4] != 0) { /* swap p->model1 and p->model2 */ }
```

`_McdInteractions` opens with four function pointers, so `swap` is the fifth WORD at i386 and
`[4]` is exactly it. At LP64 those pointers take 32 bytes, `swap` moves to `[8]`, and `[4]` reads
the upper half of `intersectFn` — non-zero, so **`McdHello` swapped every pair it was given**.
Invisible to every offset rule because an array subscript is the whole expression: no cast, no
`+ K` to key on.

★★ **How it was found is the reusable part.** The symptom was a box pair reaching
`McdBoxBoxIntersect` with an exactly negated normal and the same penetration to seven digits.
Five instruments, each eliminating a layer: the AABBs (identical), the sweep's own reports
(identical), `CxSmallSort::Insert` (same ids, same order), the pair manager's 56 creations
(identical — `(1,2)` created as `(box0, box1)` at both widths), and finally **the same pair
object read back as (8,7) having been created as (7,8)**. Same object, different contents — that
is what said a *writer* had swapped it, and there was exactly one. ⚠ The first hypothesis was the
broadphase, and every broadphase layer measured identical; the writer was two subsystems away.
⚠ An instrument lied first: `p->model1->mSpaceID` read as garbage at both widths and proved
nothing, while the box's own `mR[0]` is stable across widths and made the swap legible.
⚠ And two *empty* files compared equal — a link failure left both AABB dumps empty and `diff -q`
called them identical. Assert the measurement is non-empty before believing it.

★★ **THE BIGGEST FINDING: AN ENTIRE TYPE FAMILY WAS INVISIBLE TO THE OFFSET MAP.** The SDK
declares every concrete geometry as an *anonymous* struct typedef — `typedef struct { McdGeometry
m_g; MeReal mR[3]; ... } McdBox;`, no tag before the brace — and `fix_literal_offsets` built its
map by scanning for `struct NAME {`. So McdBox, McdSphere, McdCylinder, McdSphyl, McdConvexMesh,
McdAggregate and McdNull all had **empty** offset maps and 412 sites across 16 objects sat in the
"out of scope, the base carries no structure" bucket unexamined. `McdBoxUpdateAABB` therefore read
the box half-extents at the i386 `+0x10/0x14/0x18`; `_McdGeometry` is 16 bytes here and **32**
there, so those land inside the base and read **zero**, the box's AABB came back as a POINT, and
the broadphase never reported the box/plane pair until the box CENTRE was through the plane.
Measured both ways: the AABB reads `±0.505,±0.405,z±0.305` at i386 against `±0.005,±0.005,z±0.005`
at LP64, and a call counter on `McdBoxPlaneIntersect` reads `0,1,2,3,4` across steps 43–47 at i386
against `0,0,0,0,1` at LP64. **The narrow phase was never wrong; it was never called.**

★★ **THE TRAJECTORY REFERENCE HAD BEEN THE WRONG BUILD.** `lp64_run.sh` diffed against an i386
control built WITH AddressSanitizer, and ran the plain scenes against no reference at all. ASan
changes the numbers, so the plain rows need a **plain i386 control** — which the harness now
builds, and which is what makes the first-differing-step reading mean anything.
⚠ And `0.00e+00 over 901 rows` was an artefact of the comparator: `nan > x` is False, so every
non-finite sample failed the divergence test *and* left the worst delta at zero. Counted now.
⚠⚠ **A conclusion was drawn through that broken instrument and it was wrong.** On the strength of
that `0.00e+00` I recorded that the sanitized ragdoll blew up "at both widths" from an
uninitialised read. Repairing the `McdHello` swap removed the NaNs *and* the spinning together —
the NaN storm was downstream of a real LP64 defect. What is true, measured five runs each with
zero sanitizer errors: the ragdoll's own ASan verdict is unstable **at i386 too** (BLOWN UP 5/5
there, 3/5 at LP64), because the scene sits on its `escaped > 1e3` threshold and ASan's layout
tips it. The plain rows are the pointer-width verdict.

★★ **AND TWO OF THE SIX WERE RULES THAT ALREADY EXISTED AND HAD SILENTLY STOPPED MATCHING**, both
because they keyed on a spelling an EARLIER PASS rewrites — `fix_frame_slots`' trailing addend
required a literal `(int)` where `fix_ptrwidth` writes `(kd_iptr)` four passes earlier (20 sites,
no match, **no decline printed**), and `fix_vtable_offsets`' slot read matched `(*(char **)&obj)`
while its own partner rule accepted `char|undefined4|void`. A pattern that does not fire has
nothing to report, so both read as objects with nothing to do. Both matchers are structural now
and both **refuse** rather than half-apply — half-applying that vtable repair is worse than not
applying it, because the address point moved and the slots did not, so `+8` reached slot ONE and
`makeFromColMajorPSM` (nine arguments, called with nine) dispatched into `makeFromJMJT` (seven).

**The rest of the chain** (full detail in `proven.txt` `LP64-THREE-CLEAN`): the unary spelling of
the unsigned-wrap offset (27 sites — and `auStack_3c + -uVar6` addresses a *different* array from
`(kd_iptr)auStack_3c - uVar6` five lines above it, confirmed against six successive `sub
%edi,%esp` in the shipped object); a pointer compared against a 32-bit-narrowed address that
**no compiler diagnostic can see** (`-Wall`, `-Wextra`, `-Wint-conversion`, `-Weverything` all
silent); and the kea pool then being genuinely undersized, where **the rounding addend is elements
too** — `(n & ~15) * 4 + 0x40` has `0x40 == 16 * 4`, and with these matrices `n < 16` so the
addend IS the whole reservation. Scaling only the stride changed the pool by not one byte and read
exactly like a wrong diagnosis.

**Also repaired, and latent:** a table walked by a byte cursor with a baked stride —
`iVar10 = iVar10 + 0x30` in `McdBatchFlatten`, where `0xc` is one `McdBatchContactPool` and `0x30`
is four, 12 bytes each here and **16** there. Six cursors across four objects. ⚠ It is written
down *because* it is latent: repairing it alone changed not one number in any scene. Real by
measurement, and **not** the cause of the divergence it was found while chasing. Bisect before
believing — four for four now.

**New tool:** `tools/fix_pool_reserve.py`. **Changed:** `fix_literal_offsets` (anonymous typedefs,
geometry-registration typing, the word-subscript rule, revocable declines), `fix_strides` (the
byte-cursor shape), `fix_narrow_pointers` (rules I2 and J, anonymous typedefs), 
`fix_vtable_offsets`, `fix_frame_slots`, `lp64_run.sh`, `lp64_pipeline.sh`.

**Heads:** engine-ut2004 `karma/decompile @ 7028ede` — committed, **not pushed**. Monorepo
`main` — this file only. No E2E was warranted: native-only post-pass tooling over a copy in `/tmp`, and
`generated/allobj` is unchanged.

★★★ **PREVIOUS: 2026-08-29 (fourth leg) — the COLLISION HALF was dead at 64-bit pointer width,
and unpicking it was a chain of nine defects, each invisible until the one before it was
repaired.** All in `engine-ut2004/karma-decomp` (`karma/decompile @ ae7eab3`); the monorepo is
untouched except this file and `generated/allobj` is byte-for-byte what it was.

```
scene_chain            ASan clean, plain clean, trajectory matches all 900 rows
scene_boxes_on_plane   ASan clean, plain SIGSEGV after 51 rows
scene_ragdoll          ASan clean, plain SIGSEGV at row 0
```

i386 acceptance **145/145 byte-identical** throughout, `check_frame_bounds` 0. Still FAIL, and
both remaining crashes are the SAME site: `keaLCPSolver::solveLCP`, `keaLCP_new.c:270`.

★★ **THE INSTRUMENT CHANGE IS THE HEADLINE, because it is what found the last three.**
`lp64_run.sh` counted AddressSanitizer errors and nothing else. It now also runs every scene
**without** the sanitizer — and that is not belt-and-braces. **ASan HIDES this entire class:** a
pointer that lost its top 32 bits addresses somewhere in the low 4 GB, and under ASan that
region is MAPPED (its shadow and its allocator live there), so the load succeeds and the run
reads clean. Measured: with ASan reporting "no sanitizer error" on all three scenes, the plain
build segfaulted on two. It also builds the i386 control for **every** scene and diffs the
trajectory, and reports a short run as INCOMPLETE rather than matching — the first version
zipped the traces, so a scene that timed out at row 20 reported "matches" on 20 rows of 900.

**The chain**, in the order it had to be unpicked (full detail in `proven.txt`
`LP64-COLLISION-CHAIN`):

1. **`McdIntersect` dispatched through a NULL** — the interaction table's `intersectFn` read at
   `+8`, which is 16 at LP64, so every dispatch went through `goodbyeFn`. ⚠ The cause was **one
   `\s` in a regex**: `MEPUBLIC` sits on its own line above the declaration, `\s` crosses
   newlines, and the return type came out as `MEPUBLIC McdInteractions*` — which resolves to no
   struct, so the site declined silently. One character, and the whole collision half was dead.
2. **the star is not always written** — `MdtContactGroupID MEAPI MdtConstraintDCastContactGroup`
   returns a handle typedef, so the partitioner reported `contactCount = 0` on every step while
   the packer packed them, and the row budget it sized the kea arena from was 24 where the run
   needed 74.
3. **the kea arena's `+ 0x5c`** is `sizeof(MdtKeaConstraints)`, 92 → 152. ⚠ `proven.txt` said
   this carve-up needed "a static analysis, not a pattern match"; measured, every other term is
   width-independent and it is ONE literal.
4. **`alloca(n * 0x10 + 0x10)`** is `sizeof(McdContactLink)`; the element type is in the cast
   that consumes the block on a LATER line, and the trailing addend is an element too.
5–7. **three more spellings of the invented argument area** — `kd_argarea_X[N]` addressed
   forwards, the same addressed downwards from a derived pointer, and a whole materialised
   `char *kd_frame = alloca(...)` whose trailing constants are the argument words.
8. **a 4-byte read of an 8-byte pointer field**, then offsets off the result with no cast on the
   base for any pattern to key on. Each half needs the other pass's output to be recognisable,
   so `fix_literal_offsets` is now run **twice** — each run resolves one more link of the chain.
9. **`uVar6 * -2` on a `uint`** — unsigned, so it wraps correctly at i386 and moves the pointer
   **four gigabytes** the wrong way at LP64. ⚠ `(kd_iptr)` is the wrong repair and was the first
   tried: it makes the multiply signed and all eight sites decline on byte-identity. `(kd_uptr)`
   **is** `unsigned int` at i386. Preserve signedness.

**Heads:** engine-ut2004 `karma/decompile @ ae7eab3` — committed, **not pushed**. Monorepo
`main` — this file only. No E2E was warranted: native-only post-pass tooling over a copy in
`/tmp`, and `generated/allobj` is unchanged.

★★★ **PREVIOUS: 2026-08-29 (third leg) — MEMORY SAFETY IS CLEAN ON ALL THREE SCENES AT 64-BIT
POINTER WIDTH, and what is left is a TRAJECTORY divergence localised to the collision side.**
All in `engine-ut2004/karma-decomp` (`karma/decompile`); the monorepo is untouched except this
file, and `generated/allobj` is untouched, so nothing the browser executes changed.

With the i386 control now built and run for **every** scene (it was the first scene only, and the
first scene creates no collision models):

```
scene_chain            0 ASan errors   trajectory MATCHES the i386 control (worst 4.9e-04)
scene_boxes_on_plane   0 ASan errors   diverges >1% at step 33
scene_ragdoll          0 ASan errors   diverges >1% at step 1, own verdict BLOWN UP
```

i386 acceptance **145/145 byte-identical** throughout. Still FAIL — but the whole memory-safety
front is closed, and what remains is *located*: both divergences begin at the scene's FIRST
CONTACT, and `scene_chain` is COLLISION-FREE and matches over all 900 steps. **The remaining
defect is on the collision side**, not in the dynamics, the solver or the arithmetic.

**Six classes closed, five new tools.** Full accounting in `proven.txt` `LP64-COLLISION-SIDE`;
each class has its own entry.

★ **1. A `void *` API is typed by its INSTALLER**, and that closed `MdtBcl` — 600 baked offsets
in one object. `MdtBcl.h` declares `void *const constraint`, so it is the ORIGINAL API and no
header can type it; but each of the sixteen `MdtBclAdd*` is *registered as a callback on the type
it takes*, corpus-wide. Which parameter is not guessed either: the one whose every baked offset
lands on a real field of that type.

⚠★ **Raising the offset map's nesting depth alone costs twenty repairs — a regression no gate
here can see.** `McdSpace.c`'s six offsets went from fitting ONE type to fitting twenty-two,
declined as ambiguous, and the tool fell from 22 rewrites to 2. **A decline compiles perfectly.**
The fit is now asked in three tiers, narrowest first.

★ **And the prescribed repair was not byte-identical on the object that mattered.**
`*(T *)&p->FIELD` re-spells the whole address and gcc then commons the base pointer across the
function — `MdtBcl` came back 268 bytes smaller. Substituting the LITERAL and nothing else does
all 600 in one compile.

**2. An Itanium vtable addressed in 4-byte words** (26 sites). At LP64 `+ 8` then `+ 16` reaches
`vtable[3]`, so the call meant for `platformInit` — no arguments — **entered a seven-argument
function** and read its `blist` out of a register nobody set. The arithmetic predicts the observed
callee exactly.

**3. An alignment mask frozen at 32 bits** (36 sites). `& 0xffffffc0` is an `unsigned int`, so at
LP64 it **cuts the top half off the pointer** instead of rounding it down. ★ The first evidence
was a register dump: the faulting address IS the low half of a live pointer. ⚠ The report landed
two files away on correct code; every baked offset in that statement was repaired first, on the
strength of the file and line. **Read the registers, not the line number.**

**4. A pointer held in something four bytes wide** (139 sites) — the class `fix_ptrwidth.py` has
been reporting as "N diagnostic(s) remain". Narrow locals, narrow access types, and pointer arrays
walked — and allocated — four bytes at a time.

**5. Ghidra's invented argument area, addressed in 4-byte words** (22 areas) — and ★ **this
corrects a prediction in `proven.txt`**, which called the class unfixable under the byte-identity
gate because "generated/allobj moves". True of the repair it had in mind (upstream in
`recover.py`); not true of scaling the offsets **and the object** together in a post-pass, where
both fold to the original text at 32-bit width. Measured on `MstUtils`, the object the upstream
attempt "knocked out of the build entirely": byte-identical. **Fourth time this session a class
called unfixable turned out to be fixable — never decline a repair on a prediction.**

⚠★ **And it blinds a gate if you let it.** `check_frame_bounds.py` exists for exactly this defect
and reads *constant* offsets and bounds; after the pass both are constant expressions. A
deliberate out-of-range offset is caught before and **missed after** — which is how the blinding
was confirmed rather than argued. The gate has been taught both spellings and re-checked against
the same deliberate violation.

★★ **6. And the scenes themselves had a defect the control found on its first run.**
`scene_ragdoll` handed `MstFixedModelCreate` a loop-iteration `MeMatrix4`, and that call keeps the
POINTER — so every obstacle transform was **dead stack for the whole run, at every pointer
width**, for as long as the scene has existed. 24 sanitizer reports, all in `McdSphylBoxIntersect`.
⚠ And I nearly reported the opposite: the control binary exits 0 and its own verdict reads
"plausible", so a first pass called it clean and used it as a trajectory reference. **Check the
stderr, not the exit code** — the scene's verdict and the sanitizer's are different questions.

⚠ **THE HARNESS WAS REPORTING A FAILURE AS PASS.** `lp64_run.sh` counted AddressSanitizer errors
and nothing else, so ragdoll exiting 1 on its own "BLOWN UP" verdict was a green row. It now fails
on a non-zero exit, keeps the report (`KD_KEEP=1`), and diffs every scene's trajectory against the
i386 control. ⚠ The control's flags must match down to `-O` and `-mfpmath`: an `-O2` reference
against the `-O1` LP64 build measures x87 excess-precision rounding, and it read plausibly either
way.

**Heads:** engine-ut2004 `karma/decompile` — committed, **not pushed**. Monorepo `main` — this
file only. **No E2E was run this leg** and none was warranted: the LP64 work is native-only
post-pass tooling over a copy in `/tmp`, and `generated/allobj` is byte-for-byte what it was.

★★★ **PREVIOUS: 2026-08-28 (second leg) — Android's LP64 blocker has an ORACLE, one defect class is
closed, and the coverage number everyone has been quoting was the wrong one.** Two pieces of work,
both in `engine-ut2004/karma-decomp`; the monorepo is untouched except this file.

**1. LP64 — the amd64 library is a usable oracle, and it is LLP64.** The owner supplied UT2004
v3369's `metoolkit/lib.rel/win_amd64_single/*.lib`: a 64-bit build of the same MathEngine source,
real x86-64 COFF, not stripped. `tools/amd64_oracle.py` reads it — `McdSphereGetRadius` reads
`0x20` there against `0x10` here — with five self-checks that fail loudly rather than return
nothing. ★ **The trap that would have produced wrong numbers: it is MSVC for Windows, so `long` is
4 bytes there and 8 on Android.** `sizeof(MdtBody)` is 576 / **696** / **704** across i386 / win64 /
Android. So it is the right oracle for *which type a site means* and the wrong number to paste —
the repair is always `sizeof(T)`. `x86_64-w64-mingw32-gcc` reproduces the win64 column exactly,
which is what makes the check mechanical.

With it, the **baked-size class is closed**: 102 allocations + **7 pool element strides** now
`sizeof(T)`. The pool form is the one that mattered — `MePoolAPI.init(&w->bodyPool, n, 0x240, 0x10)`
is `sizeof(MdtBody)` at i386, so at LP64 every body overlaps the next and the crash surfaces two
files away in a red-black tree walk. `lp64_run.sh` went from **failing on the first statement of
the first scene** to getting through world creation, framework creation, every pool and the
interaction table. **It still FAILS** — three classes remain, counted not estimated, in
`proven.txt` `LP64-BAKED-SIZES`.

★ **And the next failure is fully root-caused and small**: `proven.txt` `LP64-REBUILT-DATA`.
`gen_prelude.py` rebuilds exported data symbols as `void *[]`, so `MstUniverseDefaultSizes` — which
`MstTypes.h` declares as 7 ints and 2 floats, 36 bytes on every target — is 36 bytes at i386 and
**72 at LP64**, and every other field reads 0. Chased symptom to cause: ASan SEGV → `CxSmallSort::New`
returning NULL → a probe printing `nobj=0 npairs=0`. Five symbols in two objects; the fix is to emit
a 4-byte slot when no slot carries a relocation (`readelf -r` settles it per symbol), and i386 stays
byte-identical by construction. **No existing gate can see it** — `check_symbol_bindings.py` compares
sizes against the shipped *i386* object, where `void *[9]` is 36 bytes and matches.

★★ **The method lesson, and it changed a tool.** `fix_baked_sizeof.py` said its rewrite was "a no-op
on i386 by construction" and prescribed one spelling. The next site wanted the opposite:
`count << 2` is byte-identical as `(int)(count * sizeof(T))` and **differs** as the prescribed
`count * (int)sizeof(T)`. Both are the same value on every target; which one gcc schedules the same
way is a property of the surrounding function. **The tool now compiles every candidate and keeps
whichever reproduces the baseline object byte for byte**, declining the site if neither does — so
the corpus-wide acceptance test confirms rather than discovers. (⚠ that test only works if the file
keeps its NAME: gcc records the source basename in an `STT_FILE` symbol, so identical text compiled
from `/tmp/t.c` yields a different object and reads exactly like a codegen change.)

**2. Coverage triage — 301, not 1,204.** `tools/cold_triage.py` intersects the census with
`reachable.py`: of 1,877 functions, 673 have run and **301 (16.0%) are reachable, referenced and
never measured** — the rest of the cold set is unreachable object (71), unreferenced symbol (682) or
file-local (150, where symbol reachability has nothing to say and folding them in would be an
artefact). Two corrections fell out: **148 of the "2,025 recovered functions" are
`__x86.get_pc_thunk.*`**, in every `nm`-based count this project has printed; and
**`COVERAGE-CENSUS`'s ragdoll lead is withdrawn** — `MdtLimit` enters 8 of 34 on four of five runs,
so "never executed on ANY native run" was a property of the run set. ⚠ Also measured: **adding maps
buys almost nothing** — `test-karma-1` alone reaches 658 of the union's 673.

⚠ **The trap that nearly published a wrong number:** the first triage ran against a census tree whose
objects were **four commits old**. It resolved cleanly and reported plausible figures for a build
that no longer existed. A census trace is a list of runtime addresses and means nothing except
against the binary that produced it; `cmake` will not rebuild what it thinks is current, so the
failure is silent. Rebuilt and re-ran all five.

**New instruments** (all with self-checks that refuse rather than return zero):
`tools/amd64_oracle.py`, `tools/cold_triage.py`, `test/lp64_pipeline.sh` (copy → both post-passes →
i386 acceptance → harness, stopping before the harness if the acceptance test is not clean).

**Heads:** engine-ut2004 `karma/decompile` — committed, **not pushed**. Monorepo `main` — this file
only. **No E2E was run this leg** (nothing the browser executes changed: the LP64 work is native-only
post-pass tooling and the recovery's `generated/allobj` is byte-identical, verified by re-running
`recover.py`). i386 acceptance 145/145, `amd64_oracle --selftest` 5/5.

★★ **SECOND PASS (same day) — the baked-size class is not one class, it is five, and the i386 gate
could never have validated the most important part of it.**

`lp64_run.sh` now gets `scene_boxes_on_plane` and `scene_ragdoll` from **aborting on the first
statement of the first scene** to **one SEGV each**. `scene_chain` remains a separate front in
`MdtPartition`/`MdtMainLoop`. Still FAIL; the movement is the result.

★ **The gate was blind and seven wrong rewrites had shipped.** `fix_baked_sizeof.py` read the
allocation target's type from the whole FILE, and Ghidra names a local `pMVar1` in every function it
decompiles — `McdModelPairManager.c` declares it four different ways. `MeXMLTree.c:285` and `:286`
had `Attribute` and `AttributeNode` **swapped with each other**. Every one passed byte-identity,
*by construction*: the rewrite is only offered when `literal == sizeof_i386(T)`, so any type of the
right i386 size gives the identical i386 object and a different size at 64-bit — which is the entire
point of the change. **A gate that can only see the target you are not changing proves nothing about
the change.** Fixed by scoping the lookup to the site's own function *and* confirming the chosen type
against the shipped amd64 build (107 of 120 confirm; 13 sit in functions that build lacks and are
counted apart rather than called confirmed).

**Four more classes closed, all verified per site:**
- **rebuilt data symbols** emitted as `void *[]` — `MstUniverseDefaultSizes` is 36 bytes on every
  target and 72 at LP64, so every other field read 0 (5 symbols);
- **base-versus-derived allocations** — `McdBoxCreate` reads as `2 * sizeof(McdGeometry)`, right at
  i386, while the amd64 build passes `0x30`; all seven concrete geometry types now allocate their own
  `sizeof`;
- **word-counted table loops** (3) — recorded here as *possibly unfixable* under the byte-identity
  gate. **That was never measured and it was wrong**: the trip count is constant-folded and both
  candidate spellings reproduce the object exactly;
- **baked field offsets** (22) — `*(T *)((char *)p + K)` → `*(T *)&p->FIELD`, with the concrete type
  inferred from the offsets themselves and confirmed against the amd64 displacements.

⚠ **Two counts this file quoted are wrong.** `layout_check.py`'s "OFFSET 128" is two classes added
together — only 27 are struct-field offsets, the rest are Ghidra's invented stack frames — so it
overstates LP64 exposure 4.7×. And "281 derived-geometry sites" is both an undercount and misnamed:
it came from grepping `_McdGeometry`'s field names, so it finds only the geometry. The shape is
general, and the instance now blocking both scenes is `Link` versus `CxSmallSortMarker` with no
geometry involved.

★★ **THIRD PASS — all three scenes now converge on one front.** One line was the last thing between
the collision side and a clean LP64 run: `pCVar5 = (CxSmallSortRep *)&pCVar5->mAABBMarkers[0].mOrdinate;`
must step two markers per axis, and at i386 `offsetof(mAABBMarkers)+offsetof(mOrdinate)` is 40 —
which is also `2*sizeof(marker)`. At LP64 they are 72 and 80. The shipped amd64 `_Update` does
`add $0x50` (80), which is the confirmation.

⚠ **A confident hypothesis was wrong first, for the third time this session.** The obvious suspect
was the unrolled init loop in `CxSmallSort::New` (baked `0x98` stride, baked `-0x18`). It looks
exactly like the defect and *is* one. Patching all ten of its substitutions changed **nothing**; the
single line above, alone, cleared it.

★ **The spelling that keeps byte-identity is the reusable part.** `(char *)p + 2 * sizeof(marker)` is
the obvious repair and is **not** byte-identical — gcc re-allocates registers across the whole
function, 508 differing instructions, for the same address; four spellings were tried and all four
differed. What works is to **keep the expression Ghidra wrote and add a correction term that is
provably zero on the shipped target**. Anchor-and-correct is general for this family and is what
makes the byte-identity gate survivable where a rewritten expression is not.

⚠ **And the tool reported a repair it did not make** — a local shadowed the output `path`, so the
repaired text went to a file named `mAABBMarkers[0].mOrdinate` in the working directory while the
summary said "4 repaired". Diff the source; do not read the summary.

**Where the scenes stand:** all three run through world creation, the framework, every pool, the
interaction table and the whole broadphase before finding anything. Remaining: `MdtPartition` 7,
`MdtMainLoop` 5, `McdBox` 5, `MstUtils` 4, `McdBatch` 2, `McdSphyl` 1 — and `McdBox`/`McdSphyl` are
the **derived-field accessors**, so that class is now on the critical path rather than merely counted.

★★ **FOURTH PASS — the derived-field class, 186 sites, and the Mcd half is effectively clean.**
`*(float *)&(g[1].mRefCtAndID)` is `((McdSphere *)g)->mRadius`: the geometry types derive from
`McdGeometry` by prefixing it, Ghidra has only `McdGeometry *`, and at LP64 the base's fields move
*differently* from the derived struct's — for `McdBox`, `[1].prev` lands at 40 where `mR[1]` is at
36, and `[1].next`/`[1].frame` run off the end.

★ **The access type has to change too**, which separates this from the offset class: the recovery
stores through the *base* field's type — a **pointer** — into what is really a 4-byte `MeReal`. The
read and write shapes are mirror images, because Ghidra types the local as `McdGeometryID` and every
use spells it `*(float *)&pMVar1`, a float in a pointer's clothing.

★ **And here the byte-identity gate is strong**, unlike in the sizeof class where any type of the
right i386 size passed and seven wrong ones shipped: a wrong field is a different *address*, a wrong
type is a different *store width*, and either changes the object. All 186 were compiled and compared.

⚠ Two measurement bugs the self-checks caught, both of which would have read as "nothing here":
`MeVector3` is a `MeReal[3]` **behind a typedef**, so a syntactic array scan left holes and made
`McdTriangleList` ambiguous — **all 70 of its sites declined, which looks like a decision**; and the
bare member name won over element 0 at the same offset.

**Result:** `scene_ragdoll` now fails **entirely** in `MdtPartition`/`MdtMainLoop` with no collision
site at all, and `scene_boxes_on_plane` has one `McdBox` read left. The Mcd half of the library is
effectively LP64-clean under these scenes.

★★ **FIFTH PASS — the partition arena, and a correction I owe twice over.** This file said the
partitioner "will almost certainly not be byte-identical". **It is.** That is the third wrong
prediction of that kind in one session, all three from reasoning about what gcc would emit instead
of asking it.

`MdtPartOutCreateFromChunk` cuts one block into seven arrays with three things frozen at i386: the
header size (64 → 96), the per-body total (32 → 36, because `bodies` is a *pointer* array and the
other four are `int`), and a pointer-sized cursor whose `+ maxBodies` steps 4 here and 8 there —
right for the one pointer array it walks, wrong for the four `int` ones.

★ The obvious repair genuinely does fail, and the reason is the keeper: `info` and `constraints`
**share** the subexpression `(pppMVar2 + maxBodies)`, so rewriting both changes what gcc CSEs — five
of six edits compose and the sixth breaks it, while each is byte-identical alone. **Anchor-and-correct**
fixes it, the same technique the stride case found; it is now **two for two** on classes that looked
unfixable under the gate.

**Result: `scene_chain` 25 → 3 errors, `scene_ragdoll` 19 → 3 — and ragdoll's three are all Ghidra's
INVENTED STACK FRAMES** (`MstUtils`, with `McdBatch` as a consequence), which is a *decompilation*
defect and belongs upstream in the dump rather than in any post-pass. ⚠ Error COUNTS move between
runs (ASan keeps going, so how far a scene gets changes what it reports) — read the site list.

★★ **SEVENTH PASS — one literal byte offset was the whole partitioner failure.**

    if ((*(byte *)((int)pMVar9->data + 0x1ec) & 2) == 0) goto ...

`0x1ec` is `offsetof(MdtBody, flags)` at i386; at LP64 it is **556**. So `MdtUpdatePartitions`'s
VISITED test reads a byte 64 short of the flag, no body is ever seen as visited, the root loop
re-seeds one already placed, and it surfaces as `addedBodies[12]` overflowing a 12-element buffer.

**`scene_chain` went from 25 AddressSanitizer errors to ONE.** Every `MdtPartition`/`MdtMainLoop`
site is gone. Scenes now: **chain 1, boxes 3, ragdoll 3** — and ragdoll's three are all the
invented-stack-frame class. i386 acceptance 145/145 throughout.

⚠ **The symptom looks nothing like a layout defect, and this file said so in as many words** one
pass earlier: "a COUNT overrunning … the next defect is in the partitioner's BOOKKEEPING … and NOT
in any allocation." The mechanism named was right — it *is* the visited test — and the **category**
was wrong, because the reason it fails is a baked byte offset. Measuring `offsetof(MdtBody, flags)`
at both widths settled it in one command; two rounds of reading the traversal logic had not.

⚠ Two probes misled first, both worth keeping: `local_3c = (MdtBody *)((kd_iptr)&(local_3c->keaBody)
.tag + 1)` is an integer increment spelled as an in-struct address and looks exactly like the stride
class — it is **not** a defect, because that offset is 0 on *both* targets. And adding an `fprintf`
moved the failure, which reads like stack corruption; `MdtPartition` has none of the raw frame-slot
form, `recover.py` having already converted all 44 of its slots to named arrays that are in bounds
at both widths. The probe was only perturbing which out-of-bounds byte got hit.

The repair extends `fix_literal_offsets.py` to a **member-expression base**: `pMVar9->data` is a
`void *` and carries no type, so what names it is the same FIELD read into a typed local elsewhere
in the function. ⚠ And the cast may **not** be elided there — the inferred type belongs to what the
member points at, so eliding it emits `(pMVar9->data)->flags`, which does not compile and declines
in a way that reads like the repair being wrong rather than the spelling.

★★ **EIGHTH PASS — all three scenes are down to TWO distinct defects.** A guarded third spelling for
the derived-field *read* shape closed `McdBox`'s last sites, and that cascaded: ragdoll's `MstUtils`
pair vanished with it, and `McdBatch.c:829` turns out to be a *consequence* (`*resultCount = 0`,
where `resultCount` arrived through one of MstUtils' frame slots). **Most of what looked like breadth
was one defect seen from several call sites.**

```
scene_chain            1   MdtBcl.c:519
scene_boxes_on_plane   3   MstUtils.c:91,97 + McdBatch.c:829
scene_ragdoll          1   MdtBcl.c:519
```

**What is left — two things, and NEITHER IS FINISHABLE AS AN INCREMENT.** Both were attempted this
leg and both were stopped deliberately, with the blocker measured:
1. **`MdtBcl` is a genuinely `void *` API.** `MdtBcl.h` declares `void *const constraint`, so the Bcl
   layer knowing its layout by offset is the **original design**, not Ghidra losing a type. Measured:
   no struct with a complete body covers the offsets, per file (54) *or* per function (18 for
   `MdtBclAddBSJoint`), even with array elements and nested members expanded. ★ The amd64 build
   **does** have the LP64 displacements — but using them means **aligning two compilers' instruction
   streams**, a different technique that deserves its own design rather than being bolted on.
2. **`MstUtils` is Ghidra's invented stack frames** — a *decompilation* defect, and the answer to
   "why did the conversion decline here" is now known: its slots are the **single-shift** case that
   `ghidra_clean.py`'s `AREA` rule deliberately excludes, and that exclusion is load-bearing. The
   rule's own note records that extending it to one shift *"changed five of those seven objects and
   knocked MstUtils out of the build entirely."* Measured scope: **124 sites across 8 objects, five
   of them released and validated**. It is a **pipeline** change, so `generated/allobj` moves and
   **byte-identity cannot be the gate** — giving scratch its own storage is a different stack layout
   by construction. Validating it means the nine gates plus the behavioural harnesses on those five.

★ For **`MdtBcl` the type IS derivable**, and the evidence is the **installer**, not the disassembly:
each `MdtBclAdd*` is registered as a callback on the very type it takes —
`(pMVar1->head).bclFunction = MdtBclAddBSJoint;` — so `constraint` is an `MdtBSJoint *`. That
resolves all sixteen mechanically. ⚠ What blocks it is the **offset map**, not the type: with the
installer types the offsets still do not all land (`MdtBclAddContact` 27 of 31, `MdtBclAddBSJoint` 4
of 18), and `0xb4`/`0xb8` miss for **every one of the sixteen** — a uniform miss on a shared `head`
field, i.e. a nesting-depth limit in `field_paths`, which recurses one level. Raising it naively
returns **zero** offsets, because the cycle guard caches an empty dict under `(tag, depth)` and a
deeper walk re-enters it. Fix the guard, then the depth, then re-measure the sixteen.

Lower priority, none of it blocking a scene: five more arena carve-ups
(`MdtKeaConstraintsCreateFromChunk`, four in `MdtWorld.c`), one sibling offset site at
`MdtPartition.c:334`, and 92 derived-field sites (44 genuinely ambiguous, 48 declined).

⚠ **Error counts move between runs** — ASan uses `-fsanitize-recover`, so how far a scene gets
changes what it reports; ragdoll has shown 1 and 3 on consecutive runs of the same binary. Read the
site list, not the number.

New passes this leg: `tools/fix_arena_carve.py`, `alloca` support and a member-expression base in
`fix_literal_offsets.py`. Engine head `ca0716f`, still unpushed.

New passes: `tools/fix_strides.py` (renamed from `fix_word_loops.py`), `tools/fix_literal_offsets.py`,
`tools/fix_derived_fields.py`, all wired into `test/lp64_pipeline.sh`. Engine head `3d5d90f`,
still unpushed.

---

★★★ **2026-08-28 (first leg) — the recovered Karma now RUNS RIGHT on the web.** The owner played it and
reported physics that ran and misbehaved: vehicles sinking through terrain until
`bDestroyOnWorldPenetrate` blew them up, every KActor falling through the floor, friction too high,
ragdolls with no joint limits. **All of it is fixed and measured.** Four real defects, one
regression of my own, one pre-existing glue race — and the method matters more than the list.

**Pushed heads (2026-08-28)** — monorepo `main` = `f8058ea`, engine-ut2004 `karma/decompile` =
`669781e`. Both clean fast-forwards, 0 behind. Browser suite **51/51 (36.9m)**, `yarn gates` all
green, `yarn test` 15/15.

| defect | where | how it was found |
|---|---|---|
| numeric conversion where the original moves 4 bytes | `McdSphere`, `McdTriangleList` | complement bisect on a new per-frame body trace |
| `.ka` joint booleans parsed as floats → **joint limits never enabled** | `MeAssetDBXMLInput_1_0` | complement bisect scored on ragdoll invariants |
| an x87 80-bit intermediate rounded to `float` | `MeMath::MeQuaternionFromTM` | same, on the residual |
| **my own `_UNICODE` guard regression** (tenth session) — broke every native ragdoll | `KUtils`, `KSkeletal` | `#error` inside the real TU |
| `persistNow()` resolved before its IndexedDB writes committed | `packages/glue` | the E2E suite going 51→50 twice |

★ **THE METHOD, and it is the reusable part.** Nine gates and 145 objects read green while the game
was visibly broken, because every gate here holds ONE object against the original in isolation —
`difftest_pair` reads byte-identically before and after the fix, since it links the geometry
objects from the shipped library and the broken accessor was never in the loop. **"145 objects
pass" is a statement about 145 separate links, not about the program.** What found all four was
`karma-decomp/test/ktrace_*` (per-frame body state from inside `KTickLevelKarma`) plus
`ktrace_subst.sh` — rebuild with a chosen SET taken from the shipped library, both controls first,
then the COMPLEMENT (keep one family of ours), which has no blind spot when two objects are
defective, and two were.

⚠ **A CONFIDENT, WELL-REASONED HYPOTHESIS WAS WRONG.** The handover's ranked suspects led with
`MdtContactParams` because friction is a dynamics concern; `keep Mdt` MATCHED and the whole family
is innocent. Collision was handing dynamics a wrong radius and every downstream effect looked like
a dynamics bug. Bisect before believing.

★ **NEW ORACLE: the owner supplied UT2004 v3369's 64-bit build.** `metoolkit/lib.rel/
win_amd64_single/*.lib` is real x86-64 COFF, **not stripped, 1,089 symbols** (the loose `.obj`
files beside them are MSVC LTCG and disassemble to nothing). MSVC x64 has no x87, so float
association is written down there — the question `assoc_scan.py` says it "decides nothing" about.
**And it decided that the obvious fix is wrong**: the order is instruction scheduling and differs
per ROW of one function, our sites are mostly already correct, and the two shipped builds sometimes
disagree with each other. Survey recorded in `karma-decomp/assoc-survey.txt`; **nothing changed**,
because wasm already reproduces i386 to 0.007° so there is no acceptance test for that class.
**The same library is the unblock for Android's LP64 struct layouts** — its field offsets *are* the
layouts `layout_check.py` can only bound. That is the recommended next step, with coverage triage
(`tools/census_report.py`: **656 of 2,025 functions have ever executed**) after it.

Detail lives in `engine-ut2004/karma-decomp/proven.txt` — entries `MCD-GEOM-FLOAT-FIELDS`,
`UNICODE-GUARD-REGRESSION`, `COVERAGE-CENSUS`, `ASSOC-SURVEY`.

---
