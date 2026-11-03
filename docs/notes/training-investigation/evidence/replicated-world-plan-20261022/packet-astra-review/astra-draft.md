## Conclusion

Proceed with a **bounded, experimental replicated-world design within the existing executor**, not a second trainer. Each GPU independently projects/bins the same immutable world snapshot, evaluates complementary owned rows with required halos, and captures native pre-regularizer world gradients. The authority sums gradients and performs **one** native appearance, optimizer, density/topology and publication sequence.

Two issues must be resolved explicitly:

1. **Worker capture admission:** the existing validator requires optimizer state. Split capture-input validation from update validation; do not allocate worker moments merely to satisfy it.
2. **Numerical acceptance:** same-camera spatial world-gradient and full ordinary-update equivalence have no approved threshold. Existing exact roundtrip and consumer gates cannot fill that gap.

This is an independent design based only on supplied artifacts; I performed no source inspection or experiments. Fable’s draft and parent integration were not supplied, so disagreements with them remain unassessed.

## 1. Shared contracts and implementation ownership

Use one owner per slice; all interfaces below are proposals unless already identified in the supplied facts.

| Owner | Files / symbols | Responsibility |
|---|---|---|
| Engine-seam owner | `EngineOptim.cpp`, existing `engine_fpbo_capture_data_gradients`, `engine_fpbo_step_from_data_gradients`, `FpboLaunchReset`; `EngineState.h` | Capture-only admission without moments; preserve strict authority External validation, native layouts and existing RAII. Explicitly reject nested overrides. |
| Runtime/protocol owner | `ImageStripExecutor.cpp` and existing protocol definitions | New replicated-world mode, versioned snapshot/result contracts, persistent worker, uploads, fences, phased collectives and failure handling. No second transport or trainer. |
| Train-step owner | `EngineTrainStep.cpp`, `EngineForward.cpp`, `EngineLoss.cpp`, optimizer-entry integration | Dispatch before projection; collect world gradients after backward screen stash; choose External **instead of** Internal; authority-only appearance/topology and publication. |
| Qualification owner | `g1_native_proof.cpp`, targeted harness/launcher, existing profiling/reporting | Deterministic tests, receipts, finite arm ledger, immutable gates, private evidence and public sanitized report. |

Settle shared contracts before parallel edits.

**Snapshot identity:** source/config/build/schema fingerprints; full step; snapshot generation; topology epoch; capacity/live count; K and active SH degree; world-ID map; owned rows/halos; camera, intrinsics and appearance identity. Results additionally identify collective phase and completion status.

Replicate canonical values and codec bounds **byte-for-byte**, not moments or reconstructed/reencoded values. Gradients use full-capacity six-field FP32 buffers with explicit live/unused semantics and world-ID indexing. Baseline transport includes full values plus appearance each step and full gradient returns; no assumed sparse/delta optimization.

Reject stale, duplicate, incomplete, nonfinite or mismatched results before any optimizer application. Keep upload storage alive through fences. No mutable authority snapshot while the worker consumes it. Topology invalidates replicas; require complete refreshed-state acknowledgement before the next step.

## 2. Finite autonomous execution graph

### P0 — Preserve and admit

Record dirty-worktree ownership and hashes; preserve existing changes, protected source, endpoints and failures. Check foreign jobs without terminating them. Reserve disk for planned growth while retaining at least 10 GiB free. Verify dataset availability without publishing private paths.

Native remains default; experimental mode is explicit. No CUDA, commits, push, PR or promotion.

### P1 — Preparation recovery, separate from architecture work

Resolve the launcher explicitly, validate lint rules on changed material, and build using repository `build_develop.bat` with Vulkan, GUI off and patented features off.

**Budget:** one consolidated preparation-repair pass, followed by one recheck of failed preparation checks. Persistent failure ends as **toolchain-blocked**, not mathematical or performance failure. Do not reopen the retired portfolio.

### P2 — Cost and memory admission

Before large integration, produce a lifetime/ownership ledger and, where existing facilities suffice, measure the actual complete transport route.

Known components:

- Canonical world values: **148,048,920 B**.
- Authority moments: **148,392,736 B**.
- Each six-field capture: **236,000,000 B**.
- Worker values plus capture: **384,048,920 B**, excluding substantial remaining allocations.

Account for both devices’ retained pools, projection/sort/intersections, raster/loss/pyramids, appearance, density, staging and simultaneous capture/merge lifetimes. Measure actual peaks when integration permits; these component counts do not establish 12-GiB fit.

Compare native critical-path opportunity with measured complete-route latency and overlap dependencies. Transport-only measurements inform cost, **never establish speedup**. Unknown overlap is not an invented lower bound; recommend retirement or bounded implementation transparently rather than declaring impossibility from bytes.

