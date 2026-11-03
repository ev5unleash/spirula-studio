# Multi-GPU training execution plan

Status: **Gate 2b complete; faster strip retained, net-speedup qualification parked**.
Next proposal: **full-image RGB-grid parameter VJP**, correctness gate pending approval.
This plan follows the NVIDIA Vulkan continuation and independent Fable 5.1 /
Astra brainstorm. Native remains default. CUDA is forbidden. Historical closed
campaigns remain closed; this is a new, bounded decision sequence.

## Goal and decision

Reduce elapsed training time for one model on two or more GPUs while retaining
quality. First pursue the existing exact-objective synchronous pixel split.
Establish completion-aligned timing before optimizing it. The first engineering
candidate is fewer loss-collective rounds, not a cut sweep or packing campaign.

Maintain three distinct lanes:

1. **Current contract:** one logical batch/objective, active appearance and
   topology, one authoritative native optimizer update, unchanged numerical gates.
2. **Ownership redesign:** Gaussian/codec-block owners plus pixel owners, preserving
   a synchronous global mathematical step but revising A-alone physical ownership.
3. **Changed semantics:** multiview batch two, then possibly spatial/local methods,
   evaluated by time to quality rather than updates per second.

Lanes 2 and 3 need separate design approval. Brainstorming them does not authorize
implementation or relaxing lane 1 acceptance. No speedup is promised.

## Evidence and limits

The retained, unprofiled fixed-input NVIDIA screen used two RTX 3060 devices,
driver 617.14, staged PPISP, full source step 10000, horizon 30000, input 847 at
2880 by 2880, and independent source restores for every arm.

| Updates 3–8, host timer | Native | Strip | Native repeat |
|---|---:|---:|---:|
| Mean ms/update | 312.947 | 260.374 | 312.453 |
| Median ms/update | 297.455 | 248.838 | 296.885 |
| Update 8 ms (not steady state) | 277.261 | 269.829 | 275.079 |

Native means differed by 0.16%; strip mean was about 16.7% lower. However, its
last-update advantage against native repeat was only 1.91%. Only native repeated.
The host timer does not establish equivalent GPU-completion boundaries, and the
repeated descending native sequence does not establish steady state.

The existing one-update NVIDIA proof passed unchanged gradient gates and exact
owned RGB / last-intersection checks against two native references. It is not
32-update equivalence, ordinary-sampler, quality or recovery qualification.

The retained native profile includes setup, all eight updates, save and teardown.
Its kernel shares are not disjoint warm critical-path shares. Neither an Amdahl
ceiling nor a hard impossibility bound follows. Strip snapshot, collective,
worker and join intervals overlap; do not sum them. The measured 13.39 ms median
collective interval is not a guaranteed removable saving.

