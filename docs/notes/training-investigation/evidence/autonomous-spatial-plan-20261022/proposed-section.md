## Current execution — autonomous native spatial work elimination

**Status: planned, not executed.** This section is the current execution queue.
The earlier gates, campaigns and closeout above are completed history, not work
to replay. Fable 5.1 and Astra jointly reviewed this continuation. Execution
requires no routine per-phase approval; preparing this plan has not run it.

### Objective, invariants and outcome labels

Find a repeatable latency improvement for the existing synchronous batch-one
row split against optimized native training. Preserve the same logical objective,
active PPISP/RGB-grid/AdaGrad and topology, one authoritative optimizer update,
global mask/loss normalization and existing numerical gates. Use the protected
full step-10000 source, 1M capacity, original 30000 horizon and unchanged dataset
ordering/split. Endpoints never replace that source. NVIDIA Vulkan is authorized;
CUDA is forbidden. Native stays default and all changes remain opt-in.

This is a finite correctness/performance-screen portfolio, not a quality campaign
or an all-algorithms search. Its strongest ordinary outcome is **repeatable
fixed-input timing winner, existing correctness screens passed, full-update and
quality equivalence unqualified**. No new numerical tolerance, post-hoc quality
envelope, native-repeat acceptance band or deployment/default promotion is
implicit. More than two devices remain untested. A screen pass is not a
whole-training or time-to-quality win.

### Automatic decision graph

| State | Bounded action | Automatic successor |
|---|---|---|
| S0 — preflight | Validate source/config/data/build identity, two Vulkan UUIDs, resources and existing proof modes; freeze a private arm/environment manifest. | Safe -> S1. External blocker -> finish reachable S7 design/report work; do not launch unsafe GPU work. |
| S1 — attribution | Reuse retained matching evidence first; otherwise at most one eight-update native/row profile pair. Close the warm/phase/dependency attribution gap with the bounded scoped measurement below if needed. | One supported removable target -> S2. Missing/negative/inconclusive causal evidence -> S7. |
| S2 — select and implement | Freeze exactly one target and its work-elimination/ownership contract before coding. No bundled optimization families or replacement candidate. | Build and implementation ready -> S3. Semantic conflict or unresolved implementation failure -> S7. |
| S3 — correctness and safety | Apply operator, ingestion, source/cross-cut, worker-loss and STOP/resume gates below; at most one repair cycle. | All applicable existing gates pass -> S4. Unresolved failure -> retire candidate, S7. Never time a known failing candidate. |
| S4 — intervention check | Two source-restored scoped candidate-row measurements compared to the two S1 row windows. | Target work/counts demonstrably removed and measured target cost lower in both observations -> S5. Otherwise retire or mark inconclusive -> S7. |
| S5 — unprofiled latency | Three alternating native/candidate pairs, 32 updates/arm, original completion-block protocol. | Every pair >=5% faster with no late reversal -> S6. Otherwise screen fails/inconclusive -> S7. No extra pair or cut sweep. |
| S6 — continuation diagnostics | Four-update native/native-repeat/candidate triplet and actual ordinary-sampler STOP/resume, if not already exercised on the identical candidate build. | Report exact results and screen-only status -> S7. New correctness/lifecycle failure invalidates the candidate. |
| S7 — architecture fallback and closeout | Complete one bounded replicated-world-gradient feasibility package and conditional compact-camera comparison; no second architecture implementation in this portfolio. | Final ranked report: screened candidate, completed negative/inconclusive portfolio, or genuine external blocker with reachable work finished. |

Routine pass/fail/retirement decisions advance automatically. A candidate failure
is evidence, not a request for permission to take the next listed step. No
unchanged failed campaign, parameter sweep, batch/schedule change, full suite or
long training campaign enters this queue.

### S0 — reproducible and safe execution

Use the existing dedicated worktree, preserving all preexisting uncommitted work.
Record task-owned deltas without stashing/resetting user changes. Resolve private
source/config/dataset records locally; media moved to Y:, not Z:, and retired
remote shares must not be assumed available. Verify hashes rather than rebuild
or replace the source/dataset. Prefer unchanged config/path mapping; any path-only
working copy retains original/new identities. Checkpoint-local config takes
precedence over run config through the shared resolver.

Rediscover UUIDs, driver/toolchain, timestamp support and topology. Inspect foreign
GPU jobs before each GPU batch; do not terminate them. If occupied, permit one
bounded recheck, then classify that GPU lane blocked and finish reachable work.
Budget all retained endpoints/logs/build growth and retain >=10 GiB free after
growth. Never discard failed evidence to meet that reserve; reduce unnecessary
new outputs or report the storage blocker. One trainer process per GPU.

