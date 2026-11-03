# Vulkan backend (step 5 of the backend plan — see ../README.md)

Design decisions here are derived from THIS codebase (primitives as types,
camera model / SH degree / distortion as value parameters, eval3d vs
non-eval3d sharing one kernel source, single-stream engine, Slang device-math
layer), not from VkSplat. VkSplat (Apache-2.0) is used as a reference for
Vulkan mechanics only; its research-prototype patterns (dedicated allocation
per buffer, busy-wait single fence, per-variant `-D` shader builds,
descriptor-set data plane, compiled-out error handling) are deliberately not
reproduced.

## Verified premises (probed 2026-07 with slang-2026.2.1, SDK 1.3.296;
## Vulkan backend now pins slang-2026.12.0.1 — see "Slang compiler notes")

- The existing `src/shaders/*.slang` device functions compile to SPIR-V unchanged:
  a compute entry point that `#include`s `primitive_3dgs.slang` and calls
  `projection_3dgs<cam, ...>` validates for Vulkan 1.2 requiring only
  `PhysicalStorageBufferAddresses` + `Int64` (+ `Shader`).
- Raw `T*` parameters in an entry point's `uniform Params` struct become a
  push-constant block of 64-bit device addresses at natural C offsets — the
  byte layout of the corresponding C++ struct. This is what lets the Slang
  math (written against raw pointers for the CUDA target) be reused verbatim.
- `[SpecializationConstant]` + `switch` over instantiations of
  `projection_3dgs<let camera_model, ...>` folds at pipeline creation.

## Device baseline

Vulkan 1.2 core with features: `bufferDeviceAddress`, `timelineSemaphore`
(both core-1.2 features; MoltenVK exposes both on Apple silicon), and compute
subgroups of at most 64 lanes, pinned per kernel where the device allows (below). Optional,
probed per device and reflected as pipeline variants where needed
(spirv_tool compiles every subset of an entry's applicable variants, so
any capability combination finds an exact blob; SS_VK_NATIVE_ATOMICS=0 /
SS_VK_NATIVE_INT64=0 / SS_VK_NATIVE_INT8=0 force the fallback blobs
for A/B testing):

