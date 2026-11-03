# Investigation portfolio: what was tried and what it established

## Reading this history

The investigation pursued several different objectives: safely scheduling independent jobs, preparing datasets across devices or hosts, fitting larger models, and accelerating **one ordinary training job at comparable quality**. Success on one objective does not establish success on another. Across the recorded portfolio, **no qualified single-training-time/quality winner was established; native training remains the default**.

This chapter synthesizes the repository records named below. Its metrics are documentary observations recorded in those plans, not a new execution or independent re-verification of their original private receipts. Selected underlying records are exported separately as **derived, sanitized evidence**; provenance and original-versus-portable hashes are recorded in [the history manifest](provenance/history-manifest.json). A portable rendering is not an original immutable seal. Original line intervals below are navigation locators into the source records; sanitization can change exported line numbers.

Historical headings such as “current authority,” “approved,” and “next” describe the state at their original date. They are not live permission, including in the long producer handoff. No command, remaining allowance, old passing gate, or successful source reconstruction reactivates a stopped campaign.

### Measurement and scientific invariants

- **Wall reduction** is `(control − candidate) / control`; **throughput speedup** is a rate ratio. A 41.85% wall reduction is not a 41.85% throughput increase. Independent-job throughput near 2× is not a 2× improvement in one model's time to quality.
- A kernel/operator timing, fixed-input suffix, profile-on run, training-loop interval, checkpoint-inclusive call and complete fresh job are different measurements. Overlapping stage timers cannot be summed into wall time. Different source/configuration digests are not interchangeable controls.
- Comparable training preserves the logical batch, view population/order contract, resolution, objective, appearance, topology/densification, native precision/codecs, optimizer state and clocks. Reduced exposure, frozen state, larger logical batches or cheaper data do not silently become equivalent acceleration.
- There is one optimizer authority. Workers return contributions, not independently optimized packed parameters. Gradient tolerances do not imply identical quantized updates; immediate save/load equality does not imply long-history recovery or quality equivalence.
- Source/config/data/build bindings, finite-value checks, checkpoint publication, process attribution and trustworthy closure are part of qualification, not optional overhead removable from the result.

## 1. Independent scheduling and dataset production

### Explicit-device scheduling: a successful, different problem

**Hypothesis.** Independent preparation, reconstruction and training jobs can make progress on separate explicitly selected devices without borrowing each other's state or outputs.

**Implementation and exercise.** The scheduler introduced UUID-bound device selection, per-device admission, durable workspace/run leases, immutable phase requests, atomic recovery and one native phase-worker protocol. Preparation, built-in SfM, geometry and training reused their existing implementations. Process-tree supervision distinguishes cooperative stop from forced termination. Output leases span phase gaps; survivor-held scheduler ownership, collision-safe outputs and phase-aware shutdown support recovery. GUI submission freezes its own target separately from the desktop device; retry, deferred actions and notification/lifecycle states were integrated.

**Result and disposition.** The supported-device continuation closed its reconciled scheduling, recovery, retargeting, preparation/SfM/geometry, bounded training/checkpoint and desktop acceptance. It did not claim exhaustive replay of every historical fault scenario, patented-video coverage, cooperative training or a throughput improvement. This is useful infrastructure, not the missing single-model acceleration result.

Source: [device scheduling plan](history/repository/device-job-scheduling-plan.md), original lines 369–484.

### Distributed dataset creation: sealed shards, not geometry equivalence

**Hypothesis.** Feature-production work can be partitioned into identity-bound shards and collected centrally across hosts or local GPUs.

**Actual exercise.** Two separately scoped scenarios passed: a two-physical-host split and concurrent workers on two local AMD GPUs. Each collected **101/101 valid images**. There was no combined distributed-plus-local-parallel acceptance scenario or performance qualification. The collector validated transferred result identities and sealed the output; central reconstruction and trainer handoff were exercised.

The broader diagnostics matter. An Intel **8192-feature** profile repeatedly stalled at descriptor production, including an isolated-image attempt; **4096 features** completed. Application/driver/hardware causality was not isolated. At 4096 features, central and distributed reconstructions registered **97 and 98 images**, respectively, but position RMSE was **18.49% of scene extent**. Different-device feature recomputation was not the frozen-identical-payload equivalence test. Sequential pairing worsened disagreement; bottom-up mapping fragmented the model, and a dual-fisheye control was itself partial. An interrupted 8192-feature attempt retained 18 receipts, but adoption of completed work was not qualified before the repeated stall.

