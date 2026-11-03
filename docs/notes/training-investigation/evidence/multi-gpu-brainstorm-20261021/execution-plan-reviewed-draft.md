# Multi-GPU training execution plan

Status: **proposed; execution not authorized by this document**.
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
- Use a new output directory, retain stdout/stderr, exit code, JSONL, full endpoint,
  launch environment and exact binary/source/toolchain hashes privately.
- Clear inherited SS_ / SSPLAT_ worker and debug overrides, then set only the
  declared settings. Native has no worker. Staged PPISP is identical in all arms.
- Keep patented features off. Build only through the Vulkan dev entrypoint.

## Gate 0 — measurement correctness and persistence

**Approval requested separately:** measurement-only runner change, one Vulkan
headless build and focused runner smoke, then one native 32-update arm and one
strip 32-update arm. No operator/transport/cut changes and no profiler.

Owner: existing source-run runner in
`src/backend/tests/engine/g1_native_proof.cpp`; reuse `TrainerSession` and backend
synchronization. Inspect definitions/references before changing the timing seam.
Do not introduce a second trainer or overwrite the legacy host timer fields.

Timing contract:

1. Restore the same full source independently for each arm. Preserve horizon
   30000, input 847, dimensions, current split, appearance/topology and staged PPISP.
2. Retain updates 1–8 separately. After update 8, drain all work required to
   complete the authoritative update, then start a monotonic host block timer.
3. Measure updates 9–20; after update 20 drain required work, stop the timer and
   record the completed block. Begin the next timer after that drain.
4. Measure updates 21–32 in the same way, including its final completion drain.
   Preserve normal asynchronous CPU/GPU overlap inside each block; no per-step
   native fences. Resolve required streams and worker completion explicitly.
5. Exclude setup and checkpoint save from block time. Retain per-step legacy host
   timing separately. Record precisely whether callbacks/logging are inside block
   timing; keep the same policy across arms. Full endpoint must be step 10032.
6. Record boundaries, completed update counts, durations and completion policy in
   machine-readable output. Refuse missing/nonpositive durations or wrong endpoint.

Before real arms, smoke the changed runner's boundary accounting with the
smallest supported fixture/throwaway scenario, including final-work completion
and failure publication. Timing/schema changes must not alter ordinary training.
No numeric threshold or performance conclusion comes from this smoke.

Decision: if strip is lower in both completed blocks and the two arms show no
unresolved warm-up/interference trend, call it **provisional fixed-input headroom**
only. Otherwise mark this screen inconclusive or no observed headroom. Do not
move the window after seeing results or declare steady state from two windows.
A non-win does not rule out other decompositions. Stop GPU execution here and
review the recorded trace before choosing the next gate.

## Gate 1 — repeatability and ordinary-input relevance

Only for a promising Gate 0 result. Before execution, approve an exact run count,
order, bounded update budget and interference rule. Counterbalance/repeat the
native and strip arms; retain every measured block, not only favorable repeats.
Use fresh native controls from the same build and host conditions.

Then use the existing trainer's ordinary sampler, or a predeclared recorded
ordinary-view trace that preserves dataset ordering, preprocessing and sampler
semantics. Define source state, trace identity, variable-shape eligibility,
completion boundaries and warm-up windows before running. Do not cycle input 847
or cache just its GT and call that ordinary training. Any unsupported pass must
refuse rather than silently omit part of the logical batch.

Pass requires repeatable completion-aligned gain on the representative workload,
with all admitted numerical checks passing. A fixed-view-only improvement is not
a training win. Declare a practical minimum gain and uncertainty/repeat rule in
this gate's approval packet, using Gate 0 variation before candidate tuning;
no post-hoc threshold. If gain is unresolved, park current transport/split or
approve one narrowly justified investigation, not an unbounded search.

## Gate 2 — one engineering candidate: collective fusion

Requires Gate 1 evidence plus approval of a precise protocol/memory design.
Map the actual exposed critical path first. If collective barriers are not on it,
do not implement fusion merely because it ranks first in the brainstorm.

Relevant owners: `src/backend/vulkan/kernels/PerPixelLoss.cpp`,
`src/engine/EngineLoss.cpp`, `src/app/ImageStripExecutor.cpp` and existing shared
loss interfaces. Reuse native kernels, reductions and VJPs.

- All pyramid levels are constructed before the scale loop. Independent per-scale
  raw statistics can potentially share one exchange; each backward still consumes
  its own globally positioned, normalized statistics.
- Specify per-scale scratch lifetimes and peak VRAM. Current scratch reuse cannot
  be retained accidentally across a batched exchange.
- Preserve reduction/addition order where required by existing numerical gates,
  global row indexing, masks, halos, normalization and clipping dependencies.
- Treat SSIM display scalars separately from gradient-critical dependencies.
  Do not fuse optional full-resolution maps until their producer dependencies
  are proven. Preserve proof/readout semantics and failure publication.
- Revise protocol/version validation coherently across parent and worker; no
  compatibility shim for an obsolete in-tree protocol. Preserve finite validation.

Build once on final source, run focused loss/operator checks and the existing
one-update two-device source proof with unchanged thresholds, then exercise the
actual candidate through a bounded completion-aligned native/candidate screen.
Apply any native-benefiting optimization to the native control too. Report net
wall time, peak memory, bytes, rounds and failures; fewer rounds alone is not a
pass. Reuse Gate 1 workload/acceptance, with a fresh matched native control.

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

A final claim must state the supported input/config/device scope, uncertainty,
complete-wall time including setup/save, quality, recovery limits and scaling
range. Native remains default unless a separate default-change decision is made.

## Gate 4 — three or more GPUs / ownership redesign

This is a design gate, not an automatic extension of the two-device executor.
First inventory actual pairwise topology, device groups, peer-memory features,
external-host-memory compatibility and synchronization on the destination host.
No NVLink is not proof of no Vulkan transport; extension presence is not proof
of usable cross-card access. No capability probe is authorized by this plan alone.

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

The next actionable approval is Gate 0 only. Gates 1–4 and the changed-semantics
lane remain conditional; a well-supported parked result is a valid outcome.