Use `build_develop.bat -DSS_BACKEND=vulkan -DSS_BUILD_GUI=OFF -DSS_ENABLE_PATENTED=OFF`
for source changes, focused checks during repair, and the final full dev build
once on final source. Keep matching `spirula.exe`/`g1_native_proof.exe` identities.
Clear inherited worker/B1/B2/debug overrides and deprecated aliases. Select
staged PPISP explicitly in every arm. Native timing must use its strongest
applicable existing selector, not `SS_BILAGRID_BWD=off` merely because proof modes
admit it. If `auto` selects a different optimized path, retain the admitted-path
reference for fidelity and use optimized native for the performance decision;
record why controls are identical if they resolve to the same dispatch.

### S1 — attribution before optimization

Existing `SS_PROFILE` is latched before main by variable presence: `0` still
enables it. It reports cumulative per-process/per-entry GPU totals including
setup, warmup, save and teardown. Worker tables are separable by child-output
provenance, not by assuming authority totals include both devices. Timestamp
support, pool exhaustion and missing/invalid pairs must be recorded. Existing
`--completion-blocks` drains boundaries but does not reset profiler totals.

First reuse a retained record only when source, config, build, devices, staged
PPISP, raw row cut and interval scope match. If that inventory cannot identify
hot entries, run one eight-update native/row pair through the existing
`image-strip-source-run` interface on input 847, restoring the source per arm.
These are hotspot profiles, never updates-3–8 or unprofiled controls.

If selection still needs scoped evidence, minimally extend the existing profiler
and proof runner, not a new tracing/benchmark framework. At completed boundaries,
record deltas for eight warmups then one 12-update window, separately for authority
and worker. Include role, step/phase/entry, counts, global work/owned/halo extents,
bytes cleared/copied, timestamp coverage and common-host-clock dependency spans.
Do not force extra per-kernel waits in the unprofiled path. Reuse safe existing
fork/join/barrier boundaries; missing causal visibility remains unknown.
Run two restored native/row pairs, reversing pair order (20 updates/arm).

Account for ingestion/warp/prefix clearing, PPISP stages, active RGB-grid paths,
RGB/SSIM/global statistics and snapshot/merge/update dependencies. The source
already scopes substantial arithmetic to work/owned rows. Full buffers do not
prove full-image color computation; halo work is not automatically waste.

Select only a source-proven removable operation on an observed delaying dependency
path, with repeatable nontrivial device cost and an explicit work/count reduction.
For prioritization, require its scoped device interval to exceed 5% of the matched
profiled native update interval in both observations. This is an admission
heuristic, not a promised net saving or a hard lower/upper bound; full row deficit,
added dispatch/clear/synchronization costs and overlap remain visible. If scope or
coverage cannot support the comparison, record **inconclusive** and go to S7.
Never scale native time by row/byte fractions or sum overlapping timers to prove
impossibility. S4 tests intervention; only S5 tests end-to-end latency.

### S2–S3 — one narrowly specified change, unchanged correctness

Rank measured targets, not imagined full-image waste. Prefer launch/index work
elision that preserves retained threads' original global calculation. Examples:
PPISP full-image guarded forward launches; wholly empty staged-backward groups;
RGB-grid corner preloads before ownership clipping. Ingestion enters only if its
actual dispatch/dependency cost was attributed. Pick exactly one family.

Preserve global dimensions/origin/strides, PPISP intrinsics, q16 scalar indices,
grid sampling coordinates, pyramid phase, aligned cut, halo formula and original
normalization. Preserve original partial indices and reduction tree; explicitly
initialize skipped partials/output regions. Do not assume adding/removing floating
zeros is automatically bit-exact. Never add divergent exits around barriers.
Do not compact tensor height or remove SSIM halo producers in this portfolio.
Such changes need a separate dependency/ownership design, not an opportunistic fix.

Reuse the same native operator implementation and compare old/new invocation
paths, not a second test-only implementation. Add focused boundary regressions
only where new indexing has plausible consumer-visible failures: full and empty
ownership, top/bottom and interior valid aligned cuts, odd image/tile extents,
maximum admitted multiscale halo, plus invalid cuts rejected by existing admission.
Do not turn an invalid odd cut into an accepted fixture or assume existing tests
cover maximum scales without observing them. Poison/reuse buffers to catch stale
partials and verify empty contributions/zero-gradient behavior.

For an index/launch-only transformation require exact defined outputs/partials
against the old path. Failure is a bug or unsupported transform, not a reason to
add tolerance. Preserve source-proof gates: exact owned RGB/last IDs against both
native references; appearance/loss maxabs <=1e-6 and relRMS <=1e-3; raster maxabs
<=1e-4 + 1e-4*reference L2 and relRMS <=5e-4; exact-zero/native-repeat checks intact.
Run applicable ten-camera/nine-row ingestion cases, row source proof and camera
cross-cut proof, dispatched/idle worker-loss refusals and real ordinary CLI
STOP/resume at full steps 10003/10007. Verify direct checkpoint refusal after
loss/teardown and no owned orphans; retain active appearance/topology/horizon.
At most one repair cycle; unresolved failures retire the candidate.

