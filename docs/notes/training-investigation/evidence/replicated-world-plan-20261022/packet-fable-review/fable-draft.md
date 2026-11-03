# Fable design: replicated-world same-camera two-GPU plan

## Conclusion first

Feasible as a **bounded experiment**, not a predicted win. Three facts decide the plan shape:

1. **No declared world-gradient equivalence contract exists.** Summing two complementary row-partitions in FP32 cannot be byte-equal to one native pass (accumulation order), so no existing exact gate transfers. The plan must separate *immutable existing screen gates* (reused unchanged) from *one prospective six-field parity decision* that is escalated, never inferred post hoc.
2. **The worker must not own optimizer state.** `_fpbo_validate_seam` (EngineOptim.cpp:317-388) couples Capture to moments; the only clean route is splitting capture-input validation from update validation, not allocating 148MB of worker moments to appease a validator.
3. **Fit and transport are unknown, not disproven.** Worker components ~384MB plus screen/sort/loss/pool; authority adds its own capture 236MB and must *accumulate the worker return in place* (no third 236MB merge buffer). Admission is a measured complete-route critical path, read from receipts, not byte extrapolation.

Disposition: expect S0–S4 to complete; S5/S6 may retire on measured transport or absent speedup. Any outcome is a documented closure, not a "win" unless the three-pair protocol passes.

## Finite state graph (autonomous)

| State | Entry | Exit / disposition |
|---|---|---|
| **S0 Prepare** (no GPU) | worktree HEAD 9c56cfb9 + uncommitted preserved | lint gate (prose ≤3 lines) + `build_develop.bat` Vulkan GUI-off patented-off compile. Budget: 3 consolidated repair rounds, each lint→compile. Fail → STOP, report, zero arms spent. |
| **S1 Single-GPU seam** | S0 pass | New g1 flags pass on one GPU (see Tests). Substantive budget: 2 repairs per failing flag; a third failure retires that slice. |
| **S2 Receipts** | S1 pass | Memory (pool accounting both processes), transport (actual pinned route, fenced), source identity. Retire if worker peak > 12GiB headroom or route critical path exceeds the native authority per-step interval it must hide under. |
| **S3 Two-GPU one-cut proof** | S2 admit | Fixed cut (one aligned row boundary, halo=(11<<(scales-1))-1), 1 update, input 847: existing screen gates + roundtrip exact + parity *diagnostic* reported. |
| **S4 Lifecycle/topology** | S3 pass | 4 updates spanning densify/prune epoch, lost-worker injection, stale-epoch rejection. |
| **S5 Profile + causal** | S4 pass | SS_PROFILE presence, snapshot deltas at 8/20/32; one causal intervention (worker skips raster bwd → measures hidden vs exposed time). No per-kernel waits/query pools. |
| **S6 Matched timing** | S5 done | Unprofiled, 3 alternating N/C,C/N,N/C pairs, 32 updates each, strongest native auto selector. ≥5% pair mean in every pair and each late block faster, else "no win". At most one documented infrastructure replacement. |
| **S7 Report** | any terminal | Ranked report; cleanup; private evidence preserved outside public docs. |

No retry is performance-driven; S6 runs exactly once per arm.

## Slices, files, owners (one owner each)

**Slice A — Identity/protocol contract** (owner: protocol). `ImageStripExecutor.cpp` Frame (:119-150) gains: source/config/build/schema hash, full_step, snapshot_generation, topology_epoch, capacity, live_N, K/active_SH, world-ID-map hash, owned rows + halo rows, mode=`ReplicatedWorld`. Authority rejects stale/duplicate/incomplete/non-finite/lost results *before* optim/publication, reusing existing inflight/lost/teardown guards.

**Slice B — Capture-only worker admission** (owner: engine seam). `EngineOptim.cpp`: split `_fpbo_validate_seam` into `validate_capture_inputs` (packed 3dgs forward, camera/intrinsics/radii, codec layouts, per-row clocks *read-only*) and `validate_update_inputs` (adds moments). `engine_fpbo_capture_data_gradients` on the worker uses only the former; authority External keeps full admission unchanged. Reuse `FpboLaunchReset` RAII; reject nested override rather than leak (:379-387,576-579). Capture keeps clock-skip (:466-475). Trade-off explicit: worker saves 148MB moments; if the split proves infeasible, that is a reported blocker, not silent allocation.

**Slice C — World snapshot dispatch before projection** (owner: forward). Move worker dispatch from post-binning (EngineForward.cpp:396-400) to before native projection (EngineTrainStep.cpp:143-153). Worker replaces current "install prepared screen views" (ImageStripExecutor.cpp:1336-1355) with "install canonical world values (bytes+bounds, SH q16+float2, non-SH float) + appearance preimages + world-ID map", then runs native projection/bin/forward on its owned rows+halo. No re-encoding, no delta codec.

**Slice D — World reduce + External** (owner: backward/optim). Between screen VJP stash and optim+density (EngineTrainStep.cpp:286-291): worker captures six FP32 fields, returns them; authority accumulates in place into its own capture buffers in fixed order (authority then worker). Then select External *instead of* Internal at the native optimizer entry — never External followed by Internal. Density score uses merged mean gradient (fpbo.slang:432-436); Max/Sum/Avg merged per existing finalize rules; radii/accum/clocks authority-only.

