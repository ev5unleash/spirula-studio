**Best near-term path: retain the synchronous pixel split, reduce its critical-path overhead, and establish whether its advantage survives ordinary training inputs.** Gaussian/optimizer sharding offers broader parallelism but requires substantially more engineering. Changed-objective methods remain separate research choices.

Model identifier exposed by this session: `openai-codex/gpt-6-astra`. This is an independent assessment of the supplied evidence, not a joint Fable/Astra conclusion. No execution performed.

## Evidence boundary

The RTX 3060 screen establishes feasibility and a **short-window improvement, not sustained acceleration**: strip mean was about 16.7% lower, but its update-8 advantage over native repeat was only 1.91%. Repeated native decay makes initialization, caching, and evolving workload plausible explanations; their causes are unisolated. The different completion boundaries further limit interpretation.

The one-update proof covers owned pixels and specified gradient gates—not full-update trajectory, ordinary sampler operation, or time to acceptable quality. The cumulative profile identifies work worth investigating, not an additive critical path.

## Candidates, ranked

### 1. Preserve the pixel split; improve routing, residency, and balance — **A: same objective**

**Ownership:** A retains model, optimizer, topology, sampler, and projection/binning. Workers own disjoint loss-output regions and return gradients; halos provide context without duplicating objective contributions.

**Communication:** Cache genuinely static/per-view inputs when valid; refresh update-dependent projection and appearance. Route only intersections and projected rows needed by each region, with explicit local-to-global identities and additive gradient return. Current transfers include all prepared projection data; GT is already region-plus-halo limited.

**Serial remainder:** A’s projection/binning, authoritative update, topology operations, and unavoidable joins.

**Critical-path hypothesis:** [INFERENCE] Reducing worker preparation/transport and assigning regions by measured pixel workload—not equal area—will shorten the slower branch or join enough to preserve an advantage after warmup. Falsified if these changes save work outside the limiting path, or packing and extra synchronization consume the savings.

Keep process isolation initially. NVIDIA Vulkan peer/device-group/external-memory transport is a capability question, not an available optimization. Same-process multi-device support would require ownership changes throughout runtime and allocation management.

**Tradeoff:** Smallest semantic distance and strongest local evidence; limited by A’s retained work. For three or more GPUs, use several work-balanced regions, but expect increasing routing, halo, and reduction costs.

### 2. Keep the split; move loss reductions off the CPU path — **A**

**Ownership:** Preserve distributed raster and appearance computation. Make A’s GPU the initial reduction owner for global loss statistics.

**Communication:** Workers transfer partial raw statistics; A reduces them on GPU and distributes the required totals. Host staging may remain necessary. Account separately for scalar/row statistics and any full-resolution normalization map; the latter is not “small metadata.”

Preserve global SSIM, multiscale phase, normalization, and once-only regularizers. Computing complete loss centrally is another placement option, but would require transporting rendered values and pixel adjoints; it may exchange barriers for substantially more traffic.

**Serial remainder:** Reduction dependencies and A’s native update remain.

**Critical-path hypothesis:** [INFERENCE] Removing CPU arithmetic, readbacks, and avoidable fence rounds reduces the exposed join. Falsified if transport or raster imbalance dominates, or GPU reduction merely moves an already-hidden operation.

**Tradeoff:** Narrower than state sharding, but savings cannot be inferred by summing the supplied diagnostic medians. More GPUs increase the importance of reduction placement without guaranteeing a useful reduction tree.

### 3. Shard Gaussian ownership and optimizer state; route pixels — **A, larger redesign**

**Ownership:** Each GPU owns stable Gaussian identities and their optimizer state. Owners project their rows; projected contributors route to pixel owners, which merge them into globally correct depth order and compute losses. Reverse gradients return to Gaussian owners.

**Communication:** Forward projected contributors, reverse projected gradients, global loss statistics, shared appearance gradients, and topology coordination. A coordinator controls sampling, update boundaries, and structural changes. Appearance can initially remain authoritative on A.

