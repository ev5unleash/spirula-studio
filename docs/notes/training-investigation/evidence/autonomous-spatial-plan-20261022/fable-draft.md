# Fable draft: bounded autonomous multi-GPU execution plan

Scope: a new "Current execution" section appended to `docs/notes/multi-gpu-training-execution-plan.md` in the existing worktree; the closed ledger stays untouched. Everything below is a plan; nothing has been run.

## 1. Finite state machine

Each state has one of four exits. "Advance" is automatic. "Retire" closes that branch and moves to the named successor. "Block" stops with a recorded external cause. "Complete" ends the graph with a ranked report. Total admitted candidates: **one** spatial candidate, plus **one** replacement only if the first retires at S3 (correctness), never on timing. No wall-clock limits; counts are the bound.

| State | Kind | Work | Advance | Retire → | Block |
|---|---|---|---|---|---|
| S0 Preflight/provenance | evidence | Discover: both GPUs idle of foreign jobs (inspect, never kill), Y: dataset reachable with private checksums matched, ≥10 GiB free after planned growth (profile logs + 3 pairs × 2 arms × checkpoints), worktree builds with `build_develop.bat -DSS_BACKEND=vulkan -DSS_BUILD_GUI=OFF -DSS_ENABLE_PATENTED=OFF`, uncommitted changes stashed-in-place (recorded `git status` hash, not stashed), step-10000 source checksum unchanged, config resolver target check passes | all true | — | any false after one retry → Block (human) |
| S1 Attribution | evidence | Per-kernel SS_PROFILE on row arm and native b1 arm (§2) | profile decoded, intervals labelled | — | profile tooling cannot label a kernel → Block only if attribution of *every* candidate kernel is impossible; otherwise mark unknown and continue |
| S2 Selection | decision | Apply the upper-bound rule (§2) to rank candidates | exactly one candidate passes | none passes → S7 | — |
| S3 Operator/source/lifecycle gates | implementation + correctness | Smallest change (§3); one-update gradient/appearance proofs, raw-ingestion cases, worker-loss refusal, STOP/resume targeted checks | all PASS with identity criterion (§4) | any FAIL after one repair attempt → retire candidate; admit replacement once, else → S7 | — |
| S4 Microtiming | microtiming | Same SS_PROFILE windows as S1 on patched row arm | patched kernel time decreased by ≥ half its S1 estimated waste | otherwise → S7 (change kept behind opt-in, labelled "no measurable saving") | — |
| S5 Matched end-to-end | drained e2e | Exact prior protocol: three alternating 32-update pairs, 8 warmup, two 12-update drained blocks, row(patched) vs native b1, PPISP staged in both arms, Y: dataset, step-10000 source copy | ≥5% paired-mean gain in **every** pair | otherwise → S7 with portfolio entry | storage/foreign-job condition fails mid-run → owned workers refuse publication, clean orphans, re-check S0 once, else Block |
| S6 Qualification screen | correctness/quality | Four-update diagnostic (24 fields/28 arrays, nonfinite=0), owned-output identity vs unpatched row (§4) | PASS → **Complete: "timing-qualified candidate (screen-level)"** | FAIL → candidate retired, → S7 | — |
| S7 Fallback feasibility | evidence/design | World-gradient exchange sizing and compact-camera dependency audit (§5) | deliverable written | — | — → **Complete: negative/inconclusive portfolio + fallback verdict** |

Terminal results: (a) timing-qualified candidate with screen-level correctness, explicitly not deployable qualification; (b) completed negative/inconclusive portfolio with fallback verdict; (c) external blocker with reachable work finished and recorded.

## 2. Profiling/attribution scope

**Run count:** 2 arms (row, native b1) × 3 warm windows of 12 updates after 8 warmup = 6 windows, 72 updates total, at step-10000 source, batch-one objective, PPISP staged. No new framework: SS_PROFILE plus existing proof tooling and the decode script used for the 24-field diagnostic.

**Metadata per window:** arm, candidate build hash, worktree dirty-state hash, GPU IDs, driver, dataset root letter (Y:), source checkpoint checksum reference (private evidence pointer only), per-kernel GPU interval per update, the existing snapshot/mapping/join intervals, work_rows/owned_rows/halo per device.