**Disposition.** Scoped shard-production acceptance passed. Recovery/adoption, geometry equivalence, chunk integration, GUI/learned-frontends and speed remained unqualified, rather than being implied by the two successful 101-image collections.

Source: [distributed creation plan](history/repository/distributed-dataset-creation-plan.md), original lines 997–1100.

### SfM/BA producer and the long handoff

Preparing a meaningful training source proved a separate dependency, not free setup. The full **4,416-image** mapping failed. A later **1,104-view** subset reconstructed with CPU bundle adjustment, registering **1,083 images (98.10%)**, with 286,599 points and 1.258 px mean reprojection error. The Source19 GPU shared-pair BA candidate was parked. Reducing reconstruction views lowered preparation/caching/evaluation work; it did not make a fixed-step training workload four times cheaper.

The historical producer sequence also contains failed admission, build, extraction, resource/custody and deadline attempts, changed prospective routes and charged N-call accounting. The [long producer handoff](history/repository/multi-gpu-training-handoff-20261002.md) preserves that detailed chronology; it must not be replaced by a claim that the pipeline simply succeeded. Its old active header is historical, and neither obsolete custody permissions nor later route changes confer present authority. The consolidated outcome is recorded in the [training portfolio](history/repository/multi-gpu-training-plan.md), original lines 61–83; the frozen handoff begins at original lines 1–90 and continues through its retained ledger.

## 2. Early training portfolio: M0, B1/B2, O1 and G1–G3

### M0: baseline quality and independent throughput

**Hypothesis.** Establish a useful source/quality baseline and distinguish concurrency from cooperative scaling. X4 3M/6M experiments reached raw PSNR **19.7718/19.8785 dB**, below the provisional **24 dB** screen; the 6M case exceeded three hours. A kitchen full-resolution native 1M run reached **20.299 dB**, but had no predeclared quality pass. Independent jobs achieved **2.01×/1.98×/1.97×** aggregate throughput in early/middle/late windows.

**Meaning.** These observations price workloads and independent job concurrency. They do not qualify the kitchen result, prove cooperative scaling or establish faster comparable-quality single-model training. Source: [M0 execution](history/repository/multi-gpu-training-m0-execution.md), original lines 79–86 and 231–309.

### B1 approximate blocks and B2 residency/reuse

**Hypothesis.** Split ownership into block-oriented approximations, then reduce repeated preparation/loading with persistent owners and valid reuse. The development progression added native source/view/coverage/clocks/merge contracts, bounded persistent workers, preparation reuse, checkpoints, final publication and owner recovery mechanisms.

| Evidence stage | Recorded result | Qualification boundary |
|---|---|---|
| B2 bounded cold/reuse benchmark | **357.438/250.755 s**, versus **431.199 s** control: **17.11%/41.85% less wall**, three repeats and 1,200 aggregate measured exposures | Throughput benchmark selection, not quality/recovery acceptance |
| Refresh every 1000 | Raw/color-corrected deficits **0.573/0.906 dB**; barriers **227.666 s** | Refresh cost and remaining quality regression defeat an equivalence claim |
| Longer-history qualification | Deficits **1.602/2.534 dB**; both recovered owners failed unchanged decoded **1e−4** screen | Release withheld; evaluation boundaries also made walls unequal |
| Equal-row causal control | Deficits **1.674/2.358 dB** persisted | Not explained away by unequal row work |
| Full-view policy | Improved B2 by **1.049/1.288 dB**, but retained **0.597/1.050 dB** deficits | Doubled exposures; no acceleration established |

The causal work found immediate save/load exactness, while repeats with no save also diverged. Thus a unique checkpoint-induced cause was **not established**. Full views partially reduced the gap, not eliminated it. The apparent win cannot be promoted by deleting inconvenient quality or recovery gates.

A later comparison recorded complete-wall medians of **2614.295323 s native**, **1323.576282 s B2 frozen**, and **1624.831338 s refresh1000**. Both B2 arms failed the frozen quality rule; a **1337.948733 s one-GPU frozen causal control** showed why the headline saving did not identify a comparable multi-GPU benefit. Those complete-wall comparisons are distinct from the bounded cold/reuse benchmark.

