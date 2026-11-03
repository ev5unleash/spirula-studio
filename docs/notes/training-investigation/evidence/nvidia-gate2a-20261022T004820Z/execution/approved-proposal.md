# Gate 2a retained-evidence disposition

## Decision

Existing aggregate timing does not establish a net-saving candidate. Do not implement fusion, change cuts, pack projection data or rerun Gate0 unchanged. Recommend one separately approved causal trace pair: native32 + strip32, preserving current semantics and adaptive policy. No source changes, builds, GPU probes/runs or tests performed for this review. The analysis executed against retained32-update records; numeric extraction is in retained-causal-statistics.json and retained-strip-diagnostics.json.

## Confirmed workload and dependency graph

Config loss_scale_min_pixels1920 resolves2880² to2scales (EngineLoss.cpp443–457,497–498); normalization false and clipquantile1 remove optional full-map exchange (688–697). RawLossIndex has32fields. Actual strip logs report3rounds and1105928 parent collective_bytes on every update, matching raw rows2880*32floats, scale0SSIMscalar, then1440*32floats. Logical one-copy payload552964bytes; parent counter2P=1105928; both devices D2H+H2D combined4P=2211856, excluding shared-memory CPUcopies/validation.

Authority prepares/projections/bins, snapshots and publishes. Authority pixels overlap worker mapping/validation/preparation/H2D. At each phase both drain preceding pixels and download local statistics; worker publishes and waits; authority waits/reduces/publishes sum; both upload/fence and resume. At end worker downloads/validates/copies/publishes; authority waits, copies/validates/uploads/merges/fences; sole authority then completes projection backward/optimizer/topology. See ImageStripExecutor.cpp587–750,851–1048; EngineLoss.cpp294–300; EngineTrainStep.cpp193–296.

No new H2D-overlap opportunity is established: worker preparation/H2D already overlaps authority pixels. Pixel timing segments stop/synchronize before collective timers, so these are not complete branch wall intervals or pure useful compute. Current aggregates cannot separate intrinsic barrier cost from peer arrival skew.

## Retained window21–32 medians (overlapping; never sum)

- Snapshot11.1595ms; authority mapping5.3105ms.
- Authority pixel segments129.245ms; worker78.722ms. Not sufficient to select a different cut.
- Worker H2D7.0805ms; D2H2.871ms; mapping7.847ms; prepare6.5935ms. Prepare already contains input mapping/validation; H2D includes setup/allocation/zeroing/fence.
- Authority collectives9.0335ms; worker13.476ms. These are neither assured savings nor a hard ceiling.
- Final authority join wait0.003ms versus join31.363ms. Final worker notification wait was negligible by this point; join includes consumption/validation/upload/merge/check. No causal attribution to a late result or worker validation tail follows.

The actual current whole_step_ms starts in executor.begin_step and ends after finish's fence (ImageStripExecutor.cpp508–518,753–771), spanning managed training. It is NOT merely pixel fork→join. Historical handoff wording must not override the actual code's timer definition; it still differs from complete trainer/process wall time.

## Adaptive raster policy is an additional confound

Strip selected macro_log2=3 updates1–12,2 updates13–18,3 updates19–32. The first measured block mixes6updates each at2/3; second uses3only. Intersections jump~1.25M→2.15M→1.26M while projected rows stay~664k. Source shows an automatic timing-based A/B/A tuner, not a fixed final policy (EngineForward.cpp51–129; EngineState.h587–606). Return to3at19 is mandatory baseline restoration; remaining3at25is consistent with rejection, not independently logged proof of the decision.

Both arms use this tuner, but timing differences can change decisions. The native log contains no per-step macro_log2 or bin-tile decision evidence. Do not silently freeze bin_tile_size or attribute all block evolution to warm-up, GPU clocks or the tuner. Source establishes a mechanism, not a causal contribution. Future trace must record actual per-step policy in both arms.