**What it proves:** per-kernel GPU time in each arm; the ratio `T_k(row)/T_k(native)`. It cannot prove how much of a kernel's time is *attributable* to non-owned pixels (occupancy and tail effects are nonlinear), nor can overlapping transport intervals be summed into a budget.

**Decision rule (upper bound, not lower bound).** For kernel k define `waste_k = T_k(row) − T_k(native) × (work_rows_k + halo_k)/H`, i.e. the time row spends *beyond* a perfectly proportional dispatch over the rows it must legitimately touch. This is the **maximum** saving a dispatch-extent change can deliver; real savings are smaller. Required gain `G = 0.05 × T_native_update + max(0, mean current row deficit)`, using the three measured pairs (9.87% slower, 3.09% faster, 7.56% slower → mean ≈ 4.8% slower), so G ≈ 10% of native update time. Admit candidate k only if `waste_k ≥ G` in all three windows. If no single kernel family (PPISP staged bwd, bilagrid grid-grad, SSIM, RGB loss, ingestion) meets it, S2 retires to S7 *honestly*: even perfect waste removal cannot reach the gate. This uses the upper bound only to reject, never to promise.

Expected candidates by source evidence (ranked by plausibility, confirmed only by S1): (1) PPISP staged backward full `ceil(HW/64)` groups + full-partials reduce (`PpispImage.cpp:258-280`, `ppisp_image.slang:250-333`); (2) bilagrid PPISP-RGB grid gradient corner load/q16 decode before owned clip (`bilagrid_ppisp.slang:394-470`, `Bilagrid.cpp:590-706`); (3) raw ingestion dispatch (`ImageStripExecutor.cpp:1332-1420`, unattributed today — S1 must label it before ranking); (4) SSIM halo (`fused_ssim.slang:176-419`) — admissible only with a producer-validity proof, see §7.

## 3. Smallest source changes and drift constraints

| Candidate | Change | Must stay identical | Numerical evidence before timing |
|---|---|---|---|
| PPISP staged bwd | Dispatch groups only for `[gt_begin*W/64, ceil(work_end*W/64))`; either zero non-dispatched partials once per update or clip the final reduce to the dispatched range; shared param reduction indices unchanged | Partial buffer layout `B*ceil(HW/64)*P`, P ordering, owned VJP guard, overexposure denominator on original B,H,W | Owned gradient outputs bit-identical to unpatched row (adding exact zeros cannot change float sums); param reductions identical; empty-work device produces identical zero contribution |
| Bilagrid grid-grad | Move owned-range clip before corner load/decode/barrier; keep barrier count per workgroup uniform (early-exit must not create divergent barriers) | Global `hi/(h-1)`, q16 index/bounds, full grid strides, image-grad non-owned zero writes | Grid gradient bit-identical; a divergent-barrier regression would show as hang or nonfinite in the four-update diagnostic |
| Ingestion | Only if S1 shows it ≥ G; restrict warped-face/prefix work to the selected face/owned range | Face selection, zero prefix below gt_begin | Raw ingestion 10 camera + 9 row cases PASS unchanged |

Explicitly **not** changed: `ImageStrip.cpp` halo formula `(11<<(scales-1))-1 (+2 depth)`, zero_outside prefix/suffix clears, raw-stats combine order, RGB loss ownership guard, SSIM halo arithmetic.

Coverage without combinatorics: reuse the existing 10 camera / 9 row raw cases (they already span u8/u16/masks/image-color/K1-warped/K2 two-face) plus three targeted additions in the same harness: empty-work device (owned_rows=0), full-image single device (owned=H), and odd H with cut not aligned to 64 at the deepest scale. Multiscale is covered by the existing scales in those cases; no new matrix.

## 4. Numerical and quality limits

- **Correctness criterion:** for dispatch-extent-only changes the natural expectation is bit identity of owned outputs vs unpatched row; use the existing one-update gradient/appearance comparators in identity mode. No tolerance is invented; identity is derived from the change class.
- **Row-vs-native equivalence is not a gate.** Observation cohort 960921 is not stable row identity; the .57672/.58966 means remain diagnostic. The four-update diagnostic requires only nonfinite=0 and decoded shape/field counts unchanged.
- **Quality:** no accepted full-update threshold exists and no long campaign is authorized. Therefore the best terminal label is **"timing-qualified, correctness-screened candidate; deployability requires a separately designed paired quality campaign (seeded, ≥2 repeats per arm, 108 held-out, pre-registered PSNR/SSIM tolerance)."** That campaign is a deliverable *specification* in the report, not executed here.
- The existing b1/b2 30000/15000 unpaired PSNR comparison stays cited as a single stochastic observation.

