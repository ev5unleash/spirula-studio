# Multi-GPU training brainstorm — adjudication

Consulted the exact requested models independently on the same brief: anthropic/claude-fable-5-1 and openai-codex/gpt-6-astra. Identity is verified from returned message metadata, not model self-report. Named custom expert agents were unavailable; tool-disabled, ephemeral omp print sessions supplied the consultations. No repository edits, builds, GPU probes, profiling, training or tests were performed for this brainstorm. CUDA remains forbidden; NVIDIA Vulkan is authorized.

## Decision

Pursue two exact-objective design horizons and keep a separately approved changed-semantics lane:
1. Near term: improve the existing synchronous image-space executor, prioritizing avoidable collective rounds and transfer orchestration, then measured work balance/region routing.
2. Longer term for3+GPUs: exclusive Gaussian/codec-block owners plus pixel owners, with reverse gradient routing and one synchronized global update. Keep one process per device initially; do not first refactor the whole engine into multiple in-process contexts.
3. If algorithm changes are acceptable: small global multiview batches are the first alternative to evaluate for time-to-quality. Independent/stale local models and spatial decomposition remain research options, not disproved algorithms or drop-in equivalents.

The current native-strip-native screen establishes short-run host-wall headroom only: means312.947/260.374167/312.453ms on updates3–8; native means agree within0.16%, but the final-step strip advantage is1.91%. Only native was repeated. No steady-state, ordinary-sampler, equivalent GPU-completion, eight-update numerical or quality claim follows. Native remains default.

## Where experts agree and disagree

Both rank the existing pixel seam as the least-risk near-term path, and Gaussian/optimizer ownership sharding as the larger architectural option. Both require better completion accounting and a non-fixed-view check before a real-training win claim.

Fable puts rebalancing/overlap/shared-host transport first, then sharding, then batch2. Astra separates loss-reduction placement as a high-priority option and keeps localSGD/spatial methods as unproved changed-objective candidates.

Adjudication:
- Reject the hard approximately1.6x ceiling derived from cumulative kernel shares. They are neither warm-only nor disjoint critical-path times. PPISP image work is already in the pixel split; treating all PPISP as serial is inaccurate.
- Do not infer an optimal cut from authority131ms versus worker81ms. Explicit collective waits are excluded by clock stop/restart, but intervals can still include submission gaps. Use actual branch-completion/work evidence. The authority's extra post-join optimizer work does not automatically imply a larger worker strip; critical-path order matters.
- H2D already overlaps authority pixel work in the current fork. Do not count an already-existing overlap as a new optimization.
- No NVLink is not a proof that every Vulkan peer/host-import route is unavailable. Query actual device groups, memory features, handle compatibility and synchronization later if approved. No capability proof exists on these NVIDIA cards.
- O1's all-block/all-clock changes refute visibility-only optimizer writeback assumptions, not all localSGD or compression schemes. B2 rejected specific schedules, not all spatial/local optimization.
- Dense FP32 world gradients (~236MB) are not the same payload as packed parameter refresh. Price a replica design's actual refreshed fields; do not reject it by substituting gradient-array bytes. It nevertheless looks less attractive than prepared-data routing until communication is measured.
- FPBO is not arbitrarily per-element shard-independent: codec bounds, joint state, row clocks, block/tail alignment, global regularizers and topology must be honored.

## Ranked mechanisms

### 1. Reduce loss collective round trips

Keep current authority/worker ownership and current kernels. All pyramid levels are constructed before the scale loop; raw statistics for different scales are independent of preceding reductions. Each scale's backward still needs that scale's globally combined, correctly positioned row statistics. Retain separate per-scale raw buffers, exchange/merge them together, then reuse the existing hierarchical reductions and per-scale VJPs. Preserve addition order and normalization. A display-only SSIM scalar can potentially ride final result publication rather than forcing a separate gradient-critical round, but readout/proof semantics must remain valid. Optional full-resolution clipping/normalization maps have later dependencies and must not be folded blindly into the initial exchange.

Evidence: src/backend/vulkan/kernels/PerPixelLoss.cpp:275-327,347-390,951-1081,1120-1179; src/engine/EngineLoss.cpp:688-697. Raw scratch currently aliases/reuses memory, so this needs deliberate lifetimes, not merely batching messages. Current collectives total1.106MB/update and authority-collective median13.39ms, but that median is not guaranteed removable critical-path time. Hypothesis: fewer barriers beat the extra retained buffers/protocol overhead.

### 2. Transfer only region-relevant prepared work, plus measured balance

A still projects/bins once and alone updates native state. For each worker, select every projected contributor needed by owned pixels AND loss halos, remap local/global identities and return gradients via a correct scatter/reduction. Preserve complete per-pixel depth order, density sum/max rules and zero contributions. Sparse data gradients do not imply sparse optimizer updates: the native optimizer still touches the required full state.

Choose balanced contiguous globally aligned regions from actual work/branch timing, not just area. Do not introduce a cut sweep before establishing the bottleneck. Packing, remapping and scatter cost must be included in measured net time; removable bytes are not a pass gate. Current whole-scene prepared attributes and dense gradient returns make this a credible3+GPU communication-scaling mechanism, not yet a proven win.