- `VK_EXT_shader_atomic_float` (`shaderBufferFloat32AtomicAdd`) — training
  backward passes (~1,069 float atomicAdd sites). Every entry that calls
  `atomic_add_f32` is compiled twice by `shaders/spirv_tool.cpp`: the base
  blob uses a CAS-loop emulation (Intel ANV), and a
  `.atomicadd`-suffixed blob uses native `OpAtomicFAddEXT`; the pipeline
  layer picks per device at module load (no in-shader branch). Unlike
  VkSplat, both variants are always built. In Windows builds the CAS-loop
  blob has a second shape behind the spec constant `kXchgFloatAdd` (ID 1000,
  clear of every kernel's own 0..n-1): an add built from two float atomic
  exchanges. Its float atomics are in the module whether the constant takes
  them or not, so every device loading a CAS-loop blob there enables
  `shaderBufferFloat32Atomics` where it has it; elsewhere the path is not
  compiled, since SPIRV-Cross emits it as `atomic_float`, which MSL lacks
  before 3.0. The pipeline layer sets the constant only on AMD's Windows
  driver without native fp32 add (`amd_windows_emulated_fadd`,
  `VulkanContext.cpp`); such a device without the exchange either is what
  still reports `backend::DeviceIssue::AmdWindowsFloatAtomics`. That driver drops the
  index of an indexed float pointer once it is reinterpreted as `uint*`
  (OpBitcast and OpConvertPtrToU alike; the SPIR-V validates), so every CAS
  of an array element hit the array's base and float sums came out
  thousands of times too large (issue #23). Seen in the ISA of an
  RX 6800 XT, Adrenalin 26.8.1 (driverVersion 2.0.353), via
  VK_KHR_pipeline_executable_properties. `SS_VK_XCHG_FLOAT_ADD=0/1` forces
  it either way. The same device also gets the word-packed int8 blobs: 13 of
  the 148 ".int8" ones (ppl_fwd, ppl_bwd, fused_adam_qq, ...) crash its
  compiler in amdvlk64.dll, and the gindex_t loads index before they cast,
  the shape the float CAS was miscompiled in.
- `shaderInt64` — 64-bit sort keys, morton codes, large-buffer indexing.
  Entries in an int64_compat-including source get a `.noint64` variant
  compiled with `-DSS_EMULATE_INT64` (`backend/vulkan/shaders/int64_compat.slang`),
  and the embed step keeps only those whose base blob actually declares
  `OpCapability Int64` (the rest compile to a base-identical blob and are
  dropped). With emulation: index arithmetic narrows to int32
  (fine — devices without shaderInt64 cannot hold 2^31-element buffers,
  which the host guards regardless), int64-layout tensors and push fields
  are accessed as `uint2` word pairs, sort keys / morton codes use
  bit-identical (lo, hi) pair emulation, and pointer null checks bitcast to
  `uint2` instead of the Int64-dragging `ConvertPtrToU` slang emits for
  `p == nullptr` (`is_null`). spirv_tool fails the build if a kept
  `.noint64` blob still declares Int64. Old Intel iGPUs (and some mobile
  parts) lack shaderInt64. The emulated i64 scan accumulator must stay a
  `uint2`, not a two-field struct: the Intel Windows driver (igvk64.dll,
  Gen9.5 UHD) segfaults in vkCreateComputePipelines on the struct form
  (groupshared struct array + struct BDA loads), while other
  struct-pointee kernels (densify) compile fine there — vectors are the
  safe shape (`acc_add`/`acc_sub` in sort_scan.slang carry explicitly).
- `shaderInt8` + `storageBuffer8BitAccess` — byte-buffer access. The
  baseline reads/writes uint8 buffers as packed u32 words
  (`backend/vulkan/shaders/int8_compat.slang`: `u8_load`/`s8_load`/`u8_store`; word
  reads past `n` stay in bounds because allocations are 16-byte rounded,
  and byte stores are an InterlockedAnd+Or pair). Entries that call those
  helpers get an `.int8` variant with native byte loads and plain byte
  stores.
  Forward/render path does not need it (only float atomicMax on radii,
  which is integer-monotonic on non-negative floats → emulate with
  u32 atomicMax over the float bit pattern; exact, not a CAS loop).
- Subgroup size: 8 to 64 lanes, never assumed. Kernels use `WaveActive*` /
  `WavePrefixSum`, uint4 ballots and per-wave partials counted with
  `WaveGetLaneCount()`; a 32-thread workgroup on a 64-wide wave
  (rasterize_bwd, the single-thread finals) is one half-full wave. Where the
  device offers both 32 and 64 (RDNA), the kernels in `kWave64Entries`
  (VulkanPipelines.cpp) run at 64 and the rest at 32. `SS_VK_SUBGROUP=N`
  forces one width on every kernel: A/B timing, and on RDNA a stand-in for
  wave64-only GCN (docs/testing.md). A device whose narrowest compute
  subgroup is over 64 is refused in `probe_device`.

## Experimental same-view image strips

The restored row/camera and RGB-grid mechanisms below remain opt-in. Their
reported source proofs and timings are historical pre-merge results, not
qualification of the merged ABI, changed defaults or tensor formats. Preserved
commands describe reusable diagnostics, not a new source or timing campaign.
The user separately authorized faithful blur-tolerant SSIM and native compact
prepared images, then expanded compatibility to native max-weight tracking and
fused appearance when active, before protected admission-only/W0 re-admission;
see the [active prerequisite](../../../docs/notes/multi-gpu-replicated-world-execution-plan.md#faithful-compatibility-prerequisite--authorized-2026-10-23).
**C0–C3/W0 and W1–W3 passed within bounded proofs, including actual protected-source
dual update/fit and nine W3 consumer gates. P22 W4/W5 bounded evidence passed;
W6 is a valid FAILED speed screen with no winner. Current W7 closeout is pending;
the meaningful dual-GPU training goal remains ACTIVE and UNMET.** Earlier failures
remain history; no broad numerical, quality or speed benefit is established.
Native single-device remains default.
Preserve original checkpoint/config/defaults/dirty work;
do not force SSIM/F32 or disable native fused/max-weight lanes to gain admission.

W1 Capture validation/launch assembly no longer requires optimizer moments or fake
initialized flags and does not specialize from absent moment pointers. It retains
real SH value codecs and six full-capacity zero-initialized outputs; External
retains strict native optimizer-state checks. Capture has no optimizer mutation;
native Internal/External ownership semantics are unchanged. Override nesting and
exception lifetime are guarded.

The proof runner's `replicated-world-seam-fixture` and
`replicated-world-seam-source` modes passed on both selected devices, alongside
six fixed C1 commands. Same-capture/restored-prestate Internal/External state was
all-bytes exact, with once-only clocks/uint32 visits and changed world values;
absent-state Capture/External refusal and empty/invisible/tail/override cases
passed. These are world-only seam calls, zero full trained updates or checkpoint
publications; see [W1 commands and scope](../../../docs/testing.md#replicated-world-native-seam-w1).

W2 adds `Cut::ReplicatedWorld` and `SS_REPLICATED_WORLD_WORKER_DEVICE` on the
shared persistent executor (wire13/world schema1): full refresh of five F32 fields
and native q16 SH codecs, independent worker projection/binning/forward/backward,
optimizer-free six-field Capture, root GPU `float_add_into` and one External
update. Worker optimizer storage/init/fused state and prepared/diagnostic screen
input are absent. Diagnostic B-screen/ID and actual six-field captured-transport
identity hooks are default-absent, not a normal screen-input route.

The pre-W2 archive is complete. Substantive6 corrected two observer
`DeviceVector.numel` byte counts to `size()*sizeof(float3)` after the initial build
failure; the rebuild and W2 arming passed. The persistent native fixture passed two
full updates/four actual A/B projection/binning/FWD/BWD/Captures/two External
updates/one worker, views2 then0, changed world values and once-only clocks/uint32
visits. Protected-source W2 rejected before projection or any worker request with
zero completed updates and unchanged source hashes. Repair7 fixed raw saved
`cfg.optim.split_batch` rejection versus native effective one-camera nonsplit
resolution; its build, CPU arming and persistent fixture passed again. Source then
rejected `canonical world SH degree outside [0,3]` before projection, zero completed
updates/source hashes unchanged. Repair8 fixed two executor predicates for native
uncapped SH warmup counter9 installed before fork; projection's `color_spec` caps
evaluation to stored15 coefficients/effective degree3, without changing actual
argument9 or original config maximum degree3. Repair8 build passed in39.383s;
CPU arming and the two-full-update persistent fixture passed. Source raw-degree9
admission passed, then the worker reported generic nonfinite gradient/raw statistics,
zero completed updates/source hashes unchanged. Repair9 build34.675s/CPU arming/
two-update fixture passed; precise source failure is phase0 `world.input.means`
component42/row14=`FFC00000`, not gradient. Original source contains17438 all-three-NaN
mean rows/52314 NaN components (all `FFC00000`); other982562 mean rows/all quaternion/
scale/opacity/DC values are finite. Native Adapt mask7 identifies inactive rows;
invalid packed-projection AABB excludes them, Capture zero. No explicit native
`isnan` branch/initializer is established; External still evolves native optimizer/
regularization state, not an inactive-row skip. Counts preparation7/substantive15,
history/authority intact. Repair10 permits finite or all-three-NaN means preserving
raw bytes; mixed NaN/Inf/other fields/bounds/all outputs stay strict. Real G1 fixture
adds NaN-map/actual zero-Capture A/received-B gradient-row checks. Source fit remained
unadmitted and W3 unrun at this stage.
The first substantive10 build exited1 in2.091s at the mandatory comment gate before
compilation/GPU work. After archival (34 source paths/five substantive9 binaries),
preparation7 replaced four lines of executor prose with one cross-file invariant
rationale, no semantics changed or gate skipped. Preparation7/substantive10 build
passed in40.683s; CPU arming/two-update NaN fixture passed. Source train returned
one actual full A/B update then failed initial→final NaN-map assertion17438→0;
old post-gate `completed_updates=0` means actual1/gate-accepted0, protected hashes
unchanged. W1 post-state equivalence did not establish unchanged initial NaN maps.
Substantive11 adds one bounded Native Internal source847 full update, no child/
Capture/External/checkpoint, actual3M-byte final map/strict source-context provenance.
Compare candidate AFTER to native AFTER; fixture unchanged-map/zero-Capture checks
stay. Actual counting follows train return, accepted is separate; live-mean change
requires finite before values. Exception drain keeps pinned/events/map alive,
failed drain exits owned worker44, no extra success wait; existing pinned-free
flush/wait/fail-retain means no demonstrated UAF. Source per-rank audit661226
projected/1247240 intersections, values148048920/gradients236000000 bytes,
worker optimizer0/false, owned backing peaks1980035728/1512365328 (not residency).
Substantive11 build41.480s/CPU arming/two-update fixture passed. Genuine Native
Internal control returned one full update, confirmed native map17438→0, then failed
post-full-step bias+1 proof, accepted0; candidate11 unlaunched. Native densification
after world optimization/appearance relocates/resets bias/visits. Repair12 adds
default-null `managed_step_after_world_optim` at actual Internal/External full-training
world application before appearance/densification, not Capture/worker/oracle/skipped/
error. Existing clock/visit readbacks move, no extra copies; strict native exact-once/
External actual-opacity-sum visit checks remain, native-control visits are observed
without fake predicate. Before-optimizer hook is correct; backward only stashes,
no inline optimizer or established lazy reset. Final map/active/capacity compare
matched native AFTER topology, not immutable initial state. Detailed failure metadata
preserves actual/accepted counts: cumulative source1 world+1 Native control actual/
accepted0, fixtures12 actual at that stage. Substantive12 build47.313s passed;
W2 CPU arming4.610s/fixture two updates1.510s/Native control18.265s/source real dual
update11.208s passed. Source active/capacity1M fit admitted with full canonical q1/
raw codecs, real A/B projection/bin/FWD/BWD/Capture, worker optimizer0, exact
post-world/pre-topology clocks/native-opacity-sum visits, finite-before live mean
change and final map17438→0/active/capacity matching actual native AFTER.
Root owned peak2008293824 bytes/prior worker1512365328 owned backing, not residency.
W3 known-answer passed1.456s with actual B transport/mixed sums/External full opaque
native oracle. W3 source failed17.830s at `strip proof named array layout changed`,
before candidate full update(actual0/accepted0); exact site uninstrumented, earlier
native-repeat attribution inferred, not demonstrated numerical/native nondeterminism.
Sub13 build26.555s passed, proof-only/production native hash unchanged12. Source13
failed23.432s/full0/accepted0/source unchanged after two native FWD/BWD/Capture refs
passed nine gates:661226 same IDs/screen[661226,10]/1247240 bins/macro3/2880²/rawSH10,
exact RGB/IDs/loss/valid raster+appearance. Join then rejected no-pending-or-wrong
6-versus1-arity guard, actual count unknown; source12 exact site not resolved.
Repair14 fixes static proof lifetime: directly invoked global capturing handler
replaces/restores itself during replay, backup cannot retain original executing
target. Root-scope owner before cleanup guard/global `std::ref(owner)` survives
replay/continuation, cleanup before destruction. Failure-only pending/arity/shapes/
IDs metadata leaves normal wire/math/sync unchanged. SH replay10 differs loaded9,
no clamp/stored15 cap unchanged. Sub14 build40.355s/source fail25.576s, full0accepted0/
protected unchanged. Stable callable reached real dispatch/transport/GPU merge:
29093944 diagnostic bytes/661226 rows/stride10. Native repeat nine gates/actual eight
consumer fields passed; only PPISP35100 bytes/nine elements failed,
maxabs.0025928989/relRMS.9999695. Confirmed proof contamination: shallow PPISP copy/
state snapshots omit gradients; replay2 retains native full gradients, initialized
`ensure` does not zero, shader atomic-add accumulates A+B. Approx2× is inference,
not observed values; no32768 scaling implementation found, old scale hypothesis
withdrawn. Repair15 snapshots actual original gradient bytes once, restores every
replay/final/error and accounts retention; approved extra35100-byte proof readback,
no extra native operators/zero assumptions/boundary/scaling/math/config/gate/
production changes. Retained12 W2/known/native-control schema16. Sub15 build26.499s/
W3 source27.709s passed, protected unchanged: one accepted full update/four project/
bin/FWD/BWD/Captures(two native references+actual A/B), root External1/child1/
publications0. Nine actual consumer gates/exact B transport/sum/clocks/visits/native
final-map-topology shape passed. Explicit diagnostic screen29093944 bytes/normal0.
Root owned peak2020022320 bytes includes proof readbacks, not driver residency.
Cumulative world3 actual2 accepted/Native controls2 actual1 accepted/fixture15 actual.
Before-W4 archive34 paths/five binaries complete. Subsequent P22 bounded W4
qualification and ordinary checkpoint chain passed; W5 scoped profiling passed;
W6 validly failed. Historical prep7/sub15 counts and failed receipts remain spent,
not reset/current totals. No broad numerical/quality/meaningful dual-benefit claim.
See the
[exact W2/W3 commands and bounded scopes](../../../docs/testing.md#replicated-world-route-and-numerical-proofs-w2w3);
all categorical, numeric and consumer gates still apply. Ordinary
`SS_STOP_AT_STEP` (deprecated prefix `SSPLAT_STOP_AT_STEP`) is independent of B1,
requires `start_step <= target < num_iterations`, preserves the original horizon,
and stops before the next update at the exact completed-step boundary. Equality
with start means zero updates. Ordinary non-refresh stop uses the existing full
resumable native checkpoint flow and CLI saved-stop exit42. Obsolete B1-specific
stop aliases have no shim. Ordinary changing-camera10000→10003 stop/save then
resume→10007 completed with expected42 both times and original config/horizon30000
preserved. This is bounded continuation evidence, not long-horizon quality.

### Current experimental replicated-world status — 2026-10-24

Bounded-proof candidate P22/S18 is default-off, wire16/world schema2, two distinct
physical devices, unchanged native full objective/precision/config/source horizon.
Root alone owns original optimizer/state; Worker native window VJP supplies six
compact canonical gradient fields for native float additions and the original
NativeExternal update. Shared-host import removes CPU payload copies, **not PCIe
traffic**. Native single-device remains default.

S18's mandatory strictly increasing/in-bounds ID GPU prepass guards six scatters;
invalid IDs suppress them all. Finite flags, minus-zero and existing refusal
fence remain; only the production CPU full scan is removed, not independent
audit/cold diagnostics. PPISP v1 owned-empty rejection is group-uniform before
shared preload/barriers; full-frame/patched behavior and arithmetic are unchanged.

P22 build passed. Bounded qualification completed101 actual full updates, five
checkpoint publications, eight native CPU config proofs, four Python state/
sampling inspections and41 native invocations including pre-GPU refusals.
C1/loss/formats/raster, native consumers, codec/receiver refusal, Rows/Camera,
finite/topology/lifecycle and active TinyKnown validation in both processes were
covered. Protected source stayed unchanged with `source_changes_during_run=[]`.
This does not establish broad trained numerical equivalence or long-horizon
quality; existing magnitude comparisons remain diagnostic without new tolerance.

P22 GpuClock respects the existing profiler enable flag. Off emits no timing
query events, reports `gpu_clock_profiled=0` and both GPU durations `-1`
(UNMEASURED, not zero), retaining unconditional non-timing copied-event record/
synchronize/check. The timing-only begin flush is omitted off, so submission
boundaries are not claimed identical. On emits real event timings and marker1.
Native bilagrid auto remains unchanged. Latest P22 W5 profiling completed
four32-update arms N/C,C/N,128 updates/four checkpoints/five postpacket CPU proofs,
with real finite timing/coverage; do not pool different-source historical profiles.

The [canonical W6 table](../../../docs/notes/multi-gpu-replicated-world-execution-plan.md#w6-valid-failed-screen)
records six restored32-update arms N/C,C/N,N/C, six exit0/checkpoints10032,
seven postpacket CPU proofs and passing source/protected/binary checks. All96
candidate updates were profile-off. Continuous24 CPU elapsed/24 yielded pair
improvements−24.385184%,−14.509064%,−12.181167%; every Candidate late12 was slower.
The unchanged **every-pair≥5% AND every-Candidate-late12-strictly-faster** gate
failed: `accepted=false`, only three speed-gate errors. No resampling/rerun or
whole-training-speed/default-promotion claim follows.

The actual Anthropic `claude-opus-5-5` max-effort consult and temporary D1–D3
findings are [recorded separately](../../../docs/notes/multi-gpu-replicated-world-execution-plan.md#exact-opus-consult-and-d1d3-findings).
Observed launch geometry/halo/context were correct; the low-clock pattern followed
physical card A after a role swap, not training role. This is correlation, not
causal thermal/config/software/driver diagnosis or inevitable performance limit.
No clock/power/driver configuration changed. Transfer-queue overlap, calibrated
GPU timestamps and a new cut remain unimplemented/unapproved proposals; hardware-
policy changes require authority. Parent confirmed diagnostic sources/patch/five
binaries archived (all four diagnostic sources preserved), owned header removed
and exact restoration of three accepted P22 source hashes/five binary hashes.
Preexisting dirty `Bilagrid.cpp` was restored from preserved source, not HEAD;
no user changes were discarded. Final headless gate passed17/17, zero failures,
83.96s real, including `b1_merge_contract` (4.24s). Current W7 and the meaningful
training goal remain open/unmet; no latency win or broad numerical/quality claim.

Windows Vulkan only; native single-device training remains the default.
Select authority A with ordinary `train --device uuid:A` and opt in to a
persistent worker on a distinct usable Vulkan device with
`SS_IMAGE_STRIP_WORKER_DEVICE=uuid:B`. The runtime refuses unusable or identical
devices but applies no vendor filter. Running on NVIDIA Vulkan devices requires
explicit user authorization under the existing support policy; CUDA remains out
of scope. Leave that variable unset for native
training. The authority projects/bins once; both devices process complementary
rows of the same view, with loss-pyramid halos and shared raw statistics.
Reduced screen/density/appearance gradients feed one authority optimizer update,
preserving the logical batch and objective rather than training separate views.

The historical pre-compatibility admitted lane is packed `3dgs` with native FPBO,
one camera/pass, RGB GT
with optional mask, fixed black background, optional PPISP and optional native
`ppisp` RGB bilagrid. Quantized grid camera slices must align to 256-value blocks.
It refuses BVH, B1/B2/debug execution modes, multi-camera/multi-pass batches,
depth/normal GT or grids, learned/nonblack backgrounds, color-shift/overexposure
regularizers, edge-aware loss maps and distortion/depth-normal loss lanes.
The historical shared admission guards also required explicit `ssim`, float32
image storage (`quantization_level=0` and actual float32 stage/GT tensors),
no learned scores or luminance normalization, no engaged fused appearance chain
and no active max-weight dead tracking. Faithful blur/compact/max-weight/fused
support is authorized, not yet qualified: saved absent objective → native
`ssim_blur_tolerant`, saved level1 → native F16 stage, native U8/F32 prepared GT.
Max-weight is active at protected step10000; fused engagement remains conditional
until actual dispatch is resolved, not inferred from a requested configuration.
The implemented, C1-checked halo is 20/33/59/103 for scales 1–4 (depth-normal context adds2,
without admitting otherwise unsupported geometry); ownership cuts are not image
boundaries. A legacy source is not automatically admitted; remaining guards must
be reported, never bypassed. See the
[conditional admission limits](../../../docs/testing.md#experimental-same-view-image-strips).

Stale/incomplete worker results and nonfinite merged gradients fail rather than
being applied; partial or poisoned sessions cannot publish a checkpoint. The
engine checkpoint guard (row and camera cuts) also refuses direct engine saves
during a step, after a failure and after any worker exit that the executor's
clean shutdown did not request (checked on an owned process handle, so idle
loss is seen before supervision catches up), outliving executor/session
teardown until `engine_reset()`.

Before compatibility, both cuts shipped B's sampled camera as decoded rather
than as prepared float GT in a protocol-10 frame. The implementation report now
targets wire v12 (v11 was an untested intermediate) with separately validated
prepared-GT, stage and typed-audit fields; final build passed, integrated admission UNQUALIFIED. Raw uint16 metadata never
means PixelFormat F16.
The native ingestion route is retained: the managed step hands its batch to the executor
(`image_strip_input`) before A's own upload, and the fork copies that camera's
native-dtype RGB (u8/u16, or f32 unwarped), mask at its own size and the
lens/face/re-distort metadata into the mapping. B runs the same
`set_training_data` or `set_training_data_warped` and image-side color
conversion A ran. A still prepares every camera; there is no sampler refetch,
cache or alternate preprocessing. A batch that does not match the step and the
native camera index fails before publication. Optional
`image_strip_audit_inputs` returns B's prepared GT RGB/mask at the join; when
unset, no audit bytes are transferred.
The wire combines raw-ingestion metadata with `PreparedForwardContext` and a
trivially copyable `FrameConfig`, not the heap-owning `EngineStepConfig`.
Producer and consumer must agree on the new version; historical protocol-8/9/10
results do not qualify the compatibility layout.
Decoded native-dtype transport previously did not admit compact prepared GT:
actual uint8/float16 prepared tensors refused before sender copies. Compatibility
must validate actual prepared format, native F16 stage allocation/format and
aligned `pixel_buffer_bytes`, with F32 gradients; it must not widen native storage
to force admission. Typed input audits must compare matching native compact bytes
exactly; widened-F32 readouts are diagnostic only. The restored synthetic
ingestion cases remain required with current defaults; historical passes are
not a passing gate for this change. World/grid codecs remain unchanged.
Expanded native-lane contracts are pending validation: worker max-weight
observations clear current world rows each request, use authority `step_scale`
and actual Gaussian-to-world IDs, then join as `max(old,A,B)` at authority.
Authority alone initializes/rebases metadata or applies topology; preserve
capacity tails. Fused appearance must use native forward/backward/raw16 replay,
resolved allow/transient state and PPISP placement, with actual engagement
evidence and no worker appearance-optimizer initialization. Admission evidence
comes from the managed native preoptimizer seam, not a preview approximation.

Current C2A invocation failed before fixture logging/session setup because the
planned output parent was missing (`create_directory`, path not found).
This is preparation oversight, not numerical/implementation rejection; no C2 GPU
training update/checkpoint. C2B/C3/W0/W1–W6 were not launched. Exhausted repair
budgets require terminal W7 with no extra GPU invocation. Terminal CPU arm smoke/
protected-source identity passed and final native binding matches substantive2;
`closeout.json` seals W7 cleanup/closeout COMPLETE, not campaign completion.
Campaign preparation-budget-exhausted/INCOMPLETE, C2 compatibility UNQUALIFIED;
these are not integrated admission receipts.
Retain unchanged source/build as diagnostic work, not qualified feature support.
Native remains default; world architecture untested/not disproved, broader
numerics/quality/speed unqualified.

The row cut ingests the full view (one post camera: unwarped, or K=1
re-distort), then zeroes GT rows above its owned rows and halo before pixel
work, as the prepared-float transport did; its audit is slot 0 rows from the
halo start to the bottom.

The camera cut (`SS_CAMERA_PARALLEL_WORKER_DEVICE=uuid:B`, mutually exclusive
with the row cut) keeps the same native two-camera logical batch: A renders
camera 0, B camera 1, with summed raw loss statistics and full projected-row
screen/density/appearance gradients joined into A's one FPBO update. B selects
camera 1's face after ingestion. Admitted: equal-size single-pass unwarped
batches and warped batches (re-distort, or one input split into two faces). Its
audit is the full slot-1 GT.

Historical pre-merge raw ingestion passed ten camera and nine nonempty row cases,
source/cross-cut gradient proofs, dispatched/idle worker-loss checks and ordinary STOP/resume.
The row four-update native comparison decoded all persistent state with zero
unexpected nonfinites; that is not endpoint numerical-equivalence qualification.

Historical pre-merge timing: three alternating 32-update pairs found raw camera 13–27% slower than native B2.
Raw row paired means were 9.87% slower, 3.09% faster and 7.56% slower than native
B1. Neither met the prospective 5%-in-every-pair/no-late-reversal gate; native
stays default. The separate single-GPU B2 quality screen was close in aggregate
but unpaired and not qualified; it does not establish two-GPU quality or
time-to-quality. Full tables and limits are in the execution plan.

`SS_PPISP_REDUCTION=staged` independently opts into the two-dispatch PPISP
parameter-gradient reduction used for the efficient single-device control;
unset or `native` retains native reduction. Global addition order differs, so
the strip contract uses checked numerics, not native canonical byte equality.
See [focused commands](../../../docs/testing.md#experimental-same-view-image-strips)
and the [investigation](../../../docs/notes/multi-gpu-image-strip-investigation.md)
for evidence and limits; this is not runtime, quality/recovery or speedup
qualification.

## Experimental full-image RGB-grid VJP

Windows Vulkan only; native training remains default. Select authority A with
`train --device uuid:A` and opt in with
`SS_RGB_GRID_VJP_WORKER_DEVICE=uuid:B` on a distinct usable device.
NVIDIA Vulkan requires explicit user authorization; CUDA is out of scope.
The admitted lane requires packed 3DGS/FPBO, one RGB/mask camera pass, fixed black
background, a q16 PPISP-type RGB grid and explicit `SS_BILAGRID_BWD=off` (native
v1). Unlike row/camera admission, this lane requires `quantization_level=1`
and an already-positive `color_shift_reg_weight`: native `appearance.allow`
is then false and the persistent stage inputs stay float32. Other settings
are refused before executor construction; saved config/defaults are never
changed to fit. Strip/B1/B2/ordered-raster modes, v2 and depth/normal grid lanes
refuse. The worker selector must be an explicit `uuid:...` identity.
Snapshot capacity is fixed by the first frame; larger later frames refuse rather
than silently switching ownership or falling back.
The RGB/cotangent IPC snapshots are float32-only; the executor verifies the
actual pre-grid format before raw readout rather than reinterpreting float16
storage. The native grid kernel's `PixelPtr` interface can represent float16,
but that does not widen this transport's admission. The independent RGB-grid
transport remains protocol 1 and does not serialize a training config.
An engaged native fusion path alone is not refused: fusion skips only the
duplicated PPISP work and still reaches the bilagrid hook. Default float16
stage inputs remain unsupported by this transport.

A renders and computes the full-image objective. B receives owned pre-grid RGB,
incoming cotangent and a codec-aligned selected-camera grid slice; it runs only
the existing native parameter-grid VJP. A uses the native RGB-only dispatch and
retains all parameters, TV/regularizers, optimizers, topology and checkpoints.
Raw B gradients join at the end of prepared pixel backward, after raster
backward but before diagnostic observers and every optimizer.

Frame identity/extent and finite-result checks precede the merge. Worker loss
poisons the session; its checkpoint guard outlives executor/session teardown and
clears only with `engine_reset()`, not by discarding the failed executor.
The targeted fault proof covers pre-update worker loss, not general recovery.
Native default and the existing image-strip implementation are unchanged.
See [focused checks](../../../docs/testing.md#experimental-full-image-rgb-grid-vjp)
and [evidence/limits](../../../docs/notes/multi-gpu-training-execution-plan.md#rgb-grid-parameter-vjp).
Historical pre-merge one-update numerical and worker-loss checks passed. The
approved 32-update timing screen then measured the branch at 68–77% slower per completed update
than matched native, so the branch is parked. No speedup, ordinary-sampler,
endpoint-quality or broad lifecycle qualification is claimed.

## Memory model

`backend::device_malloc` = one `VkBuffer` (+ dedicated `VkDeviceMemory`,
`STORAGE | TRANSFER_SRC | TRANSFER_DST | SHADER_DEVICE_ADDRESS`) per
allocation; returns the buffer device address as `void*`. Rationale:
`DevicePool` (Tensor.h) already pools with high-water-mark semantics above
this seam — allocation count is bounded by pool slots (≪
`maxMemoryAllocationCount` ≈ 4096), so a suballocator below the pool would
duplicate what the pool does. Revisit only if allocation count observably
grows.

- A global address-range map (base address → {VkBuffer, size, memory})
  backs `is_device_pointer` (range check), memcpy routing for
  `MemcpyKind::Auto`, and address→(buffer, offset) resolution for
  `vkCmdCopyBuffer`/`vkCmdFillBuffer`. Pointer arithmetic on device
  pointers stays valid: BDA addresses are linear within a buffer.
- `host_malloc_pinned` = dedicated host-visible|coherent buffer,
  persistently mapped; returns the MAPPED pointer (host-dereferenceable,
  like `cudaMallocHost`). Registered in a host-address map so async D2H/H2D
  copies to/from pinned memory record a direct `vkCmdCopyBuffer` — no
  staging hop, mirroring CUDA's pinned fast path.
- Pageable-host copies go through a persistently-mapped staging ring with
  timeline-based reclamation; sync copies wait, async-to-pageable degrades
  to sync (same as CUDA).
- `memset` = `vkCmdFillBuffer` with the byte replicated to a 32-bit word.
  Allocation sizes are rounded up to 4 so whole-tensor fills (the only
  pattern in the engine) never need a byte tail; non-4-aligned fills are
  rejected loudly rather than silently mis-set.
- `device_free` honors the documented contract (all in-flight work
  completes first) by flushing every stream and waiting the queue timeline
  before destroying.

`SS_WORKER_DEVICE_LIMIT_BYTES` enables pre-allocation admission in the actual
training runtime. B1 owner workers bind at most **24 GiB**; direct `train` runs
opt in explicitly. The ledger reserves `VkMemoryRequirements::size` before
`vkAllocateMemory` and charges device, pinned-host, pageable-staging and params
backing once, including host-visible allocations on non-device-local heaps.
Pool slots, scratch and alias-arena views are attribution, not additional charges.
Reservations survive until safe backing release, and failed allocations roll back.

Capped allocation also requires a supported worker-local budget query and
**1 GiB** headroom on the selected heap, using the larger of reported usage and
accounted backing plus pending reservations. Refusal throws through the native
worker failure path; it cannot publish group completion. `[worker-backing]`
reports PID/device, categories, committed bytes and conservative
`reservation_peak`; neither that bound nor sampled driver usage is a physical
VRAM-peak guarantee. Separate NN/SfM/video devices are outside this ordinary
training-worker ledger.

`vk_runtime_smoke --backing-cap` exercises actual allocation refusal, concurrent
reservations, staging/params, overlap, pinned storage and reuse.
`--invalid-backing-cap` exercises clean failure/destructor cleanup.

## Streams, submission, synchronization

By default, one compute queue. `backend::Stream` = pointer to a per-stream command-batch
context (`kDefaultStream`/nullptr = lazily created default context, matching
the engine's stream-0-only launch macros; the viewer's second stream maps to
a second context — its high-priority preemption nuance is intentionally
dropped for now and noted as a limitation).

- Each context: `VkCommandPool` + a small ring of command buffers.
  Dispatches/copies record into the open command buffer; a flush ends it
  and submits, signaling one shared queue-level timeline semaphore with a
  monotonically increasing value. Submission order on the single queue
  serializes streams — a strictly stronger ordering than CUDA streams,
  never weaker.
- Flush points: `stream_synchronize` / `device_synchronize` (wait timeline),
  sync memcpy/memset, `event_record`, staging-ring reclamation. Timeline
  waits on GPU devices spin-poll `vkGetSemaphoreCounterValue` (bounded, then
  fall back to blocking `vkWaitSemaphores`) — the blocking path measures
  slower on desktop drivers, the same way `vkGetFenceStatus` polling beats
  `vkWaitForFences`. CPU devices (llvmpipe) always block
  (`SS_VK_POLL_WAIT=0/1` overrides).
- Watchdog: a launch that grows with the input (rasterizer, bilateral grid,
  SSIM, per-pixel losses) goes through `dispatch_budgeted`, which flushes
  and, past `core/SubmitBudget.h`'s target, splits it into
  `vkCmdDispatchBase` ranges, each its own submit
  (docs/notes/gpu-submit-budget.md). Only an entry whose workgroups are
  independent may use it. `SS_VK_SUBMIT_LOG=<ms>` prints every submit
  longer than that, with its kernels.
- Barriers: a conservative global `COMPUTE|TRANSFER → COMPUTE|TRANSFER`
  memory barrier after every dispatch/copy inside a batch reproduces CUDA
  stream ordering exactly. Per-resource narrowing is a later optimization,
  applied with profiling, not by default.
- `Event` = {timeline value at record, optional timestamp-query slot}.
  `event_elapsed_ms` reads the two timestamps × `timestampPeriod`.
- Errors: sticky `VkResult` + message; `last_error()` returns-and-clears
  (cudaGetLastError semantics). Nothing is compiled out: failures always
  set the sticky error, and allocation failures return nullptr.

### Optional branch readout lane

`SS_RGB_GRID_VJP_WORKER_DEVICE` requests an independent copy queue at context
creation, preferring a transfer-only family, then another compute family, then a
second queue in the compute family. `BranchReadout` refuses construction when no
independent queue exists; it does not fall back to a stream on the same queue.
Generic streams/barriers still use the one compute queue.

`VulkanBranchReadout.h` exposes a fixed-capacity, noncopyable readout. `submit()`
runs on the stream-recording thread and snapshots the borrowed device range into
owned GPU storage before later in-place writers. The copy queue waits on that
producer's main-timeline value, writes owned coherent host storage, performs the
transfer-to-host visibility barrier and signals a per-readout completion timeline.
It never signals the shared main timeline. Cross-family buffers use concurrent
sharing; no peer memory or external-host import is involved.

`wait()` waits only for that readout and returns its host bytes; it does not drain
main compute. One object cannot submit/wait concurrently or submit again until
its prior wait completes. Repeated waits return the completed bytes, valid until
the next submit or destruction; `size()` is the latest submitted byte count.
Different readouts can have separate waiters while the main thread enqueues work.
Destruction waits for owned work before freeing storage. Global
`device_synchronize()` retains its full-drain contract and also waits the copy
queue; it does not consume an object's submit/wait state.

The functional fixtures establish snapshot/alias and host-wait invariants, not
measured independent DMA/compute overlap. Queue enumeration alone is insufficient
to claim concurrency or a net whole-training latency saving.

The generated `vk_runtime_smoke --branch-readout` mode exercises the actual
snapshot A / overwrite B / wait A / reuse B path without a worker or model.
Set both `SS_VK_DEVICE` and `SS_RGB_GRID_VJP_WORKER_DEVICE` to the selected
device's `uuid:...` before context creation; in this smoke the latter merely
requests the independent queue. Missing queue capacity fails. See the
[readout-only invocation](../../../docs/testing.md#experimental-full-image-rgb-grid-vjp)
for bounded storage and per-device usage; it makes no timing claim.

## Kernel ABI

Per-kernel `struct XxxParams` defined once in the entry-point `.slang` file
and mirrored in the C++ launcher (static_assert'd layout). Members are
device addresses (the by-value pointer structs of the CUDA ABI —
`WorldBuffer`/`ScreenBuffer` `TensorArray<N>`, `DeviceTensor2D`,
`CameraDistortionCoeffsBuffer` — flatten to address + stride/size fields
with identical semantics) plus scalars.

- sizeof(Params) ≤ 128 → pushed directly (spec-guaranteed floor;
  the three local test devices all report 256).
- Larger → the struct is written to a mapped params ring and a single
  device address is pushed. Explicit per kernel; no silent switching.

Variant axes follow the CUDA instantiation structure
(`generate_kernel_instantiation.py`):

- **Primitive** (Vanilla3DGS / MipSplatting / Vanilla3DGUT) is a type
  parameter → separate entry point (buffer layouts differ).
- **Camera model, lens-distortion tier, SH degree, DistortionType,
  output_median, VALUE_BITS** are value parameters → specialization
  constants on ONE SPIR-V module, folded at pipeline creation. Pipelines are
  created lazily and cached by (entry point, spec-constant tuple, device
  capability set). So is **kSbLobes**, the spherical-beta lobe count, which
  only this backend has (below).

### The lens-distortion tier (`kDistortion`)

`CameraDistortionType` (0 None / 1 OpenCV / 2 ThinPrism, see
`core/CameraModel.h`) is a Slang generic `D : ICameraDistortion` in
`shaders/projection_utils.slang`. `backend/vulkan/shaders/dist_spec.slang`
carries the glue: `load_dist_coeffs<D>` (a camera's prefix of the 8-float
storage row), `pixel_ray<D>`, and the `SS_DISPATCH_DIST` /
`SS_DISPATCH_CAM_DIST` macros that fold the constant — the latter covering
only the ten compiled (model, tier) pairs, with the rest falling through
to the nearest compiled tier. Launchers reject an uncompiled pair up front
(`vkk::cam_dist_spec`), so the fallthrough is never reached.

**`kDistortion` is declared LAST in every module, and its value appended last
in every `SpecList`.** Spec-constant IDs are assigned by declaration order
within a module and the host passes `SpecList` by index, so a constant
inserted mid-module silently renumbers every axis after it (the class of bug
the densify copy kernel hit — see "Spec IDs follow declaration order" below).
The resulting IDs: warp 0; background_sh / pixel_wise_{render,train} /
meshing_raster / visualizer 1; rasterize_moments 3; rasterize_fwd 4;
projection_fwd 6; rasterize_bwd 6; projection_bwd 7; projection_qgrad 9;
fpbo 12 (13 axes, still under `SpecList::kMax` = 16).

The one axis declared after `kDistortion` is warp's `kFromSource` (ID 1),
which selects the source-camera projection in the wide warps: it trails so the
launches that never re-distort keep passing their one-element `SpecList`.

### The colour row (`kShDegree`, `kSbLobes`)

A splat's view-dependent colour is one row of `features_sh`: the SH bands
past the DC, then `kSbLobes` spherical-beta lobes of two float3 each
(`core/ColorBasis.h`; docs/notes/spherical-beta.md). Every storage path --
the q8/q16 value codec in both layouts, the 8-bit Adam state, the gradq
accumulator, densify's copies -- treats the row as opaque cells, so the lobes
ride through them unchanged. What knows the split:
`backend/vulkan/shaders/view_color.slang` (the colour and its VJP, shared by
the whole projection family through `ColorRow`), the per-cell optimizers
(`sb_cells.slang`: their own rate, the regularizer on the amplitude only, no
colour trust region), and FPBO, whose writeback walks the row's cells in
order across the active bands, the warmup's zero bands and the lobes.
Launchers resolve the lobes' first coefficient once (`vkk::color_spec`) and
pass it as `sb_base`; `kShDegree` is the warmup's degree, so the stored bands
cannot be inferred from it. The CUDA kernels carry no lobes and refuse a
launch that asks for any.

## Shaders: build and shipping

Entry points live in `backend/vulkan/shaders/*.slang` and `#include` the existing
`src/shaders/*.slang` module files (same trick as the CUDA side's
`#define CudaDeviceExport ForceInline` include). SPIR-V is NEVER committed
(unlike VkSplat): CMake compiles it at build time. The build is fully native
(no Python): `shaders/spirv_tool.cpp` — a self-contained C++17 host tool
compiled once via `try_compile`, driven by `shaders/SpirvShaders.cmake` —
`discover`s every blob (scanning entries + feature variants over the
transitive #include closure), and CMake emits one slangc `-target spirv`
custom command per blob so the build's `-j` bounds how many run at once
(each blob is a normal Ninja edge, printed `[n/m] SPIR-V <name>`, and only
stale blobs recompile). The same tool then `embed`s the blobs into one
generated TU (byte arrays + name registry), so binaries are self-contained.
CMake locates slangc in PATH / `-DSS_SLANGC=`, checks
`slangc -v` against the pinned `SS_SLANG_VERSION`, and on miss or
mismatch downloads + extracts the pinned GitHub release into the build tree
(platform-detected archive; verified again after extraction).

## Slang compiler notes (2026-07: pinned 2026.12.0.1 for SPIR-V)

The Vulkan backend pins `SS_SLANG_VERSION = 2026.12.0.1` (root
CMakeLists); the CUDA emission flow stays on 2026.2.1. The upgrade was
needed because 2026.2.1 could not compile the projection-backward autodiff
(bwd_diff of the full projection chain). Slang autodiff has a history of
bugs (see shader-slang/slang #8777, #11160, both filed from this project) —
three were worked around in the CANONICAL slang sources (all verified to
still compile + emit identical CUDA exports with 2026.2.1):

- `primitive_3dgs.slang`: `_projection_3dgs_vjp` took the projection
  interface as an existential VALUE parameter and called
  `bwd_diff(iface.projection)` — 2026.12 segfaults IR-gen on this shape.
  Rewritten as a generic constraint (`<ProjT : _DiffProjection3DGS>` +
  `bwd_diff(ProjT::projection)`).
- `projection_utils.slang`: the `*_proj_jac` Jacobians used
  `fwd_diff(*_proj<true>)` where the projection writes through an `out`
  parameter — the exact bwd-of-fwd x out-param combination of issue #11160.
  Each camera projection now has a value-returning `*_proj_uv` core (used
  by both the bool wrapper and the Jacobians; identical primal ops in every
  path).
- `pixel_wise.slang`: 2026.12 SPIR-V codegen constant-folds the SCALAR's
  derivative of `scalar * vector` to zero under bwd_diff — SILENT wrong
  code (v_transmittance in blend_background came back all-zero; caught by
  pwtrain_parity). The workaround was an explicit `float3(t, t, t) * vector`
  splat; blend_background now carries a hand-written `[BackwardDerivative]`
  and no longer needs it. RULE: when a differentiable function needs the
  gradient of a scalar that multiplies a vector, write the splat explicitly,
  and treat parity coverage of every scalar gradient as mandatory.

### slangc `[unroll]` is a hint; `[ForceUnroll]` is the one that unrolls

`[unroll]` leaves the loop rolled in the emitted SPIR-V (31 `OpLoopMerge` in
`src/nn/shaders/gemm.slang`, 4 after switching). Drivers that consume SPIR-V
unroll it themselves, so nothing shows. MoltenVK does not: SPIRV-Cross
reproduces the loop, a function-scope array indexed by the loop variable stays
dynamically indexed, and Metal keeps such an array in *memory* rather than
registers. The GEMM's `acc[4][4]` landing there is what made SAM 3 image
encoding take 90 s on an M2; `[ForceUnroll]` alone brought it to 16 s, with no
measurable difference on an RTX 5070.

Not a blanket win — unrolling costs registers, and Apple runs out sooner. The
matcher's 32-word descriptor loop is **8x slower** unrolled on the same M2
(49 -> 416 ms per 8192x8192 pair). Use it where a small indexed array must live
in registers, and measure on Apple either way.

## MoltenVK (macOS): two rules the SPIR-V -> MSL step imposes

MoltenVK translates our SPIR-V to Metal Shading Language through
SPIRV-Cross, and two of its habits turn correct SPIR-V into wrong or
uncompilable MSL. Both are invisible on every other driver, and both were
found the same way: `spirv-cross --msl --stage comp build_vulkan/spirv/<blob>.spv`
prints exactly what the Metal compiler will see, so read that before
guessing.

**1. A load must not stay live across a store to the same buffer.**
SPIRV-Cross forwards a load from a physical-storage pointer as an
*expression*, re-reading memory where the value is used rather than where
the source loaded it, and it does not invalidate that expression on a store
through another pointer to the same buffer. It also reorders freely: the
optimizers' `zero_grad` write ended up emitted *above* the gradient read it
invalidated, so every such kernel trained on zeros. Write in-place updates
so the last store comes after the last use — the optimizers zero the
gradient at the end of the kernel for this reason — or force the load into
an MSL temporary by giving it a bitcast (`asfloat` off a `uint*` buffer,
as `misc.slang`'s RoPE does).

Groupshared memory is not exempt, and a loop is where it bites. `vis_blit`'s
BVH descent pops a node index off `_blit_stack[tid][stackSize]` and then
visits two children, the first of which pushes back into that same slot;
SPIRV-Cross emitted the pop *inside* the child loop, once per iteration, so
child 1 read what child 0 had just pushed and the descent left half the tree
unvisited (macOS drew fragmented overlay lines for months). `[ForceUnroll]`
on the two-iteration child loop fixes it, because unrolling leaves nowhere
to re-materialize the read; a rolled loop that both reads and writes one
groupshared slot needs that, or the value copied somewhere the store cannot
reach.

**2. One pointer type per buffer, and never a 3-component vector.**
SPIRV-Cross drops the bitcast between two physical-storage pointer types
and emits `reinterpret_cast<device T*>` of the *loaded value*, which the
Metal compiler rejects — the whole shader library fails to compile and
every pipeline in it fails to create. So `(int*)(float* addr)` is out
(`atomic_max_f32_nonneg` takes bits instead), and so is
`(float3*)(float* p)`. `float3*` is worse than the cast: `packed_float3`
pointer arithmetic hits the same bug with the pointer's own `ulong`, so
`background_sh.slang` addresses SH coefficients as flat `float*` and calls
the `float*` overloads.

Beyond those, MoltenVK compiles every shader with Metal fast-math unless
told not to. `VulkanContext::init()` turns it off through
`VK_EXT_layer_settings`, because three parity tools exceed their tolerance
with it on; `SS_VK_FAST_MATH=1` restores it for A/B timing. See
`docs/testing.md` for what still differs on Apple silicon.

## Sort / scan (backend/common/SortScan.h implementation)

Implemented in Slang (not the vendored GLSL): classic 3-kernel LSD radix
sort — per-partition histogram (upsweep), spine scan, rank-and-scatter
(downsweep) — 8 bits/pass, `begin_bit`/`end_bit` skipping unused passes,
subgroup-size-agnostic. **Keys are 64-bit or 32-bit** (two compiled variants;
the 64-bit requirement is DECIDED — tile keys are `(tile_id << 32) |
ordered_float_depth` and 32-bit packing overflows on large real-world
scenes). Values int32. Host side ping-pongs the caller's `DoubleBuffer`
exactly like CUB. `inclusive_sum`/`exclusive_sum` = two-level
workgroup-scan (int32/int64, plus a float inclusive_sum for the densify
MCMC sampling cumsum — deterministic per device, but its summation
association differs from CUB's so cross-backend float cumsums agree only
to rounding); `select_flagged` = scan + scatter + count readback.
Parity-tested against CPU references on every available device. Float
keys are sorted by emitting the order-preserving uint32 flip transform
from the producing kernel and sorting raw-unsigned via the int32 overload
(matches CUB's float-key order bit-exactly for identical key bits).

## Phase order (from ../README.md step 5) and status

| Phase | Contents | Status |
|---|---|---|
| 0 | Runtime (this doc's memory/stream model) + pipeline layer + smoke test | DONE 2026-07 |
| 1 | SortScan (64-bit radix, scans, select) + parity tests | DONE 2026-07 |
| 2 | Projection fwd (3 primitives × spec-const cams/SH) + parity vs CUDA | DONE 2026-07 incl. 3DGUT + packed + SH value-quant q8/q16 |
| 3 | Background SH fwd, tile intersect (key gen + offsets over SortScan) | DONE 2026-07 |
| 4 | Rasterization fwd (2D + eval3D shared source), visualizer blit | DONE 2026-07 (+ render-path PixelWise, engine-level end-to-end parity) |
| 5 | Training: losses, backwards (float-atomic variants), optimizer, densify | DONE 2026-07: optimizer/utility kernels, pixel-wise backwards, background-SH backward, rasterization backward, projection backward family (plain + quantgrad + fused-optimizer), densify/MCMC + remaining optimizer variants (adamtr color, fused 3DGS geometry), bilagrid/PPISP color pipeline (all five sampler families, TV/channel-mean, fused TV-Adam/AdaGrad, PPISP image transform + reg losses), multi-scale per-pixel loss stack (per-pixel fused losses, fused SSIM, image pyramid, edge-aware maps, quantile radix-select), dataset warp/conversion kernels + end-to-end train-step verification (optim_parity, pwtrain_parity, raster_bwd_parity, proj_bwd_parity, projqgrad_parity, fpbo_parity, optimgeo_parity, densify_parity, bilagrid_parity, ppisp_parity, msloss_parity, warp_parity, engine_train_parity). NO kernel stubs remain at all |
| 6 | Meshing: occupancy field, LBVH, rasterize-and-sample | DONE 2026-08: mesh/Meshing.cu and mesh/MeshingRaster.cu split into a portable host driver (mesh/OccupancyEvaluator.cpp, mesh/MeshingRasterHost.cpp) over the mesh/MeshingDevice.h seam, plus shaders/meshing.slang, shaders/meshing_raster.slang and shaders/rasterize_moments.slang. `spirula mesh` now builds on both backends (meshing_parity) |

Phase-0/1 hard-won portability rules (validated on NVIDIA proprietary,
Mesa ANV, llvmpipe — all tests + validation layers clean on all three):

- **Pin the subgroup size.** Compute pipelines are created with
  VK_EXT_subgroup_size_control's required size whenever the device supports
  it. Intel/ANV's default is a VARYING SIMD width, which
  silently breaks `tid / WaveGetLaneCount()` subgroup indexing (the radix
  sort produced garbage on Intel until pinned). Full subgroups are required
  too wherever the workgroup's **X dimension** is a multiple of the width
  (VUID-02757) — a 16x16 workgroup fails even though its total is 256, so 2D
  kernels use flat 64/128/256-wide X layouts. The 32-wide kernels skip it
  only on a 64-wide device.
- **No unguarded 8-bit types in shaders.** `uint8_t` loads / `uint8_t*`
  push-constant members require shaderInt8 / 8-bit-storage features outside
  the baseline. Byte access goes through `int8_compat.slang` (packed-u32
  words on the baseline, native bytes in the feature-gated `.int8` blob
  variant); device allocations are 16-byte rounded so word reads past `n`
  stay in bounds. spirv_tool fails the build if a non-`.int8` blob
  declares 8-bit capabilities.
- **No unguarded 64-bit integers in shaders.** Applies to `int64_t` locals,
  `uint64_t*` pointee types in param structs (even when only cast away),
  and `p == nullptr` comparisons — all of them drag `OpCapability Int64`
  into the blob. Use `int64_compat.slang` types (`gindex_t`, `i64mem_t`,
  `u64key_t`, `is_null`) so the `.noint64` variant stays legal.
- **Subgroup scratch sizing.** Ballot-ranking scratch is bounded by
  MAX_NSG = workgroup / 8 (llvmpipe's subgroup is 8); at workgroup 128 and
  RADIX 256 this is 17KB shared — inside every device's 32KB floor.

Phase-2 state (projection forward): `kernels/ProjectionFwd.cpp` +
`kernels/ProjectionPackedFwd.cpp` implement the full `ProjectionFwd.cuh` /
`ProjectionPackedFwd.cuh` APIs (fp32 SH) for all three primitives via
`backend/vulkan/shaders/projection_fwd.slang` — the same `projection_3dgs<cam,...>` /
`sh{N}_to_color` slang device functions the CUDA kernels use. Spec-constant
axes: camera model, SH degree, antialiased (MIP), eval3d (3DGUT; its
"conic" output lands in the screen scale slot, used by the eval3d
rasterizer for culling). Params exceeding the 128-byte push floor use the
params-ring pattern (`vk::params_alloc` + 8-byte address push); the packed
mask kernel fits and is pushed directly. Float `atomicMax` on radii is
`InterlockedMax` on the u32 bit pattern (exact for non-negative floats).
Packed projection stores visibility as a bitmask (`shaders/packed_mask.h`):
one bit per (camera, gaussian) pair built with `InterlockedOr` on
groupshared words, plus one `countbits` per workgroup; only those workgroup
counts go through `backend::inclusive_sum<int32>`, and the compaction pass
rebuilds an element's slot from the scanned count and the bits below it. Parity: `backend/tests/projection_parity.cpp` builds under BOTH
backends (CUDA `-DSS_BUILD_BACKEND_TESTS=ON` dumps, Vulkan compares);
30 fused + 6 packed fp32 configs plus 12 fused + 2 packed value-quant
configs, ~7.2M floats, zero tolerance violations on all three local devices
(packed nnz and compaction order match exactly).

**SH value-quant (q8/q16)** is implemented WITHOUT any 8/16-bit device
features: `backend/vulkan/shaders/sh_quant.slang` mirrors harmonics.slang's
`_sh_load_q{8,16}` + `sh_coeffs_to_color_q{8,16}` math but reads the packed
byte/short buffer as u32 words (the no-8-bit-types rule above), so quantized
checkpoints render on the plain baseline. `kShValueBits` (0/8/16) is a new
spec-constant axis on the projection entries (declared before `kEval3d`,
which is now spec id 4); bounds / base / stride plumb through the params
structs with the CUDA kernels' exact semantics (stride 0 -> the FPBO
per-splat-block default). Gotcha: the bounds-block division must run in
u32 — Intel/ANV effectively hangs (30+ min CPU-bound in the driver compiler)
lowering the slang-emitted 64-bit integer division; u32 is identical while
the packed buffer stays under 2^32 cells.

Phase-3 + raster-fwd state (full forward render): the whole
projection -> tile-intersect -> rasterize -> background chain now runs on
Vulkan.

- `kernels/BackgroundShFwd.cpp` + `backend/vulkan/shaders/background_sh.slang`:
  per-pixel skybox via the same `generate_ray` / `transform_ray_d` /
  `sh{N}_to_color_dir` exports the CUDA kernel wraps. SH degree is a spec
  constant; camera model is a runtime int (as in CUDA). The backward throws
  until the training phase (`TODO` in the file).
- `kernels/IntersectTile.cpp` + `backend/vulkan/shaders/intersect_tile.slang`:
  `do_intersect_tile_generic` = count -> `backend::inclusive_sum<int32>` ->
  4-byte n_isects readback -> key write -> `backend::sort_pairs<int64,int32>`
  (begin 0, end 32 + tile bits, exactly the CUB call) -> offset kernel.
  Ellipse-vs-AABB mode is a runtime null-check on proj_conic (the CUDA
  template bool only folds that check).
- `kernels/RasterizeFwd.cpp` + `backend/vulkan/shaders/rasterize_fwd.slang`: closely
  follows RasterizationEval3DFwd_kernel.cuh (the CUDA source of both the 2D
  and eval3D kernels). Two entries (2D shared by 3DGS/MIP; 3DGUT eval3d
  reusing `evaluate_alpha_3dgs` / `evaluate_color_3dgs` /
  `compute_3dgut_iscl_rot`), spec axes kCameraModel (eval3d) / kDistType
  (None, D, RGB_D) / kOutputMedian. 64-thread micro-tile workgroups;
  CUDA's `__syncthreads_count(done)` early-out is a monotonic groupshared
  counter (each thread adds exactly once, on its done transition; the
  loop-top barrier publishes it). Params via the ring.
- Parity: `backend/tests/render_parity.cpp` (background images + 8
  full-pipeline configs across primitives / packed / distortion / median,
  ~5.7M floats). NVIDIA: zero violations. Intel / llvmpipe: <= 0.0008%
  violations — near-tie depth keys sort differently when the projected
  depths differ in the last ulp across compilers, reordering the blend for
  a handful of pixels; the violation-fraction cap absorbs this.
- the SPIR-V entry scanner (now `shaders/spirv_tool.cpp`) tolerates `//`
  comments between the [shader]/[numthreads] attributes and `void`.

Phase-4 completion + engine-level end-to-end (2026-07): the REAL engine
render path (`forward_3dgs` -> background blend -> color space ->
depth-normal -> `engine_blit_view`) runs on Vulkan, verified against CUDA at
the engine level.

- `kernels/PixelWiseRender.cpp` + `backend/vulkan/shaders/pixel_wise_render.slang`:
  the render-path PixelWise subset — `blend_background_forward`,
  `blend_background_noise_forward` (hash_uint3 ported bit-exact),
  `blend_background_color_forward`,
  `rgb_to_srgb_forward`, `depth_to_normal_forward{,_tv}` (16x16 shared-mem
  apron tile as a flat 256-thread workgroup per the X-dim subgroup rule).
- `kernels/Visualizer.cpp` + `backend/vulkan/shaders/visualizer.slang`: full
  visualizer — frustum geometry, LBVH build (morton keys over
  `backend::sort_pairs<int64,int32>` bits 0..63, Karras internal nodes,
  bottom-up AABBs), depth min/max, the annotate/colormap/overlay blit, the
  thumbnail capture, and both entry points (`engine_blit_view` cached path +
  legacy `blit_train_cameras_tensor`). Portability substitutions: float
  atomicMin/Max as InterlockedMin/Max over an ORDER-PRESERVING u32 mapping
  (exact; tree AABBs unmapped by a small pass, min_max decoded by the
  consumer), the 8x4 warp-ballot gray fit as a groupshared serial reduction
  (CUDA assumes warp==32), all uint8 I/O as u32 words with a separate RGB8
  pack kernel writing the [H,W,3] byte image in whole words (tail lands in
  the allocation's 4-byte rounding). Viewer work runs on the default stream
  (the high-priority viewer stream nuance is dropped; single-queue
  submission order already serializes). `SS_VK_DEBUG_SYNC=1` (legacy alias
  `SS_VIS_DEBUG_SYNC`) syncs + reports after EVERY kernel dispatch —
  the standard way to bisect device-lost/segfault failures to a kernel.
- **UB-loop portability rule**: Visualizer.cu's Karras split search
  (`for (tf = 2; (t = (l+tf-1)/tf) >= 1; tf <<= 1)`) terminates only through
  signed-overflow / divide-by-zero UB. NVIDIA and llvmpipe happen to exit;
  Intel spins forever -> VK_ERROR_DEVICE_LOST. The port uses the bounded
  ceil-halving form (identical probe sequence and converged split). Grep any
  future kernel port for loops whose exit depends on overflow.
- **Nested-dynamic-loop rule (NVIDIA shader-compiler SIGILL)**: a
  variable-trip-count loop under an `if` under another variable-trip-count
  loop makes `libnvidia-gpucomp` (580.105.08) execute a `ud2` inside
  `vkCreateComputePipelines` -- the process dies with SIGILL and no
  `VkResult`, so nothing host-side can catch it. It cost
  projection_qgrad.slang's SH writeback its `for (k = fb; k <= b; ++k)` byte
  mask, now the closed-form `(~0u >> 8*(3-b)) & (~0u << 8*fb)`. Either
  flattening (closed form, or a constant-trip loop with a predicated body)
  clears it; the atomics around it are irrelevant. A 22-line shader with just
  that loop nest reproduces it.
- `EngineBackground.cu` became portable `EngineBackground.cpp` (its one raw
  kernel replaced by the existing `float_add_into` launcher, cudaMemcpy* ->
  backend::). It now compiles into BOTH backends unchanged.
- **Speculated-load portability rule (llvmpipe segfault)**: llvmpipe's LLVM
  JIT can SPECULATE a load that sits behind a runtime branch — a
  constant-offset load guarded by `if (p.ptr != nullptr)` executed with a
  null device address segfaulted the process (densify_update_weight's
  accum_weight_scalar; discrete GPUs shrug off null BDA reads, the CPU JIT
  does not). Rules, now applied across every kernel TU: a params pointer
  field a shader may load through is NEVER null — launchers substitute
  `vkk::or_fallback()` (a 4 KB zeroed allocation in KernelCommon.h);
  "null means zeros" inputs (dist_coeffs and friends) just read the
  fallback (the identity distortion tier reads nothing at all: a large
  camera index would run past the 4 KB fallback);
  "null selects a mode" moved to specialization constants
  (intersect_tile kEllipse/kHasXy/kPacked, rasterize_fwd kRasterPacked —
  spec-folding removes the dead load entirely) or explicit flag fields
  (blit has_lss/has_tri, thumbnails has_alpha, optimizer has_steps/
  grad_quant, densify use_opacs/use_w2). Guarded STORES are fine (never
  speculated).
- **Shared launcher helpers** live in `kernels/KernelCommon.h` (namespace
  `vkk`): fold_1d 65535-grid folding, dispatch/dispatch_flat/dispatch_ring
  (throwing, debug-sync hook), or_fallback, resolve_sh_quant. New kernel TUs
  should not hand-roll these.
- **Optimizer port (phase 5, first slice)**: `kernels/Optimizer.cpp` +
  `backend/vulkan/shaders/optimizer.slang` implement fused_adam_step (fp32),
  fused_adam_step_quantized (4/8-bit state), fused_adam_step_quantized_value
  (state x value x optional gradq int8 grad), fused_adagrad_step,
  float_add_into, increment_int32_inplace; `kernels/Densify.cpp` +
  `densify.slang` implement densify_update_weight. The quantized-state
  codecs live in `backend/vulkan/shaders/optim_quant.slang` (QuantizedAdamState /
  QuantizedTensor / gradq::Codec<8> mirrors): packed cells are read as u32
  words and written by cooperative word assembly in groupshared (a
  256-cell quant block is always word-aligned; CUDA leaves final-word tail
  bytes untouched, the port zeroes them — nothing reads them). CUDA's
  warp-shuffle min/max block reductions became a deterministic groupshared
  serial reduction; log1pf/expm1f are emulated with the compensated forms
  (parity: codes within +-1 step). Kernels with barriers mask work with
  `inside`/`blk_ok` instead of early returns so every thread reaches every
  barrier. `optim_parity` (dump/compare like the others) covers all of it:
  158k floats + 148k codes, 0 violations on NVIDIA/Intel/llvmpipe.
  densify_update_weight's Median mode draws contraction-sensitive hash14
  randomness — parity compares only its deterministic count channel.
- **Pixel-wise training + background-SH backward (phase 5, second slice)**:
  `kernels/PixelWiseTrain.cpp` + `pixel_wise_train.slang` implement the
  blend/noise/color/srgb backwards, overexposure_grad_add, depth_to_normal_backward
  (16x16 tile apron + neighbor scatter), linear_depth_to_ray_depth_inplace,
  and color_shift_reg_step (ColorShiftReg.cu; shared-mem float atomics ->
  groupshared serial reduce + one portable atomic add per channel/block).
  `atomic_float.slang` provides the portable float atomic add: a
  compare-exchange loop over the u32 bit image (no VK_EXT_shader_atomic_float
  dependency; same nondeterministic ordering as CUDA atomicAdd).
  render_background_sh_backward replaces CUDA's warp==32 block-atomic SH
  reduction (`sh_block_atomic_add_f3_512`) with an atomics-free design: a
  fixed grid of 16384 grid-striding threads each accumulates a private
  float3 scratch slice through the plain `sh{N}_to_color_dir_vjp_inplace`
  exports, then a single-workgroup deterministic reduce folds slices into
  v_sh_coeffs. `pwtrain_parity` covers all of it (incl. bg SH fwd+bwd at
  degrees 1/3): 221k floats, <=0.003% violations x 3 devices (the outliers
  are fisheye-boundary pixels of the undistort iteration).
- **Rasterization backward (phase 5, third slice)**: `kernels/RasterizeBwd.cpp`
  + `rasterize_bwd.slang` (both primitives; tile constants + the ellipse/box
  cull now shared with the forward via `raster_common.slang`). The CUDA
  kernel runs ONE WARP per 8x8 sub-tile with a back-to-front systolic sweep
  (thread k undoes pixel (t-k) for survivor splat k, __syncwarp per step)
  and __ballot_sync survivor compaction; the port keeps the exact schedule
  with a 32-thread workgroup but replaces every warp-width assumption:
  __syncwarp -> full workgroup barriers (the sweep body is an inlined
  function so its early-outs are returns, never skipping the caller's
  barrier), ballot compaction -> WavePrefixCountBits + per-wave totals in
  groupshared, float atomicAdd/atomicMax -> atomic_add_f32 CAS loop /
  atomic_max_f32 signed-int-max trick (atomic_float.slang) with CUDA's
  isfinite filter. Six spec-constant axes (camera, dist, median,
  accum-weight, viewmat-grad, packed). The 2D fragment vjp math is ported
  inline; 3DGUT goes through the evaluate_{alpha,color}_3dgs_vjp +
  compute_3dgut_iscl_rot_vjp slang exports. `raster_bwd_parity` builds real
  forward state through the ported projection/intersect/raster-fwd chain,
  then compares 285k gradient floats over 5 configs: NVIDIA 1 violation
  (0.0004%); Intel/llvmpipe ~0.05% — verified to be inherited upstream
  near-tie blend-order flips, not a port defect, by comparing those devices
  against an NVIDIA-Vulkan dump of the SAME shader (identical diffs).
  Note: Primitive.cuh zeros_pool had a leftover raw cudaMemset (host code)
  -> backend::memset_sync (both backends re-verified).
- **Projection backward family (phase 5, fourth slice)**: three kernels over
  shared machinery in `proj_bwd_common.slang` (splat/camera loaders, the
  per-intersection projection VJP wrappers over the primitive_3dgs.slang
  autodiff exports, SH color VJP dispatch, CAS scatter helpers) +
  `sh_vjp.slang` (register-array mirror of harmonics.slang's
  `_sh_coeffs_to_color_vjp` float3 form — SPIR-V physical pointers cannot
  address locals and the CUDA `_vjp_atomic` variant needs float
  InterlockedAdd, so the VJP accumulates into an `inout float3[24]` and
  callers either keep it in registers or scatter with atomic_add_f32; source
  coefficients decode once via fp32 or the word-based q8/q16 codec).
  - `kernels/ProjectionBwd.cpp` + `projection_bwd.slang`
    (projection_{3dgs,mip,3dgut}_backward): one thread per intersection,
    spec axes camera/degree/antialiased/value-bits/packed/viewmat-grad;
    world grads + optional v_viewmats accumulate with CAS adds (CUDA's
    labeled-partition warp reduce is a perf shortcut with the same
    order-nondeterministic sums). `proj_bwd_parity`: 1.24M gradient floats
    over 7 configs (3 primitives, 4 cameras, packed, q8/q16, viewmat grad).
  - `kernels/ProjectionBwdQuantGrad.cpp` + `projection_qgrad.slang`
    (projection_*_backward_quantgrad): splat-parallel camera loop in
    registers, then decode -> add -> block-reduce bounds -> encode onto the
    signed-symmetric gradq codec (16-bit non-SH / 8-bit SH, added to
    optim_quant.slang together with `vkq_store_u16/u8` — And+Or masked
    sub-word atomic stores for per-splat cell runs that need not be
    word-aligned; disjoint masks commute under any interleaving). Packed
    preprocessing (identity-perm radix sort by gaussian id via
    backend::sort_pairs + [N+1] camera ranges) lives in
    `vkk::build_packed_camera_ranges`, shared with FPBO. Active attributes
    are a spec bitmask (kGqMask) so inactive loads are dead at pipeline
    creation. `projqgrad_parity`: two sub-batch calls (the second decodes
    real state), 62k floats + 845k codes, +-1 quantum.
  - `kernels/FusedProjectionBwdOptim.cpp` + `fpbo.slang`
    (fused_projection_bwd_optimizer_*): the 1080-line CUDA kernel —
    camera-loop gradients + per-splat regularizers (per_splat_losses.slang)
    + in-place Adam on all six attributes with optional 16-bit qadam non-SH
    state, 8-bit qadam SH state and the 16-bit SH value codec (LEVEL axis).
    11 spec axes; block reduces via the deterministic oq_block_reduce
    helpers. `fpbo_parity`: two steps from the zero quantized state, 1.81M
    floats + 915k codes over 5 configs. Two test-design caveats mirrored
    from CUDA semantics: N must be a multiple of the 256 block (the CUDA
    kernel reads tail-thread aabb/screen entries it later discards — fine
    against pooled slack, not against exact-size test buffers), and
    scale-agnostic means x non-SH quant is excluded from comparison (mixed
    g1/g2 units make u = g1/sqrt(g2) unbounded for radii==0 splats, so +-1
    quantum decode differences amplify chaotically — inherent to the lossy
    codec, on CUDA too).
  - Porting this slice surfaced a HOST bug worth remembering:
    `backend::vk::SpecList` had a fixed 8-entry array and the 11-spec fpbo
    dispatch overflowed it in the initializer-list constructor (clobbering
    `count` and beyond) — NVIDIA segfaulted inside pipeline creation,
    llvmpipe silently ran with garbage spec values. kMax is now 16 with an
    assert; if a kernel ever needs more axes, raise kMax explicitly.
- **Densify/MCMC + remaining optimizer variants (phase 5, fifth slice)**:
  `kernels/Densify.cpp` implements the full densification API
  (densify_clip_scale, MCMC/revised noise, long-axis-split relocate/add,
  MCMC relocate/add) over `backend/vulkan/shaders/densify.slang`, which includes the
  canonical `shaders/densify.slang` device code (long_axis_split_3dgs, the
  randn3 noise kernels) and mirrors the McmcRelocation.cu-only mcmc_relocation
  math; `kernels/Optimizer.cpp` gains the adamtr trust-region color
  variants (`backend/vulkan/shaders/optim_color.slang`) and the fused 3DGS geometry
  step (`backend/vulkan/shaders/optim_geometry.slang`, sharing the FPBO helpers
  refactored into optim_quant.slang: oq_state_read/oq_accum_us/
  oq_state_encode/oq_sqrt3/oq_sqrt4). Design notes:
  - **Weighted sampling without replacement**: the efraimidis-spirakis
    float key `w / log(1 - u)` is emitted through the order-preserving
    uint32 flip (`b ^= (b >> 31) ? 0xffffffff : 0x80000000`), so the
    raw-unsigned radix sort reproduces CUB's float-key ascending order for
    identical key bits. The `u` draw hashes (seed, blockIdx, threadIdx)
    with an integer hash (bit-exact both backends); the kernels keep
    CUDA's 256-thread linearized geometry so hashes match.
  - **Float cumsum**: `backend::inclusive_sum<float>` (new
    scan_blocks/spine/add_f32 entries in sort_scan.slang) feeds the MCMC
    binary-search draws. Its summation association differs from CUB's, so
    cross-backend cumsums agree only to rounding — rare boundary flips in
    the sampled indices are expected and the parity tool budgets for them
    (loose channel / code violation caps; each flip rewrites one splat's
    row).
  - **Relocation compaction** keeps CUDA's atomic-counter form, so the
    src→dst PAIRING is scheduling-dependent (true on CUDA alone);
    densify_parity's relocate configs are built with exactly one
    relocating splat, while the add path (same kernel, deterministic
    dst = cur + i, 300-600 concurrent dsts) covers the multi-splat
    behavior including neighbor-word And+Or masked stores in the 8/4-bit
    SH-state zeroing and 16/8-bit value-codec copies.
  - **Spec IDs follow declaration order per module** (kShOptimBits = 0,
    kShValueBits = 1 in densify.slang): the copy-kernel dispatch initially
    passed `SpecList{bits}`, which set kShOptimBits instead and left
    kShValueBits at its default 16 — in the 8-bit value config the copy
    then ran 16-bit halfword stores at 2x the byte offset, corrupting
    neighboring pool buffers. When a dispatch only cares about a later
    spec axis it must still supply the earlier IDs.
  - The adamtr kernels mirror two upstream CUDA quirks bit-for-bit
    (flagged, not fixed): they never write exp_avg/exp_avg_sq back, and
    the SH variant launches num_gs threads over an element-indexed
    [N, K, 3] tensor so only the first num_gs scalars update per call.
  - Parity: `optimgeo_parity` (1.04M floats + 86K codes; 4 geometry
    configs covering scale-agnostic means, per-splat steps, densify score,
    zero-init non-SH 16-bit qadam two-step protocol, 16-bit grad-quant
    decode; 4 adamtr variants) and `densify_parity` (24K tight + 3.24M
    loose floats + 2.8M codes; 10 configs over sh_optim_bits 32/8/4 x
    sh_value_bits 32/16/8 x bounds layouts x non-SH quant x degree
    warmup). All three devices pass; validation clean.
- **Bilagrid/PPISP color pipeline (phase 5, sixth slice)**:
  `kernels/Bilagrid.cpp` implements the full kernels/bilagrid/BilagridBindings.h raw
  launcher family (affine / PPISP / log-linear / depth / normal samplers:
  uniform + patched + per-pixel-coords + packed, forward + backward v1/v2)
  plus TV loss / channel mean and the EngineInternal.h fused
  TV-Adam/AdaGrad, q16 encode, identity init and scatter;
  `kernels/PpispImage.cpp` implements the PixelWise.cuh PPISP image
  transform + regularization APIs and the PpispInit.cu helpers. Device
  work: `backend/vulkan/shaders/bilagrid_{common,affine,ppisp,loglinear,depth,
  normal,tv,optim}.slang` + `ppisp_image.slang` (37 new entries). Design
  notes:
  - **BilagridReader** maps to three never-null pointer fields
    (`vkk::or_fallback`) + a `kValueQuant` spec constant; the
    `grid_indices == nullptr -> identity` semantic becomes a
    has_grid_indices flag field (llvmpipe speculation rule). Uniform vs
    patched layouts share one entry via a `kPatched` spec axis.
  - **PPISP math is the canonical slang** (`shaders/ppisp.slang`) on both
    backends: the image transform + reg losses call the same
    apply_ppisp* / compute_*_loss* exports the CUDA build gets through
    generated/ppisp.cuh, so ppisp_parity's per-pixel values AND gradients
    are tight-channel. The bilagrid-PPISP samplers reuse
    apply_exposure/apply_color_correction_ppisp with Slang autodiff for
    the backward — analytically equal to the hand-written CUDA chain in
    BilagridPpispMathBwd.cuh but rounded differently, so those gradients
    are loose-channel. The normal family's axis-angle backward is a
    hand-written Rodrigues-form gradient upstream (NOT autodiff of its
    forward), so it is hand-mirrored term by term and stays tight.
  - **Frozen PPISP RGB backward** shares the joint backward image pipeline:
    both use three specialization axes and the same 88-byte parameter ABI.
    A null `v_ppisp_params` pointer uniformly skips parameter filtering,
    reduction, barriers and atomics at runtime; canonical RGB VJP and stores
    remain unchanged. Regularization retains its three specialization axes.
    This does not imply compiled parameter-adjoint elimination or a speedup.
  - **backward_v1 grid-grad kernels** keep CUDA's logical 8x8 block
    geometry / mult_x-mult_y tile decomposition exactly (the per-thread
    pixel-range partition determines the writeback structure), but run as
    flat 64-wide workgroups with an in-shader 8x8 decode — full subgroups
    need workgroup X to be a multiple of the pinned width (VUID-02757;
    same reason the TV/channel-mean 4x4x4 blocks and the single-thread
    reg-loss finals are 64-/32-wide with logical decode / a tid-0 guard).
    The warp-shuffle block reduce becomes a groupshared tree
    (`bg_block_add_64`); CUDA's fast/slow writeback three-path split is
    preserved.
  - **Fused TV-Adam/AdaGrad**: one 256-cell codec block per workgroup;
    Adam moments through QuantizedAdamState<4|8>, the AdaGrad accumulator
    through a new QuantizedTensorLog<4|8> port in optim_quant.slang
    (qtlog_*; the CUDA 4-bit odd/even two-phase byte serialization is
    subsumed by the cooperative whole-word store). The cross-block TV
    neighbor reads race with value writeback on BOTH backends (documented
    partial-update semantic); bilagrid_parity therefore runs tv_weight > 0
    only in the fp32-state configs — through the QUANTIZED states'
    log-domain block bounds (log1p(sqrt(g2)/eps) of near-zero cells) the
    tiny race shift rescales entire blocks of codes, and llvmpipe's
    sequential block execution makes the race systematic.
  - A residual cross-backend sensitivity worth knowing: a single 4-bit
    state code on a rounding boundary (FMA contraction differences) can
    shift one cell's next-step value by ~lr * (state range / 15); if that
    cell is a value-quant block's min/max, the whole block's 16-bit codes
    shift by a fixed offset (~300 codes = ~0.007 in value space on
    NVIDIA). Same +-1-flip amplification class as fpbo_parity; the code
    violation caps budget for it.
  - Parity: `bilagrid_parity` (372K tight + 207K loose floats + 20K
    codes; all 30 sampler launchers incl. q16 readers, grid_indices,
    mult>1 block-reduce path, mi batching, packed int64 indices; TV /
    channel mean; 4 fused-optimizer configs x Adam/AdaGrad; encode/init/
    scatter utils) and `ppisp_parity` (63K tight + 0.9K loose; 3 param
    types x cam_indices on/off + reg fwd/bwd with synthetic deterministic
    bwd inputs). All three devices pass; validation clean.
  - **PLANNED — backward-implementation selection**: the grid-gradient
    backward ships only as `*_bwd_v1_grid` (thread-per-cell *gather*), which
    profiling flags as a consistent top cost on every device (NVIDIA, amdvlk,
    RADV, Intel, llvmpipe). The plan is to add a thread-per-pixel *scatter*
    `*_bwd_v2` alternative (the disabled `#if 0` CUDA
    `BilagridUniformSampleBwdV2_kernel.cuh` revived + a new Slang port) and
    pick between v1/v2 at runtime with a small **online contextual** selector
    keyed on `(family, resolution, grid shape)` — reusing vksplat's
    Gaussian-Thompson-sampling stats but making them per-key, so it needs no
    offline calibration pass (unlike fused-bilagrid) and does not average over
    resolutions (unlike vksplat's context-free bandit). When porting v2, the
    `needs_image_grad` axis is a Slang spec-constant (false for depth/normal,
    which skip the image-grad scatter — the v2 analogue of the existing
    `v_in == nullptr` skip), and the grid-fold tail rule + null-`v_in` guard
    above apply unchanged.
- **Multi-scale per-pixel loss stack (phase 5, seventh slice)**:
  `kernels/PerPixelLoss.cpp` mirrors `compute_multi_scale_per_pixel_losses`
  (PerPixelLoss.cu) end to end — pyramid construction, per-scale grad
  aliasing/upsample accumulation, and the one-iteration-behind AsyncReadout
  loss/SSIM display path (DevicePool + AsyncReadout are backend-portable).
  `kernels/Quantile.cpp` implements `batch_quantile_masked_radix_select`
  for real (was a manual stub; the `<true>` instantiation is used by
  BilagridBindings). Device work in 4 new modules:
  - `multi_scale_loss.slang` includes the CANONICAL
    `shaders/per_pixel_losses.slang` (CudaDeviceExport -> ForceInline, like
    ppisp), so the per-pixel loss math and its autodiff backward are the
    same functions CUDA emits -> per-pixel grads land tight. Bilinear
    GT-resolution sampling/scatter re-derived from Interpolation.cuh.
    Optional buffers become in_flags/out_flags bit fields over never-null
    (or_fallback) pointers; bool masks are read via u32 words and the bool
    2x-downsample writes one whole u32 word per thread (And/Or atomics for
    the tail word) since 8-bit storage isn't baseline.
  - `fused_ssim.slang` ports the memory-efficient inplace SSIM
    forward+backward. CUDA's 24x24 tile needs ~68 KB of shared overlays,
    over llvmpipe's 32 KB floor -> restructured to 16x16 logical tiles in
    flat 256-wide workgroups (~30 KB, same buffer1/buffer2 overlay reuse).
    Every per-pixel output is a pure function of the zero-padded input, so
    tile size does not change the map or dL/dimg1 (tight); only the
    display-only scalar's accumulation grouping differs (loose). Its
    `scielab_*` entries port the S-CIELAB loss with the CUDA kernel's own
    16x16 tile and 28 KB overlay, under the floor on every device; its
    `flip_*` entries port FLIP the same way at 31.4 KB, keeping each lane's
    window centres in registers across the passes, as the CUDA kernel does.
    The `ssim_bt_*` entries are blur-tolerant SSIM: a blur pass, the fused
    kernel on SSIM's tile (30 KB at 16, 47.7 KB at 24), and the blur's
    adjoint (`docs/notes/ssim-blur-tolerance.md`).
  - `canny.slang` (canny rgb/scalar + BT.601 residual luma + Tukey
    biweight) with globally-clamped loads -> per-pixel deterministic, so
    even the RobustEdgeAware densification map compares tight.
  - `quantile.slang`: 4-pass radix select over float bit images; all
    integer histograms/atomics -> bit-exact across backends and devices.
  - One CUDA-reference quirk survives (display-only, documented in
    msloss_parity.cpp): the SSIM scalar sums over TILE-GRID positions, so
    non-multiple-of-tile images pick up zero-padded out-of-image
    contributions that differ 24-vs-16. Gradients and loss values are
    unaffected. The other one -- `blockAtomicAdd<576>` dropping warps 8
    and 17 of 18 to a 9/4/2/1 fold -- is fixed in Common.cuh
    (`warpFoldStride`), and the two backends' scalars now agree.
  - Parity: `msloss_parity` (432K tight + 22K loose; 6 configs covering
    all 7 loss-map modes, equal-shape + scaled GT modalities, masks at
    equal/different resolutions, camera_indices, 1-3 pyramid scales, plus
    direct quantile checks with NaN/Inf/zero poisoning). All three
    devices pass (<= 0.018% tight — isolated branch-flip classes:
    normal_loss's 0.5/sqrt(cos_sim_loss) gradient near aligned normals
    under bilinear-resampled GT, and the Pearson-depth chain fed by
    atomic-order-dependent sums); validation clean.
- **Dataset warp/conversion + end-to-end training (phase 5, eighth and
  final slice)**: `kernels/Warp.cpp` implements the 16 remaining launch
  APIs — the fused byte->float GT warps of GtDepthNormalWarp.cu
  (`launch_warp_{byte_to_float,mask,depth,normal}_{wide,equi}`), the
  ImageRedistort.cu family (`launch_redistort_*`) and the raw converters
  (`uint8/16_{image,depth,normal}_to_float_raw` and the DeviceTensor3D
  wrappers). Device work in `warp.slang`:
  - The wide warps project each pinhole-face ray through the CANONICAL
    `projection_utils.slang` `*_proj_nav` exports (same functions the
    CUDA kernels call), with the camera model as a runtime params field
    exactly like the CUDA `CameraModelType` argument — every path loads
    through the same pointers, so the branch is speculation-safe on
    llvmpipe. The CUDA `T_in` template axis becomes an `elem_kind` field
    (u8/u16/f32 extracted from u32 words).
  - Warp entries run 16x16 logical tiles as flat 256-wide workgroups over
    a `(ceil(W/16), ceil(H/16), B)` grid; the mask warps instead map one
    thread per whole u32 OUTPUT word in the flat byte space (4 bytes
    decoded independently, one store, no atomics; allocations are
    16-byte rounded so the trailing partial word stays in bounds).
  - Non-wrap bilinear/nearest coordinates are pre-clamped to a window
    that preserves the all-taps-padding result — float->int conversion
    of an unbounded projected uv is UB that the CUDA kernels only avoid
    by accident of the `valid` guard.
  - One `bytes_to_float` entry (elem_kind + scale + offset) covers all
    four raw converters.
  - **Re-distort** (`launch_redistort_{byte_to_float,float,mask,normal}`,
    mirroring ImageRedistort.cu): a COLMAP camera with no exact distortion
    tier is fitted onto one, and the GT is resampled from the TRUE source
    projection (`shaders/camera_source.slang`, shared with CUDA) instead of
    from the fit. `redistort_{img,mask,normal}` cover the four launchers —
    byte->float and float->float differ only in `elem_kind`. The fused
    fisheye case never materializes the fitted camera: the wide warps take
    the source projection directly under the `kFromSource` axis.
  - Parity: `warp_parity` (170K floats, one tight channel — everything
    here is deterministic per-pixel math; <= 0.0012% violations, isolated
    proj_nav valid-flip / nearest-rounding boundary pixels) and
    `engine_train_parity`, the end-to-end training check: it drives the
    REAL fused train-step entrypoints — 4x engine_train_step (pinhole,
    u8 rgb + u16 depth + u8 normal + u8 mask GT through the raw
    converters, multi-scale loss + SSIM + loss map + Adam) then 2x2
    engine_train_step_warped (fisheye + equirectangular inputs split to
    K=2 pinhole faces through the fused warps) — and compares the
    engine's post-warp GT buffers (tight, zero violations), the per-step
    loss maps and the splat parameters after all 8 optimizer steps
    (loose, <= 0.05% — isolated Adam sign-flips on near-zero atomically
    accumulated gradients). All three devices pass; validation clean.
  - Test-authoring gotcha: EngineDensify's step gate evaluates
    `step % refine_every` whenever `step > refine_start_iter`, so
    "densify disabled" configs must keep refine_every nonzero (a zero
    default SIGFPEs) — disable via a large refine_start_iter.
- **Real-dataset training via CLI/GUI (phase 5 wrap-up)**: the
  `SS_BACKEND=vulkan` CMake branch now builds `spirula train` (always —
  it is this build's primary artifact, as in the CUDA no-torch build) and
  the GUI (unless `SS_BUILD_GUI=OFF`), linking `csrc_portable` +
  `ss_backend_vulkan` through the shared app-target section
  (`SS_APP_LIBS` selects the per-backend libraries). `spirula mesh` builds
  here too since the phase-6 meshing port. The app layer
  (TrainerCore, parsers, RenderWorker, GUI) needed no changes — it was
  already CUDA-free apart from the guarded driver preflight.
  Verified end-to-end on 360_v2 garden_4 (185 cameras, 1296x840,
  nerfstudio format with depth/normal GT): `spirula train 3dgs
  --num-iterations 3000` with stock preset defaults (bilagrid-PPISP RGB +
  depth/normal bilagrids, PPISP, quantization level 1, FPBO) trains
  cleanly on NVIDIA Vulkan — 138.8k -> 447.5k splats through MCMC
  densification, PSNR ~14 -> ~26, ~29 ms/step at 200k splats — and the
  loss/PSNR trajectory tracks a CUDA run of the same command.
  - Bring-up caught a latent slice-6 bug the parity harness missed: the
    engine's depth/normal bilagrid hooks pass `v_rgb = nullptr` meaning
    "skip the GT-side input-grad kernel" (the CUDA launchers guard on it),
    but the shared Vulkan `launch_family_bwd_v1` dispatched it anyway —
    writing C*h*w*12 bytes through a null device address, faulting the
    device into a semaphore wait that never returns (GPU idle, host in
    poll: the signature of a lost submission). Fixed with the same skip;
    `bilagrid_parity` now covers the null-input-grad call.
  - Debugging aid added: `SS_VK_DEBUG_SYNC=1` now prints each entry
    name + grid dims BEFORE dispatching (plus the existing post-sync
    "ok"), so a hang bisects to the exact dispatch even when the sync
    never returns.
- **Grid-fold tail rule** (found on a 966-camera THIN_PRISM_FISHEYE COLMAP
  rig dataset, 2026-07): when `fold_1d` folds a flat dispatch past 65535
  workgroups into a second grid row, the tail of the last row is padding —
  whole workgroups past the final quant block. Kernels that keep
  out-of-range threads alive for groupshared block reductions and index
  per-block bounds arrays by the flat workgroup id MUST gate those
  accesses: `blk_ok = block_id < ceil(total / 256)` on writes (and either
  `blk_ok`-select or a clamped index on reads — optimizer.slang documents
  the convention). An ungated `bounds[block_id]` write from a padding
  block is an out-of-bounds device write => device fault => the same
  never-returning semaphore wait as the null-pointer write. Hit for real
  in `bilagrid_optim.slang` (tv_adam/tv_adagrad: 966 cams x 12 x 2048
  cells = 23.7M > 16.78M-cell fold threshold; garden_4's 185 cams never
  folded); the same latent pattern was fixed in `optim_geometry.slang`,
  `fpbo.slang`, and `projection_qgrad.slang` (those fold only past ~16.7M
  splats). `bilagrid_parity` now has a `test_fold_tail` case (16,777,280
  cells -> 65,537 blocks -> 2 fold rows) exercising both optimizers'
  quantized paths; kernels that early-return on a flat-index guard before
  any barrier need nothing.
- **Device enumeration / selection** (`backend::device_count / device_info /
  device_select / device_select_identity / device_selection_error /
  device_current` in `BackendRuntime.h`): enumeration uses a throwaway
  VkInstance (never initializes the Context singleton), so apps can list
  devices before committing. Native selectors accept `auto`, a raw ordinal, a
  unique case-insensitive name substring, or `uuid:<32 hex digits>`. Explicit
  selection wins over `SS_VK_DEVICE`, then shared Auto ranking resolves to a
  canonical UUID plus the diagnostic name; failed selection details are
  available through `device_selection_error()`.
  One device per process: after the context exists, selection only succeeds
  for the device already in use. The CUDA backend is separate and ordinal-only;
  `device_bind()` reapplies its frozen ordinal on each CUDA worker thread.
  `spirula train` uses `--device <index|name|auto|uuid:hex>` for Vulkan and
  `--device <index>` for CUDA. The GUI's native picker is shared by built-in
  Vulkan workflows; CUDA training has its own ordinal picker.
- **Training stubs**: `kernels/TrainingStubs.gen.cpp` (generated by
  `tools/codegen/generate_vulkan_stubs.py` from a link probe of
  csrc_portable vs the backend lib) provides throwing
  definitions for every still-CUDA-only launch function, so the FULL
  portable engine links against ss_backend_vulkan today. It is currently
  EMPTY -- nothing is CUDA-only any more; the hand-written companion
  (TrainingStubsManual.cpp, the meshing::OccupancyEvaluator methods) is
  gone with the meshing port. Regenerate
  after porting a module (a ported symbol must lose its stub). The
  kernel-level parity tools never pull these objects (static-lib
  granularity), so they stay engine-free.
- Parity: `backend/tests/engine/engine_render_parity.cpp` links the whole
  portable engine (CMake `backend/tests/engine/` group; CUDA branch builds
  it against csrc under SS_BUILD_BACKEND_TESTS). It drives
  set_data_3dgs / set_camera_params / engine_init_background_{sh,noise} /
  engine_init_color_space / forward_3dgs (4 primitive-camera configs +
  noise-mode config) / depth_to_normal / engine_viewer_init + set_grid +
  engine_blit_view. ~4.1M floats: NVIDIA zero violations; Intel/llvmpipe
  <= 0.0005% (the usual near-tie sort flips). 259K blit bytes: <= 0.014%
  of bytes differ by more than 2 (frustum-line edge pixels at rounding /
  gray-threshold boundaries). Validation clean on all three devices.

Each phase lands with tests that run on all local Vulkan devices (RTX 5070 =
NVIDIA proprietary, Intel iGPU = Mesa ANV, llvmpipe = CPU/no-float-atomics
stand-in for portability gaps).