## 5. Fallback contract (S7)

**Recommendation: end at feasibility; do not build either architecture in this plan.**

- *World-gradient DP:* each device projects all Gaussians for its camera and exchanges per-Gaussian world gradients. Deliverable: exchange size = active Gaussian count × gradient parameters × 4 B (from the actual param layout in source, not assumed), per update, both directions; compared against measured row transport (59.18 MB in / 34.62 MB out, mapping 3.5+6.2 ms CPU memcpy) and the camera-parallel deficits (13.4–26.9% slower than native b2). Verdict rule: feasible-to-build only if exchange bytes ≤ current row transport *and* the design is camera-parallel (batch-two) — meaning it must first beat native b2, a lane already 13–27% behind with no peer transport. Expected verdict: not justified without demonstrated device-to-device transport. Building it would add a batch-two arm the constraints already rank behind.
- *Compact camera:* Gaussian-major rows interleave cameras (`gid=idx/C, cid=idx%C`); needs gather, projected-ID map, intersection rewrite, VJP scatter, with global world IDs/density. That is a transport rewrite across projection, tiling and backward: scope expansion by the brief's own definition. Deliverable: dependency list with file:line of every buffer whose layout changes, and a count-bounded staged plan for a *future* authorized task.

Why not build: both are batch-two designs that must clear native b2 before batch-one comparison; current evidence shows no transport primitive to make that plausible, and building either inside an autonomous plan with no approval pauses is exactly the "real scope expansion" that should block.

## 6. Resources, lifecycle, cleanup, human triggers

- One process per GPU; foreign jobs inspected at S0 and before each S5 pair; if a needed GPU is foreign-occupied on two checks ten minutes apart, Block (do not wait indefinitely).
- Source: originals never written; all arms run from a separate working copy with original/new identity recorded; checkpoint-local config wins.
- Owned worker failure → refuse publication, remove orphans, record in portfolio; STOP/resume checked once at cuts 10000→10003→10007 on the patched build only.
- Cleanup: delete profile logs over 10k tokens after extracting ranges, remove working copies and temp checkpoints, keep worktree uncommitted changes intact; no commits/push/PR, no Caddy.
- Final report: ranked table of every state exit, per-kernel waste table, pair-by-pair e2e results, identity results, fallback verdict, quality-campaign specification, exact blocker (if any).
- **Human genuinely needed only for:** external prerequisite unreachable (Y:, GPUs, storage, unbuildable clean worktree); conflict with uncommitted changes in a file the candidate must touch; any need to drop SSIM/multiscale halo arithmetic (correctness-contract change); any decision to build §5 architectures.

## 7. Risks and disagreements with the parent graph

1. **"Spatial-work candidate" may be the wrong axis.** The row deficit could live in snapshot/mapping/join (overlapping, unsummable) rather than kernel waste. S1 must attribute transport intervals alongside kernels; if `waste_k < G` everywhere, the honest exit is S7, not a second tweak.
2. **Three-pair protocol has low power** (spread 13 pp between pairs). I keep it for comparability but the "every pair ≥5%" rule means a true 5% candidate can fail; label that "inconclusive", not "negative".
3. **"Qualification if successful" overstates.** Only a timing/correctness screen is deliverable; the plan must say so.
4. **Bypass criterion must be explicit.** The upper-bound rule above is my proposal; without it "bypass if unsupported" is a judgement call.
5. **SSIM halo is the largest non-owned arithmetic but the riskiest**: dropping it changes the correctness contract unless producer validity is proven.

**Question for Astra:** Do you accept the upper-bound rejection rule (`waste_k ≥ G` with G ≈ 10% of native update time), and which single kernel family do you predict clears it — or do you believe the SSIM/multiscale halo makes row work fundamentally ≥ (owned+halo)/H so that no dispatch-extent change can reach the gate?