**Serial remainder:** Global coordination, shared-state updates, and any indivisible topology decisions. Projection, backward projection, and eligible optimizer work become distributed.

**Critical-path hypothesis:** [INFERENCE] Removing A’s projection/update bottleneck saves more than contributor routing and synchronization cost. Falsified by widespread cross-region visibility, skewed ownership, or communication-bound owner returns.

Partition optimizer state only along valid codec/state boundaries. Honor row clocks, bounds, topology identities, and every row the native update touches; observed dense state changes reject visibility-only writeback. Avoid introducing a dense world-gradient all-reduce by default.

**Tradeoff:** Greatest strict-synchronous scaling potential, highest implementation risk. Grendel and distributed gsplat supply architectural ideas, not performance evidence or CUDA dependencies.

### 4. Pipeline preparation and assign independent auxiliary work — **A**

Prepare upcoming camera data, decoding, masks, and immutable uploads while the current step executes. A spare GPU could handle a genuinely independent preparation stage if its outputs are cheap to transfer.

Keep current-state-dependent projection, appearance, and updates behind their actual dependencies. Speculative sampling must preserve consumption order and retry behavior.

**Hypothesis:** [INFERENCE] Exposed input preparation leaves GPUs idle and can be hidden. Falsified if preparation is already overlapped or the helper competes with rasterization. This complements the first three candidates; it is not inherently a second-GPU win.

### 5. Multiview batches or gradient accumulation — **B unless partitioning an existing batch**

Replicate model state; assign views to GPUs; reduce gradients; apply one synchronized update. Optimizer/topology remain centralized initially.

For a current single-view update, combining successive views changes optimizer timing, schedules, and potentially topology statistics. It does not reproduce sequential adaptive updates.

**Hypothesis:** [INFERENCE] Better utilization and amortized synchronization reduce time to quality despite altered sample/update efficiency. Falsified by poorer convergence or dense-gradient traffic. Requires explicit approval of batching and schedule changes.

### 6. Local SGD or spatial blocks, followed by global refinement — **B**

Give workers local models or overlapping spatial cells. Synchronize periodically, or reconcile into a global model before refinement. These are distinct algorithms sharing reduced communication frequency.

Specify identity reconciliation, seam handling, appearance consistency, and optimizer-state policy. A merged PLY is not a resumable native optimizer checkpoint.

**Hypothesis:** [INFERENCE] Cheap local progress outweighs inconsistency and repair work. Falsified by persistent named-view deficits or refinement consuming the gain. Historical B2 results make this lower priority, not impossible. More GPUs can increase inconsistency as well as parallelism.

## One smallest discriminating next experiment — proposal only

**Run a completion-aligned, ordinary-input screen of the existing native and strip paths before modifying either.**

- Restore the identical checkpoint for every arm; use one predetermined ordinary-sampler trace, not repeated diagnostic view 847.
- Use two paired repetitions with reversed arm order, fixed at 64 updates each.
- Prospectively separate updates 1–16; report 17–40 and 41–64 independently, plus the full trace. Do not assume the exclusion establishes steady state.
- Use matching completion fences and host timer boundaries encompassing all required work. Disable profiling/auditing; hold desktop conditions constant.
- Retain endpoints and apply existing numerical/finite-state gates. This screen cannot certify quality equivalence.

**Decisions:** A consistent advantage in both later windows and both pairs justifies investigating candidate 1. Continued narrowing, reversal, or conflicting pairs stops sustained-speed claims and optimization selection from this screen; investigate timing/workload evolution first. Any correctness failure stops performance interpretation.

## Quality and approval boundaries

A fixed-view cache can exaggerate reusable input residency while hiding normal camera turnover. Cache keys must distinguish immutable inputs from state-dependent appearance and projection.

Ultimately compare **time to acceptable quality**, including aggregate and named-view checks, topology behavior, and resumable state—not equal update counts alone. No old quality envelope or undeclared trajectory tolerance supplies acceptance automatically.

New user decisions are needed for B-method semantics, optimizer-state transitions, and any new quality/trajectory tolerances. Conservative transport, ownership, and measurement choices within A need no new semantic approval.