### S4–S6 — causal check, timing screen and limited claims

Use scoped counters plus two restored 20-update candidate-row profiles to confirm
actual target work removal and lower target cost in both measured windows. Inspect
offsetting synchronization/clear/reduction costs; an unexplained offset is
inconclusive. No profiled wall-time speedup claim follows.

Then unset both `SS_PROFILE` and `SSPLAT_PROFILE`, and any audit/tracing overrides.
With the same candidate build, input 847, source/config, devices, staged PPISP and
predeclared idle policy, run three native/candidate pairs in N/C, C/N, N/C order.
Each arm restores step 10000 independently and retains the original horizon:
8 warmups, drained blocks 9–20 and 21–32, full endpoint 10032. Exclude setup/save
identically; preserve all block times and verify final GPU completion, identities,
finite losses/counts and lack of interference. Every paired-mean gain must be
>=5%, and each late block must remain faster. A favorable average or one pair
cannot pass. If selector differences need an extra admitted native reference,
bound it to one 32-update arm; it cannot replace the optimized-native comparison.

Retain any invalidated arm with its reason; allow at most one replacement pair
for independently observed infrastructure interference, never a performance miss.
Unresolved contention/storage stops unsafe GPU work and goes to S7/report.

One four-update native/native-repeat/candidate triplet exercises the existing
CPU decoded checkpoint comparison. Require expected schema/horizon, active-state
invariants and zero unexpected nonfinites, not an invented equivalence threshold.
Topology events and row-clock/cohort changes remain explicit; positional cohorts
are not stable IDs. Compare new/old row operator behavior separately from the
unresolved row-versus-native full-update question. No full-quality certification
or automatic quality campaign follows a screen pass.

### S7 — bounded architectural fallback, not a permission loop

Complete this package whether the spatial candidate wins, fails or is bypassed.
Map the existing projection/FPBO backward fusion seam and enumerate every gradient,
codec/parameter field, appearance dependency and topology/density statistic that
an independent projection would produce. Give exact source symbols/ownership,
logical step/topology IDs, world-ID layout, normalization, merge and stale/lost
worker behavior. One authority alone owns optimizer, topology and publication.
Distinguish same-camera spatial decomposition from batch-two camera DP; independent
projection does not inherently require a changed batch or stale weights.

Size actual per-device resident state, immutable snapshot/update traffic, returned
world gradients and merge scratch against 12 GB devices and measured routes.
Separate known timings from assumptions; do not reject solely because bytes exceed
current row traffic or because peer import is unproven. CPU-staged transport exists
but may lose; removed compute and added communication must both be represented.
Use current evidence, source layouts and at most one additional CPU-only sizing
probe. Do not launch a speculative transport benchmark or second GPU architecture.

Include a compact-camera alternative only if current evidence identifies material
camera transport/processing. Enumerate Gaussian-major gather, projected-ID map,
intersection rewrite and returned-VJP scatter while preserving world IDs/density;
no fictitious contiguous camera slice. Compare against native batch two, not batch
one. Deliver concrete implementation seams, proof requirements, count-bounded next
trial and a feasible/unsupported/unknown verdict for each architecture considered.
Unknown capability is not physical impossibility. S7 is a finite design deliverable,
not an approval request or an unfinished implementation promise in this portfolio.

### Interruption, cleanup and completion

Persist a private manifest/state ledger at every phase transition: immutable
source/build/config hashes, arm order, receipts, completed gates, next state and
owned process IDs. After cancellation/restart inspect processes and revalidate
identity before continuing; never infer pass from a log without its exit receipt.
Incomplete arms stay preserved and are not resumed from experimental endpoints
for matched timing. Restore only the protected source for replacement arms.
Drain/stop only owned jobs and retain publication refusal for a failed logical step.

A real external blocker is unreachable source/data, occupied hardware, insufficient
safe storage, missing required toolchain/capability or an unresolved destructive
conflict with user work. Finish reachable S7/report work, state the exact missing
prerequisite and stop that unsafe lane; do not repeatedly ask at routine gates.
Do not change numerical/quality acceptance or obtain authority by relabeling a
screen win. Source-level fixes within this contract are ordinary execution choices.

Before final delivery retain originals, failed attempts, full checkpoints, logs,
commands, exact exit codes, identities and scoped profiler coverage privately.
Archive/remove owned disposable helpers/instrumentation that is no longer needed;
retain useful opt-in code and regressions, no hidden active tracing/defaults.
Remove only task-created disposable resources, never the unintegrated worktree or
user corpus. No commit, push, PR, CUDA or unrelated process cleanup.
Report graph traversal and every candidate/retirement, per-operator work deltas,
all paired blocks, numerical/lifecycle/ordinary-sampler evidence, acceptance limits,
ranked next architecture and cleanup/blockers. A screen win still recommends
native by default until separately approved numerical/quality qualification.