**Disposition.** Historical throughput selection remains valid only for its benchmark; longer-history qualification failed and native remained default. Sources: [portfolio](history/repository/multi-gpu-training-plan.md), original lines 6719–6724, 7505–7512 and 7682–7773; [B2 qualification](history/repository/multi-gpu-training-b2-qualification-20261001.md), 283–416; [causal record](history/repository/multi-gpu-training-b2-causal-20261001.md), 418–510; [view policy](history/repository/multi-gpu-training-b2-view-policy-20261002.md), 405–515; [synchronous plan](history/repository/multi-gpu-training-synchronous-plan.md), 24–35.

### O1: out-of-core feasibility rejected for tested schedules

**Hypothesis.** Stream only needed Gaussian/optimizer blocks under a lower retained-memory cap. Native diagnostics instead observed dense million-row clocks and all **3,907 codec blocks dirty**, undermining visibility-only writeback assumptions. Bounded render discovery, native block-range optimizer work and partial-gradient/state servicing were missing mechanisms.

Two explicit **7 GiB** schedules failed resource admission. The first lower bound exceeded the cap by **64,961,720 bytes** before unresolved optimizer/mapping/staging overhead; an ordered-scratch retention alternative exceeded it by **285,085,296 bytes**. These are conservative retained-capacity lower bounds, not measured simultaneous driver peaks or proof that all out-of-core architectures are impossible. Subsequent mechanisms/transfer timing were not run.

**Disposition.** Tested schedules **not admitted**; capacity benefit, complete peaks and implementation costs unknown. Source: [O1 screen](history/repository/multi-gpu-training-o1-screen-20260930.md), original lines 21–40, 64–145, 164–228 and 375–501; consolidated arithmetic in [portfolio](history/repository/multi-gpu-training-plan.md), 7698–7752.

### G1 synchronous/native gradients; conditional G2/G3

**Hypothesis.** Preserve native FPBO update semantics while exchanging exact-source gradients rather than approximate owner histories. Actual-source and edge cases exercised external-float-gradient/native update parity, partial tails, frozen context and failed-publication/stop/readback behavior.

**Result.** G1 **C3 correctness passed; C4 performance failed**. The original staged schedule was **7.036× slower** in complete wall. Another digest reports **7.147× slower** in its own context, not an additional comparable replicate. Mapped exchange cost **41.191 s versus 12.407/13.098 s** diagnostic controls. Cache work reduced **30.586→26.241 s**, but did not establish matched CLI equivalence; once/primed equivalence failed. Tolerable world-gradient error did not necessarily preserve quantized updates.

**Disposition.** Tested G1 schedules closed as noncompetitive. G2/G3, cheaper coverage, mutable shared-state/statistic reductions and reconciliation remained conditional—not completed accelerators. Sources: [micro protocol](history/repository/multi-gpu-training-micro-01.md), original lines 1–39 and 340–375; [portfolio](history/repository/multi-gpu-training-plan.md), 7682–7773; [O1 digest](history/repository/multi-gpu-training-o1-screen-20260930.md).

## 3. Raster, appearance and camera decomposition

### Exact raster-only, PPISP and image strips

**Raster-backward-only hypothesis.** Partition same-view microtiles, sum screen cotangents, then run one native projection/optimizer/appearance/topology update. Gate 0 found the optimistic backward-only saving did not exceed native short-control wall spread. Gates 1–5 were unentered: no partition/IPC executor was implemented for this route. This was a negative ceiling screen, not a failed full implementation. Source: [synchronous plan](history/repository/multi-gpu-training-synchronous-plan.md), original lines 1–35.

**PPISP hypothesis.** Separate parameter-tail reduction or offload it to another GPU. A staged local operator measured about **2.5 ms versus 82–116 ms** joint native PPISP. RGB cotangents were byte-identical, with finite parameter-gradient diagnostics, but timings excluded resets, allocation, readback and validation. PPISP-only offload would transfer roughly **199 MB** at the measured image size to avoid about 2.5 ms efficient local work. It was rejected against that control. The local operator result is not whole-job savings. Whole-image delegation similarly follows a dependency chain; it is not parallel logical-step acceleration.

