# Karma decompilation — status

**What this is:** UT2004's physics engine, rebuilt from the shipped binaries so the web, Android
and 64-bit versions can have vehicles and ragdolls. When this started they had no physics at all.

**Updated 2026-09-02.**

---

# ✅ COMPLETE FOR UT2004

Every code path UT2004 exercises is recovered, repaired and measured. Every target the game ships
on runs on the rebuilt physics. **If someone asks "what is the state of Karma", the answer is: done
for UT2004** — and the open items below are all about being a *general-purpose Karma SDK*, which
was never the goal.

## Where we are

| | |
|---|---|
| **Pieces of the original library the game still needs from us** | **none** |
| **Can MathEngine's original object code still be linked at all?** | **No — the build path was removed.** It is not "we choose not to"; there is no longer a way to. |
| Collision — does A hit B | done, proven in live matches |
| Movement — how things fall and swing | done, and the game runs on it |
| Loading vehicle and ragdoll files | done, and the game runs on it |
| **Web (wasm32)** | **ships** — 55/55 browser suite, Onslaught with vehicles and bots |
| **Linux 32-bit** | **plays** — the drop-in with every original piece deleted |
| **Linux 64-bit** | **plays** — 25-minute Onslaught match, 8 of 8 gametypes clean |
| **Windows 64-bit** | **plays** — and its physics is the 32-bit control's, to the last digit |
| **Android arm64** | **plays** — 23-minute Onslaught match on a real device |
| **Android armv7** | **plays** — the same match on the 32-bit slice |

## How "complete" was decided, so it can be re-checked rather than believed

Not by counting objects. By measuring which code the game **enters** and closing that set.

```
execution census   660 functions entered over two Onslaught matches
                   111 of 147 recovered objects entered; 36 never entered
open defects in the entered set                                     0
declined-but-unrepaired sites in the entered set                    0
   398 decline lines, 368 in entered objects, 262 already carrying a
   measured verdict, and the remaining layout exposure is 47 sites whose
   base is declared a pointer to exactly the type it indexes
```

The gates behind that, all green on 2026-09-02:

```
i386 acceptance      145 objects, 0 compile failures, 0 byte differences
run-standalone       12 passed, 0 failed
LP64 trajectory      byte-identical to the 32-bit control (md5 c31ed77b7323, K=1396),
                     and identical across two runs of the same binary
Windows x64          same gate, differs only at the 1e-17 floor (mingw libm vs glibc)
web artefact         sha256 6a380872… — the file the 55/55 suite passed on
```

---

## Found 2026-11-16 by the line-segment gate

**Repaired: every 64-bit build's ragdoll traces.** `IxSphylLineSegment` read the capsule's radius and
half-height at their 32-bit offsets, so on native x86-64, Win64 and Android every trace against a
ragdoll tested a capsule whose radius was an address. The generator now reads the registry that types
it; `test/standalone/lineseg_lp64.sh` is the gate. 32-bit and web: unchanged, byte for byte.

**Repaired 2026-11-17, at every width including the web: a trace that misses a ragdoll bone is a
miss again.** `IxAggregateLineSegment` compared a float against a double literal of FLT_MAX and so
reported a hit for every bone a trace missed (distance FLT_MAX, no position); McdSpace's line-segment
queries did the same with their `1e25` sentinel, and ten more comparisons read a float sentinel the
same way. The generator now spells each as the float the shipped instruction reads;
`test/standalone/float_sentinel.sh` drives them at the sentinel against MathEngine's library. The web
artefact changes in nine objects, in those comparisons only. Details: `docs/STATE.md`, 2026-11-17.

## Found 2026-11-26 by a second game, Unreal II

**Repaired: five defects in code UT2004 never enters.** Unreal II's native port links this product, and its
engine and Golem ragdolls use MathEngine's own broadphase (`McdSpace` and its axis sort, `CxSmallSort`), its
stepper (`MdtWorldStep`) and its contact-group handler (`MstSetWorldHandlers`), which UT2004 replaces with its
own. There: every `McdSpaceDestroy` freed the space twice (every width, the web included: the vtable's
complete-object slot held the deleting destructor); `MdtUpdatePartitions` cleared a flag through an
uninitialised stack word (every width — and it is why MdtPartition diverged on every scene here, from step 1);
and at 64-bit `CxSmallSort::New` and `Remove`, McdSpace's line-segment queries and its model iterator walked the
record table at its 32-bit shape, and a destroyed contact group's pointer was cleared by four bytes. Each is
repaired in the generator; `test/standalone/mcdspace_lp64.sh` is the new gate for the space. UT2004's physics is
unchanged (the trace gate reads the same `c31ed77b7323` before and after). Details: `docs/STATE.md`, 2026-11-26.