## One concrete fusion possibility, not a recommendation

Produce independent per-scale raw rows into distinct storage, exchange once, consume each slice through existing reductions/VJPs in original scale order, defer scale0display scalar to a second round. Current path3→2rounds, unchanged logical payload. Raw packet552960bytes; incremental scratch/VRAM depends on allocation/lifetime design, not simply packet size. Preserve exact global row positions, population denominators, row/chunk trees and authority A+B order. Locally reducing before exchange would reassociate arithmetic. Optional normalized/clipped full maps have later dependencies; do not include them blindly.

Missing: per-phase producer/drain/arrival/publication/consume timestamps, final validation/merge split, actual native policy, common-clock branch ordering and allocation/queue slack. No credible measured net headroom yet supports coding fusion over routing/balance/host-copy changes.

## Proposed bounded causal trace (requires separate approval)

Scope: temporary opt-in instrumentation only in ImageStripExecutor.cpp and g1_native_proof.cpp. No engine/runtime/shader changes, algorithm changes, parameter sweeps, per-step extraGPUfences or SS_PROFILE. Native remains default. Use existing source-run/TrainerSession and completion-block flag.

Budget: one instrumented Vulkan headless dev build; one CPU-only trace-record/schema/overflow check with no source training; one native32 then one strip32, each independent protected10000→10032, horizon30000, fixed8472880², stagedPPISP, sameUUIDroles. Preserve current automatic bin-tile policy; record it, do not freeze. Retain all32updates and original windows8/20/32. No additional source proof/gradient audit or quality claim: numerical kernels/gates unchanged. Any code outside the two files or addedGPUtimingqueries requires a revised proposal.

Record QPC ticks/frequency on both processes and validate host common-clock ordering before attribution. Key by attempt/request/step/role/phase and payloadbytes. Preallocate a bounded buffer (at most8192records per role, at most1MiB per role); refuse causal acceptance on overflow/missing/invalid sequence instead of dropping events. Flush outside completed timed blocks; retain original per-step logs. Trace overhead must be disclosed; trace wall is not a new uninstrumented speed baseline.

Events: selected macro policy/projected/intersection counts and tuner observation identity per update in both arms; authority begin/update-return/finish; snapshot camera-read/enqueue/fence/copy/publish; worker wake/map/validate/prepare/H2D fence; every pixel-segment existing GPU-stop entry/return; per-phase D2H fence/local-stat publish/peer wait/reduction/sum publish/H2D fence; final return D2H/validation/copy/Complete; authority wait/copy/validation/upload/merge/fence. Use existing synchronization only. Stage identifiers must distinguish overlapping or nested intervals. Common-clock ordering resolves who arrives first; it does not make host envelopes pure GPU compute.

Preflight after desktop cleanup: rediscover devices/driver, source/config/dataset identities, competing processes, storage with10GiB post-growth floor, clocks/temperature/power/CPU policy and fixed idle gap. Pause and report sustained unrelated GPU activity rather than silently reusing the previous interference override; a new override requires user approval. Retain full endpoints, failed evidence, source/build identities, traces and actual exit codes privately.

Acceptance: correct run identity/completion, complete causally ordered traces, known timing scope and bounded/no-dropped records. Rank candidates only by exposed, nonoverlapping dependencies and a stated counterfactual, not sum of aggregate medians or byte fractions. If host envelopes leave queue/driver slack unresolved, return inconclusive and propose targeted GPUtimestamps separately. No claim that trace-only hypothetical deletion equals realizable speedup.

Removal: retain instrumented source patch/exact binary/trace privately; remove temporary instrumentation after analysis and restore the proven Gate0 source (not pre-existing user edits), then perform one restoration Vulkan dev build. Thus at most2devbuilds and2source arms. Retain Gate0 timing/smoke capability and all evidence. No automatic optimization, Gate1/3/4, next run, commit/push/PR. Native stays default; CUDA prohibited.