### 3. Reduce host copies / pipeline genuinely independent preparation

Investigate shared host buffers registered/imported into both per-device processes to remove CPU memcpy stages, or batched transfers reducing driver/fence overhead. This is not assumed direct GPU peer memory. Preserve post-transfer validation, visibility, ownership/lifetime and failure publication rules. Current worker_H2D median7.62ms and D2H2.77ms do not establish that bandwidth dominates; snapshot18.73ms and join30.80ms overlap other work.

Prefetch decoding/static masks and other weight-independent input work. Never pipeline a future training update using old weights and call it exact. Cache by immutable dataset/preprocessing identity; appearance/projection remain step-dependent. A fixed847 GPU-cache win may vanish with975 camera views, so do not optimize the diagnostic instead of the trainer.

### 4. Gaussian ownership plus pixel ownership

Each device/process owns complete native codec blocks, parameter/moment/clock state and local projection. Route projected contributors to the pixel regions they affect; pixel owners merge contributors in correct global depth order, execute the globally normalized objective and return gradients to the unique owners. Each owner applies the native update once to its state; shared appearance can initially remain on A. A coordinator owns sampler, global generation/update boundary and topology plan. Distributed physical optimizer ownership revises the current A-alone-update implementation contract and must be explicit, even if the mathematical global step is preserved.

This avoids repeating a whole-scene prepared snapshot to every new worker and parallelizes more than pixel work. It does not guarantee scaling: communication fanout, large splats, imbalance, shared appearance, topology migration and synchronization remain. Stable global identities, codec-block-aligned partitioning, native update clocks, migration, padding and coherent full checkpoints are first-class design requirements. Existing global engine/pool/context singletons make separate processes the conservative initial architecture.

Architectural references: Grendel https://arxiv.org/abs/2406.18533 and distributed gsplat https://docs.gsplat.studio/main/apis/rasterization.html . These are ideas, not CUDA/PyTorch dependencies or borrowed speed guarantees.

### 5. Multiview batch2 / fixed global-batch data parallelism

Assign a view to each GPU, synchronize current model state and combine gradients for one global update. This removes same-image halo/statistic exchanges between views, but may add large world-gradient/weight traffic. Current FPBO/split-batch limitations require a deliberate integration design. Start with batch2 rather than assume larger batches scale.

For today's batch-one trainer this changes Adam/sampling/topology schedules, not just execution placement. Define images-seen versus optimizer-update budgets, learning-rate/densification clocks, shared appearance ownership and full optimizer-state transition. Published optimizer scaling is an approximation, not sequential-Adam equivalence. Evaluate wall time to fresh agreed quality/named-view targets, not updates/second.

### 6. Spatial cells/global finish or localSGD

Potentially larger communication savings, but new objectives/trajectories. Overlapping cells, boundary consistency, appearance and native full-state reunification must be designed; PLY merge is insufficient for resume. A later global polish must repair quality within the saved wall budget. Historical B2 failures make this lower priority, not impossible. Reference VastGaussian https://arxiv.org/abs/2402.17427 .

## One proposed next experiment (not executed or approved)

First settle whether short-run headroom persists with correct completion accounting. Use a small measurement-only extension of the EXISTING source-run runner, not a new trainer or profiler. Current flags do not expose this timing policy.

Propose one native32update arm and one strip32update arm, each independently from the same full step10000 source and horizon30000, input847/stagedPPISP unchanged. Prospectively separate updates1–8; measure completed blocks9–20 and21–32. Drain required work once at each block boundary and time each whole block, preserving normal asynchronous scheduling INSIDE the block. Retain existing per-step host timing separately. Do not add a fence to every native step: that can remove legitimate CPU/GPU overlap and become a different baseline. Exclude setup/checkpoint from block time but retain complete logs and full endpoints.

This is a proposal, not an existing executable command or steady-state guarantee. If windows keep evolving or the advantage collapses, do not claim sustained speedup. If promising, counterbalance/repeat before a claim, then test the real sampler or an ordinary-view trace through the existing trainer; the fixed-input result alone must not trigger a large implementation. Inspect remaining exposed synchronization/transfer shortfall before choosing one optimization. A slower current executor does not rule out a genuinely different ownership/transport design.

For any candidate, keep unchanged operator/gradient gates. Declare functional/full-update/quality acceptance and fresh native controls before examining candidate endpoints or launching a longer campaign. Changed-semantics lane requires an explicit user decision; no old quality envelope or post-hoc trajectory threshold is inherited. Any optimization that also benefits native belongs in both arms before attributing gains to distribution.

## Stop and continuation rules

- Correctness/lifecycle refusal: stop performance interpretation; preserve evidence.
- Fixed-view or transient-only gain: no real-training win claim; do not hide it by changing the window.
- Positive completion-aligned, ordinary-input result with fresh controls: justify one targeted engineering candidate, not an unbounded campaign.
- No credible net headroom for current cut/transport: park that mechanism, not every image-space algorithm.
- Before3+GPU implementation, establish actual transport/topology capabilities and ownership/collective architecture; buying/adding cards alone is not a software plan.