**Full image-strip hypothesis.** Split same-view pixel work while preserving appearance, losses, merged data gradients and one authority. The source proof passed one update, exact owned RGB/last-ID audits, finite appearance and gradient gates. An audit-free two-update path published a checkpoint. A decode-error exercise used a quiescent diagnostic sampler, not ordinary asynchronous-sampler coverage. Gradient acceptance did not prove optimizer-byte equivalence. The decoded endpoint comparator declared no pass tolerance; matching clocks were not a quality pass or stable-row-identity proof.

**Timing/disposition.** Fixed-input strip training was **75.4% slower** than mean native loop timing. Setup/cache/I/O ordering made full-path numbers unsuitable for a qualified wall comparison. A short reversal remained **63.67% slower**; even hypothetically removing the whole result tail did not win. Native was recommended. Sources: [image-strip investigation](history/repository/multi-gpu-image-strip-investigation.md), original lines 28–109 and 163–261; [short-run plan](history/repository/multi-gpu-training-short-run-plan.md), 159–281.

### Later fixed-screen and camera experiments

These are separate source/configuration contexts, not pooled repeats of the earlier strip experiment.

| Avenue / hypothesis | What was exercised and observed | Disposition / missing proof |
|---|---|---|
| Later NVIDIA fixed-screen strip | Measured candidate **22.63% slower** | Negative local screen, not a portable backend permission |
| Validator overhead | Removing/reworking validation improved strip **8.76–10.33%** | Mixed comparison with native; a faster candidate is not automatically a winner |
| RGB-grid decomposition | Measured **68–77% slower** | Rejected performance screen |
| Camera batch-two | Measured **20–29.6% slower**; quality differences **−0.0193/−0.0412 dB** | Quality/wall comparisons unpaired or confounded; no time-to-quality pass |
| Raw-camera path | Measured **13.40–26.86% slower** | Negative screen |
| Raw-row path | Reported changes **+9.87%/−3.09%/+7.56%** | Mixed signs; no consistent improvement |
| Spatial attribution | Intended to identify exploitable spatial ownership | Build failed; no measured training benefit |
| Compact-camera/shared-host transport | Proposed lower transport/setup cost | Unmeasured; extension availability is not demonstrated cross-card sharing |

Source: [training execution record](history/repository/multi-gpu-training-execution-plan.md), original lines 937–1211, 1365–1430, 1498–1748 and 2068–2243. Transfer probes measured host/device legs, not end-to-end IPC; separate device groups and advertised external-memory extensions did not prove direct peer access.

**Separate unrun preregistration.** The main-checkout [camera-parallel gate](history/repository/multi-gpu-training-camera-parallel-gate.md), original lines 136–138, ends **“Preflight: pending.”** Its reference Python quality gate used earlier 0.10 dB / .003 / .001 floors, a 10% per-view rule and worst-PSNR −3 dB criterion. That reference is not native execution or the later master's stricter componentwise-all-views rule. It must not be merged with the later camera timings or called passed.

## 4. Replicated world: bounded correctness before a failed speed gate

The next architecture replicated world values on a persistent worker while leaving optimizer authority on the root. Both devices performed projection/binning/forward/backward/Capture for owned pixels; gradients were combined before one External update. Full native appearance, topology and source configuration remained material constraints.

| Gate | Established exercise | What it did not establish |
|---|---|---|
| C0 | Aggregate historical pass assertion | Exact classifier case counts are not established here |
| C1 | Six frozen loss/format/raster commands; three executables across both roles | Unrestricted source qualification |
| C2 | Nine ingestion cases/18 updates/nine workers; eight native-lane cases/16 updates/eight workers plus 32 native FWD/BWD references | Protected-source training, quality or speed |
| C3/W0 | Managed source input 847, 2880², cut1472 reached native pre-optimizer boundary | **Zero** optimizer updates, checkpoints or worker dispatches |
| W1 | Ten commands; six forwards/ten backwards, 18 Captures/12 world-only seams; exact Internal/External state oracle | No full trained updates, child training or checkpoints |
| W2 | Two-update persistent fixture; eventual one-update source fit; worker optimizer storage zero | Driver residency or production equivalence; root/worker owned backing peaks were **2,008,293,824/1,512,365,328 bytes** |
| W3 | Known-answer transport/sum, eventual one accepted source update, two native references plus actual A/B, nine consumer gates | Long-run quality; no checkpoint in source proof |
| W4 | **101 updates, five checkpoints, eight CPU proofs, four inspections, 41 native invocations**; resume 10000→10003→10007 and exit42 | Complete fresh-job acceleration |
| W5 | Latest **128 updates, four checkpoints, five CPU proofs** | Historical **640/20/25** spans different sources and cannot be pooled |
| W6 | Six 32-update arms; continuous 24-interval CPU estimator | Failed useful latency gate, not a success awaiting promotion |