**Repaired the same day: three wasm32 traps in the same code.** Unreal II's web build stopped with "function
signature mismatch" in `McdSpaceDestroy` (the vtable's destructor slot, called with a type the destructor did
not have) and in the collision step (`McdBatchIntersectBucket` called each pair's intersect function with four
arguments where it takes two); `MePoolMallocAPI`'s free asked a `void` function for a result. Calls through
Ghidra's untyped `code` now take their callee's type in the generator, and `mcdspace_lp64.sh` runs its cases
under node as well, where such a call traps. The web artefact changes in those three objects. Details:
`docs/STATE.md`, 2026-11-26 (later).

## Gated 2026-12-06 for a third game, Unreal II XMP

**Its car wheels, hinges and cone limits: no defect, at any width.** XMP's KCars put every wheel on an
`MdtCarWheel` and set its suspension, steering, drive and brake every step; its maps' KHinges and KConeLimits and
its Golem ragdolls use the hinge and the cone limit. `scene_car.c` and `scene_hinge.c` make those calls with the
game's parameters. Each recovered object substituted alone: 142 of 145 bit-identical on each scene, the car wheel,
hinge, cone limit and limit objects among them; the other three come down to four functions whose every call
writes the same rows as MathEngine's, values within 1.2e-7 (`ab_joint.sh`). The whole product stays within 2.6x
of how far MathEngine's own library departs from itself one ulp away; at LP64 (gcc and the NDK's clang) and
wasm32 (-O2 and the shipping -O3 -pthread) the trajectories are bit-identical to the 32-bit control. Nothing
UT2004 links changed. Details: `docs/STATE.md`, 2026-12-06 (vehicles).

**Its tyres against chassis, crates and each other (2026-12-07): no defect, at any width.** XMP's vehicles call
`McdBoxCylinderIntersect`, `McdBoxSphereIntersect` and `McdCylinderSphereIntersect`, which UT2004 registers and
never calls. `difftest_pair.sh` now drives each (200,000 cases of XMP's shapes in six categories: resting, deep,
near the tolerance, on edges and corners, exact ties) against MathEngine's object, and `pair_lp64.sh` drives the
whole product through the interaction table as XMP's engine does: at LP64 (gcc and the NDK's clang) and wasm32
(-O2 and the shipping -O3 -pthread) bit-identical to the 32-bit control in all 36,000 cases. What differs from
MathEngine at i386 is x87 rounding at knife edges — less than MathEngine departs from itself under a 1e-7 nudge —
traced to two functions gcc 15 inlines or clones where gcc 3.2 did not; it is recorded, not repaired (a repair
reaches UT2004's objects). On the way the standalone tier learned to see a defect that changes only a contact's
position or only a touch decision, which it could not before. Nothing UT2004 links changed. Details:
`docs/STATE.md`, 2026-12-07.

## What is still open — and all of it is BEYOND UT2004

None of the following affects the game. They are listed so that "complete" is a precise claim and
not a vague one: this is a **UT2004 physics backend**, not a validated general-purpose Karma.

**1. Code UT2004 never enters (36 recovered objects).** Measured, not assumed. It includes five
constraint types the game never instantiates (`MdtLinear1`, `MdtLinear2`, `MdtPrismatic`,
`MdtSpring`, `MdtUniversal`, `MdtCarWheel`, `MdtRPROJoint`, …), the XML asset writer, the profiler,
debug draw, and `MdtLOD`. It compiles and it is byte-identical at i386; **it has never executed.**
A different game driving Karma differently would be relying on code no measurement here covers.
★ **Except, since 2026-12-06, what Unreal II XMP's vehicles and hinges run:** `MdtCarWheel` (26 of 27
functions), `MdtHinge`, `MdtConeLimit`, `MdtLimit`'s stops, motor and controller, and their solvers
(`MdtBclAddCarWheel`, `AddHinge`, `AddConeLimit`) execute in two scenes made as XMP makes its cars, hinges and
Golem joints, against MathEngine's library at i386 (and call by call) and against the 32-bit control at LP64
and wasm32 (`test/standalone/vehicle_lp64.sh`, `ab_joint.sh`). No defect. UT2004 still enters none of it; the
36 is UT2004's count and stands. ★ **And since 2026-12-07, three collision pairs XMP's tyres call:**
`IxBoxCylinder`, `IxBoxSphere` and `IxCylinderSphere` count among UT2004's 111 entered objects only because their
registration runs at start-up; their intersect functions do not run in UT2004's census (Box x Sphere did once:
5,101 calls in a 900 s match on ONS-UCMP-ABC-ECE). They are driven now at i386 against MathEngine's objects and at LP64 and wasm32
against the 32-bit control (`difftest_pair.sh`, `pair_lp64.sh`). Their `...SafeTime` functions are not: neither
game calls them.