Private evidence: the timing-screen closure, one-update proof assessment and
brainstorm synthesis are indexed privately. Keep exact paths, captures, hashes,
commands and full logs out of this repository. See also the
[handoff](multi-gpu-training-brainstorm-handoff.md),
[strip investigation](multi-gpu-image-strip-investigation.md),
[comparison](multi-gpu-training-comparison-20260929.md) and
[short-run result](multi-gpu-training-short-run-plan.md#execution-result--2026-10-17).
Historical AMD outcomes do not substitute for current NVIDIA controls.

## Acceptance ledger

The [settled contract](multi-gpu-image-strip-investigation.md#decision-and-numerical-contract)
and [existing source-proof gates](multi-gpu-image-strip-investigation.md#actual-source-single-update-proof)
remain authoritative for lane 1:

- Same logical objective/batch, active appearance/topology and one synchronous
  authoritative native update; not byte-identical optimizer state.
- Exact owned RGB / last IDs against both native references, exact-zero reference
  checks, finite active appearance, and unchanged native-repeat/gradient checks.
  Appearance/loss: maxabs ≤1e-6 and relRMS ≤1e-3. Raster: maxabs
  ≤1e-4 + 1e-4 times reference L2 and relRMS ≤5e-4.
- Gates 0–1 exercise timing/publication, not multi-update equivalence. Their
  endpoints remain diagnostic; **32-update equivalence is unassessed**.
- Gate 2 repeats applicable existing operator/source-proof checks. Gate 3 must
  resolve the still-undeclared multi-update and quality acceptance before candidate
  comparisons; defining workloads does not relax established gates.

Native-repeat endpoint spread is diagnostic evidence, not an automatic acceptable
state-error envelope: topology/identity and quantization complicate that inference.
Any new threshold or semantic relaxation needs explicit approval before inspecting
candidate comparison results. No old failed gate becomes a pass under this plan.

## Approval and resource rules

Approval is per gate, including its code/build scope and bounded GPU budget.
A gate result is a decision point, not permission to launch the next gate.
No automatic retries, sweeps, profiles, longer campaigns or full suite.
Record failed attempts and preserve originals. Never resume from an experimental
endpoint instead of the protected full step-10000 source.

Before each approved GPU batch:

- Verify source/build identity, path-only relocated config, dataset ordering and
  prepared input identity; preserve original config and relocation record.
- Rediscover UUID assignments, driver and topology; use UUIDs, not ordinals.
  NVIDIA Vulkan is permitted; CUDA is not.
- Inspect competing jobs, output/build capacity and projected checkpoint growth.
  Retain at least 10 GiB free after growth; one trainer process per GPU. Do not
  terminate unrelated desktop work. Report interference and failed eligibility.
- Declare arm order and idle gap. Record CPU/power-plan/affinity policy and each
  GPU's clocks, power and temperature before/after each arm using read-only driver
  telemetry, not CUDA. If telemetry is unavailable, state it; do not interpret a
  marginal result as resolved. Driver/build changes require fresh controls.
- Use a new output directory, retain stdout/stderr, exit code, JSONL, full endpoint,
  launch environment and exact binary/source/toolchain hashes privately.
- Clear inherited SS_ / SSPLAT_ worker and debug overrides, then set only the
  declared settings. Native has no worker. Staged PPISP is identical in all arms.
- Keep patented features off. Build only through the Vulkan dev entrypoint.

## Gate 0 — measurement correctness and persistence

**Approval requested separately:** measurement-only runner change, one Vulkan
headless build and focused runner smoke, then one native 32-update arm and one
strip 32-update arm. No operator/transport/cut changes and no profiler.

Code scope: existing source-run runner
`src/backend/tests/engine/g1_native_proof.cpp` only; reuse `TrainerSession` and
existing backend synchronization. Inspect definitions/references before editing.
If the required completion seam needs engine/TrainerCore changes, return a scoped
proposal rather than expanding this approval. Do not introduce a second trainer
or overwrite legacy host timer fields.

Timing contract:

1. Restore the same full source independently for each arm. Preserve horizon
   30000, input 847, dimensions, current split, appearance/topology and staged PPISP.
2. Retain updates 1–8 separately. After update 8, establish device-visible
   completion of A's optimizer/update on every contributing stream, and, for
   strip, acknowledgement that B's step-8 work/result is complete. Name the actual
   fences/events/messages in the approval packet and output; do not assume the
   existing host callback proves this. No next-update dependent work crosses the
   boundary. Document any preparation overlap removed by the boundary.
3. Start a monotonic timer after that drain. Measure updates 9–20, including the
   final update-20 drain. Record the completed block; begin the next timer after
   that drain and boundary bookkeeping.
4. Measure updates 21–32 identically, including final completion. Preserve normal
   asynchronous CPU/GPU overlap inside blocks; no per-step native fences. Record
   drain durations with their exact host start/end definitions separately.
5. Also retain the continuous elapsed interval from the update-8 drain through
   update-32 completion, including inter-block bookkeeping. Limit boundary work
   to recording counters/timestamps; defer serialization where feasible.
6. Exclude setup/checkpoint save from these intervals. Keep legacy per-step timing.
   Declare callback/logging inclusion identically across arms. Record boundaries,
   update counts, durations and completion policy in machine-readable output.
   Refuse missing/nonpositive durations or an endpoint other than full step 10032.

The approval packet must name one concrete NVIDIA-Vulkan runner smoke, its fixture,
maximum updates/attempts, and observable proof of final-work completion and failure
publication. Prefer an existing fixture; do not silently add source training runs
to the two-arm budget. If no suitable bounded smoke exists, propose it first.
Timing/schema changes must not alter ordinary training.

Decision: this two-arm screen diagnoses persistence and trends, not between-run
uncertainty or a performance pass. Lower strip time in both blocks is only a
directional signal. Any marginal delta, evolving block times or interference
remains unresolved; do not derive a noise floor from the old descending tail.
Legacy timing may expose warm-up behavior but does not establish its cause.
Do not move windows after seeing results or declare steady state from two windows.

After review, choose one separately approved branch:

- Directional headroom: Gate 1a repeatability, then ordinary-input relevance.
- No headroom/inconclusive: park this implementation, or approve one bounded
  causal investigation under Gate 2a. An engineering candidate needs credible
  net-saving evidence, not an already-winning unoptimized baseline.
- Evidence of structural authority/fanout limits: independent Gate 4 design.

Stop GPU execution at the decision; no branch starts automatically.

## Gate 1 — repeatability and ordinary-input relevance

### 1a. Fixed-input repeatability

For a directional Gate 0 result, approve an exact run count/order, bounded update
budget and interference rule. Counterbalance native/strip arms and retain every
block. Use fresh native controls from the same build and host conditions.
Gate 0 informs budgeting/trend diagnosis only; between-run uncertainty comes from
these repetitions. Before candidate tuning, declare a practical minimum gain from
the intended benefit and a repeat/uncertainty rule. No post-hoc noise threshold.

### 1b. Ordinary-input eligibility and relevance

First audit the current executor against ordinary inputs: varying shapes, masks,
halos, preprocessing, prefetch, GT staging and all admitted camera/loss passes.
Do not assume worker-side duplicate decoding exists; trace the actual ownership.
If support is missing, propose its exact code/build/check scope for approval.

Then use the existing trainer's ordinary sampler or a predeclared ordinary-view
trace, explicitly identifying any difference from ordinary sampler semantics.
Define source state, trace identity, eligibility, completion and warm-up windows
before execution. Do not cycle/cache input 847 and call it ordinary training.
Unsupported passes must refuse, never silently omit part of the logical batch.

Pass requires repeatable completion-aligned gain under the predeclared rule on
the representative workload, with existing numerical obligations unchanged.
It remains provisional until Gate 3. Fixed-view-only or unresolved gain parks the
current mechanism or motivates one bounded investigation, not an unbounded search.

## Gate 2 — causal map, then one engineering candidate

### 2a. Exposed critical-path decision

May follow either Gate 0 branch; Gate 1 success is not a prerequisite. Reuse
retained evidence first. If insufficient, request a bounded instrumentation scope,
run budget and removal plan separately. Separate transport/driver cost, explicit
barriers, peer-wait/imbalance and useful work; intervals alone do not identify them.
Rank collective fusion, region routing/balance and host-copy changes by credible
net saving. If host completion accounting remains unresolved, propose targeted
GPU timestamp instrumentation rather than assuming per-step fences are neutral.

### 2b. First candidate to assess: collective fusion

Approve a precise protocol/memory design only if 2a supports exposed barrier
savings. Otherwise choose another justified candidate or park. Do not rank fusion
first merely because its total collective interval is 13.39 ms; some of that is
necessary data movement or peer-wait, and none is an established saving ceiling.

Relevant owners: `src/backend/vulkan/kernels/PerPixelLoss.cpp`,
`src/engine/EngineLoss.cpp`, `src/app/ImageStripExecutor.cpp` and existing shared
loss interfaces. Reuse native kernels, reductions and VJPs.

- Source research found all pyramid levels constructed before the scale loop;
  recheck the current revision before design. Independent per-scale raw statistics
  may share one exchange; backward still needs each scale's global statistics.
- Specify per-scale scratch lifetimes, exact payload shapes and peak VRAM,
  distinguishing row statistics from full-resolution maps. A 2880² float map is
  about 33 MB. Current aliased scratch cannot survive a batched exchange by accident.
- Preserve reduction/addition order where required by existing numerical gates,
  global row indexing, masks, halos, normalization and clipping dependencies.
- Treat SSIM display scalars separately from gradient-critical dependencies.
  Do not fuse optional full-resolution maps until their producer dependencies
  are proven. Preserve proof/readout semantics and failure publication.
- Revise protocol/version validation coherently across parent and worker; no
  compatibility shim for an obsolete in-tree protocol. Preserve finite validation.

Build once on final source, run focused loss/operator checks and the existing
one-update two-device source proof with unchanged thresholds, then execute one
bounded matched **native / unfused strip / fused strip** comparison. The approval
packet fixes run counts/order and workload; prefer one final build with an explicit
experimental candidate selector, or retain exact source-difference provenance.
Do not retain obsolete protocol compatibility paths for this comparison.

Report fused-versus-unfused incremental effect separately from fused-versus-native
net gain. Apply native-benefiting changes to native too. Report wall time, memory,
bytes, rounds and failures; fewer rounds alone is not a pass. A promising candidate
must pass Gate 1 repeatability/ordinary-input relevance before Gate 3.

If fusion fails, preserve the result. Region-relevant routing/remapping,
work-based balance or reduced host-copy transport are separate candidates that
need their own causal evidence and approval. Count packing, remapping, validation,
scatter and synchronization in net time; a removable-byte fraction is not a gate.

## Gate 3 — numerical, quality and lifecycle qualification

A short timing winner is experimental, not qualified. Before a longer run,
approve fresh matched native controls, exact source/horizon/work budget, quality
and full-update acceptance, named views, repeat count and wall accounting.
Retain raw and colour-corrected L1/PSNR/SSIM, aggregate and named-view results;
no compensation between metrics. Do not inherit failed B2 envelopes or invent
trajectory thresholds after examining candidate endpoints.

Keep active appearance/topology. Slot-clock equality is not stable identity proof.
Use decoded full-state observations to diagnose, not to assert undeclared update
equivalence. Verify ordinary CLI STOP/resume, full native checkpoint restoration,
worker/controller loss and refusal to publish a misleading checkpoint. Reuse
existing targeted cases; no automatic full recovery campaign or full suite.

Final success is conjunctive: established numerical/objective obligations,
predeclared multi-update and quality acceptance, lifecycle checks within the
claimed scope, and a meaningful **complete-wall reduction including setup/save**
under the accepted matched work budget. Block timing alone cannot qualify.
State supported input/config/device scope, uncertainty and scaling range.
Native remains default unless a separate default-change decision is made.

## Gate 4 — three or more GPUs / ownership redesign

This independently approvable design branch can follow a parked two-device result;
Gate 3 success is not required. The current host has two GPUs; 3+ execution is
deferred pending an identified host and explicit approval.

The current A projects/bins all Gaussians, fans out prepared work and owns the
entire optimizer update. The redesign targets those serial/fanout limits, not
just more pixel workers. First inventory actual pairwise topology, device groups,
peer-memory features, external-host-memory compatibility and synchronization.
No NVLink is not proof of no Vulkan transport; extension presence is not proof
of cross-card access. No capability probe is authorized by this plan alone.

If current prepared-data fanout/serial authority limits credible scaling, design
exclusive codec-block-aligned Gaussian/optimizer owners and pixel owners with:

- Stable global identities, correct global depth order and reverse gradient route.
- One synchronous global update; codec bounds, moments, clocks, regularizers,
  active topology, migration and tail alignment preserved.
- Explicit shared appearance ownership and globally normalized loss collectives.
- Coherent full checkpoints and atomic failure/publication semantics.
- Measured all-to-all/fanout, imbalance, host-copy, memory and synchronization costs.

Start with separate processes; the current Vulkan context, engine and pool are
singletons. A global multi-context refactor is not a prerequisite. Approve revised
physical ownership and a two-device correctness slice before scaling to 3+.
References: [Grendel](https://arxiv.org/abs/2406.18533) and
[distributed gsplat](https://docs.gsplat.studio/main/apis/rasterization.html) are
architecture references, not CUDA/PyTorch dependencies or speed guarantees.

## Optional changed-semantics lane

If approved separately, start with global multiview batch two. Define images-seen
versus update budgets, LR/optimizer transitions, sampling and densification clocks,
shared appearance and communication. Sequential Adam equivalence is not implied
by gradient averaging or LR scaling. Judge wall time to fresh agreed quality.

Spatial cells/global finish and localSGD are lower-priority research alternatives,
not disproved by the specific failed B2 schedules. Require boundary consistency,
quality within the saved wall budget and full native-state reunification; merging
PLYs is insufficient. They do not bypass the current contract without approval.

## Completion and reporting

Each gate produces one private evidence index and a public, path-free disposition:
pass, fail, inconclusive or blocked, with exact limits and next approval request.
Clean up only temporary resources created for that gate; retain evidence,
originals and unintegrated work. No push, PR or commit is implied.

The bounded current-mechanism execution is complete through Gate 2b. Its net
native gain remains unresolved, so qualification is parked under the declared
decision rule. Conditional repeatability/ownership branches are not pass claims.

## Independent review disposition

Fable 5.1 and Astra independently reviewed the same draft. This revision accepts
their requests for precise completion/drain accounting, telemetry and bounded
smoke scope; a no-headroom causal branch; separate ordinary-input eligibility;
matched unfused/fused controls; explicit acceptance authority; and conjunctive
complete-wall success. The draft and full reviews are retained privately.

Not adopted: deriving a noise floor from the old three-update tail, treating the
collective interval as a hard saving ceiling, assuming duplicate worker decoding,
or making native-repeat state spread an automatic equivalence tolerance. Those
inferences are unsupported by the retained evidence. Gate 0 is a trend diagnostic;
Gate 1 sets repeatability criteria prospectively. Additional arms, acceptance
changes and engine instrumentation remain separate approval decisions.

## Gate 0 execution result — 2026-10-21

The user approved execution and a runner-only Vulkan buffer smoke. The only
native code change is in `src/backend/tests/engine/g1_native_proof.cpp`: opt-in
`--completion-blocks` for exactly 32 updates and its shared-helper smoke.
No engine, operator, shader, transport, cut or numerical-threshold change.
The existing no-flag path adds no completion-boundary drains.

The Windows Vulkan headless dev build passed, patented features off. One initial
launcher failed on command quoting before invoking the build; its log is retained.
The corrected launcher performed the one dev build. The resulting runner SHA256
is `2a40d45ead67f03fa8c7da1404c72ce0fbc30af839ce38409ddfc9982526e221`.
The ordinary `spirula` binary and strip executor source hashes are unchanged.

The one smoke invocation passed on the authority RTX 3060: 1 KiB device plus
2 KiB pinned host, three asynchronous buffer operations, verified contents after
the final helper drain. Incomplete, skipped-counter and injected-exception cases
refused timing publication. This is not a backend-failure, trainer or recovery proof.

The original eligibility attempt observed authority utilization 37%, 37%, 36%
with no trainer present and refused before either arm launched. The user then
explicitly approved a confounded diagnostic without stopping desktop applications.
The actual native and strip pre-arm samples each reported 0% on both GPUs; no
continuous interference attribution was performed. Authority starting temperatures
were 47°C for native and 42–43°C for strip. Thermal state was not matched.

Both arms ran once, native then strip, with a fixed 30-second pre-arm idle gap,
independent full step-10000 restores, unchanged horizon 30000, input 847 at
2880², staged PPISP and no profiling or gradient audits. Both exited 0 and
accepted all 32 updates with finite reported losses and full step-10032 endpoints.
The source/config identities matched the preserved records. Decoded UINT8 RGB
was byte-identical across arms (24,883,200 bytes); its new hash is distinct from
the historical prepared FLOAT32 device-GT hash, which was not remeasured.

| Completion-aligned interval | Native | Strip | Strip relative to native |
|---|---:|---:|---:|
| Updates 9–20, ms/update | 210.0324 | 261.9768 | 24.73% slower |
| Updates 21–32, ms/update | 189.4632 | 227.9192 | 20.30% slower |
| Continuous updates 9–32, seconds | 4.7939483 | 5.8787514 | 22.63% slower |
| Full path including setup/save, seconds | 19.8010829 | 20.4693755 | descriptive only |

Authority closing drains were 85.139 / 81.978 ms in native and 0.0082 / 0.0081 ms
in strip; these are host synchronization-call intervals, not extra costs to add
to the table. Continuous timing includes boundary bookkeeping. Legacy per-step
host timings remain separate. The new completion accounting exposes outstanding
native work at these boundaries; it does not by itself explain earlier timing.

**Disposition:** no observed current-executor headroom in this diagnostic.
Block two improved over block one by 9.79% native and 13.00% strip, so neither
arm establishes steady state. There was one pair, no counterbalance/repeat, and
desktop/thermal conditions were not controlled. No clean performance, numerical
32-update equivalence, ordinary-sampler, quality or recovery qualification follows.
This does not rule out collective fusion or another decomposition.

The subsequent Gate 2a investigation is recorded below. Do not implement fusion,
rerun the pair or launch Gate 1 automatically.

Private evidence retains the packet and interference approval, source/build hashes,
failed launcher and eligibility samples, before/after telemetry, smoke/arm logs,
exit codes, JSONL, both full endpoints and `gate0-assessment.json`. More than
98 GiB remained free on build/output storage; no trainer/proof processes remained.
No CUDA, full suite, extra training arms, commit, push or PR.

## Gate 2a execution result — 2026-10-22 UTC

The user approved temporary instrumentation in the executor and source runner,
one Vulkan build, one CPU-only trace check and one native32/strip32 trace pair.
No numerical kernels, transport, cut, defaults or GPU fences changed.

The bounded trace check passed. Both arms exited successfully, continued the
protected full source from 10000 to 10032 at horizon 30000, and retained input
847 at 2880², staged PPISP and active appearance/topology. All 288 cross-process
ordering checks passed, with no dropped, overflowed or incomplete trace records.
Native and strip actual raster macro-log2 policies matched: 3 on updates 1–12,
2 on 13–18 and 3 on 19–32. This does not recover Gate 0's missing native policy.

| Instrumented completion block | Native ms/update | Strip ms/update |
|---|---:|---:|
| Updates 9–20 | 209.02585 | 264.39139 |
| Updates 21–32 | 224.37850 | 228.94518 |

These are trace-mode observations, not a new uninstrumented speed baseline.
One pair, evolving block times and uncontrolled desktop/thermal conditions
preclude a repeatable speedup claim, numerical equivalence or qualification.

Updates 21–32 exposed the following median enclosures:

- Authority pre-merge validation: **25.70 ms**. The first enclosure also contains
  result-buffer/invalid-flag setup; this is not an isolated validator benchmark.
- Worker result validation: **25.55 ms**, largely overlapped by authority work.
  Worker completion led authority final pixel-stop return by **2.08 ms**;
  authority final-notification wait was **0.004 ms**. Do not sum both scans as
  51 ms of removable latency.
- Once both statistics were ready, joint summed-upload completion took
  **1.06 / 0.16 / 0.57 ms** across the three collective phases. Much of the longer
  apparent collective duration was arrival skew: worker late in phase one,
  authority late in phases two and three.

These joint enclosures are not hard fusion-savings bounds. Fusion could change
producer overlap and dependency scheduling; this trace does not price that
design. A single global cut also cannot be inferred from aggregate GPU durations.

**Disposition:** causal investigation complete; performance remains inconclusive.
The next narrow candidate is throughput of the existing host finite classifier.
A CPU-only probe should compare its current implementation with bulk classification
using the existing host-callable `q_finite`, while retaining every nonfinite
refusal and checking signed zeros, subnormals, finite limits, infinities, NaNs
and tail placements. No validator change has been implemented or approved.
Only a measured, semantically identical improvement justifies a separately
approved Gate 2b implementation and matched timing controls.

Exact instrumented source/binaries, logs, telemetry, traces, policies, endpoints
and analysis are preserved privately. The temporary instrumentation was removed;
both source files exactly match their proven pre-trace hashes, retaining Gate 0
timing/smoke support and NVIDIA Vulkan enablement. The restored Vulkan dev build
passed. Its rebuilt executable has a new identity and was not rerun on a GPU.
No extra training arms, profile, full suite, CUDA, commit, push or PR.

## CPU-only validator probe — 2026-10-22 UTC

The user approved the CPU-only probe and necessary Vulkan build, explicitly
retaining approval boundaries before implementation or training. A temporary
runner command compared the unchanged executor `finite()` helper with an
accumulated invalid flag using existing `q_finite`. Training callsites were
unchanged. Both validators were invoked through volatile function pointers.

All **257 correctness cases passed**, including 170 expected accepts and 87
expected refusals, with matching exception messages. Cases covered signed zeros,
normal/subnormal limits, signed infinities, quiet/signaling NaNs, first/middle/tail
placements, multiple invalid values and null-plus-zero length.

Each synthetic finite buffer used two warmup pairs and fourteen measured pairs,
alternating validator order. Contents were identical within each pair; allocation,
filling and output were outside timing. These are representative byte footprints,
not captured gradient distributions.

| Buffer bytes | Current median ms | Bulk median ms | Scan speedup |
|---|---:|---:|---:|
| 184320 | 0.08890 | 0.02230 | 3.99× |
| 368640 | 0.19105 | 0.04620 | 4.14× |
| 34600000 | 17.16535 | 4.62410 | 3.71× |

Scalar medians were below clock resolution; no scalar performance claim follows.
This single CPU probe does not establish exact inlined training-callsite cost,
GPU overlap, whole-training saving, numerical equivalence or lifecycle coverage.
Do not subtract its 12.54 ms large-buffer difference from another run's step time.

**Disposition:** the candidate has measured CPU throughput headroom and passes
the tested classification contract. Proposed Gate 2b: replace only the existing
helper's per-element failure branch with bulk `q_finite` classification and the
same final refusal. This scans the full bounded buffer before refusing, rather
than stopping at its first invalid value; refusal still precedes consumption.
No kernel, protocol, transport, cut or numerical operation changes are proposed.

Approval must cover the permanent helper change, focused refusal checks, unchanged
one-update source proof and one matched native32/current-strip32/candidate-strip32
comparison. Retain exact old/new build provenance; no permanent baseline selector
is needed. Use the protected source, full horizon, input and staged PPISP settings.
Report incremental strip improvement separately from net gain over native.
That CPU-only gate authorized no implementation or GPU execution. The subsequently
authorized Gate 2b result is recorded below.

The probe succeeded with Vulkan driver discovery directed to a nonexistent ICD
file; no GPU execution or dataset/checkpoint loading was needed. Temporary probe
code was removed and both source hashes exactly restored. The restored Vulkan
dev build passed; its new executable was not given an additional GPU run.
Exact probe source/binary, compiler rules, per-pair timings, logs and assessment
are retained privately. No CUDA, full suite, commit, push or PR.

## Finite-validator Gate 2b — 2026-10-22 UTC

The user authorized autonomous continuation of the proposed candidate and bounded
comparison. Host finite validation now accumulates `!q_finite(value)` over the
bounded array and performs the existing refusal once afterward. All host input,
collective and result checks remain; GPU checks, including Max-merge safety,
are unchanged. No kernel, protocol, transport, cut or default changed.

An internal actual-helper seam supports permanent CPU regression coverage.
The baseline and candidate each passed **261** boundary/refusal cases without
Vulkan initialization. The existing GPU finite-flag fixture passed on both
RTX 3060 devices. The unchanged source proof passed one update, 10000→10001:
both roles' owned RGB and last IDs were exact against both native references,
active appearance stayed finite, predecode recovery passed and all 39 comparison
records passed with the existing loss/appearance/raster thresholds.
This is not Max-lane merge, ordinary-async, multi-update or quality qualification.

One matched baseline build retained the original `std::isfinite` algorithm;
one candidate build changed the classifier. Both contained the same actual-step
raster-policy metadata and internal regression seam. The candidate's CPU-only
regression additionally replaced small vector/set allocations with stack storage;
that test code is not used during timing. Exact source/binary differences remain
preserved; there is no permanent old-classifier selector.

One native32/current-strip32/candidate-strip32 set ran in that order, with declared
15-second idle gaps and fresh protected source restores. Every arm exited zero,
completed 10000→10032 at horizon 30000, retained input 847 at 2880², staged PPISP,
matching source/config/decoded-input identities and full endpoint checkpoints.
All actual policies matched: macro-log2 3 on updates 1–12, 2 on 13–18, then 3.

| Completion block | Native ms/update | Original strip ms/update | Optimized strip ms/update |
|---|---:|---:|---:|
| Updates 9–20 | 213.64180 | 266.64063 | 243.29363 |
| Updates 21–32 | 222.98758 | 231.42717 | 207.51083 |

Strip improved **8.76% / 10.33%** against its original control. Against native,
it was **13.88% slower / 6.94% faster**. The two equal-length block averages were
218.31469 ms native and 225.40223 ms candidate; do not discard the first block.
Complete mode-entry-through-destruction walls were **23.13996 / 23.35037 /
23.18315 s** for native/original/candidate: no demonstrated complete-wall saving.
These are one non-counterbalanced fixed-input screen with evolving block times
and uncontrolled desktop/thermal conditions, not repeatability or steady-state
evidence. The policy transition is observed, not an established cause of trends.

**Disposition:** retain the faster, refusal-preserving validator in the opt-in
strip implementation; native stays default. Net training speedup is unresolved.
No Gate 1 or quality pass follows from the second-block result. Inspect matching
retained optimized-native profiles before another candidate or GPU diagnostic;
do not restart closed campaigns or turn this into a parameter sweep.

The two Vulkan builds passed. Private evidence retains launch/exit receipts,
pre/post telemetry, protected-input identity checks, exact variants, CPU/GPU
checks, source proof, all three full endpoints and timing analysis.
No CUDA, full suite, longer campaign, threshold relaxation, commit, push or PR.

## Retained headroom and continuation disposition — 2026-10-22 UTC

A matching optimized-native profile was found and inspected: RTX 3060 authority,
driver 617.14, staged PPISP, full step-10000 source, horizon 30000 and input 847
at 2880². Build/toolchain and source/config records are retained. It used
`SS_PROFILE=1` for eight updates and reports process-cumulative GPU kernel time,
including setup/warmup/checkpoint/teardown. It is not a warm-only critical path
or an unprofiled speed control. Its prepared RGB tensor hash was not revalidated.
No replacement profile was run.

| Retained native kernel group | Cumulative GPU ms |
|---|---:|
| Raster forward/backward | 849.314 |
| RGB-grid image forward/backward | 269.554 |
| Multiscale loss/SSIM | 230.626 |
| PPISP image, including staged reduction | 42.067 |
| FPBO | 169.751 |

All rounded kernel rows total 1702.819 ms. The four image-oriented groups account
for about 81.72%, but include reductions and do not all halve for free. For the
stated same-view row split, halos, global statistics, shared appearance, prepared
state/gradient exchange and authority-only updates remain. Their intervals
overlap. Neither kernel sums nor byte fractions establish a wall-time bound.
Exclusive Gaussian/optimizer ownership would add routing, codec/topology and
checkpoint obligations; this profile alone does not price its net benefit.

Source inspection also explains the observed policy schedule without claiming
timing causality. With fresh single-resolution state and one observation/update,
the tuner discards eight initial samples, brackets trial 2 with baseline 3,
discards two samples after each change and averages four observations. Returning
to 3 at update 19 is mandatory bracketing, not yet a rejection. Remaining at 3
through update 32 is consistent with rejection after update 24; future trials
are expected. Its clock covers CPU forward/loss/backward, not the completed
optimizer update. These facts do not establish steady state or justify dropping
the first timing block.

Ordinary-input eligibility was audited, not exercised. Existing source-run mode
forces one decoded input; proof without an input index still uses a quiescent
sampler. Ordinary CLI can stop externally, but has no exact completed-update
stop mode preserving the horizon. Bounded ordinary-async continuation therefore
needs a scoped entrypoint change and coverage of varying shapes, masks, halos,
camera/loss passes and staging before a relevance claim.

**Current-mechanism disposition: parked for performance qualification**, not
removed or declared physically incapable of speedup. The validated faster
classifier remains in the experimental path; native remains default. The second
block's 6.94% advantage is insufficient to promote a mixed, fixed-view screen.
No new numerical/quality thresholds, longer campaign, parameter sweep or further
GPU diagnostic was invented. Gate 1/3 qualification and a changed ownership
design remain conditional decisions requiring their predeclared scope and
acceptance, not unfinished closed campaigns or permission to publish a win.

## Next candidate — full-image RGB-grid parameter VJP

Selected for a bounded correctness proposal, not implemented or timed. This is
branch parallelism within one full-image objective, not another image-strip run
or exclusive Gaussian/optimizer ownership.

### Evidence and choice

For the retained native profile, RGB-grid parameter backward consumed 215.917
cumulative GPU ms over eight calls (about 26.99 ms/call), input-RGB backward
35.747 ms and raster backward 533.295 ms. These are profiled kernel costs, not
promised wall savings or a measured overlap budget.

The v1 PPISP-type bilagrid launcher dispatches parameter-grid and input-RGB VJPs
separately. Both independently read the saved pre-grid RGB, incoming cotangent
and current grid values; neither consumes the other's result
(`backend/vulkan/kernels/Bilagrid.cpp:617-692`,
`backend/vulkan/shaders/bilagrid_ppisp.slang:365-644`).
The public launcher can skip RGB backward but cannot yet request RGB-only.
V2 fuses the branches and is outside this proposal; do not silently replace a
better native v2 policy to manufacture a candidate advantage.

The proposed ownership is:

- A retains full rendering, loss, input-RGB VJP, PPISP/background/color backward,
  raster backward, all parameters/optimizers, topology and checkpoints.
- B computes only the native full-image parameter-grid VJP.
- B returns raw grid cotangents. It performs no TV, normalization, optimizer
  update or independent objective. Existing global normalization is already in
  the incoming cotangent.

SSIM offload was not selected: it requires a full predicted image and substantial
returned image gradients, with an earlier appearance-backward join. FPBO block
ownership has a native seam but adds persistent state/topology routing for only
an optimistic half of the retained 21.22-ms/call FPBO kernel cost.

### Exact source payload and alias hazards

The protected checkpoint's tensor metadata confirms RGB grid `L=8,H=16,W=16`,
nine channels, q16 values and quantized AdaGrad. For one 2880² view:

- A→B dynamic images: two float32 RGB tensors, 199,065,600 bytes total.
- Current selected-camera grid: 36,864 packed-value bytes plus 576 bound bytes.
  Reuse the existing codec-aligned camera extraction/remapping; no new compression.
- B→A raw grid gradient: 73,728 bytes, indexed by batch slot.

This sends more image input than the old strip path; it is not a byte-reduction
claim. Its hypothesis is an earlier preimage send, overlapping remote parameter
backward with A's remaining backward work, and a small result tail.

`EngineBilagrid.cpp:495-575` aliases incoming and outgoing RGB cotangents.
The forward preimage is also borrowed storage. Snapshot both into privately
owned buffers before overwrite/phase reuse. No asynchronous borrow of pool
slices is allowed. Join before any gradient observer or first optimizer update,
not merely before the later bilagrid optimizer; worker failure must prevent
partial-update/checkpoint publication.

### Transport inventory — executed 2026-10-22 UTC

Read-only `vulkaninfoSDK` enumeration exited zero on the current host:

- Two separate one-device groups; no demonstrated Vulkan device-group peer route.
- Each RTX 3060 advertises family 0: 16 graphics/compute/transfer queues;
  family 1: two transfer-only queues; family 2: eight compute/transfer queues.
- Both expose external-host-memory support and 4096-byte imported-host alignment.
  Actual cross-process import and copy/compute concurrency remain untested.

The application requests only one compute queue. Existing pinned asynchronous
D2H plus event recording permits CPU enqueue progress, but broad barriers
serialize subsequent GPU compute behind transfers. More stream handles do not
solve that ordering (`VulkanRuntime.cpp:460-486,969-983,1167-1190`).

Do not assume DMA overlap from queue counts. If an isolated transfer lane is
implemented, it needs private snapshot storage, producer-scoped dependencies,
host-visibility waits, completion-owned lifetimes and its own completion timeline.
Signaling the current shared timeline out of order from another queue would make
later values incorrectly imply unrelated earlier completion. Do not loosen the
existing runtime's global barriers or reinterpret device synchronization.

### Proposed next approval slice

1. Reuse native v1 shaders; expose the grid-only/RGB-only host dispatch seam.
   Make the new worker mode opt-in and incompatible with image-strip/B1/B2 modes.
   Keep native default and current strip implementation unchanged.
2. Implement one Windows Vulkan full-image branch with owned snapshots and a
   bounded persistent worker. Include all copy, compact-grid, IPC, finite-result,
   upload and join costs. Add an isolated transfer lane only with explicit
   resource/completion semantics; neither peer memory nor host import is assumed.
3. Build once through the Vulkan dev script. Run focused real-kernel branch/
   alias/finite checks on each card and one new source-based pre-update proof
   reusing the unchanged native-repeat/gradient/appearance numerical thresholds.
   A's full RGB/IDs must match native; B does not render pixels, so do not relabel
   the old two-role pixel-ownership audits as evidence for this branch.
4. Cover worker loss before the update barrier and refuse checkpoint publication.
   Preserve the protected source, full horizon and one synchronous update.
   No timed training comparison or quality campaign is authorized by this slice.

After correctness, separately fix practical gain, run order/count, completion
boundaries and representative-input eligibility before timing or tuning.
Capability enumeration and source/header inspection are the only executions
performed for this new candidate; no build, kernel probe, profile or training run.

Proposed execution budget: one final Vulkan dev build, one real-kernel
branch/alias/finite fixture on each GPU, one successful source proof and one
source-based pre-update worker-loss refusal attempt. The source remains full
step 10000, horizon 30000, capacity 1M and input 847 at 2880², with staged PPISP
and all native optimizers active. Recheck identities, idle devices, memory and
the 10-GiB post-growth disk floor before execution. These are correctness/fault
checks, not a new timing screen; retain every result and failed attempt.
