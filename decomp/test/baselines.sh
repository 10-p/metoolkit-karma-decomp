#!/usr/bin/env bash
# baselines.sh — the numbers these gates are SUPPOSED to produce.
#
# ---------------------------------------------------------------------------
# WHY THIS FILE EXISTS, AND IT IS THE MOST IMPORTANT THING IN THE TIER.
#
# Three of the standalone gates EXIT NON-ZERO ON A CORRECT TREE, and always
# have. `proven.txt` says so in as many words:
#
#     "THE FULL DIFFTEST REPRODUCES THE DOCUMENTED BASELINE EXACTLY. 14 pairs,
#      200,000 each: IxBoxBox 1 count, IxSphereTriList 137 dims,
#      IxCylinderCylinder 1 count + 20 dims, the other eleven 0/0/0. The
#      aggregate exit is 1 — those three FAILs ARE the baseline, not a
#      regression, and a future session should not read them as one."
#
# and HANDOVER.md §4 says the same about substitute_test.sh: read the per-object
# lines, never the summary, and never the exit code.
#
# A runner that reads those exit codes reports three failures on a perfect tree.
# That is worse than no gate: it trains the reader to skip the red. So the tier
# asserts on the MEASURED BASELINE instead, and a change in either direction —
# a new divergence OR one that disappeared — is a finding.
#
# ⚠ A NUMBER HERE MOVING IS NOT AUTOMATICALLY A BUG, AND MUST NOT BE EDITED TO
# MAKE THE GATE GREEN. It means the recovery's behaviour changed. Find out why,
# record it in proven.txt, and then update this file in the same commit.
#
# Measured 2026-08-30 on the relocated repository, and A/B'd against
# engine-ut2004's karma/decompile tree object-for-object: identical.
# ---------------------------------------------------------------------------

# --- difftest_pair.sh, all 17 pairs, 200k transforms each ------------------
# "<pair> <different-ret/touch> <different-contact-count> <different-contact-dims> <different-values>"
# where <different-values> counts the pairs that agree in every decision and still
# have a contact position, normal or separation, or the result normal, more than
# 1e-3 apart. Anything not listed must be 0 0 0 0.
#
# The ret/touch and values columns are asserted since 2026-12-07. Until then
# check_difftest read the count and dims lines only, and the driver dumped a value
# outlier without counting it: a defect that flips only touch decisions, or a term
# swapped in a contact's position, passed the tier. Measured that day, nothing
# else changed: ret/touch 0 on all fourteen earlier pairs; values 2 on McdGjk
# (two cases, a contact 6.0e-2 apart at worst) and 20 on IxBoxTriList (up to 2.0
# apart; KIntersect bypasses that object, HANDOVER.md §3a), 0 elsewhere. The
# driver always dumped those as "contact position differs"; they are pinned now,
# not explained here.
KD_BASE_DIFFTEST="
McdBoxBoxIntersect                 0    1    0    0
McdGjkCgIntersect                  0    0    0    2
McdSphereTriangleListIntersect     0    0  137    0
McdBoxTriangleListIntersect        0    0    0   20
McdCylinderCylinderIntersect       0    1   20    0
McdBoxCylinderIntersect           28  199    1    9
McdBoxSphereIntersect            281    0    0    0
McdCylinderSphereIntersect         3    0    1    0
"

# IxBoxBox, IxSphereTriList and IxCylinderCylinder are the original three pairs
# allowed to differ at all. Their causes are recorded: IxCylinderCylinder's residue
# is smaller than the SHIPPED library's own run-to-run self-consistency (KD_JITTER:
# 9,744 count_diff / 975 dims_diff against itself at 1e-7 m input noise, versus our
# 1 / 20), which is why CYLCYL-GRIND concluded that closing it "would demand more
# consistency than MathEngine has".
#
# The last three rows are Unreal II XMP's tyres (2026-12-07; pair_cases.h makes their
# cases, six categories). Every difference is x87 rounding at a knife edge, localised
# function by function against the shipped copies (proven.txt XMP-PAIR-GATES), and
# smaller than MathEngine's own KD_JITTER departure on the same cases (175 ret / 641
# count / 238 dims; 57 ret / 602 dims; 75 ret / 446 dims):
#   IxBoxSphere       280 at a sphere EXACTLY at the contact tolerance (near-miss at
#                     gap = eps, grid's exact ties), the 281st 4e-5 beyond it at the
#                     bay, where floats are 6e-5 apart. gcc 15 inlines the static
#                     McdVanillaOverlapOBBSphere that gcc 3.2 kept out of line, and the
#                     x87 then compares the relative position at 80 bits where the
#                     shipped code had stored it as floats: kept out of line, the
#                     object is BIT-IDENTICAL to the shipped one on all 200,000.
#   IxBoxCylinder     the static McdVanillaSegmentCylinderIntersect (28 ret, 195 count:
#                     a .constprop clone, and tInMax rounded at other points than the
#                     shipped spills — return and tOutMin never differ, 1.7 M calls)
#                     and OverlapOBBCyl's own body (4 count, 1 dims, 8 values: the same
#                     equal-depth contacts in another order, or another point of a flat
#                     cap contact, where an axis ties).
#   IxCylinderSphere  OverlapCylSphere: 3 ret at gap = eps exactly, 1 dims (side or rim
#                     at a near tie, at XMP-Garden's float spacing).