**Slice E — Collectives** (owner: loss/appearance). Reuse phased interleaved collectives (ImageStripExecutor.cpp:334-346,1460-1489): global RGB max(MaskTotal,1), SSIM scale weights, PPISP 9-param grad sum and grid image_grad sum before authority AdaGrad/Adam+TV/PPISP regularization. Non-9-param PPISP models reject. Worker keeps appearance-optimizer-free path (EngineLoss.cpp:769-778).

**Slice F — Tests** (owner: g1). New flags in `g1_native_proof.cpp`, no edits to existing fixtures.

**Slice G — Receipts/profiling/timing scripts** (owner: ops).

## Tests (decisive, finite)

Single GPU (S1):
- `--rw-roundtrip`: Capture on full image → restore → Internal → restore → External with same fields → **all bytes exact** (reuses :370-385 criterion).
- `--rw-split-emul`: two partitions emulated sequentially on one GPU; candidate run twice → **byte-exact candidate/candidate repeat** (determinism of the new path). Empty/invisible rows → byte-zero world gradients, clocks advance once (modelled on :8878-8978).
- `--rw-capture-only`: worker-style engine without moments admits Capture; External on same engine is rejected with a named error.
- `--rw-identity-reject`: stale epoch, duplicate generation, truncated/non-finite return all rejected pre-update; pre-step state bytes unchanged.

Two GPU (S3/S4): existing one-update screen gates immutable (owned RGB/last-IDs exact vs two native references; loss/appearance ≤1e-6 maxabs, ≤1e-3 relRMS; raster bounds; exact-zero/native-repeat). Plus **parity diagnostic**: merged six fields vs native full Capture, per-field maxabs/relRMS **reported only**.

## Unresolved acceptance choices (escalate, do not infer)

1. **Six-field world-gradient parity threshold.** No existing gate applies (image-average rtol at :7440-7520 is over independent images; generic G1 atol=0 means byte equality). Conservative proposal: adopt the generic G1 form `|x−y| ≤ atol + 0.003·max(|x|,|y|)` with per-field atol = 1e-6·field-RMS, *prospective, owner-approved before S3 results are seen*. Until approved, S3 passes on screen gates only and is labelled "screen-only evidence".
2. **Post-update state parity.** One-ulp divergence after External is expected; whether a 4-update CPU-decoded finite/schema check suffices for "bounded completion" (yes, proposed) versus "deployable" (needs separate quality campaign, not in this plan).
3. **Lost-worker disposition.** Authority holds only partial capture; proposed conservative: reject step, write pre-step safe checkpoint, terminate the experimental run (clean cutover, no silent native fallback mid-run). Alternative (re-run step natively) doubles work and blurs timing; rejected.
4. **Halo gradient ownership.** Proposed: worker returns gradients from halo rows too (needed for correct SSIM/pyramid), authority sums all; no masking by ownership. If Astra proposes owned-only world gradients, that is a correctness disagreement to resolve by the parity diagnostic.

## Memory and transport receipts

Authority: canonical 148MB + moments 148MB + capture 236MB (worker return added in place via staging chunks through existing pinned route; fences bound host mapping lifetime, :1140-1158). Worker: canonical 148MB + capture 236MB + screen/sort/intersections/raster/loss/pool. Receipts: pool peak per process, free VRAM after planned growth ≥10GiB, per-step route times (snapshot broadcast, return) measured inside the real step with existing fences — presented as admission inputs, never speed claims. Foreign jobs inspected, never terminated; one process per GPU.

## Profiling and causal intervention

SS_PROFILE by presence before main; snapshot differences at 8/20/32 boundaries. One causal arm: worker performs projection/forward but returns zero capture (authority sums nothing) — isolates transport+sync cost from gradient compute; a second arm skips return entirely. Worker coverage honestly incomplete; admission does not depend on worker-side kernel timing. Both SS_PROFILE/SSPLAT_PROFILE removed for S6; stderr checked for absent profiler on both processes.

## Budgets

- Preparation (S0): 3 lint→compile rounds.
- Seam repair (S1): 2 repairs per flag, slice retire on third.
- Receipt/admission (S2): zero repairs; measured facts only.
- Two-GPU gates (S3/S4): 1 launcher/infra recovery (documented), 1 substantive repair per failing gate.
- Timing (S6): zero retries; one documented infrastructure replacement for incomplete launches.

## Expected disagreements with Astra (Astra draft not supplied; these are predictions, not claims)

- Worker moments allocation for validator convenience (Fable: forbidden without explicit trade-off).
- Where the sum happens (Fable: authority in place; worker-side sum needs a second transport hop).
- Inventing a parity tolerance from first results (Fable: escalate before S3).
- Native fallback on lost worker (Fable: reject+checkpoint).

## Closure

Camera-compaction remains deferred; retired spatial portfolio stays closed. No CUDA, commits, push, PR, or default promotion. Private paths and worktree evidence stay out of public docs; raw logs/receipts preserved privately. Bounded completion = S0–S4 plus S6 run with ranked report; deployable win = S6 three-pair pass *and* later owner-approved seeded quality campaign, which this plan does not launch.
