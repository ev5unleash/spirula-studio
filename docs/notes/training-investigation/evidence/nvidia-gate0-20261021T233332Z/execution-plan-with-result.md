# Multi-GPU training execution plan

Status: **Gate 0 executed 2026-10-21; no observed headroom, qualification inconclusive**.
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

Gate 0 is complete; later gates and the changed-semantics lane remain conditional.
The next proposed approval is a bounded Gate 2a causal investigation, not a repeat
or longer training campaign. A well-supported parked result is valid.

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

The recommended next decision is Gate 2a: inspect this retained timeline evidence,
then seek approval for one bounded causal instrumentation run only if necessary.
Do not implement fusion, rerun the pair or launch Gate 1 automatically.

Private evidence retains the packet and interference approval, source/build hashes,
failed launcher and eligibility samples, before/after telemetry, smoke/arm logs,
exit codes, JSONL, both full endpoints and `gate0-assessment.json`. More than
98 GiB remained free on build/output storage; no trainer/proof processes remained.
No CUDA, full suite, extra training arms, commit, push or PR.