### Failures retained through W2/W3

The progression was not a straight series of passes. Initial observer expressions failed the build. Source admission then rejected raw saved split-batch versus effective one-camera semantics, and uncapped SH warmup versus stored effective degree. Diagnostics subsequently located native inactive all-three-NaN means, rather than the initially generic “nonfinite gradient” description. The repair preserved native inactive encodings and strict rejection of invalid mixed NaN/Inf/output values.

An actual world update then failed an initial-to-final NaN-map assertion; a native control demonstrated that native topology changed that map too. A following native control failed a post-full-step bias+1 assertion because densification could relocate/reset clock state. The corrected observation boundary was post-world-optimizer, before topology—not a relaxed clock rule. Actual updates and gate-accepted updates were kept separate.

W3 failed first at a named-array layout boundary, then a pending/arity join guard. The earlier exact site and a nondeterminism explanation were not established. A capturing callable's self-replacement caused a lifetime problem; keeping a root-scope owner corrected that proof lifetime. A later run passed eight consumer fields but failed PPISP because shallow proof descriptors let native replay gradients contaminate subsequent accumulation. Restoring captured original gradient bytes repaired the proof without changing production math, normalization or tolerance. The eventual source proof passed all nine consumer gates. These earlier failures remain spent historical evidence.

### W6 result

All candidate pairs were worse: recorded improvements were **−24.385%, −14.509%, −12.181%**, and all late windows were slower. The unchanged requirement was every pair at least 5% better plus a faster late-12 window. **W6 failed validly**. Earlier source-fit, state and recovery successes do not supersede this result.

Sources: [training execution record](history/repository/multi-gpu-training-execution-plan.md), original lines 45–77 and 281–460; [replicated-world plan](history/repository/multi-gpu-replicated-world-execution-plan.md). These records distinguish fixture, source-control, actual/accepted counts and proof-only memory from normal execution.

## 5. H100: the 100-watt heterogeneous experiment and retirement

**H100 means a fixed 100 W heterogeneous-compensation experiment, not the NVIDIA H100 GPU model.** The root retained authority and the other device was optimizer-free. Cuts1472 and1280 partitioned `[0,cut)` and `[cut,2880)`;1280 was a seed, not an optimality result. The intention was to test whether adjusted work ownership helped under the fixed power condition, first proving lifecycle/numerical admission and only then latency.

| Packet | Actual outcome and context | Qualification/disposition |
|---|---|---|
| r1 | Watchdog access/permissions prevented launch; zero updates, proofs, references or checkpoints | Readiness failure; no native performance observation |
| r2 | CPU/map/route proof and two updates; observed cut1280 ownership; one CPU proof | Job counted three processes against authority+worker two. Historical third-process identity remains **UNKNOWN** |
| CPU accounting investigation | Matched production-flags fixtures reproduced an extra console helper; outer/nested/no-window controls separated mechanisms | Explains fixture behavior, not historical r2 identity |
| r3 | One numerical update and two native references accepted by native computation; cumulative three updates | Signed console helper command used `0x4`, outside frozen `0xffffffff -ForceV1` grammar. Admission failed; completed references were not erased |
| r4 | Approved numerical supplement; three finite-allocation cases, two updates each; cut65 refusal did zero native work | Worker/helper EXIT notifications were missing. Signaled retained handles did not satisfy the frozen closure contract |
| r5 | Separately approved authoritative-exit supplement: identity-bound handles and exact aggregate coverage; fresh invalid-extent refusal completed H1 | NativeA completed 32 updates/one checkpoint; World1472 interrupted. World1280, NativeB and H3 unrun |