### P3 — Implement and qualify native seams

Run targeted CPU/protocol checks before GPU qualification.

Preserve the existing **all-bytes-exact same-captured-gradient Internal/External roundtrip**. Extend fixtures for capture-only worker admission, empty/invisible rows, carried momentum, single clock advancement, codec tails and override cleanup.

Then use the protected source’s ordinary active configuration for native/native-repeat/candidate diagnostics, preserving PPISP and RGB-grid preimages. Exact seam replay does not certify spatial summation.

**Substantive repair budget:** one consolidated correctness-repair pass and affected focused rerun; no performance-driven repair loop. Remaining failures retire this revision.

### P4 — One fixed two-GPU spatial proof

Use the same camera and fixed owned rows `[0,1440)` and `[1440,2880)`. Verify the configured pyramid’s global phase/alignment before dispatch. Halo width remains `(11 << (scales−1))−1`, up to 87 pixels; halos provide context, not duplicate owned loss.

Each process independently invokes native projection/binning and raster/backward. Reuse interleaved global loss/statistic collectives—not merely a final gradient sum:

- RGB normalization uses global `max(MaskTotal,1)`.
- SSIM retains logical-batch-one normalization, global scale phase and native scale/upsample factors.
- Sum spatial contributions, never rank-average.
- Reduce PPISP gradients and grid image gradients before authority Adam/AdaGrad, TV and PPISP regularization.
- Support the source’s nine-parameter PPISP; reject unsupported variants explicitly.

Capture both world-gradient sets, merge by world ID, and run authority External once. Apply regularizers once. Density uses the **merged mean gradient**; preserve Max/Sum/Avg semantics, Avg numerator/denominator, radii, clocks, accumulators and optional oversize statistics.

Exercise topology refresh, lost/truncated worker, stale/duplicate result, interrupted upload and teardown through bounded targeted fixtures. Small fixtures may force topology events; they supplement, not replace, the active full-source proof. On failure, never publish partial state: preserve/reload the last safe authority checkpoint or reject saving.

### P5 — Profile and causal diagnosis

Only after correctness gates permit progression: one matched native/candidate profiled pair, using existing 32-update boundaries and optional snapshots at 8/20/32.

Instrument dependency edges and transfer/capture/reduction/update intervals without per-kernel waits or new query pools. Incomplete worker coverage is acceptable unless a conclusion depends on it.

One predeclared intervention may deliberately serialize otherwise overlapped transport in a **diagnostic-only** candidate arm. Unchanged outputs plus changed dependency timing can test an overlap hypothesis; this arm cannot count toward speed acceptance.

### P6 — Final unprofiled screen

Use strongest applicable native auto selection. Remove both profiling environment variables and verify authority **and worker** stderr.

Run three independently restored alternating pairs: `N/C`, `C/N`, `N/C`; each arm uses 8 warm updates followed by drained 12+12 blocks. Require ≥5% pair-mean improvement in every pair and faster candidate late blocks. Missing/mixed evidence is not a win.

**Performance budget:** two profile arms, one intervention arm, six timing arms; at most one documented infrastructure replacement across them. Charge incomplete launches in the ledger. No replacement for a performance miss.

## 3. Unresolved acceptance choice

Resolve this **before a gate requiring spatial equivalence**, preferably before P3:

- **Recommended:** owner prospectively approves a world-gradient and full-update contract covering all six fields, values/codecs, moments, clocks, appearance, density and topology, including native-repeat behavior and exact-zero/nonfinite rules.
- **Without approval:** permit only bounded diagnostic/screen-only work under existing immutable gates; stop before winner qualification. Do not let the executor select tolerances after observing results.

Keep existing exact RGB/last-ID and established loss/appearance/raster gates where their prerequisites remain valid. Independent projection may require proving those prerequisites anew. Existing image-average tolerances, finite-only appearance checks and four-update schema checks are not substitutes.

## 4. Dispositions and final report

Rank outcomes:

1. Numerically qualified, repeatable short-window speedup—**not yet a deployable training win**.
2. Qualified but slower: retire this revision; native fallback.
3. Diagnostic-only evidence: numerical acceptance unresolved.
4. Correctness, memory, lifecycle or infrastructure blocker, clearly distinguished.

Later quality requires separate owner-approved seeded paired repeats, all six metrics, all 108 held-out views and named-view reporting; no automatic long campaign.

Preserve private receipts and failures; sanitize public documentation. Remove only created disposable resources. Camera compaction stays deferred. Full deployment remains contingent on separate quality and lifecycle qualification, not this experiment’s completion.
