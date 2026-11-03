**Model:** harness exposes `anthropic/claude-fable-5-1`; I cannot verify that string independently.

## Candidates (A = same objective/sync semantics; B = new semantics)

**C1 (A) Sync pixel-strip, engineered.** Keep A as projection/bin/optimizer authority, B as pixel worker. Changes: (i) non-50/50 strip ratio — A carries all serial work, so B's strip should be larger until `pixA + serialA ≈ pixB + transport`; (ii) overlap A's own pixel forward with snapshot/H2D to B (DMA vs compute; brief's medians snapshot 18.7 ms / join 30.8 ms are the two largest diagnostics and both sit on A's critical path — [INFERENCE] they are partly serializable work, not pure wait); (iii) replace Device→pinned→shm→pinned→Device with one shared host allocation imported into both processes (`VK_EXT_external_memory_host` / win32 external memory), removing one CPU memcpy per direction. NVIDIA import support on these cards is unmeasured [INFERENCE]; device groups/peer copy are unlikely without NVLink (RTX 3060 has none) — host staging stays the realistic transport.
Serial: projection, binning, snapshot, collectives, optimizer, topology. Ceiling: profile shares raster 49.9 % + loss 13.5 % + RGBgrid 15.8 % ≈ 79 % pixel-parallel (RGBgrid as per-pixel appearance is [INFERENCE]; FPBO/PPISP assumed serial) → Amdahl ≤ ~1.6× at 2 GPUs if transport were free; measured 1.20× six-update mean, 1.02× at update 8. Profile is cumulative incl. setup/save, so shares are indicative only.

**C2 (A) Gaussian + optimizer sharding, symmetric pixel split (Grendel-style, two processes).** Each process owns N/k Gaussians, their AdaGrad/quantized state, projection and binning of its own shard; exchanges only *projected visible* screen rows of owned Gaussians (≈ half of today's `screen[P,S]` each direction); each renders its pixel region over the union; screen gradients routed to owners. Per-element optimizers make the update math shard-independent; existing global loss collectives carry over. Topology (densify/prune/identity/codec bounds/row clocks) needs a collective decision phase and ownership rebalancing — preservable but the hard part. Removes serial projection/binning/optimizer; only route that scales to 3+ GPUs without Amdahl collapse. Cost: B needs a world model/optimizer; single-context singleton (`Context::get()`, global pool, `engine_reset`) makes this a two-process design, not a thread. Large refactor; no local evidence for shard-exchange cost on NVIDIA.

**C3 (A) Pipeline non-model-dependent work.** GT region+halo decode/extract/H2D for update k+1 during update k (both devices); persistent static per-view buffers; double-buffered prepared-tensor staging. Does not touch math. Gains are bounded by whatever GT prep currently sits on the critical path — not visible in the medians given, so hypothesis-only.

**C4 (B) Two-view micro-batch.** One view per GPU, gradients summed (dense world grads 236 MB at 1M/SH3 per device, or sparse visible union), one optimizer step on batch 2 with scaled hyperparameters (Grendel scaling rule, not sequential-Adam equivalence). Halves update count per epoch; quality per update changes; needs fresh matched quality controls. Transport ≥ current path unless sparse union is small — unmeasured.

**C5 (B) Block decomposition + global refine (VastGaussian-like).** Rejected on local evidence: B2 failed 3/8 aggregate and 197/351 named views; frozen single-GPU control (1337.9 s) showed the speed came from frozen context, not the second GPU; merged PLY is not a resumable optimizer checkpoint.

**C6 (B) Local-SGD / stale replicas.** Rejected: O1 shows all codec blocks and 1M clocks change every update, so sparse/stale sync assumptions are unsafe, and B2's staleness failure is unisolated.

**Replicated projection (both devices project all Gaussians from replicas)** — rejected: per-update parameter broadcast is dense (O1) and ≈ gradient-array scale (~236 MB) > today's 83.5 MB input.

## Ranking

1. **C1 (+C3)** — only validated seam; byte-exact proof exists; lowest regression risk; cheap. Hypothesis H1: `step_wall_strip = serialA + max(pixA, pixB + H2D + D2H) + collectives + join_residual`; today pixA ≈ 131 ms vs pixB ≈ 81 ms (medians, not summable) suggests misbalanced split; falsified if rebalancing + overlap doesn't move the steady-state median by ≥ 10 % relative to native GPU-completion time.
2. **C2** — highest ceiling, preserves (A), scales. Hypothesis H2: after sharding, per-update wall ≈ max over devices of (proj_i + bin_i + pix_i + opt_i) + exchange(≈½ screen rows + ½ screen grads) + topology collective; falsified if exchange+collective exceeds the removed serial share (~21 % of kernel time). Pursue only after H1 steady-state result; design cost is weeks, not days.
3. **C4** — plausible but changes the objective; only with explicit user approval and new controls.

## Smallest discriminating next experiment (proposal only)

Question: does the strip have *any* steady-state win, or is the six-update mean a warmup artifact? Native wall falls 409→277 ms across updates 3–8 while strip stays 240–270; advantage shrinks 23 %→1.9 %. That pattern is consistent with native warmup decay plus a fixed strip floor (snapshot/join/transport), i.e. no sustained win — unproven either way.

Design: same source, same fixed input 847, same authority/stagedPPISP/horizon; 5 arms × 40 updates, interleaved ABAB order to control clocks/thermals: native, native with per-update device wait (measurement mode only, equalizes boundaries with strip's fence), strip, strip repeat, native repeat. Record host step_wall and, if SS_PROFILE's timestamp infra can attribute per update, device start/end timestamps. Prospective window: updates 17–40 (declared now). Decision rule: median strip ≤ 0.90× median native-fenced → proceed C1 engineering; 0.90–1.00× → strip is only a seam for C2, stop C1 tuning; ≥ 1.00× → stop strip, decide C2 vs C4. Repeat strip at least twice (today n=1). Total GPU time < 2 min.

## Measurement/quality traps

- **Update-8 narrowing**: do not read the six-update mean as a win; declare the window and ratio metric before running. Native's downward slope reproduced (0.16 %), so the slope is real warmup, not noise.
- **Boundary mismatch**: strip fences extra work; native host wall may run ahead of GPU (negative derived queue latency in the profile) — compare fenced-vs-fenced or device timestamps, never native host wall vs strip host wall.
- **Fixed-view cache trap**: identical view every update holds P, I, GT decode and buffer sizes constant (input 83.515–83.663 MB), so allocator growth, GT decode and intersection resize costs vanish in *both* arms and twice in the two-process strip. Any decision gating real training needs an ordinary-sampler arm (new view per update) before committing engineering.
- **Profile misuse**: the SS_PROFILE table is cumulative over setup/8 updates/save and not additive; use only for share ordering.
- **Host contamination**: Windows desktop/browser/agent active; interleaving arms is the only control available short of a dedicated host.
- **Quality**: any (A) change still needs the existing gates (byte-exact roles, gradient gates, finite appearance); any (B) change invalidates old envelopes — new matched controls, both metric means/medians and named views.

## User decisions required

Only for category B: (1) whether a batch-2 multiview objective with rescaled optimizer hyperparameters is an acceptable new baseline; (2) acceptance criteria for a changed baseline (quality metrics, named-view checks, wall-time target). Everything else (strip ratio, transport path, process topology, topology-collective design under C2) I'd choose conservatively without approval.