**2. `MdtLOD` carries two known 64-bit defects.** `bodyArray` is read four bytes wide where the
field is eight, and the partition cursor steps `0x14`, which is the element size at 32-bit and half
of it at 64-bit. UT2004 cannot reach them — the engine's only call site is guarded by
`rowCount > maxMatrixSize` with `maxMatrixSize = 0x7ffffffc`, and a breakpoint fires **zero** times
in a 235-second match. ★ **Anyone calling `MdtWorldSetMaxMatrixSize` with a real bound makes both
of them live.**

**3. Three objects do not compile** — `McduDebugDraw`, `MeASELoad`, `MeFGeometryFromMesh` — and five
more have no usable dump (`McdVanillaCore`, `MeMemoryCpp`, `MeString`, `keaStuff`, `version`). The
engine's only references to them are dead-stripped: the linked binary contains no `MeASEObject*`
symbol at all. A consumer that *does* call them has nothing to link.

**4. The convex hull is a replacement, not a recovery.** 13 shipped members (qhull) are stood in for
by a hand-written `kd_convexhull.c`, validated against the original's contract (894 canonical lines,
agreeing except last-digit float noise in one normal component). It is correct for what UT2004 asks
of it; it is not qhull.

**5. Nine objects compile with `TODO`s in their prelude**, and 13 unmodelled `extraout_*` values are
proven inert rather than modelled.

**6. Two truncation-census rows are closed as "near-miss"** (`MdtPartition` 143, `keaDebug` 665/684)
because a whole-function rule cannot separate two live ranges of one Ghidra local. The live-range
guard added on 2026-09-02 is the tool to revisit them with. Both are in code the game does not enter.

**7. ~~McdSpace's line-segment queries fault at 64-bit.~~ Repaired 2026-11-26** (the four `0x98` sites in
`McdSpace.c`, with CxSmallSort's own; `float_sentinel.sh` runs its McdSpace cases at 64-bit again and
`mcdspace_lp64.sh` gates the space). Still open in the same object, and reached by neither game: the marker
moves' culling-table branch reads the other record's culling fields through `Link`-typed indices
(`pLVar12[2].mPrev`, `pLVar12[3].mNext`), which `fix_index_layout` declines as "a traversal, not an object".
Read as wrong at 64-bit by the Unreal II port, not measured here; only a model inserted WITH a culling table
reaches it, and neither UT2004 nor Unreal II inserts one.

**8. `MeAssetDBXMLOutput`'s `KaFileWriteXML_1_0` (the .ka asset writer) is mis-recovered.** Its alloca model
takes a `sprintf` cursor for its first block and drops a loop index Ghidra reused as a later block's size.
Neither game writes `.ka` files; no gate exercises it. `docs/STATE.md`, 2026-11-26.

---

## The risks worth remembering

- **Per-object gates are blind to integration defects.** `145/145 · 0 byte differences` has been
  green for a crash, an uncompilable branch, a doubled pointer stride and a heap under-allocation.
  The trajectory trace against the 32-bit control is what caught every one of them, and it is now a
  gate that runs (`ktrace_gate.sh`) rather than a step someone remembers.
- **A green offline scene is not a running game.** `MeAssetDBXMLIO` passed every offline gate and
  killed the engine before a match started.
- **Reachability arguments have been wrong here before.** Item 2 above is an argument backed by a
  breakpoint; if the guard ever changes, it stops being one.