The helper-budget repair positively constrained the console helper instead of silently increasing native-worker allowance. CPU notification work investigated delivery mechanisms; it did not establish why historical r4 events were missing. Authoritative exit became an explicit prospective contract supplement, not a retrospective claim that notification closure had already passed.

### RADAR, cleanup and irreducible uncertainty

A retained **RADAR_PRE_LEAK_64** record named the executable, but supplied no identity-bound target creation evidence. The publisher is not the target. Temporal proximity to cleanup does not prove attribution, a leak, crash or GPU reset; missing attachments do not prove absence either. The exact-event authoritative semantics remained unresolved.

Forced process-tree cleanup occurred although the finisher reported cleanup false. The erroneous **41** count remains in the historical packet alongside reconciliation: actual completed work lies in **64–73**, not an asserted exact64. A conservative73 charge is a reserve, not a measured count. The two references were exhausted. CPU-only runner hardening/accounting and pipe-drain repair did not turn the native packet into success.

**Final disposition: RETIRED / NO QUALIFIED SOLUTION.** H1 passed only within its expressly supplemented scope; H2 remained failed/inconclusive/stopped and H3 unrun. Even the optimistic remaining cap could not fund the original complete H2/H3 program. No leftovers fund retries, new pairs, replacement arms or counter resets. Native remains default; neither W6 nor the broader training goal passed.

Documentary source: [replicated-world plan](history/repository/multi-gpu-replicated-world-execution-plan.md), original lines 94–118, 385–633 and 634–733. Derived receipt entry points: [r1](evidence/replicated-world-h100-20261029/close.json), [r2 parent](evidence/replicated-world-h100-20261029-r2/parent-continuation-close.json), [r3 parent](evidence/replicated-world-h100-20261029-r3/parent-continuation-close.json), [r4 parent](evidence/replicated-world-h100-20261029-r4/parent-continuation-close.json), [r5 parent](evidence/replicated-world-h100-20261029-r5/parent-continuation-close.json). Mechanism-only closures: [accounting](evidence/replicated-world-job-accounting-20261029/investigation-close.json), [notifications](evidence/replicated-world-notification-20261029/investigation-close.json), [helper budget](evidence/replicated-world-helper-budget-20261029/helper-budget-close.json), [runner hardening](evidence/replicated-world-runner-hardening-20261029/close.json).

## 6. Later source-only direction finding, not an implemented winner

A bounded read-only **R1 raster-tail audit** proposed removing only the middle survivor-tail copy barrier, retaining the surrounding barriers and all outputs. CPU address analysis covered **130 count/drain states** and **19,840 cross-lane pairs**, finding disjoint read/write addresses. This supports a narrow dependency argument, not compiled-shader behavior, race freedom, numerical parity or savings. **No shader edit, compilation or parity run occurred.** Compiler elimination, actual frequency, barrier cost and whole-job exposure remained unknown. The audit found no larger defensible removable-work proposal in its scope, not proof that optimization was exhausted.

SSIM and grid were identified investigation families, **not completed source audits**. Native P22 profile-on component times—**47.324608 raster backward, 39.780779 SSIM, 36.103509 grid**, against **228.385660 profile-on completion**—are prioritization evidence, not additive uninstrumented exposed costs or promised savings. The unimplemented compact-camera/shared-host routes, conditional G2/G3 and separately scoped scheduling/preparation overlap likewise remain alternatives, not qualified solutions.

Source: [training-time-reduction record](history/repository/training-time-reduction-execution-plan.md), original lines 1490–1604. Later measurement/readiness and authority closure are addressed by the report's integration chapter; this history supplies no renewed authority.

## Portfolio conclusion

The work produced useful scheduling and shard-production infrastructure, native-semantics proof seams, checkpoint/continuation evidence, diagnostic tools, and several concrete negative performance decisions. It also exposed source-format, topology, sampler, proof-lifetime, appearance-gradient, helper-accounting and closure hazards that a fresh host must not erase by reading only successful headlines.

The remaining scientific requirement is still a complete, source-bound, comparable-quality training-time result—not utilization, profile percentage, throughput, one accepted update or a faster weakened workload. None of the named avenues supplied that qualified winner. Preserving these distinctions and failed packets is part of the deliverable, not pessimism that a new pull can reset.