# --- substitute_test.sh, per scene -----------------------------------------
# "<scene> <ran-cleanly> <crashed> <bit-identical> <diverged> <FAIL objects>"
#
# MdtPartition is BIT-IDENTICAL on all three scenes since 2026-11-26. Until then it
# diverged on every scene from step 1 and FAILED the ragdoll scene, for a reason
# this file did not know: MdtUpdatePartitions cleared an added constraint's flag
# through a stray alloca (proven.txt ALLOCA-SHIFT-LIVE-RANGE; the numbers moved
# 143/1 -> 144/0, 141/3 -> 142/2, 144 1 140 4 MdtPartition -> 145 0 141 4 -).
# The remaining divergences are the collision path — the harness itself
# annotates them "expected if on the collision path".
#
# scene_car and scene_hinge (2026-12-06, Unreal II XMP's car wheels, hinges and cone limits): MdtCarWheel,
# MdtConeLimit, MdtHinge, MdtLimit and MdtUtils are bit-identical on both. The three that are not each come down
# to one function (bisect_object.sh) whose every call ab_joint.sh compares with the shipped one — the same rows,
# values within x87 rounding (at most 1.2e-7): MdtBcl is MdtBclAddCarWheel (car, first at the landing on the
# suspension limit, step 39, 6.5e-7) and MdtBclAddConeLimit (hinge, step 40, 1.4e-8); MeMath is
# MeQuaternionFiniteRotation (car: the tyres' fast-spin integration, step 221, 1.0e-7) and MeQuaternionFromTM
# (hinge: MdtBclAddHinge's angle, step 1, 7.0e-10); keaMatrix_PcSparse_vanilla differs on every scene. The car
# stays within the 1e-3 band; on the hinge scene Golem's elbow (stiff stops with restitution) amplifies them past
# it, as it amplifies MathEngine's own library one ulp away (0.39; vehicle_lp64.sh's envelope).
KD_BASE_SUBSTITUTE="
scene_chain             145  0  144  0  -
scene_boxes_on_plane    145  0  142  2  -
scene_ragdoll           145  0  141  4  -
scene_car               145  0  142  0  -
scene_hinge             145  0  142  3  -
"

# --- lineseg_lp64.sh, the default case set ----------------------------------
# "<geometry> <category> <cases>": differences from the SHIPPED library that the
# i386 SSE control reproduces case for case — the recovered source at EVERY
# pointer width, wasm32 included, so not this gate's question. Anything not
# listed must be 0. Asserted only at the case count on the first line.
#
#   aggregate degenerate 73 + end-inside 1: distances 1e-3 apart at 14-100 Karma
#     units of range (x87 against SSE in the cap's line-sphere cancellation; one
#     grazed child resolved differently, 0.31), and one normal where two children
#     are hit at the same point.
#   aggregate degenerate #2291: a 68-unit shot that truly enters the sphyl child
#     0.209 deep. The recovery reports the hit at 33.972; MathEngine's aggregate
#     returns a miss, while its own sphyl child, asked alone with fresh input
#     arrays, hits at 33.971. The candidate's answer is the same before and after
#     the float-sentinel repair; it was counted with the return-value cases below
#     until those were repaired.
#   convex: 0. Until 2026-12-06 random #1164 and #2027 were hits where MathEngine's
#     qhull and the true shape miss by 0.004: the earlier kd_convexhull.c stood
#     out of the true hull there. Its rewrite (exact visibility, qhull's float
#     tolerances; proven.txt, libMcdConvexCreateHull) agrees with both.
#
# ★ ZERO aggregate hit/miss cases otherwise. IxAggregateLineSegment ended
#   `return distance != 3.4028235e+38;` — a DOUBLE literal, which promoted FLT_MAX
#   never equals — and reported a hit on every miss: 2419 random, 1219
#   axis-parallel and 952 degenerate cases here. ghidra_clean's
#   type_float_sentinel_comparisons spells it as the float it is
#   (proven.txt FLOAT-SENTINEL-COMPARISONS); a hit/miss case in any of those
#   categories is that defect back.
KD_BASE_LINESEG="
cases-per-category 2500
aggregate end-inside        1
aggregate degenerate       74
"

# --- pair_lp64.sh, the default case set -------------------------------------
# "<pair> <category> <cases>": the recovered product at i386 with SSE math (c32)
# against the SHIPPED library where the case is NOT a knife edge (the shipped
# answer holds when its inputs move 4 ulps). c64 and wasm32 are c32 to the bit,
# so these are the recovered source at every width, not this gate's question.
# Anything not listed must be 0. Asserted only at the case count on the first line.
#
#   box-cylinder deep 3, edge 6: the contact count one apart (dims 0x6/0x7/0x9/0xa/
#     0xb), where the 1%-of-depth contact filter or the segment clip is decided by
#     x87 against SSE rounding that no 4-ulp nudge of the shipped library's inputs
#     reproduces — at 16 and 64 ulps 3 and 4 remain while 27% and 37% of the cases
#     become knife edges. The same kind as difftest's x87 residue for this pair
#     (199 count) and as MathEngine's own departure under KD_JITTER (641 count).
KD_BASE_PAIR="
cases-per-category 2000
box-cylinder deep           3
box-cylinder edge           6
"
