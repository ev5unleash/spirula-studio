# Testing

Use CTest's `headless` label for the ordinary post-build feedback loop. GPU
integration and native parity tests are separate gates; desktop rendering and
input still require the real application.

**Support policy:** NVIDIA support is deprecated, including CUDA and Vulkan on
NVIDIA GPUs. Do not run or extend those lanes unless explicitly re-enabled by
the user. Active GPU checks use Vulkan on non-NVIDIA hardware; CPU-only checks
remain supported. Historical cross-backend results below are reference material,
not current acceptance requirements. See [AGENTS.md](../AGENTS.md).

## Quick headless loop

```bat
build_develop.bat -DSS_BACKEND=vulkan
cmake -E chdir build_vulkan ctest -L headless --output-on-failure --no-tests=error -j 2
```

On Linux use `bash build_develop.bash` with the same options; on macOS the
build directory is `build`. Use `-L fast` for deterministic CPU checks,
`-L worker` for subprocess/scheduler contracts, and `-R <name>` to focus.
Keep `--no-tests=error`: an empty selection is not a successful check.
Do not use bare `ctest` when intending to avoid GPU workloads.

The Vulkan build registers 17 core headless tests and five additional GUI-adjacent
tests when GUI support is enabled. None opens a window or initializes a compute
device. `-DSS_BUILD_GUI=OFF` omits the batch, preset, argv and two stamp tests.
Historical CUDA builds also omit
`split_faces_test`, `frustum_size_test` and `bilagrid_selector_test` unless built
with `-DSS_BUILD_BACKEND_TESTS=ON`. Configure output identifies these differences.
Kernel parity and weight-dependent model tools are not automatically registered.

`cmake/SsRunTest.cmake` allocates a unique root for every CTest invocation of a
test, sets isolated temp<HOST_PATH> paths before launching it, and sets
`SS_NO_AUTO_FETCH=1`. This wrapper also isolates older tests that use fixed names
inside the system temp directory. Invoke those through CTest rather than assuming
direct executable invocations are concurrent-safe. Worker drivers receive the
target-resolved `spirula` path; no PATH lookup chooses another build.

`data_sampler_test` checks ordinary disk delivery against the sampled CPU
schedule and RGB bytes, once-per-epoch coverage, and pending-step decode retry.
Replay checks cover resume offsets across epochs, CPU/disk caches, heterogeneous
batches, prefetch/worker counts and intervening validation reads.
`b1_merge_contract` checks complementary owner merge/native consumer readback,
source-bound merged and canonical all-owned checkpoint appearance, no replacement,
and rejection of changed PLY bytes, foreign source/shared state, native step/config
mismatches, relocated/plain PLYs, different horizons, duplicate/incomplete IDs,
missing/tampered sidecars and unmarked/partial owners. `worker_request_test`
also rejects invalid block-owner payloads and
unequal, incomplete or stale group completion. These are headless contract
checks, not supported-device training recovery proof.

On Windows, `subprocess_test` cancels the nested helper after its `READY`
output, so the cancellation check does not depend on PowerShell startup speed.

On failure, read `Testing/Temporary/LastTest.log` and the printed directory under
`Testing/Artifacts/<test>-<unique-id>/`: it retains `process.log`, requests,
results, isolated application state and relevant outputs. Successful roots are
removed. CI runs the headless label on Windows, Linux and macOS and uploads its
job-owned `Testing/` directory on failure. Fast/worker/GPU outer timeouts are
60/300/600 seconds; subprocess drivers bound and reap their own children.

## Real training lifecycle

After building Vulkan, explicitly select a compatible non-NVIDIA device:

```bat
rem Prefer the non-NVIDIA device UUID printed by the device listing.
set SS_TEST_DEVICE=uuid:YOUR_DEVICE_UUID
cmake -E chdir build_vulkan ctest -L gpu --output-on-failure --no-tests=error
```

On POSIX prefix the CTest command with `SS_TEST_DEVICE=<selector>`. This
test-only selector is required and passed explicitly to the production CLI:
Vulkan accepts its normal selectors and canonicalizes to UUID.
Missing/unusable hardware fails, never skips. The driver does not change user
device preferences or download models.

`cli_training_smoke` generates six 64×64 images and 64 seed points, trains
12 steps with a 256-splat cap and full checkpoints every five steps, then resumes
through the scheduler/worker to step 24. It validates checkpoint contents using
the production readers and matches the request/result identity and output paths.
Longer finite attempts synchronize on a readable checkpoint before cooperative
stop or force-stop. The former must be resumable; the latter must be interrupted,
not successful, and retain a valid checkpoint. `checkpoint_resolution_test`
separately rejects incomplete newer siblings. Neither test claims a deterministic
kill during the atomic publication window.

The `training_gpu` CTest resource lock serializes this test within an invocation;
it is not a system-wide reservation against another trainer. Run hardware lanes
one at a time. No exact stochastic model bytes or loss trajectory are compared.

### Experimental same-view image strips

The row, camera-parallel and RGB-grid sections below retain reusable diagnostic
commands and historical pre-merge results. Those results do not qualify the
merged wire ABI, tensor formats or changed defaults. Their source-proof,
continuation and timing commands are reference procedures, not authorization
for a new source campaign. The user has separately authorized the
[faithful compatibility prerequisite](notes/multi-gpu-replicated-world-execution-plan.md#faithful-compatibility-prerequisite--authorized-2026-10-23):
native blur-tolerant SSIM and native compact images, expanded explicitly to
faithful native max-weight tracking and fused appearance when active, then
protected admission and W0 re-admission/W1–W7. **C0–C3/W0 and W1–W3 passed within
bounded proofs; P22 W4/W5 bounded evidence passed. W6 was a valid FAILED speed
screen, not a winner; the meaningful dual-GPU goal remains ACTIVE and UNMET,
and current W7 closeout is pending.** Earlier failures remain history. NVIDIA
Vulkan only; CUDA forbidden. Preserve original source/config and native defaults,
not silently edited saved settings or disabled native lanes. The commands below remain
reference procedures unless selected by that plan's frozen manifest.

The expanded compatibility manifest below is retained as the frozen procedure:
C1 runs `msloss_parity strip` (34 fixed plain/blur, native F32 and compact
cases) and `pixel_format_parity` (four retained plus eight compact repeat cases)
once per device, plus `raster_bwd_parity strip` (25 fixed cases including ten
max-weight-active cases). C2 runs one bundle: nine-case row ingestion plus
`g1_native_proof image-strip-native-lanes-fixture`, exactly eight masked cases
`{before_encode,after_encode,postgrid,inactive}`×`{f16,f32}`, two updates/case.
The actual-lane fixture has eight sequential workers and two native references
per update; it requires real IPC max-weight/history/tail checks, exact owned
typed-stage/raw16 and actual fusion/no-worker-optimizer witnesses.
C3 runs `g1_native_proof image-strip-source-admission` once on original
input847/cut1472 using the managed native preoptimizer seam, not preview
approximation: one native forward/backward and mandatory sentinel before all
optimizers, no executor/worker, optimizer updates or checkpoint publication.
Expanded implementation targets wire v12 (v11 untested) with typed native
prepared/stage/audit formats; final build/C1 passed both devices. Do not substitute
a training/source-proof command for admission-only. Existing 34/12/9 cases remain
unchanged. Max-weight is active at protected step10000; fused engagement is
conditional until actual dispatch resolution, not proved by config requests.
Run the common CPU-only `image-strip-finite-check` once:261 fixed production
finite-validator cases, no GPU child, one JSON summary and no files.
Historical preparation closeout (superseded active status above, receipts retained):
CPU finite guard and all six C1 operator commands passed.
`initial-c2-ingestion.json` failed before fixture logging/session setup because
the planned output parent did not exist (`create_directory`, path not found);
this is preparation oversight, not numerical/implementation rejection. No C2
GPU training update/checkpoint; C2B/C3/W0/W1–W6 not launched. Exhausted repair
budgets require terminal W7; terminal CPU arm smoke/protected-source identity
passed, final native binding matches substantive2, W7 closeout COMPLETE (`closeout.json`).
Campaign preparation-budget-exhausted/INCOMPLETE; C2 compatibility UNQUALIFIED. No extra repair
or GPU invocation. Unchanged source/build is retained as unqualified diagnostic
work, not integrated support or quality/speed qualification; native stays default.

### Replicated-world native seam (W1)

The existing proof runner has two single-device modes; select each physical device
explicitly by its current UUID. These are seam checks, not dual-device training:

```bat
build_vulkan\g1_native_proof.exe replicated-world-seam-fixture --device uuid:A --output FRESH_FIXTURE_A
build_vulkan\g1_native_proof.exe replicated-world-seam-fixture --device uuid:B --output FRESH_FIXTURE_B
build_vulkan\g1_native_proof.exe replicated-world-seam-source --resume SOURCE --device uuid:A --output FRESH_SOURCE_A
build_vulkan\g1_native_proof.exe replicated-world-seam-source --resume SOURCE --device uuid:B --output FRESH_SOURCE_B
```

Use fresh private output directories (8 MiB cap each), preserve the full source/
config and bind source/build/device identities and the six fixed C1 operator
receipts. The source mode uses ordinary managed `TrainerSession` before optimizer,
not a frozen helper. The four commands collectively execute six forwards/ten
backwards,18 successful Captures and12 world-only seam update calls, with zero
full trained updates, children or checkpoint publications.

W1 passed both modes on both devices plus all six fixed C1 commands. The native
oracle compares all state bytes for Internal/External using identical captured
fields and restored prestate, including once-only clocks/uint32 visits and changed
world values. Truly absent moments/false flags Capture, External refusal before
effects, nested-override preservation/exception reset and empty/invisible/tail
byte-zero cases passed. Active source q1/F16/two-scale blur/PPISP position2/
max-weight remained intact. Saved `split_batch=true` naturally resolves native
batch1 effective false (975/800 rounded batch1); no semantic override is required.
This does not prove transport/merge, full training, continuation, quality or speed.
W2's archive is complete and substantive12 admitted actual protected-source fit.
W3 source passed on substantive15; subsequent bounded W4/W5 evidence passed,
while W6 failed the unchanged speed gate (see current coverage below).

### Replicated-world route and numerical proofs (W2/W3)

The implemented Windows Vulkan runner accepts the following exact commands. Use a
fresh `NEW_OUTPUT` with an existing parent for each invocation, current distinct
UUIDs and the original full `SOURCE`/config, without changing saved settings:

```bat
build_vulkan\g1_native_proof.exe replicated-world-route-fixture --device uuid:A --worker-device uuid:B --output NEW_OUTPUT
build_vulkan\g1_native_proof.exe replicated-world-native-map-source --resume SOURCE --device uuid:A --output NEW_CONTROL --input-index 847 --cut 1280
build_vulkan\g1_native_proof.exe replicated-world-source-route --resume SOURCE --device uuid:A --worker-device uuid:B --output NEW_OUTPUT --input-index 847 --cut 1280 --native-mean-map NEW_CONTROL/native-mean-map.json
build_vulkan\g1_native_proof.exe replicated-world-known-answer-fixture --device uuid:A --worker-device uuid:B --output NEW_OUTPUT
build_vulkan\g1_native_proof.exe replicated-world-source-numerical-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output NEW_OUTPUT --input-index 847 --cut 1280 --native-mean-map NEW_CONTROL/native-mean-map.json
```

These are interfaces, not additional runs or permission to skip the frozen manifest.
Each has one worker, zero checkpoint publications and8 MiB output cap. W2 fixture
passed two full updates/four actual A/B projection/binning/FWD/BWD/Capture operations/
two External updates with views2 then0 and once-only clocks/uint32 visits. Worker
optimizer storage/init/fused state and prepared/diagnostic screen bytes were zero.
W2 arming passed; substantive6's rebuild passed after two observer byte-count fixes.

W2 source is planned for one full update/two A/B operations/one External; the actual
attempt rejected before projection/worker request with zero completed source updates
and unchanged source hashes. Repair7 fixed raw saved split-batch rejection versus
native effective one-camera nonsplit resolution; its build, CPU arming and fixture
passed again. Source then rejected `canonical world SH degree outside [0,3]` before
projection, zero completed updates/source hashes unchanged. Repair8 fixed two
executor predicates for native uncapped warmup counter9 installed before fork;
projection caps evaluation to stored15 SH coefficients/effective degree3, without
changing actual argument9 or saved config maximum degree3. Repair8 build passed
in39.383s; CPU arming and the two-full-update fixture passed. Source raw-degree9
admission passed, but the worker reported generic nonfinite gradient/raw statistics,
zero completed source updates/hashes unchanged. Repair9 build34.675s/CPU arming/
two-update fixture passed; precise failure is phase0 `world.input.means`
component42/row14=`FFC00000`, not gradient. Original source contains17438 all-three-NaN
mean rows/52314 NaN components, other982562 mean rows/all quaternion/scale/opacity/DC
values finite. Native Adapt mask7 marks inactive rows; invalid projection AABB
excludes them, Capture zero. External still evolves native optimizer/regularization
state, with no inactive-row skip or established explicit native `isnan` initializer.
Historical preparation7/substantive15 counts preserve history/authority without reset. Repair10
allows finite or all-three-NaN means preserving raw bytes; mixed NaN/Inf/other fields/
bounds/all outputs remain strict. Real fixture adds NaN-map/actual zero-Capture A/
received-B gradient-row checks. Source fit remained unadmitted at this stage.
The first substantive10 build exited1 in2.091s at the mandatory comment gate before
compilation/GPU work. Preparation7 is the archived, comment-only four-line-to-one
invariant-rationale repair, no semantics changed/gate skipped. Preparation7/substantive10
build40.683s/CPU arming/two-update NaN fixture passed. Source returned one actual
full A/B update then failed initial→final NaN-map assertion17438→0; the old failure's
post-gate `completed_updates=0` means actual1/accepted0, protected hashes unchanged.
W1 post-state equivalence never established unchanged initial NaN maps. Substantive11
adds one bounded Native Internal source847 update (no child/Capture/External/save),
actual3M-byte final map and strict provenance; compare candidate AFTER to native AFTER.
Fixture unchanged-map/zero-Capture checks stay; actual counting follows train return,
accepted counting is separate, live-mean change requires finite before values.
Exception drain keeps pinned/events/map alive, failed drain exits owned worker44,
no extra success wait; existing pinned-free flush/wait/fail-retain is not demonstrated
UAF. Source audit per rank661226 projected/1247240 intersections,
values148048920/gradients236000000 bytes, worker optimizer0/false, owned backing
peaks1980035728/1512365328 (not residency). Substantive11 build41.480s/CPU arming/
two-update fixture passed. Native Internal control returned one full update and
confirmed17438→0 map transition, then failed post-full-step bias+1 proof (accepted0);
candidate11 unlaunched. Native densification follows world optimizer/appearance;
relocation resets bias/visits. Repair12 adds default-null
`managed_step_after_world_optim` at actual Internal/External full-training world apply,
before appearance/densification, not Capture/worker/oracle/skipped/error. It moves
existing clock/visit readbacks, no extra copies, preserves strict native exact-once/
External actual-opacity-sum visits and observes native-control visits without a fake
predicate. Before-optimizer hook is correct; backward only stashes, no inline optimizer
or established lazy reset. Final map/active/capacity compare matched native AFTER
topology, not initial immutability. Detailed clock metadata retains actual/accepted
counts: cumulative source1 world+1 Native control actual/accepted0, fixtures12 actual,
protected hashes unchanged at that stage. Substantive12 build47.313s passed; W2
CPU arming4.610s/two-update fixture1.510s/Native control18.265s/source real dual
update11.208s passed. Source active/capacity1M fit admitted with canonical q1/raw
codecs, real A/B projection/bin/FWD/BWD/Capture, optimizer-free worker, exact
post-world/pre-topology clocks/native-opacity-sum visits, finite-before mean change
and final map17438→0/active/capacity matching native AFTER. Root owned peak2008293824
bytes/prior worker1512365328 owned backing are not residency. Known-answer passed
1.456s, actual B transport/mixed sums/External full opaque native oracle. Source
failed17.830s `strip proof named array layout changed` before candidate full update,
actual0/accepted0; exact site uninstrumented/prior native-repeat attribution inferred,
not demonstrated numerical mismatch/native nondeterminism. Sub13 build26.555s passed
(proof-only/native binary unchanged12). Source13 failed23.432s/full0/accepted0/source
unchanged after both native FWD/BWD/Capture references passed nine consumer gates:
661226 same IDs/screen[661226,10]/1247240 bins/macro3/2880²/rawSH10, exact RGB/IDs/loss,
valid raster/appearance. Then join rejected no-pending-or-wrong6-versus1-arity guard,
actual count unknown; no resolution of source12 exact site. Repair14 fixes static
proof lifetime: executing global capturing handler was replaced/restored during
replay; deep-copy backup does not retain original target. Root owner before cleanup
guard/global `std::ref(owner)` remains alive through replay/continuation, cleanup
before destruction. Failure-only join pending/arity/shapes/IDs metadata leaves normal
wire/math/sync unchanged. SH replay10 differs loaded9, no clamp/stored15 cap unchanged.
Sub14 build40.355s/source fail25.576s/full0accepted0/protected unchanged; stable
callable reached real dispatch/transport/GPU merge (29093944 diagnostic bytes/
661226 rows/stride10). Native repeat nine gates/actual eight consumer fields passed;
only PPISP35100 bytes/nine elements failed, maxabs.0025928989/relRMS.9999695.
Confirmed proof replay contamination: shallow PPISP descriptor/state snapshots omit
gradients, replay2 retains native full gradients, initialized `ensure` does not zero
and shader atomic-add adds A+B. Approx2× inferred/not observed; no32768 scaling
implementation found, prior scale hypothesis withdrawn. Repair15 snapshots actual
original gradient bytes once, restores every replay/final/error, adds retained
accounting; approved35100-byte proof readback/no extra native operators. No zero/
boundary/scaling/math/config/gate/production changes. Reuse12 W2/known/native-control
schema16. Sub15 build26.499s/W3 source27.709s passed, protected unchanged: one
accepted full update/four project-bin-FWD-BWD-Captures(two references+actual A/B)/
root External1/child1/publications0. Nine actual consumer gates/exact B transport/
sum/clocks/visits/native final-map-topology shape passed. Explicit diagnostic
screen29093944 bytes/normal0; root owned peak2020022320 includes proof readbacks,
not residency. Cumulative world3 actual2 accepted/Native controls2 actual1 accepted/
fixture15 actual. Before-W4 archive34 paths/five binaries complete. Subsequent
P22 bounded W4 continuation/failure-safety and W5 scoped profile evidence passed;
W6 failed validly, no quality/speed claim. Earlier prep7/sub15 counts and all
failures remain historical spent work, not current totals or reset allowances.

Known-answer scope is one full
update/two A/B operations plus one world-only expected-sum External (two External
calls total); source numerical scope is two full-native FWD/BWD references plus
candidate A/B (four operations), one full candidate update/one External.
Keep all [categorical, numeric and consumer gates](notes/multi-gpu-replicated-world-execution-plan.md#proof-obligations).
Fixture passes do not establish source fit, continuation, quality or speed.

### Current replicated-world coverage and profiler interpretation — 2026-10-26

**H100 OWNER-APPROVED RETIRED —2026-10-29: H0/H1 PASSED; r5 H2
FAILED_OR_INCONCLUSIVE_STOPPED; H3 NOT EXECUTED.**
The [canonical retirement and path forward](notes/multi-gpu-replicated-world-execution-plan.md#h100-owner-approved-retirement-and-path-forward--2026-10-29)
supersedes launch authority for the capped100W/1472-versus1280 package:
the full original program cannot fit the unchanged caps. Only a bounded
read-only/CPU decision review is next; any renewed campaign requires a separate
explicit complete owner-approved contract. No retry, cap increase or event-policy
relaxation is approved. Historical implementation and evidence follow.
World source modes accept an explicit interior64-aligned cut below2880. Source-run requires
`--replicated-world-worker-device uuid:B --cut ROW`; native/row/camera/grid modes
refuse `--cut` before device work. Native-map cut metadata is not an executor
partition; its exact context/hash must match the requested cut.

Wire17/world schema2 carries process-local observed authority/worker domains,
full height and worker device/PID provenance. Wire16 route evidence cannot qualify
the changed build. The Vulkan dev build, CPU arm/cut/ownership fixture,
261-case finite validator, seven actual CLI early refusals and final17/17
headless gate passed on the unchanged native source. Owner-approved supplemental
helper/authoritative-exit admission preserved the failed r2/r3/r4 receipts.
The complete numerical validator, two references and all five finite cases now
qualify bounded H1. Forty-five closure/admission and33 runner CPU checks passed.

H2 NativeA completed32 updates and checkpoint10032. World1472 was forcibly stopped
by the frozen WER event gate on `RADAR_PRE_LEAK_64`; World1280, NativeB, postpacket
CPU proofs and H3 were not launched. The report names the executable but does not
prove a target PID, leak, crash or GPU reset. Raw World callbacks prove23 completed
updates despite the closed wrapper reporting zero. Separate immutable
reconciliation records cumulative64–73 updates, interrupted completion UNKNOWN,
one CPU proof, two references and one checkpoint; never seed from the erroneous41.
CPU-only hardening proved partial-progress counting and pipe-drain preservation;
its prospective runner is native-disabled and grants no retry authority.
Compensation, consumer checkpoint qualification and meaningful speedup remain
unverified. Native default, original W6 FAILED and the open/unmet goal are unchanged.

Bounded-proof candidate P22/S18 is default-off, wire16/world schema2, two distinct physical
devices, native full objective/precision/config/horizon30000 unchanged. Root alone
owns original optimizer/state. Worker native window VJP supplies six compact
canonical gradient fields for native float additions and original NativeExternal
update. Shared-host import removes CPU payload copies, not PCIe traffic. Native
single-device remains default.

P22 built successfully. Bounded qualification completed101 actual full updates,
five checkpoint publications, eight native CPU config proofs, four Python state/
sampling inspections and41 native invocations including pre-GPU refusals.
C1/loss/formats/raster, native consumers, codec/receiver refusals, Rows/Camera,
finite/topology/lifecycle and active TinyKnown validation in both processes were
covered. Protected source remained unchanged with `source_changes_during_run=[]`.
These passes do not establish broad trained numerical equivalence or long-horizon
quality; existing magnitude comparisons are diagnostic, not a new tolerance.

With the existing profiler disabled, P22 emits no timing query events:
`gpu_clock_profiled=0` and both GPU durations `-1` mean **unmeasured, not zero**.
The unconditional non-timing copied-event record/synchronize/check stays active;
the timing-only begin flush is omitted off, so do not assert identical submission
boundaries. Profiling on uses real GPU event timings and marker1; native bilagrid
auto selection is unchanged. W5's latest same-P22 profile was four32-update arms
N/C,C/N,128 updates/four checkpoints/five postpacket native CPU proofs with finite
timing/coverage. Different-source historical profiles must not be pooled with it.

The [canonical W6 table and evidence](notes/multi-gpu-replicated-world-execution-plan.md#w6-valid-failed-screen)
retain the valid failure: all six native exits0/checkpoints10032, seven postpacket
CPU proofs, source/protected/binary checks passed, all96 candidate updates
profile-off. Continuous24 CPU elapsed/24 yielded pair improvements−24.385184%,
−14.509064%,−12.181167%; every Candidate late12 was slower. The unchanged
**every-pair≥5% AND every-Candidate-late12-strictly-faster** gate failed with only
three speed-gate errors. No resampling/rerun, numerical/quality qualification,
whole-training speedup or default promotion follows.

The exact `claude-opus-5-5` max-effort consult and D1–D3 temporary diagnostic
findings are retained in the [current evidence](notes/multi-gpu-replicated-world-execution-plan.md#exact-opus-consult-and-d1d3-findings).
The low-clock pattern followed physical card A after a role swap, not Root role;
this is correlation/discrimination, not causal diagnosis or acceptance timing.
No clock/power/driver settings changed. Hardware-policy changes and advisory
transfer-queue/timestamp/new-cut proposals are not implemented/approved.
Parent confirmed diagnostic sources/patch/five binaries archived, all four
diagnostic sources preserved, owned header removed and exact restoration of three
accepted P22 source hashes/five binary hashes. Preexisting dirty `Bilagrid.cpp`
was restored from preserved source, not HEAD, without discarding user changes.
Final headless gate passed17/17, zero failures,83.96s real, including
`b1_merge_contract` (4.24s). Current W7 and the meaningful training goal remain
open/unmet; headless success is not a latency win or broad numerical/quality pass.

Latest [D4/P23 and D5 results](notes/multi-gpu-replicated-world-execution-plan.md#d4p23-causal-packet-and-d5-concurrent-native-failure)
are diagnostic, not new acceptance. CPU-only D4 added no GPU commands/sync:
NativeA/C_AB/C_BA/NativeB all exited0,128 updates/four checkpoints/five CPU
proofs;128 candidate timeline receipts had valid coverage/order/QPC. All3032
sampled rows retained both130W caps. Observer-perturbed whole-process busy-filter
SM medians A780MHz in both dual arms, B1950/1972MHz, NativeA1425MHz/NativeB1882MHz
do not qualify speed. The128-key table overflowed six PIDs (768 retained rows/
six overflow records); `d4p23-world-causal-analysis.json` exited1, memory incomplete.
Observed active SSIM blur/main/adjoint operands at both scales reported
device_registry/rawflags0x1/hostvisible0/importedhost0, not residency/all-updates
proof. Changing alias sizes/backing bytes despite fixed pointers caused key
growth, not GPU OOM/hash collision. D4 archived; exact two-source/five-binary
accepted P22 restoration is recorded in `d4-restored-accepted-source-binaries.json`;
no permanent diagnostic code remains.

D5's concurrent independent native32 attempts used accepted P22, no world exchange:
A exited1 after restore before its first completed update (zero updates/checkpoints),
`densify.densify_clip_scale` / `vkQueueSubmit`, VkResult−4
(`VK_ERROR_DEVICE_LOST`); B exited0,32 finite updates/checkpoint10032.
Source and B native CPU config proofs passed (two); A proof unavailable without
a checkpoint; no rerun. All588 samples retained both130W caps before/during/after;
owned observer stopped and both protected sources unchanged.
`d5-concurrent-native-analysis.json` cannot establish clock causality because A
failed. Correlated `nvlddmkm`153 records3382/3383 do not prove shader/device origin
or TDR; current Video9→B registry mapping is not attribution. Source audit found
no concrete OOB bug; the dispatch name marks a submission failure boundary that
may report prior asynchronous loss. Further GPU diagnosis risks desktop disruption;
parent is investigating offline/requesting a risk decision before further GPU runs.
W6 remains valid FAILED with three speed misses, no winner/W7 closure. No GPU
settings changed; native default and broader numerical/quality limits are unchanged.

Subsequent read-only Application query exited0 without policy changes:
`d5-application-events-command-result.json` records Windows Error Reporting1001
records4614/4615, EventName `LiveKernelEvent`, P1=`141`, bucket
`LKD_0x141_Tdr:6_IMAGE_nvlddmkm.sys_Ampere`, naming
`WATCHDOG-20261024-1013.dmp`. This establishes a Windows-reported GPU-engine
timeout event in the interval; the separate `nvlddmkm`153 correlation remains
non-attributive. Neither establishes the faulting shader, physical GPU attribution
or hardware-versus-driver-versus-application cause. The report names a WATCHDOG
dump no longer present at reported/archive locations: exact dump path, archive
copy and `Report.zip` returned WinError2/FileNotFound; WATCHDOG directory was empty.
The WER report is retained privately as `d5-existing-wer-report.zip`, with
read-only evidence in `d5-existing-timeout-evidence.json`. Available `cdb` cannot
analyze a missing dump; fault origin remains unresolved. Parent will request a
risk decision before any further GPU run; both caps130W/settings unchanged.

D6 consumed permission for one concurrent one-update/card experiment using
`SS_VK_DEBUG_SYNC=1`, unchanged accepted P22 source/binaries/settings/both130W
caps, no world exchange. Native arms both exited0, one finite update10000→10001
and checkpoint10001 each; three CPU config proofs accepted=true/
config_file_unchanged=true, actual num_iterations30000 (initial
`d6-config-proof-adjudication.json` subset omitted horizon; retained
`d6-fault-localizing-native-adjudication.json` confirms source/A/B horizon30000).
Each arm had73 dispatch starts/73 `ok`, no non-ok/unpaired;808 sampled
rows retained130W before/during/after. Read-only WatchdogCapture ready/stopped,
worker exit0/cleanup_complete=true, no forced termination/snapshots/failures.
Postpacket System/Application queries exited0/relevantEvents[] for14:52:30–14:54:30.
Outer wrapper then hit missing `native_arm_exit_codes` KeyError after native
exits0/sampler stop/restoration/cap checks (`d6-wrapper-postcheck-failure.json`);
not overall wrapper success, no helper overwrite/native rerun. Separate offline
`d6-fault-localizing-native-analysis.json` exited0/errors[] using actual receipts.
Changed debug sync/run length and two paired rolling busy samples do not resolve/
exonerate D5, prove training-update overlap or qualify speed/quality. Offline
Vulkan-spec review found copy signal availability and host timeline wait before
next submission supply first shader-read visibility; no explicit post-copy
barrier defect established. Normal frees flush/wait before destroy, ring reuse
waits prior value, dispatches use global compute/transfer barriers. No concrete
source fault established in examined lifetime/barrier paths; bounded normal-path
invariants do not prove all pool aliases/kernels valid or explain D5. No
speculative barrier/sync fix. Permission consumed, no further GPU
runs/default-sync shipping fix authorized; native default, original W6 FAILED and
unmet goal/W7 limits unchanged.

D7 consumed explicit one-packet NativeOriginalMode approval using D5-exact
`--updates32 --completion-blocks`, no debug sync/profile/world exchange, unchanged
accepted P22 code/binaries/protected source. Both native exits0,32 consecutive
finite updates10001–10032 each (64 total), two resumable checkpoints10032, three
CPU config proofs accepted=true/config_file_unchanged=true/num_iterations30000.
All1736 sampled rows/before-after caps130W; clock/driver/settings unchanged.
Wrapper exit0/meta errors[] and independent analyzer exit0/evidence_errors[].
Watcher ready/stopped, worker exit0/cleanup=true/forced=false/failures[]/snapshots[];
60.000542s watch after both native outcomes was CPU-only, not extra GPU work.
Both System/Application channels completed bounded queries
15:37:23.231827–15:40:12.719329Z with zero records/events. Receipts:
`d7-original-mode-fault-capture-manifest.json`,
`d7-original-mode-fault-capture-sampler.json`,
`d7-original-mode-fault-capture-analysis.json`,
`d7-timeout-events-command-result.json`. No D5 fault reproduction/dump; not proof
of resolution/stability/hardware cause, speed/quality or faster candidate.
D6 debug sync was not required; no shipping sync fix. Process-start skew/rolling
whole-packet busy clocks are not GPU-overlap/training-isolated proof. D7 exhausted
its then-current GPU permission; native defaults, original W6 FAILED and goal
UNMET/W7 open remained unchanged.

Offline `d7-original-mode-fault-capture-adjudication.json` retains18 A reason0x20
samples, officially
[`SwThermalSlowdown`](https://docs.nvidia.com/deploy/nvml-api/latest/api/group__nvmlClocksEventReasons.html#c.nvmlClocksEventReasonSwThermalSlowdown)
([R550 numeric mapping](https://docs.nvidia.com/deploy/archive/R550/nvml-api/group__nvmlClocksEventReasons.html)).
Flagged core76–79°C/fan31–34%, unavailable memory temperature and read-only
post-run max-operating93°C/target83°C on both GPUs establish no triggering sensor,
cooler fault or D5 cause; D4 cold A780MHz/idlemask1 remains unexplained. D7 busy
medians A1410/B1830MHz do not prove update overlap/concurrency cause. Existing
wait polls/yields up to100ms then requires `vkWaitSemaphores`; no explicit15/30ms
delay/measured host wake cost supports a polling fix. Root snapshot already
batches imported-host async D2H/CPU payload copy before final release/fence.
BranchReadout needs a copy lane and adds device snapshot/private pinned host/CPU
copy: not drop-in/proven faster; “make async” is not a new candidate. No interface/
cut/packing/operator/policy change adopted; further work then awaited new fault/
host-scheduling evidence or source-backed transport design, without GPU permission.

Historical owner decision `d7-owner-pause-decision.json` on2026-10-24 paused
GPU execution at130W: no proposed CPU/GPU-traced native32/world32 comparison or
ETW session authorized/started. D7 children/sampler were terminal with watchdog
worker exit0/cleanup complete; original W6 FAILED/goal UNMET were not closure.

The2026-10-26 “Cap both at100w and retry” request authorized only the bounded
original-mode native retry, not ETW/world-acceptance replay. Both caps now remain
100W. The existing scheduled task had reapplied130W; only power-cap action/checks/
log name/description changed to100, preserving its stable identifier and exactly
unchanged Triggers/Settings/Principals. Clocks/other driver policies stayed fixed.
The first prelaunch check refused130W before training. D8 then failed both
`create_directory` calls for a missing new output parent: zero updates/checkpoints,
one successful source CPU proof. This is infrastructure failure, not a GPU pass.
After creating the parent, D9 used fresh labels for the actual case once.

D9's two concurrent independent NativeControl arms exited0 with32 finite
consecutive updates10001–10032 each:64 updates/two resumable checkpoints/three
accepted unchanged-config horizon30000 CPU proofs (four proofs across D8+D9).
No world exchange/debug sync/ETW/profiling; original source10000/input847/horizon30000,
full objective/precision, P22 five binaries and protected source unchanged.
Wrapper/analyzer exit0, `evidence_errors=[]`. Receipts:
`d9-100w-original-mode-fault-capture-manifest.json`,
`d9-100w-original-mode-fault-capture-sampler.json`,
`d9-100w-original-mode-fault-capture-analysis.json`,
`d9-100w-original-mode-fault-capture-adjudication.json`.
All1764 sampled rows/before-after/final requested and enforced caps were100W.
Watcher ready/stopped/cleanup complete, no snapshot failures/dumps, observed
60.0001896s after both outcomes. Complete System/Application queries
11:56:30.967907–11:58:56.687732Z found zero records/events. Both cards had zero
SW/HW thermal-reason samples across882 rows/card; no fault-cause/stability proof.
Warm24 CPU-step means A0.229955742/B0.184657988s versus D7 at130W
A0.230333571/B0.169757829s show A essentially unchanged/B slower. Different-date
diagnostics are not a counterbalanced power trial or world-speedup/causality proof.
The historical D9 allowance is fully consumed; only the later finite
[H100 package](notes/multi-gpu-replicated-world-execution-plan.md#h100--heterogeneous-workload-compensation)
adds prospective authority. No automatic retry, ETW/debug-sync, traced comparison
or unlisted GPU campaign is authorized. D5's timeout remains unresolved; D9 does
not exonerate it. Native default, valid FAILED W6 and ACTIVE/UNMET goal/W7 open
remain unchanged.

### General completed-step stop (bounded runtime acceptance passed)

Set `SS_STOP_AT_STEP` for ordinary training; B1 ownership is not required.
`SSPLAT_STOP_AT_STEP` is only the deprecated central environment-prefix spelling;
obsolete B1-specific stop aliases are removed with no shim. At train entry require
`start_step <= target < num_iterations`; do not shorten the original horizon.
The target counts completed updates: stop before the next update at that boundary.
Target equal to the loaded start step executes zero updates and saves that boundary.
Ordinary non-refresh stop follows the existing full native resumable checkpoint
save flow, including optimizer state; the CLI returns saved-stop exit42.
Clear both general spellings for full-horizon controls; do not set target to horizon.
Ordinary changing-camera10000→10003 stop/save then resume→10007 completed,
returning expected saved-stop exit42 both times with original config and30000
horizon preserved. This is bounded continuation evidence, not quality qualification.

### Historical row-strip procedures

These focused checks are separate from CTest's headless suite. Use a Windows
Vulkan build and two distinct compatible, usable Vulkan device UUIDs. The runtime
applies no vendor filter, but NVIDIA Vulkan devices require explicit user
authorization under the support policy above; CUDA remains out of scope:

```bat
build_vulkan\g1_native_proof.exe image-strip-finite-check
set SS_VK_DEVICE=uuid:A
set SS_PPISP_REDUCTION=native
build_vulkan\vk_runtime_smoke.exe --strip-finite
build_vulkan\raster_bwd_parity.exe strip
build_vulkan\ppisp_parity.exe strip
build_vulkan\ppisp_parity.exe staged
build_vulkan\msloss_parity.exe strip
set SS_PPISP_REDUCTION=staged
build_vulkan\g1_native_proof.exe image-strip-source-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output FRESH --input-index INDEX
build_vulkan\g1_native_proof.exe image-strip-ingestion-fixture --device uuid:A --worker-device uuid:B --output FRESH_INGEST
build_vulkan\g1_native_proof.exe image-strip-source-failure-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output FRESH_FAULT --input-index INDEX
build_vulkan\g1_native_proof.exe image-strip-source-idle-failure-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output FRESH_IDLE_FAULT --input-index INDEX
```

Repeat the five single-device checks with `SS_VK_DEVICE=uuid:B`.
`ppisp_parity strip` and `ppisp_parity staged` require native PPISP reduction
(unset or `native`). The self-contained `staged` check compares real staged
backward against joint native backward on deterministic float32 inputs for all
six parameter types, indexed and unindexed: RGB must match exactly, and
parameter gradients retain the existing 1e-6 absolute / 1e-3 relative-RMS gates.
Do not set `SS_PPISP_REDUCTION=staged` for this check: that would route the
reference through staged reduction too and turn it into a self-comparison.

`image-strip-finite-check` is CPU-only and initializes no Vulkan backend. It calls
the executor's actual host validator with empty input, finite IEEE-754 boundaries,
signed infinities and quiet/signaling NaNs at first, interior and tail positions.
The bulk validator refuses nonfinite input after scanning the bounded array,
before consuming the values. This check does not exercise GPU merging or failure
publication; retain the GPU fixture and source proof for their separate coverage.

The source proof requires a native full packed-3DGS/FPBO checkpoint with active
PPISP and RGB PPISP bilagrid, raw Avg density accumulation and one RGB/mask
camera pass; `FRESH` must not exist. `--input-index INDEX` is optional: it fixes
one source training input for diagnosis, not a production sampling policy.
Omit it to use the native sampling policy through the quiescent diagnostic
sampler; this does not exercise ordinary asynchronous sampling.

The following is the **historical pre-compatibility admission boundary**, not a
claim that authorized support has passed validation. These commands applied only
to a source whose saved config was already admitted for strips.
Before compatibility, `ImageStripExecutor` refused, before any copy or dispatch, a
perceptual loss other than `ssim` (so the newer default `ssim_blur_tolerant`,
S-CIELAB and FLIP), edge-aware/NMS/S-CIELAB/FLIP densification maps, learned
densification scores, luminance normalization, non-float32 images
(`quantization_level` other than 0, uint8/float16 ground truth), learned-score
rendering, max-weight dead tracking (`dead_criterion` `max_weight`/`either`
while relocation tracks it: `use_revised_densification`, `refine_every>0`,
before the refine stop), and an engaged fused appearance chain; the proof's
producer diagnostic also refuses non-float32 renders. Admission of a legacy
source is conditional: a pre-merge saved config that omits `perceptual_loss` or
`dead_criterion`, or relied on the old `quantization_level=1` default, now
resolves to `ssim_blur_tolerant` and float16 stage images (refused at
`check_config`) and to `dead_criterion=either` (refused at the first strip step
whenever max-weight tracking is active). Only an explicitly `ssim`,
`quantization_level=0` source with no fused appearance and no active max-weight
tracking is admitted. Nothing edits the saved
config or disables those native lanes to make a source fit, and
`image-strip-source-proof`/`image-strip-source-run` take no perceptual-loss
override. Comparing against the latest feature set needs a fresh matched native
control and a revalidated source/config identity for the selected features:
new default semantics must be accounted for and re-identified explicitly, a
source checkpoint may be adapted to canonical native form, and the original
full step-10000 source stays preserved -- this does not mean training a
replacement checkpoint. The upstream merge adds no source-proof or quality
claim.

The proof compares same-prepared-input native repeats with actual two-device
strip gradients/losses using declared numerical gates, not canonical optimizer
byte equality. Its input and numerical gates run before the single authority
update and abort on failure; it does not substitute reference gradients.
The proof also injects a pre-fetch decode exception, checks unchanged state,
saves a source-step checkpoint, and retries in the same worker session.
In the dual-device update the worker first returns its prepared GT RGB/mask rows
`[gt_begin,H)` (`gt_begin = max(cut - halo, 0)`, halo rows included) through the
slot-0 input audit, once per update at the join and before gradient merge. They
must be byte-exact to the authority's native full-image preparation, copied
before the executor fork and scoped by the actual strip context; mask bytes are
compared unnormalized. The worker's zeroed prefix `[0,gt_begin)` is not part of
this audit. Actual worker-owned RGB and last-intersection IDs are then compared
byte-exact with both full native replays before the update. These audit payloads
are absent from ordinary training. No numerical threshold changed.

The restored row and camera ingestion fixtures initially constructed current
native defaults and refused the merged admission checks before copy/dispatch:
blur-tolerant SSIM and compact stage/GT storage were not admitted. The authorized
compatibility change must exercise those defaults through native typed ingestion
and matching native-byte audits, not rewrite them to bypass guards. Their existing
case lists and acceptance fields remain binding, but no new passing fixture run
is claimed here. Merely selecting `quantization_level=0` would not make native
uint8 GT float32.

`image-strip-ingestion-fixture` reuses the camera-parallel ingestion fixture's
synthetic datasets, real sampler and executor/worker path on one-camera steps
(64x192 images, interior cut 128, so the halo and a nonempty prefix are
exercised). It runs the nine one-post-camera cases: `u8_nomask`, `u8_mask`,
`u8_mask_flip_boundary`, `u8_partial_mask_synth_white` (mask file on view 0
only), `u16_mask`, `u8_image_color`, `u16_image_color_mask`, `u8_redistort_mask`
and `u16_redistort_image_color` (K 1 re-distort). The two-face K 2 fisheye case
is outside the pre-existing one-post-camera row scope and is not claimed for
rows. Each case runs two ordinarily sampled updates that must sample distinct
views (the partial-mask case must reach a synthesized mask), dispatch, join and
deliver one input audit each. Acceptance: one `image_strip_ingestion_case` row
per case with `accepted: true`; every `image_strip_input_audit` row with zero
`rgb_different_bytes` and `mask_different_bytes`; and a final
`image_strip_ingestion_result` with `accepted: true` and
`row_two_face_k2_claimed: false`.

The two row fault proofs reuse the camera-parallel worker-loss logic (see that
section) on one fixed row input: `image-strip-source-failure-proof` terminates
only the owned worker after the fork and before the join;
`image-strip-source-idle-failure-proof` terminates it between updates. Both
require typed worker loss, no successful join, unchanged canonical state,
refused session/direct publication (also after teardown) and a refused next
update. They are not recovery qualification.

For matched short fixed-input continuations and decoded checkpoint diagnostics:

```bat
build_vulkan\g1_native_proof.exe image-strip-source-run --resume SOURCE --device uuid:A --output FRESH_RUN --updates 20 --input-index INDEX --worker-device uuid:B
build_vulkan\g1_native_proof.exe checkpoint-update-compare --source SOURCE --reference NATIVE --actual STRIP --native-repeat NATIVE_REPEAT --output FRESH_REPORT
```

Omit `--worker-device` for native controls; keep staged PPISP, source, input and
update count identical. The run uses `TrainerSession::train`, disables periodic
saves, retains the source horizon and writes one final full checkpoint. Its
fixed input does not exercise ordinary sampling. The CPU-only comparator
decodes native values/moments/bounds/clocks and enabled appearance state,
reports update-relative errors and native-repeat noise, and separates inactive
mean sentinels from unexpected nonfinite values. Its topology cohorts are
descriptive, not proven stable identities, and it supplies no acceptance gate.
It shares resume's config selection: checkpoint-local `config.json` wins, with
run-level fallback. A standalone full checkpoint needs no parent config.
`checkpoint_resolution_test` covers local precedence, fallback and missing config;
the comparator still rejects missing or duplicate `num_iterations` in raw JSON.


For completion-aligned fixed-input timing, add `--completion-blocks` and use
exactly `--updates 32`. The runner drains all authority streams through
`backend::device_synchronize()` after updates 8, 20 and 32. The strip executor
has already acknowledged worker results before the synchronous step callback.
Updates 9–20 and 21–32 retain asynchronous scheduling inside each block;
each block includes its ending drain. The continuous 9–32 interval also includes
boundary bookkeeping. Setup and final checkpoint saving are excluded.

`image_strip_completion_blocks` records block/drain durations and the continuous
interval. Legacy `step_wall_s` remains a separate host measurement. Callback
JSONL/stdout follows each timing stamp: update-8 output falls in the first block,
update-20 output in the second, and update-32 output is excluded. Missing or
invalid block timing refuses run acceptance. Without the flag, no boundary
drains are added. Neither mode certifies multi-update numerical equivalence.

Each `image_strip_run_step` also records actual-step `macro_log2`, projected splat
and intersection counts, with `counts_valid`. These read host metadata without
new fences or tuner changes; `macro_log2` is the completed forward's policy, not
the tuner's next choice. Compare these records across timing controls.

The bounded timing/publication smoke uses one device and no training dataset:

```bat
build_vulkan\g1_native_proof.exe completion-block-smoke --device uuid:A --output FRESH_SMOKE
```

It uses 1 KiB device and 2 KiB pinned host buffers, three asynchronous
write/readback operations and the same boundary helper. It verifies final
buffer contents after the drain and refuses timing publication for incomplete,
skipped-counter and injected-failure cases. This is not numerical, ordinary
`TrainerSession`, worker-lifecycle or recovery qualification.

Historical pre-merge result: on 2026-10-21 `image-strip-source-proof` (before the
input audit above) passed (exit 0) on two
RTX 3060 Vulkan devices (driver 617.14) with staged PPISP, source step 10000,
horizon 30000 and input 847 at 2880x2880. One authority update completed; both
roles' owned RGB and last IDs were byte-exact against both native references.
Active appearance was finite, and native-repeat and dual-GPU gradient gates
passed unchanged. This is one-update numerical evidence, not full-native-update
parity, endpoint/quality, ordinary-async, lifecycle or performance qualification.

Neither these commands nor implementation availability imply a passed source
proof, runtime qualification, quality/recovery proof or a performance win.
See the [investigation and evidence limits](notes/multi-gpu-image-strip-investigation.md)
and [runtime scope](../src/backend/vulkan/README.md#experimental-same-view-image-strips).

### Experimental full-image RGB-grid VJP

This opt-in Windows Vulkan branch sends only the RGB-grid parameter VJP to a
persistent worker; the authority retains every optimizer, regularizer, topology
change and checkpoint. Native remains default. Use distinct usable devices;
NVIDIA Vulkan requires explicit authorization and CUDA remains forbidden.
These are correctness/fault checks, not a timing screen or full suite:

```bat
setlocal
set "SS_PPISP_REDUCTION=staged"
set "SS_BILAGRID_BWD=off"
set "SS_RGB_GRID_VJP_WORKER_DEVICE=uuid:B"
set "SS_VK_VALIDATION=1"
build_vulkan\g1_native_proof.exe rgb-grid-vjp-check --device uuid:A
build_vulkan\g1_native_proof.exe rgb-grid-vjp-check --device uuid:B
build_vulkan\g1_native_proof.exe rgb-grid-source-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output FRESH_PROOF --input-index INDEX
build_vulkan\g1_native_proof.exe rgb-grid-source-failure-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output FRESH_FAULT --input-index INDEX
endlocal
```

Keep the matching `spirula.exe` beside `g1_native_proof.exe`: the proof host
launches that companion for `worker --rgb-grid-vjp`, not another proof host.
Outputs must be new; preserve the full source checkpoint/config and dataset.
Clear inherited strip/B1/B2/debug overrides, including deprecated aliases.
`SS_BILAGRID_BWD=off` explicitly selects the admitted native v1 seam. The proof
modes also enforce it; do not use that setting to handicap a future native timing
control. The runtime refuses unsupported lanes or a missing independent queue.
The RGB/cotangent IPC snapshots require actual float32 storage: the executor
checks the pre-grid tensor's format before any raw readout. Native `PixelPtr`
support for float16 does not make it an admitted wire format. The independent
RGB-grid transport stays at protocol 1 with no training-config serialization.
Source admission additionally requires `quantization_level=1` with an
already-positive `color_shift_reg_weight`, which naturally leaves pre-grid
storage float32 (`appearance.allow=false`). A float32 post-grid buffer from
PPISP-after-grid alone is insufficient. Native fusion is not disabled: the
bilagrid hook still runs while only duplicate PPISP work is skipped.
The worker selector must be an explicit `uuid:...`. Do not change a protected
source's config or add default/fusion overrides to make these commands run;
the current defaults may correctly refuse. The generated kernel fixture is
separate from this conditional source admission.

`rgb-grid-vjp-check` runs real q16 native full/grid-only/RGB-only kernels on an
irregular image and compacted nonzero camera slice. It checks exact RGB results
including aliasing, raw grid gradients, zero/finite controls, snapshot-before-
overwrite, readout refusal/reuse and background waiting while main work enqueues.
It does not prove hardware copy/compute overlap.

The generated readout-only smoke needs one selected device and no worker:

```bat
setlocal
set "SS_VK_DEVICE=uuid:SELECTED_DEVICE"
set "SS_RGB_GRID_VJP_WORKER_DEVICE=uuid:SELECTED_DEVICE"
build_vulkan\vk_runtime_smoke.exe --branch-readout
endlocal
```

Here the second variable only requests the independent copy queue before
context creation; it does not launch a worker. Run separately on each selected
device. The smoke snapshots 4099 finite dyadic float32 values A, completes a
main-stream overwrite with B, then requires the private wait to return exact A;
reuse must return exact B. A missing independent queue fails. Requested buffer
storage is 65,584 bytes plus Vulkan alignment/runtime pools, with 32,792 bytes
of CPU arrays. This checks actual readout completion and reuse, not timing or
hardware copy/compute overlap.

The source proof uses one warm and two measured native pre-update replays, the
unchanged native-repeat/gradient/appearance gates, and one authoritative update.
All full authority RGB/last IDs must match both native references. Its JSONL
records input/source/config identity, gates, active appearance and a qualified
finite scan of canonical float fields/codec bounds. Only all-three-NaN inactive
mean rows are exempt; packed values are not decoded. The worker renders no
pixels, so the old two-role pixel-ownership audit does not apply. Appearance
before/after observations are not native update parity.

The fault mode terminates only its owned worker after forward staging and before
backward. It requires typed worker loss, unchanged canonical parameters/moments/
clocks/appearance, no join/update, a poisoned session and refused session/direct
checkpoint publication. Direct publication must remain refused after session/
executor teardown until `engine_reset()`. Scratch may be dirty; this is not full
serialized-state preservation or recovery certification.

Historical pre-merge result: on 2026-10-22 both RTX 3060 fixtures passed. The
protected-source proof passed
10000→10001 with input 847 at 2880² and horizon 30000; the worker-loss proof also
passed, including post-teardown checkpoint refusal. No unexpected canonical
float nonfinites or Vulkan validation diagnostics were observed. See the
[execution result and limits](notes/multi-gpu-training-execution-plan.md#rgb-grid-parameter-vjp).
No ordinary-sampler, endpoint/quality or performance qualification is implied.

For a separately approved timing screen, use the existing fixed-input source
runner, not the one-update proof mode:

```bat
setlocal
set "SS_PPISP_REDUCTION=staged"
set "SS_RGB_GRID_VJP_WORKER_DEVICE="
set "SS_IMAGE_STRIP_WORKER_DEVICE="
set "SS_BILAGRID_BWD=auto"
build_vulkan\g1_native_proof.exe image-strip-source-run --resume SOURCE --device uuid:A --output FRESH_AUTO --updates 32 --input-index INDEX --completion-blocks
set "SS_BILAGRID_BWD=off"
build_vulkan\g1_native_proof.exe image-strip-source-run --resume SOURCE --device uuid:A --output FRESH_FIXED --updates 32 --input-index INDEX --completion-blocks
build_vulkan\g1_native_proof.exe image-strip-source-run --resume SOURCE --device uuid:A --output FRESH_BRANCH --updates 32 --input-index INDEX --completion-blocks --rgb-grid-worker-device uuid:B
endlocal
```

Clear inherited worker/debug overrides and deprecated aliases before these
commands; profiling and validation must follow the approved measurement policy.
The runner refuses inherited worker selectors: use the explicit RGB-grid flag,
not `--worker-device`, which still selects image strips. JSONL records the arm,
backward policy, UUIDs and actually active executor hooks. The CPU-only
`source-run-arm-check` exercises selector conflicts and activation admission.

Each arm starts from the same protected source. Updates 1–8 warm up; completed
wall blocks cover 9–20 and 21–32. Authority completion drains include the branch
result upload and optimizer work; worker results are published after worker D2H
completion and joined before optimizers. Native `auto` continues policy
exploration during this short screen: eight warmup updates do not establish its
fastest tile or steady state. Native `off` is the matching fixed-v1 mechanism
control, not automatically the best native policy. These commands do not
authorize retries, a sweep, further runs or a speedup/quality claim.

Historical pre-merge timing: on 2026-10-22 one approved screen ran native-auto,
native-off and RGB-grid arms in that order on two RTX 3060 devices. The branch
completed updates 9–20 and 21–32
at 356.7 and 386.1 ms/update, versus 212.3 and 217.9 ms for fixed-v1 native and
213.1 and 220.0 ms for shipping auto. It failed the declared criterion and is
parked; see the
[timing execution and limits](notes/multi-gpu-training-execution-plan.md#bounded-timing-execution--2026-10-22-utc).

### Experimental camera-parallel batch 2

This opt-in Windows Vulkan mode runs a native two-camera FPBO batch
(`train_batch_size` 2, `split_batch` off). The authority projects, intersects and
sorts both cameras, renders/losses/backpropagates only camera 0 and keeps the
whole FPBO, optimizer, densify and checkpoint state. A persistent worker receives
camera 1's intersections, intrinsics and appearance parameters, the full batch's
projected screen rows and Gaussian IDs, and the authority-selected decoded batch's
native RGB bytes (uint8 or uint16), processed mask and ingestion metadata. It runs
the same native `set_training_data`/`set_training_data_warped` and image-side
color conversion itself; the authority still prepares both images. It then runs
camera 1's full-image raster forward, appearance forward, loss, VJPs and raster
backward, returning a full-length screen-gradient buffer, density statistics and
appearance gradients.
The authority joins those results before FPBO. The objective must match native batch 2: loss
normalization is global over both images and FPBO covers both cameras. Native
remains default; CUDA is forbidden and NVIDIA Vulkan needs explicit authorization.

Admission (the session refuses otherwise): Windows Vulkan, packed 3DGS, two-camera
steps with one face pass (two inputs, including the K 1 re-distort lane, or one
input split into two equal faces), uint8/uint16 RGB on warp lanes, resolved
`split_batch` off and fused projection-backward
optimizer on, RGB/mask-only input, no background model, equal camera sizes, PPISP
and a q16 RGB grid as the strip mode allows them. It is mutually exclusive with
`SS_IMAGE_STRIP_WORKER_DEVICE`, `SS_RGB_GRID_VJP_WORKER_DEVICE`, B1/B2 and
ordered raster. Enable it with `SS_CAMERA_PARALLEL_WORKER_DEVICE=uuid:B`; the
runner and proofs set it from their flags and refuse an inherited value.

Run these only on two idle devices, from a cmd.exe prompt with every strip,
RGB-grid, B1/B2 and debug override cleared. Keep the matching `spirula.exe`
beside `g1_native_proof.exe` (the worker host); every output directory must be new.
Use the original source checkpoint and dataset. The two-camera batch is an explicit
config override (`max_batch_per_epoch` chosen so the sampler's nominal batch is two
images; an epoch tail can still be a single-image step, which the authority runs alone,
`split_batch` false, plus `steps_per_save` 0 in runs) recorded in the JSONL
`only_config_override`; the source config hash is recorded separately from the
override. Resumed configs written by these runs carry the override, so resume the
original SOURCE, not a camera-parallel output, for further comparisons.
`--input-index` and `--input-index-2` fix the two training cameras (distinct, same
resolution); they are a diagnostic input, not a sampling policy.
The CPU-only `camera-parallel-input-select --resume SOURCE --anchor-index I` loads
the resumed config and dataset (no device) and prints the anchor's and the first
same-size candidates' dataset index, image file, size and SHA-256. It selects the
smallest training index other than `I` with identical width, height, mask
presence and different image bytes. Dataset image index equals the DataManager
fetch index, so no camera IDs are guessed. Run JSONL records `fetched_batch_count`
and `fetched_inputs` (index, file, size, SHA-256) for the batch actually fetched.

```bat
setlocal
set "SS_PPISP_REDUCTION=staged"
set "SS_IMAGE_STRIP_WORKER_DEVICE="
set "SS_RGB_GRID_VJP_WORKER_DEVICE="
set "SS_CAMERA_PARALLEL_WORKER_DEVICE="
build_vulkan\g1_native_proof.exe source-run-arm-check
build_vulkan\g1_native_proof.exe camera-parallel-ingestion-fixture --device uuid:A --worker-device uuid:B --output FRESH_INGEST
build_vulkan\g1_native_proof.exe camera-parallel-source-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output FRESH_PROOF --input-index I --input-index-2 J
build_vulkan\g1_native_proof.exe camera-parallel-source-failure-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output FRESH_FAULT --input-index I --input-index-2 J
build_vulkan\g1_native_proof.exe camera-parallel-source-idle-failure-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output FRESH_IDLE_FAULT --input-index I --input-index-2 J
build_vulkan\g1_native_proof.exe image-strip-source-run --resume SOURCE --device uuid:A --output FRESH_NATIVE2 --updates 32 --input-index I --input-index-2 J --completion-blocks
build_vulkan\g1_native_proof.exe image-strip-source-run --resume SOURCE --device uuid:A --output FRESH_CAMERA --updates 32 --input-index I --input-index-2 J --completion-blocks --camera-parallel-worker-device uuid:B
endlocal
```

`source-run-arm-check` is CPU-only and covers the new arm, selector conflicts,
the second-input rule and activation admission. `FRESH_NATIVE2` is the native
batch-2 single-device control (arm `native`, `batch` 2, backward policy
unchanged); `FRESH_CAMERA` is arm `camera_parallel`. Both keep the existing
completion-block policy (8 warmup updates, blocks 9–20 and 21–32), exactly 32
updates, and the source horizon. Astra's prototype target is under 300 ms per
two-image update. The earlier 488 ms batch-two and 315 ms batch-one numbers came
from ordinary-sampler 50-update probes, not this completed-block fixed-input
control. Only a fresh matched comparison supports a performance statement.

The source proof makes one authoritative update from the resumed source with the
fixed pair. Before it, one warm and two measured native batch-2 replays on the
authority alone form the reference. It requires: the worker's prepared camera-1
GT RGB (float) and mask, returned through the input audit after native ingestion
and image-side color, byte-exact to the authority's own preparation of the same
batch captured at the fork before its camera-0 view slice (not post-appearance
RGB); authority camera-0 RGB and
last-intersection IDs, and worker camera-1 RGB and IDs as returned, byte-exact to
both native replays, all captured after appearance at the join; worker IDs are
restored from camera-1-local to batch indices, keeping native empty pixels at 0;
the unchanged gradient gates (appearance maxabs ≤ 1e-6 and
relRMS ≤ 1e-3; raster maxabs ≤ 1e-4 + 1e-4·L2 and relRMS ≤ 5e-4) on the joined
screen gradients, density numerator/denominator and appearance gradients, and the
appearance gate on the current update's device loss vector and SSIM scalar; the
native-repeat gate; unchanged prepared inputs; and the finite scan of canonical
float fields used by the RGB-grid proof. Both loss buffers are read after the
cross-camera raw-loss/SSIM collective, so they cover both images. The returned
loss scalar is not compared: it is the one-update-behind asynchronous readout.
The worker's input and RGB/ID returns exist only when the proof installs its
audit hooks; without them the frame carries neither region nor readback.

The current camera-ingestion command has the same expected admission refusal
under unchanged native defaults described for the row fixture above. Historical
ingestion passes below do not establish support for the merged default formats.

`camera-parallel-ingestion-fixture` is a synthetic operator fixture, separate
from the source proof and from timing: it is not source, quality or speed
qualification. For each case it writes a tiny PPM/PGM dataset under
`FRESH_INGEST\CASE\dataset`, starts a fresh session (no checkpoint, default
30000 horizon, batch-2 sampler override (admission counts inputs),
`split_batch` off) and runs two ordinary asynchronously sampled managed updates
through the real sampler, camera executor, worker and
its native ingestion. Every update must dispatch, join and deliver one input
audit, and the worker's camera-1 GT RGB/mask must be byte-exact to the
authority's own preparation. Each fork also checks the declared lane in the
decoded batch: file dtype, mask presence and lane shape. Cases (`--case NAME`
runs one; default all): `u8_nomask`, `u8_mask`,
`u8_mask_flip_boundary` (`flip_mask`, boundary offset 0.05),
`u8_partial_mask_synth_white` (mask files on even views only),
`u16_mask`, `u8_image_color` and `u16_image_color_mask` (input
Rec.2020 linear, splat side unconverted), `u8_redistort_mask` and
`u16_redistort_image_color` (sensor skew `b2`, re-distort lane: two inputs, K 1),
and `u8_fisheye_two_face_fov_mask` (`warp_to_pinhole`, three fisheye inputs of
distinct widths, so each forms its own group and every step is one input planned
as two equal faces; synthesized FOV mask). A case whose dataset does not
reach its declared lane fails instead of passing on another lane. Acceptance:
one `camera_parallel_ingestion_case` row per case with `accepted: true`, two
`dispatched_forks`, `joins` and `input_audits`; every
`camera_parallel_input_audit` row with zero `rgb_different_bytes` and
`mask_different_bytes`; and a final `camera_parallel_ingestion_result` with
`accepted: true`.

The fault proof terminates only the owned worker after the fork and before the
join. It requires typed worker loss, no successful join, unchanged canonical
parameters/moments/clocks/appearance, a poisoned session and refused session and
direct checkpoint publication, including after teardown. Scratch may be dirty.
The idle fault proof terminates the worker between updates instead; it attempts
the direct engine save before the session save, then requires the same typed
loss, refusals, refused next update and post-teardown refusal. Only an exit
after the executor's own clean shutdown request leaves publication admitted.

Not proven by these modes: multi-update numerical equivalence, ordinary
asynchronous sampling on the source (the ingestion fixture samples ordinarily, but
only on synthetic data), quality or endpoint recovery, worker lifecycle beyond the
fault proof, or any speedup. Neither the commands nor the implementation imply a
passed proof or a performance win.

Historical pre-merge results: the 2026-10-22 autonomous trials separately
exercised real-source ordinary CLI STOP/resume for both cuts (full steps
10000→10003→10007), all ingestion cases,
source/cross-cut proofs and dispatched/idle worker-loss refusals. The row
four-update CPU comparison decoded 28 persistent arrays with zero unexpected
nonfinites; it did not establish endpoint equivalence. Three alternating timing
pairs per cut then failed the prospective speedup gate: raw camera was 13–27%
slower than native batch two; raw row was 9.87% slower, 3.09% faster and 7.56%
slower than native batch one. Native remains default. Tables, separate quality
screen and scope limits are in the
[execution results](notes/multi-gpu-training-execution-plan.md#raw-ingestion-validation-results).

### Bounded native two-owner group validation

Use two distinct supported non-NVIDIA Vulkan UUIDs, a native full source
checkpoint, its validated two-owner view manifest and a new group directory:

```bat
build_vulkan\spirula.exe train-blocks --resume SOURCE --views MANIFEST --devices uuid:A,uuid:B --output NEW_GROUP --updates 4
build_vulkan\spirula.exe train-blocks --resume SOURCE --views MANIFEST --devices uuid:A,uuid:B --output NEW_FULL_GROUP --updates 4 --view-policy full
build_vulkan\spirula.exe train-blocks --resume-group GROUP
```

`--updates` is per owner and preserves the original optimizer horizon.
Resume uses immutable `group.json` and the validated latest full checkpoint
for each owner; it accepts no input overrides. While the first process is
running, send newline-terminated machine commands through redirected/piped
stdin (not interactive console input): `STOP` requests groupwide cooperative
save; `STOP 0` or `STOP 1` requests only that active owner's cooperative save,
after which terminal/refresh-abort handling stops the sibling. Missing or
terminal owner targets are ignored. Only these exact strings and `CANCEL`
are recognized, with either LF or CRLF; other strings are ignored.
`CANCEL` forces existing job cancellation; it is not cooperative save.
Then run `train-blocks --resume-group GROUP` for an incomplete group, without
policy or other overrides. Owners may stop at different steps. Run an
uninterrupted group separately to compare the owner image/face/pixel schedule
with STOP/resume.

Exit **0** and `B1_GROUP outcome=complete` mean both owners reached the bound
target and the native-readback merged PLY/completion binding was published.
`complete.json` binds the group manifest, owner checkpoints and merged PLY hash;
attempt directories retain owner outputs and scheduler records. Cooperative
incomplete exit **42** has no completion record; failure/refusal exit **2**
is not success. A foreign completion record must never be overwritten or
trusted as this invocation's result. Ordinary native `train` contract rejection
uses exit **1**. Do not treat merged PLY as globally resumable optimizer state.

The B1 frozen-context hash (`_b1_context_hash`, stored as the contract's
`frozen_context`) now also covers the per-row `eng.visit_counters` state. Owner
checkpoints saved before the upstream merge therefore fail context validation
on `--resume-group` ("B1 frozen context changed in checkpoint"). They are not
corrupt and the archived files are unchanged; read or reproduce them with the
revision that wrote them, since the current build cannot resume them. Ordinary
full native checkpoints without B1 sidecars, such as the step-10000 source,
are unaffected and remain resumable and adaptable.

The real kitchen step-10,000 four-update smoke on two AMD Radeon AI PRO R9700
devices completed to 10,004; STOP at owner steps 10,002/10,001 then native group
resume matched uninterrupted images/faces/pixels. Unowned packed state/bounds,
shared appearance and source-relative per-row clocks were exact. Owned decoded
parameters/moments/SH passed the reused `fpbo_split_parity` 1e-4 screen, **not**
byte identity; raw mixed-unit bound-screen outliers remain diagnostic.
Actual owner termination, duplicate-group/current-and-prior-owner writer
refusal, foreign completion publication refusal and explicit restart were
exercised. Wrong-owner/ordinary owner resume, config/horizon/view changes and
missing sidecars were rejected. Native merged render/eval and mesh-input
readback were exercised, not full meshing or a quality/performance gate.
See the [B2 behavioral evidence and limits](notes/multi-gpu-training-b1-execution.md#supported-device-behavioral-evidence-and-limits);
four-update owner recovery does not prove power-loss durability or arbitrary-long
exact floating trajectories. GPU smokes remain separate from the headless suite.

The [V0–V2 full-policy execution record](notes/multi-gpu-training-b2-view-policy-20261002.md#v0v2-execution-evidence-and-staged-admission)
adds an integrated dev Vulkan build, 17/17 headless checks, explicit AMD CLI 1/1,
backing/invalid-cap and FPBO split passes. Real full-policy four-update and
STOP/resume groups completed; each owner matched the bound all-owned reference's
images/faces/dimensions and 49,355,136 pixels, with exact source/frozen/clocks/
coverage oracles. Headless checks cover full 1,195-ID training coverage, held-out
exclusion, epoch/resumed sampler offsets, strict new versions and mixed merges.
Six native policy/manifest/environment/resume refusals preserved bound outputs.
Both policies require `--views`; new groups default to `partitioned`, while
`--view-policy full` selects all training indices without changing Gaussian masks.
Policy is bound in version-2 group/owner-checkpoint and worker payload schemas;
historical partitioned owners and all-owned references keep their semantics.
Resume and inherited-policy overrides are forbidden. These checks are structural
and sampler evidence, not a new numerical recovery or quality qualification.
Both fresh uninterrupted 10,000-update/owner P/F primary groups passed native
source/config/frozen/clocks/coverage/mask oracles. F's entire owner exposure
sequence equals retained all-owned N. Real mixed-policy `b1_merge` refused with
exit 1/no output; an existing-output sentinel was preserved (not coordinator
exit 2). Current native P/F/N evaluations all exited 0 on 132 named held-out
slots, showing partial full-policy gap reduction, not qualification.
See [matched metrics and identity limits](notes/multi-gpu-training-b2-view-policy-20261002.md#v4--matched-132-view-metrics).
Six bound native render runs exited 0; twelve full-resolution PNGs and two actual
contact sheets were reviewed for worst remaining slots 49/117, showing improvement
with residual error. Selected GT pixel equality is verified only for those two
views, not all 132. [V0–V5 is complete](notes/multi-gpu-training-b2-view-policy-20261002.md#v5--completed-disposition-and-next-decision);
native remains default/B2 experimental and Q/D failures are unchanged.

The [longer qualification](notes/multi-gpu-training-b2-qualification-20261001.md#q0q4-execution-results)
exercised later STOP/killed-owner recovery through step 20,000. Exact accepted
exposure replay, clocks and frozen/unowned state passed, but both owners failed
the unchanged decoded `1e-4` screen. Matched 132-view quality also regressed
against all-owned control. Successful publication is not numerical-equivalence
proof; the earlier four-update result does not qualify these longer histories.
External Vulkan query-process heap usage did not measure worker allocations.

### Experimental live context refresh (bounded A2 gates exercised; qualification pending)

The A2 cadence implementation is **experimental/unqualified**. Historical
17/17 headless checks and tiny two-AMD STOP/kill/resume workflow passed.
The resumed dev Vulkan build, retained-source native installation/refusal
proof and first source-scale group (16 updates/owner, cadence 8, source
10,000 → 10,016, horizon 30,000, two generations, exit 0/merged publication)
also passed; earlier integrated headless CTest passed 17/17 in 8.12 s.
The final current-build rerun after the owner-STOP repair passed **17/17 in
7.99 s with no exclusions**, bound by `A2-final-headless.json`/log.
The [continuation handoff](notes/multi-gpu-training-handoff-20261002.md#resumed-continuation-evidence--2026-10-02)
records exact current evidence and sampled resources alongside the historical
handoff. Both owners' 16 events exactly match each other and retained native
steps 10,000–10,015 in input/face/dimensions/pixels (197,712,576 pixels each).
This retained-prefix comparison is not contemporary timing/variability evidence
or full-horizon coverage proof.
Actual-source partial-install/transfer faults and resume, mixed-generation/pair
and no-replace refusals, independent owner-0 STOP before commit and owner-1 STOP
after commit, native eval and mesh-input consumers are now exercised.
The partial-install fault killed the exact attempt-owned process tree after one
owner's installation/local-commit acknowledgement while its peer was suspended,
before paired commit; it was **not** a native crash between install and local commit.
The one-byte-truncated transfer was refused, then resumed from original source.
Both STOP runs exited 42; owner-0's first resume exposed normal terminal `Stopped`
being mistaken for explicit STOP. `B1Group.cpp` now binds that decision to the
exact requested owner job; repaired owner-0 publication and fresh owner-1 resume
exited 0. All four final pairs have exact coherent render state, source-exact
unowned optimizer/shared state, exact clocks and complete 1,000,000-row stable-ID
coverage. Native eval scored 132 held-out views from original source (not treatment
quality); native mesh-input parsed the refreshed merged PLY (not full meshing).
New raw data was archived losslessly and native readback verified before removal;
retain `.compact.zip` files with their records and baseline/original-source dependencies.
Final application SHA-256 is
`c66ccb8088b46e3e08f592d6b08068fb0c9ca8942b07bd26f70783fc86708963`;
earlier consumer/headless records retain their own binary identities.
Cadence **1,000** is frozen before either A3 arm based on 21.3–21.94 s source
barriers: ten generations for source 10,000 → 20,000, horizon 30,000.
This is a predeclared diagnostic choice, not a winner; primary timing/quality
are unobserved. A3's fresh matched arms and A4–A6 remain required.
These bounded checks do not supersede historical B2/Q/D/V results, repair the
failed longer decoded `1e-4` recovery screen or establish a quality/performance
winner. Native remains the practical default.

On a supported non-NVIDIA Vulkan device, the explicit native proof command is:

```bat
build_vulkan\g1_native_proof.exe --b1-refresh-check uuid:YOUR_DEVICE_UUID
```

This proof uses 576 native rows (64-row codec tail and one inactive row), checks
exact installation of peer native render fields and SH codes/bounds, and checks
owned/non-render saved-state identity. It exercises stale boundary, changed hash,
wrong parent-commit and truncated-payload refusals. It uses proof-scoped ordered
raster; it does not prove the ordinary trainer's full-view sequence, two-worker
barrier, publication/rolling retention, long numerical recovery or quality.
The command is implemented in
[`g1_native_proof.cpp`](../src/backend/tests/engine/g1_native_proof.cpp); it is
not an automatically registered headless test.

For raw installation/refusal coverage on an original native optimizer source,
use a symbolic checkpoint path and canonical device selector:

```bat
build_vulkan\g1_native_proof.exe --b1-refresh-source-check --resume CHECKPOINT --device uuid:A
```

The retained source check passed with 1,000,000 rows, 3,907 codec blocks, a
64-row tail, 7,150 inactive rows (3,581 peer-inactive) and 1,195 training
indices, advancing only a synthetic boundary from 10,000 to 10,001 while
preserving the native 30,000 horizon. It checks exact peer-owned/non-render/
padding identity and full saved-state/committed-context preservation on
refusal. It performs **zero optimizer updates and no synthetic re-render**:
this is a raw installation discriminator, not trained-trajectory, quality,
long-recovery or primary cadence evidence. The tiny fixture still passed;
neither proof replaces actual group fault/event/consumer qualification.

Exercise the actual persistent two-worker path separately with a native full
source and its validated two-owner view manifest:

```bat
build_vulkan\spirula.exe train-blocks --resume SOURCE --views MANIFEST --devices uuid:A,uuid:B --output NEW_REFRESH_GROUP --updates 8 --view-policy full --refresh-cadence 2
build_vulkan\spirula.exe train-blocks --resume-group NEW_REFRESH_GROUP
```

Cadence must be a positive integer, no larger than 2,147,483,647, and divide
the per-owner `--updates`; explicit full policy is required. Boundaries are
relative to the original source step and retain its optimizer horizon.
Use two distinct supported non-NVIDIA Vulkan UUIDs and a new directory.
Omitting cadence preserves the existing frozen-context mode; cadence opts
into immutable version-3 group/owner contracts. Resume accepts no overrides.
Only peer render context is installed; owned optimizer state, moments/clocks,
topology and shared appearance stay authoritative.

For STOP/resume and killed-owner checks, compare with a separate uninterrupted
group. Unlike no-cadence independent latest-owner recovery, cadence resume must
select the **same published generation for both owners** using the validated
`refresh-commits` lineage and checkpoint/payload hashes. In-flight or separately
newer checkpoints are not recovery authority; uncommitted updates may be
discarded. Without a published pair both owners resume from the original source.
Check publication only after both installed checkpoints validate, exact peer
readback/owned-state identity, unchanged full-view image/face/pixel events,
tail/inactive-row coverage, stop/failure at each barrier phase, mixed/stale/
partial pair refusal and no-replace completion. Successful publication alone
does not prove floating trajectory equivalence; keep the existing decoded screen.
Merged PLY is never globally resumable optimizer state.

Rolling retention removes older committed checkpoint/payload pairs only after a
newer pair validates, retaining the source, latest pair, compact commit/install
lineage and scheduler evidence. Check those boundaries and budget concurrent
old/new pairs, payloads and native save staging. After validating recovery
authority, resume sweeps abandoned prior-attempt native staging, uncommitted
checkpoints and payloads inside scheduler-recorded owned attempts, refusing
symlinks/reparse paths/foreign hardlinks and retaining the checkpoint pair and
compact evidence. Existing device-backing admission still applies; fresh sampled host,
new-output and free-space admission is required, not inferred from retention.
See [source-backed usage and scope](notes/multi-gpu-training-b1-execution.md#opt-in-live-context-refresh-experimental-validation-pending)
and the [A0–A6 resource/qualification contract](notes/multi-gpu-training-plan.md#autonomous-execution-and-completion).
No NVIDIA/CUDA, remote-worker, GUI, quality or long-recovery support is added.

### Worker backing admission and bounded causal diagnostics

On a supported non-NVIDIA device, run:

```bat
set SS_VK_DEVICE=uuid:YOUR_DEVICE_UUID
build_vulkan\vk_runtime_smoke.exe --backing-cap
build_vulkan\vk_runtime_smoke.exe --invalid-backing-cap
```

The cap check exercises actual device/pinned/staging/params allocations,
pre-allocation refusal, concurrent reservations, overlap and free/reuse.
Invalid configuration must fail cleanly through shutdown. B1 workers bind at
most 24 GiB; direct training opts in with
`SS_WORKER_DEVICE_LIMIT_BYTES=25769803776`. The conservative reservation
high-water counts backing once; it is not a physical VRAM peak.
See the [runtime accounting contract](../src/backend/vulkan/README.md#memory-model).

`SS_B2_CAUSAL_STEP` enables the existing trainer's bounded diagnostic on a fresh
original-source marked-owner run (`SS_B1_OWNER=0` or `1`, source and validated
views bound through `SS_B1_SOURCE`/`SS_B1_VIEWS`). Ordinary runs leave it unset.
The diagnostic independently snapshots engine and sampler state before saving,
verifies each reset, and compares A/B/C1/C2 at immediate/1/8/64 updates:
three no-save arms and one native save/load arm. The full original horizon,
owner mask, unordered raster and shared appearance remain bound.

`SS_B2_CAUSAL_SELF_CHECK=1` additionally mutates real device state and a host
counter, requires both equality checks to reject them, and verifies independent
restoration. The actual-source step-10,001 smoke exercised that check and all
four 64-update arms. `engine_diagnostic_compare_test` covers immediate logical
changes, nonfinite codec bounds, post-update tolerance and padding classification.

Probe exit 42 and `diagnostic_complete.completed=true` mean the finite diagnostic
completed, not that numerical recovery passed or a group completed. Numerical
differences remain in `comparison.jsonl`; the saved checkpoint is the pre-save
boundary S. Synchronous native decoding and A's replayed timing inputs control
input/settings confounds; in-process reload does not prove all process-restart
state. The [causal execution record](notes/multi-gpu-training-b2-causal-20261001.md)
retains late-state results and their limits separately from the original Q failure.

The late original-owner step-15,040/15,002 probes completed all four arms with
exact immediate save/load and matching input/reset/clock/frozen invariants.
At 64 updates, save/load and both no-save repeats failed the unchanged screen;
earlier crossings were asymmetric. This demonstrates bounded native no-save
variability, not repaired long-Q recovery or a unique internal numerical cause.
Fresh all-owned source-to-20,000 validation committed 10,000 updates under the
original 30,000 horizon, and all three current-binary 132-view evaluations ran.
Equal-row B2 quality loss persists. The finite D0–D5 disposition is native
default / B2 experimental, with original Q failures and historical timings intact.

## SfM bundle-adjustment regressions

After the Vulkan build, run the CPU oracle and the dedicated production GPU
behavior test separately from the compute-free `headless` label:

```bash
./build_vulkan/sfm_ba_cpu_test
./build_vulkan/sfm_bounded_schur_test --device uuid:<DF-capable-physical-GPU-UUID>
```

On Windows use the corresponding `.exe` files. The bounded-Schur test needs a
DF-enabled SfM shader build: the default `SS_SFM_REALS` is `float;double`, so
configure with `-DSS_SFM_REALS="float;double;df"` (an existing cache that
already lists `df` stays valid; the DF variants build at `-O0` with
NoContraction, see [build.md](build.md#sfm-double-float-shader-precision)).
It requires an explicit ordinal or UUID for a physical discrete/integrated GPU with DF64 support (NVIDIA Vulkan included; CUDA is not used); it refuses
software devices and CPU fallback. The test exercises the actual
`BundleSolver` DenseObs path with the submit budget pinned to 1 µs
(`SS_SUBMIT_BUDGET_MS=0.001`, set by the test) and, after each fenced
assembly, solve and retry, requires that the last `schur_obs` launch was issued
as more than one range with a nonzero `Push.u4` base and a partial final
workgroup (`BundleSolver::lastSchurObsLaunch()`); fixtures cover
camera/intrinsics/rig column tiers, rejected-step restoration followed by
acceptance, and cold/reused solver parity against the CPU oracle.

`sfm_ba_cpu_test` checks every zero-rotation Jacobian column, including frame
and rig-member rotations; it does not skip the singular columns. CPU success
alone is not GPU coverage. Both checks are numerical/behavioral gates, not
full reconstruction, quality, performance or watchdog-causality qualification.
See [BA dispatch and precision policy](../src/sfm/ba/README.md).

## 1. Native numerical tests and historical cross-backend results

`src/backend/tests/*.cpp` — tools covering projection (fwd, bwd,
quant-grad), rasterization bwd, tile intersect, warp, FPBO, optimizer (general
+ geometry), densify, per-pixel train, PPISP, bilagrid, multi-scale loss, the
fused appearance chain and float16 / uint8 images (`appearance_parity check`
holds the fused chain to the per-stage kernels, and `pixel_format_parity`
holds every compact-format reader and writer to float32;
`mask_loss_semantics`, `reg_loss_underflow` and `fpbo_split_parity` are
self-checking rather than dump-then-compare: the first pins what an image mask
means in the loss, in both mask modes and with none; the second sweeps log
scales past every exp(scales) underflow threshold, down to -inf, and fails if
the per-splat regularizers hand the optimizer a NaN or push a splat below
kMinLogScale; the third steps FPBO and the non-fused optimizer path from the
same state and fails if they disagree, which is how the two update laws for
linear splat colour are held together),
meshing (activation, LBVH, occupancy/bisection/color, moment raster, the
per-camera samplers and the visibility cull), plus
`backend/tests/engine/` which drives the *real* engine end to end
(render parity, train parity, and two self-checking tools rather than
dump-then-compare: `engine_reset_state` trains the same scene twice across an
`engine_reset()` and the two must land in the same place, and
`gt_bilagrid_sentinels` pins the GT bilateral grids' invariants -- one depth
scalar per camera, and the no-GT sentinels passing through untouched).
`backend/vulkan/tests/` adds 3 Vulkan-only smoke tests (runtime, pipeline,
sort/scan).

`missing_depth_supervision` is self-checking on both backends: missing and
all-zero reference depth must give zero depth loss and gradients, while valid
depth must retain finite supervision. It covers masks, multiple scales and
3-million-pixel frames.

`g1_native_proof` exercises the bounded kitchen-source FPBO input and
versioned owner proof. `--packet-check` is CPU-only; `--fpbo`, `--fpbo-two-owner`,
`--fpbo-edges`, `--fpbo-stop-check`, `--fpbo-replay` and `--fpbo-producer` require
explicit supported non-NVIDIA device UUIDs. Replay uses retained source-native
gradient/state packets, not a copied optimizer; the producer probe compares
render, pixel cotangents and raster screen gradients from frozen inputs.
The [G1 implementation plan](notes/multi-gpu-training-g1-implementation-20260929.md#build-evidence-and-completion)
lists source/config requirements and commands. Same-input native canonical
bytes remain exact acceptance. Proof-scoped ordered raster now passes Gates
1/2; timing/resource measurements are a separate gate, not these diagnostics.

For a finite production-unordered Gaussian ownership mechanism comparison:

```bat
set SS_B1_OWNER=all
set SS_B1_VIEW_POLICY=
set SSPLAT_B1_VIEW_POLICY=
set SS_B1_VIEWS=BOUND_NATIVE_VIEW_MANIFEST
build_vulkan\g1_native_proof.exe --native-mask-check --resume ORIGINAL_STEP10000_CHECKPOINT --device uuid:DEVICE --output NEW_DIRECTORY
```

Use the actual unmarked native FPBO source at step 10,000 with its unchanged
30,000-step horizon, dataset/config and bound full-view manifest on a supported
non-NVIDIA Vulkan device. Clear `SS_NO_TILE_SKIP` and `SS_B1_REFRESH_CADENCE`;
do not reuse the ordered/background/tile overrides of `--kitchen` or `--fpbo`.
The mode runs four real `TrainerSession::train_step` branches, eight events each
(32 native optimizer updates, plus 32 read-only native data-gradient captures):
two all-owned repeats, then genuine marked owners 0 and 1. Every branch restores
the same device/host/sampler prestate; native input payload hashes and replayed
native bin-policy timing bind the eight-event sequence. Source/contracts are
validated by the existing B1 setup/configure/bind APIs, not fabricated sidecars.
`SS_B1_VIEW_POLICY`/`SSPLAT_B1_VIEW_POLICY` overrides must be absent. Existing
`app::b1_worker_view_policy` resolves the genuine owner=all source to `full`;
the probe verifies this canonical resolution and explicitly binds the same full
training indices for marked arms through `engine_b1_bind_contract`. It does not
change or bypass the production prohibition on policy environment overrides.
The mode explicitly enables the existing synchronous diagnostic decoder before
DataManager setup; it retains the production seed, RNG and `next_train_step_spec`
schedule and does not require the unrelated `SS_B2_CAUSAL_STEP` trigger.
Every event checks common host/settings/sampler state against arm A. Cross-role
comparison exempts only `s.b1.owner`, `s.b1.frozen_hash`, `c.owner` and
`c.frozen_context`; each marked arm must retain its own starting role/context
identity and exact mask. Source/config/views/train-index hashes, topology, SH,
background/bin policy and generator state remain required equal.

All-owned references use a real owner=all contract to freeze shared updates and
topology. A diagnostic-only wrapper selects the ordinary unmasked Gaussian FPBO
launch, then restores its owner role and kernel mask; marked branches use their
real masks. This is **not ordinary whole-trainer equivalence**, a quality/speed
benchmark, long recovery qualification, or an attribution of A3/Q failures.
All arms use the same stage hooks and synchronous readbacks. Captured gradients
are never substituted into the update: every update recomputes its own native
internal VJP/regularizers/Adam/codecs.

At events 1 and 8, compare post-appearance RGB/depth/transmittance, post-native-hook
pixel cotangents, the current device weighted loss vector, the last native-scale
SSIM scalar, raster screen gradients, and full-row float data gradients before
regularizers. Loss display values are asynchronous, so the probe reads the
device loss reduction instead. Fused regularizer contributions are not separately
materialized. Existing diagnostic decoders report final native parameters,
moment codes/bounds/decoded moments, SH values/tail padding and exact clocks,
unowned and shared invariants. Numerical deltas are descriptive, with no new
tolerance; differing event-8 screen shapes are reported rather than falsely
compared. Native-repeat variability is reported alongside owner deltas, not
identified as a unique cause.

`comparison.jsonl`, four bounded initial host-state records, stage hashes and
stdout numeric deltas are retained; redirect stdout/stderr to retain the input
hash and stage-comparison log. No full-source array dumps/checkpoints are written.
Each snapshot is admitted at at most 512 MiB; the conservative snapshot workspace
projection is six times its reported size, plus a 2 GiB combined retained/current
stage-array cap and the native gradient buffers/device scratch. Output projection
is 64 MiB of metadata/first-mismatch details plus captured console logs and native
dataset disk-cache growth, not a measured physical peak. Parent admission must
monitor the existing 24 GiB worker backing, 12 GiB sampled host, new-output/free-disk
caps; cached images, driver/pinned memory and lazy native scratch are not covered
by these workspace estimates. Success and exceptions restore the exact baseline;
invariant failure retains evidence and exits nonzero. Build through the supported
Vulkan dev entrypoint before exercising this mode; it is not a permanent headless
wiring/default/source-wording test.

For the separately admitted ordinary-one-backward versus same-forward-primed
discriminator, use the same source/device/environment requirements above:

```bat
build_vulkan\g1_native_proof.exe --once-vs-prime-check --resume ORIGINAL_STEP10000_CHECKPOINT --device uuid:DEVICE --output NEW_DIRECTORY
```

The private mode runs genuine roles2(all)/0/1, reset endpoints1/8, five arms
`N_A`, `N_B`, `N_C`, `P`, `P_C`:135 native updates,54 extra prime leaf backwards,
54 auxiliary captures. `N_A/N_B` use one ordinary backward/Internal FPBO update;
`N_C` adds capture, `P` primes/restores four statistics before ordinary backward,
`P_C` adds capture to the primed arm. The diagnostic API's explicit optional-capture
boolean gates auxiliary observation only; every update still recomputes native
gradients. Original `--native-mask-check` four-arm32-update behavior and
`source_capture` are preserved; no reference-gradient substitution.

`once-vs-prime.jsonl` binds all-event forward/loss/pixel/screen/statistics/capture
stages,43 canonical endpoints (42 native runtime fields plus CPU implicit source
row-ID order, not GPU ID readback), all1M clocks/masks/tail, and exact initial/final
source reset including all28 physical TAR NPY payloads. At most the first complete
different-field pair is retained, up to360,000,000B; other fields retain full typed
hash/numerical/first-byte summaries. Total new-output reserve427,108,864B; no new
checkpoint/PLY serializer. Keep source/run/sealed declaration and retained pair
dependencies for the campaign's independently retained backward-verification consumer.

Native exit0 means complete operational/reset evidence, **not numerical equivalence**.
Consumer0 also accepts a complete consistently negative numerical verdict;
`ordinary_repeat_exact`, `capture_equivalence_established`, and
`all_decoded_screens_pass` must be reported separately. The actual source run
completed native/consumer0 with all three flags **false**; ordinary first backward
already differed after exact forward stages, so capture/priming causality is not
isolated. Source reset was exact, not checkpoint/PLY consumer parity or a Q repair.
Unchanged decoded1e-4/nonfinite screens, Q long-recovery FAILED and native default
remain; no quality/recovery/speed qualification. Actual read-only private consumer
boundary smoke passed22 semantic cases with genuine binary hashing and no fake
scientific files; it is a validator-boundary check, not native numerical proof.

### Qualified-source PPISP microprice (experimental)

The private proof mode is positional `ppisp-price`, **not `--ppisp-price`**:

```bat
build_vulkan\g1_native_proof.exe ppisp-price --packet QUALIFIED_RETAINED_PACKET --device uuid:ADMITTED_AMD_UUID --output NEW_DIRECTORY
```

Use the same parent-sealed actual-source packet and a fresh output directory,
with parent-owned Job monitoring, current admission and the independent full
CPU consumer; native exit0 alone is not qualification. This mode accepts only
the two admitted AMD UUIDs and qualified1195-view/P9 packet. Keep the unchanged
24GiB worker backing/12GiB sampled host/8GiB root-output/10GiB free-floor gates.
It compares producer2's same three-axis common pipeline with nonnull joint
versus uniform runtime-null parameter-gradient selection. Eight warm pairs
precede32 alternating measured pairs,16/order; no configurable shortened matrix.
Timing is steady-clock launcher plus GPU sync, not GPU timestamps; first-warm
cold pipeline, parse/upload/readback, native process, monitor and independent
CPU times stay separate. Report **median paired joint/RGB ratios**, not ratio
of separate medians, and retain full RGB witnesses/input/packet hashes.

Actual both-AMD native/fullCPU acceptance and62 records/device are documented
in the [current master milestone](notes/multi-gpu-training-plan.md#current-ppisp-source-microprice--2026-10-03):
149,817,600B joint/RGB witnesses each match captured SHA, zero differing/
nonfinite elements, whole input/packet unchanged. It is one source-step10k/
horizon30k/B1/4080×3060 packet, **not statistical, full-wall training speed,
DCE, quality/recovery or release qualification**. This is distinct from the
historical six resident-owned exchange prices; native remains default,
Q decoded1e-4 remains FAILED, A4 ACTIVE/conditional families open/A5–A6 UNRUN.


The Windows-only `--fpbo-timing-smoke` checks the persistent native worker
protocol and checkpoint/failure boundary; it is not a shortened benchmark.
Without `--updates`, G1 smoke retains two measured pairs/four total updates.
`--fpbo-timing-smoke --updates 3` uses the same explicit finite schedule as
`--fpbo-timing --updates 3`: one warmup exposure, three measured G1 pairs/six
exposures, and one final exposure (five updates/eight primary events, IDs 0..7).
Only the value `3` is accepted once; it is mutually exclusive with
`--measured-exposures`. The existing source-native gradient/internal-external
and owner-publication exact comparisons, missing/stale-owner refusal,
failed-child refusal and native checkpoint readback gates remain enabled.
This diagnostic is not a benchmark or a claim that mapped divergence is repaired.
`--fpbo-timing` defaults to 1,200 measured exposures and rejects profiler
presence. `--measured-exposures N` selects a positive even bounded count,
retaining 101 warmup exposures and one final exposure; smoke does not accept
the option. Both modes require `--resume`, explicit `--devices`, a new
`--output` directory and `--method g1|control`. `--raster ordered` is the
numerical default; only full control timing accepts `--raster resident` for
the native speed comparator. G1 owner replies attest actual frozen-state
bytes instead of returning them; final native checkpoint replies remain full.
Run resource smoke separately with `SS_PROFILE=1`; do not substitute its
diagnostic wall for unprofiled benchmark repeats.

### Finite Windows mapped-packet discriminator (implemented, not qualified)

`--transport file|mapped` selects only the existing G1 packet staging;
file remains the default. Mapped uses two parent-created, attempt/owner-named
pagefile mappings before child launch, one event-acknowledged slot per worker.
The same serializer, header, field lengths and identity validator serve both
routes. `--packet-hash fnv|sha256` defaults to FNV-1a; SHA256 requires Windows
CNG, uses one process-local reusable hash object and stores only its first eight
digest bytes, little-endian, in `Header.hash`. This is **64-bit packet integrity**,
not full SHA256 scientific identity. Both algorithms hash each 8-byte field
length followed by its bytes; source/config identity and frozen-owner
attestation remain unchanged FNV. Unknown/duplicate selectors, non-Windows
SHA256 and state/hash selectors on ordinary native controls are refused.
There is no fallback. `.job` files and events still carry commands, not tensors.
Packet version/kind flags, worker launch, commands and phase/result records bind
both immutable selectors; mixed modes are rejected.

`--state-transport full|resident-owned` defaults to the old full-state path.
The experimental resident-owned path keeps one full CPU native source cache per
worker. Op 1 transfers only the peer's world fields 0–6 ownership slices and
uploads only those peer slices, then renders with owner=-1. Capture still
restores the full local cache afterward. Op 2 transfers all six dense reduced
Gaussian gradients, executes unchanged native masked FPBO math, and still
reads the **full** native GPU state back. Before projection it compares every
unowned core byte and frozen statistics/shared field against the local cache;
the reply contains owned fields 0–19 plus the unchanged frozen attestation.
Parent validates each exact slice length using the same padded-block range
helper as the old merge, and publishes canonical state only after both accepted
owners. Op 3 still receives/restores all 42 canonical fields and saves/returns
the ordinary full native checkpoint; final stable IDs remain field 43.
This reduces logical wire bytes, not all native H2D/D2H, and is not zero-copy.
Resident mapping capacity is the larger full op-3 or gradient-reply frame
(including smoke render/loss evidence), bounded by 1 GiB; the render maximum is
derived from every declared schedule image's retained dataset/post-split size
metadata, not the startup image. Fields retain the 256 MiB and 96-field limits.
Logical counters separate actual smoke render/loss payload from gradients and
record the capacity source, maximum render bytes/image, and per-image loss bound.
Native clocks, source IDs, horizon 30000,
learning rates, codec layout and ownership are unchanged.

Parent checks for this A4 bounded variant (implemented, **not yet qualified**):

```bat
build_vulkan\g1_native_proof.exe --packet-check --packet-hash fnv
build_vulkan\g1_native_proof.exe --packet-check --packet-hash sha256
build_vulkan\g1_native_proof.exe --fpbo-timing-smoke --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_RESIDENT_FNV --method g1 --transport mapped --updates 3 --state-transport resident-owned --packet-hash fnv
build_vulkan\g1_native_proof.exe --fpbo-timing-smoke --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_RESIDENT_SHA --method g1 --transport mapped --updates 3 --state-transport resident-owned --packet-hash sha256
```

Use fresh resource admission/output directories and supported AMD devices,
one run at a time. Replace `mapped` with `file` to exercise file persistence.
Resident smoke additionally returns actual render and loss bytes and checks
exact render, all six gradients, reduced gradients and merged native state
against the existing full-canonical same-input oracle each pair. Loss uses the
existing native-source comparison (atol 0.0003, rtol 0.003), without relaxation.
Its nonempty op-1 reply has nine fields: six gradients, render, loss, identity;
empty replies remain one identity and benchmark replies remain seven fields.
Existing missing-owner, malformed
packet, child-failure publication and poisoned native checkpoint consumer gates
remain active. No tolerance is weakened for stale peer optimizer state; an
oracle mismatch is a failed variant, not permission to bypass the check.
`--updates 3` still means five G1 updates/eight primary exposure events;
default smoke without that option retains its previous work unit.

Parent validation commands (do not run concurrently with compilation):

```bat
build_vulkan\g1_native_proof.exe --packet-check
build_vulkan\g1_native_proof.exe --fpbo-timing-smoke --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_SMOKE_FILE --method g1 --transport file
build_vulkan\g1_native_proof.exe --fpbo-timing-smoke --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_SMOKE_MAPPED --method g1 --transport mapped
build_vulkan\g1_native_proof.exe --fpbo-timing-smoke --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_FINITE_SMOKE_FILE --method g1 --transport file --updates 3
build_vulkan\g1_native_proof.exe --fpbo-timing-smoke --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_FINITE_SMOKE_MAPPED --method g1 --transport mapped --updates 3
```

The CPU packet check now exercises real Windows mappings, roundtrip,
unacknowledged reuse, stale/future header, damaged hash, empty/truncated/
oversized length, writer capacity overflow, oversized mapping and name
collision refusal. The source smoke retains actual native capture/reduction,
masked FPBO updates, compact owner/frozen attestations, merge, full native
checkpoint poison/reload readback and failed-child publication refusal.
Missing-file owner withholding is file-only; mapped empty-slot refusal is
covered by the packet check. No checks or timing qualification are implied
by documenting these commands.

Predeclare the following four arms before running; `CHECKPOINT`, `uuid:A/B`
must resolve to the campaign's bound unmarked step-10000 source and two
supported AMD devices, never to newly generated substitute inputs. Clear
`SS_PROFILE` for measurements. Keep source/config/views, native horizon
30000 and ownership unchanged. `--updates 3` selects the fixed finite work
unit: one warmup exposure, three measured paired work units (six exposures),
and one final exposure: IDs 0..7 in that order, real-source faces/pixels.
Each G1 run does five updates (pairs 1+2, 3+4, 5+6, half-weight gradients);
each resident control does eight sequential native updates. These are equal
primary exposures, **not equal optimizer trajectories or end clocks**.
All arms begin at the identical native world/moments/bounds/clocks.

```bat
build_vulkan\g1_native_proof.exe --fpbo-timing --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_FILE --method g1 --raster ordered --transport file --updates 3
build_vulkan\g1_native_proof.exe --fpbo-timing --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_MAPPED --method g1 --raster ordered --transport mapped --updates 3
build_vulkan\g1_native_proof.exe --fpbo-timing --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_ORDERED --method control --raster ordered --updates 3
build_vulkan\g1_native_proof.exe --fpbo-timing --resume CHECKPOINT --devices uuid:A,uuid:B --output NEW_NATIVE --method control --raster resident --updates 3
```

Run three fresh-process repeats, unique directories every time, alternating
order: file/ordered/mapped/native; mapped/native/file/ordered;
ordered/file/native/mapped. Compare per-arm three-run descriptive medians
and individual complete walls, never just measured regions. Keep the exact
eight primary image/face/pixel rows aligned; separately price startup priming,
worker contexts and smoke oracle forwards. The existing result/worker-phase
ledgers price source setup, capture/restore, packet transfer+validation,
reduction, update, synchronization, merge, checkpoint readback and shutdown.
Worker phases overlap parent barriers: do not add them to complete wall.
`parent_packet_hash_seconds`, `parent_map_copy_seconds`, and each child's
`workerN.transport.tsv` split hash and mapped memcpy as subsets of packet
phases, not extra wall. Read-validation still includes field allocation.
Logical map byte counters are not physical disk bandwidth measurements.
Worker `workerN.phases.tsv` reports decimal `read_payload_hash` and
`write_payload_hash`, followed by `packet_hash`, `state_transport` and
`loss_return_payload_bytes`: successful packet-body integrity fingerprints
over field lengths and bytes, excluding the header, using the named algorithm
(FNV-1a or SHA256 truncated to 64 bits), plus the actual loss payload accounting.
The op-2 reply body's final 8-byte frozen-owner attestation binds the attempt,
so its raw output fingerprint can legitimately differ across attempts.
No extra payload read, hash pass or allocation is added.
The input fingerprint is captured immediately after receive; the output
fingerprint follows the reply. Priming op 4 has no packet and records `0/0`;
failed packet validation does not publish a successful phase row. Named-column
TSV readers may ignore the appended columns; the native positional reader
consumes the fingerprints and validates both selectors.

These fingerprints are diagnostic, not SHA scientific-artifact identity,
evaluator evidence or long-Q recovery proof. With otherwise matched stage
conditions, identical input fingerprints with differing gradient-output
fingerprints point to capture. Identical op-2 input fingerprints with differing
native owner-output bytes point to native update, but **raw op-2 output hashes
must not support cross-attempt native-variation claims**: for FNV only, normalize
the known attempt-bound attestation suffix, or compare actual native field/slice
bytes. **Never apply FNV suffix normalization to SHA256-64.** Both 64-bit packet
integrity modes can collide and do not attest every numerical semantic or
transient backend state.
The source cause remains unresolved; this instrumentation does not establish
deterministic mapped R3 behavior or a repair.

Admission is conservative sampled parent-plus-child RSS below 12 GiB,
counting shared mapped pages twice; unknown physical peaks remain unknown.
The exact mapping reserve is `2*(capacity+16)` bytes, separately reported
from native device backing. Worker 24 GiB actual backing and 1 GiB heap
headroom remain campaign requirements. Parent admission is **per sequential
run**, including 64 MiB metadata, completed-state artifact and native endpoint
checkpoints (historical two-owner endpoints about 2*380 MB, not an exact
current projection). Refresh actual source-sized output projection, existing
new-live archives/dependencies/temp, within the campaign 8 GiB cap and leave
10 GiB free. Never retain all twelve large endpoints concurrently. Every run
must finish poison/reload byte checks, then retain metadata and endpoint hashes;
if endpoint payload retention is needed, parent losslessly archives and
verifies it before the next admission. Mapping reserve/logical bytes are
distinct from output disk bytes; local output cap is not global admission.
Retain no full per-event packet dumps.

Unrun gates: compiled integration, CPU mapping refusal, both actual-source
smokes, twelve finite runs, source packet/gradient/update/readback equivalence
between file and mapped, and admission versus both ordered and ordinary
best-native complete cost. This ordered-path transport experiment cannot
establish unordered native byte parity, repair Q recovery, establish long-run
quality, or finish A4's remaining justified candidate families after one
negative arm.


The one-device O1 residency screen is diagnostic instrumentation, not offload
training or a benchmark:

```bat
build_vulkan\g1_native_proof.exe --o1-screen --resume CHECKPOINT --device uuid:DEVICE --output NEW_DIRECTORY
```

Use the retained native source/config and a new output directory on a supported
non-NVIDIA Vulkan device. It fixes views 1188, 1165 and 760, runs three independent
source updates plus an ordered three-update sequence, discards six same-input
native internal/external canonical-byte oracle replays, and verifies exact
poisoned native checkpoint reload. Original row IDs, nonfinite rows, native
codec padding/tail and source-relative per-row clocks remain intact.
`fields.tsv`, `phases.tsv`, `summary.tsv` and `final.native` retain evidence;
phase retained capacity/epoch requests are not semantic-live peaks.
The [completed O0–O3 record and retained protocol](notes/multi-gpu-training-o1-screen-20260930.md#completed-o0o3-execution-record)
bind resource admission, field inventory and exclusions. O2 was not admitted
because bounded discovery/native chunk update and partial servicing are
unestablished; diagnostic wall does not substitute for performance repeats.

**Historical reference-generation workflow — not an active validation requirement.**
The same source can still build under both backends, but CUDA/NVIDIA execution
is deprecated. The following recipe documents existing reference provenance;
do not run its CUDA step or regenerate NVIDIA references under the current policy.

```bash
# on the CUDA machine
./build_cuda/projection_parity dump ref.bin
# on the target machine / device
./build_vulkan/projection_parity compare ref.bin
```

Inputs are deterministic, and comparison is tolerance-based — fast-math
exp/sqrt chains legitimately differ across compilers, and borderline-cull
flips change whole rows, so a small allowance for those is built in.

Two tests carry a **relative-RMS gate** alongside the per-element one, for the
same reason: they contain discrete per-pixel or per-splat decisions that flip
wherever an architecture's rounding differs from the reference's, so a handful
of large outliers is expected while the vector as a whole must still agree.
`msloss_parity`'s NMS / quantile / clip modes put an RX 7800 XT at 0.21% of
tight elements out of tolerance (max_abs 4.19) against 0% on NVIDIA Vulkan --
but 3.8e-4 relative RMS against 1.8e-7. A permuted or biased reference sits
orders of magnitude above that, which is what the RMS gate is there to catch.

`engine_train_parity` has two gates rather than one, because per-element
agreement is not something any implementation can hold across 12 optimizer
steps. The threshold-crossing kernels -- median depth, masked-tile skip, the
rasterize-bwd survivor batching -- flip a handful of pixels per step wherever
an architecture's rounding differs from the reference's, and Adam turns a
flipped gradient sign into a full-size parameter step, so the trajectories
separate. Measured against a CUDA reference (2026-08-25): NVIDIA Vulkan lands
0.003% of elements out of tolerance at 4.8e-7 relative RMS, while an RX 7800 XT
lands 4.4% at 1.4e-4 -- identically on amdvlk and RADV, and unchanged by
`RADV_PERFTEST=wave32`, so it is not a wave-size effect. The divergence starts
in `depth_loss` and `normal_loss` (discrete median-depth selection); `rgb_loss`,
`ssim` and `psnr` stay at 1e-7. An indexing or layout break, by contrast, puts
30%+ of elements out of tolerance at a relative RMS above 1. The RMS gate is
what keeps the test sharp; the element gate is loose enough to absorb the drift.

`msloss_parity` splits its reference into two channels. **Tight**: per-pixel
gradients (deterministic given the raw-loss sums, which enter them only through
smooth reduce math), the densification loss map in every mode, equal-shape
`v_ref_depth` / `v_ref_normal` scatters (one atomic per cell), and the quantile
outputs. **Loose**: `LossValues`, the SSIM display scalar, and scaled-GT
scatters, which accumulate atomically in a backend-specific order. Each config
runs twice and compares the second return, because the scalars come back
through a one-iteration-behind async readout on both backends. One expected
mismatch survives: the CUDA SSIM scalar sums over TILE-GRID positions, so an
image whose dims are not a multiple of the tile picks up zero-padded
out-of-image contributions that differ between the 24- and 16-wide tiles
(`ssim_cs` cfg). It is display-only; gradients and loss values are unaffected.

`msloss_parity strip` also covers empty masks and exactly matching RGB inputs.
The PSNR diagnostic is zero for an empty mask or zero normalized RGB MSE;
the logarithm is evaluated only for positive MSE. All-masked RGB loss and
RGB gradients must be zero. Positive-MSE PSNR is `-10 * log10(MSE)`.

Several tools also take a `*_DUMP_GOT` environment variable
(`FPBO_DUMP_GOT`, `PPISP_DUMP_GOT`, `MSLOSS_DUMP_GOT`, `PWTRAIN_DUMP_GOT`,
`BILAGRID_DUMP_GOT`, `DENSIFY_DUMP_GOT`) to write the *actual* values
alongside the reference, which is how you diff a mismatch numerically instead
of guessing.

### Building them

```bash
# Active Vulkan tests are built unconditionally.
bash build_develop.bash -DSS_BACKEND=vulkan
```

Each `.cpp` becomes an executable of the same base name in `build_vulkan/`
(`build/` on macOS).

### Historical cross-machine / cross-vendor runs

The following transfer procedure describes how existing CUDA references were
produced. It is historical, not a request to run NVIDIA validation:

1. Transfer a matching `slangc` to the target and point `-DSS_SLANGC=` at
   it — SPIR-V is compiled at build time and never committed, so the target
   needs a compiler, and the version is pinned.
2. Dump references on the CUDA host.
3. Copy the `.bin` files over and run `compare` on the target.

Keep reference dumps out of git (`parity_refs/` is gitignored).

### macOS / MoltenVK

All 17 parity tools pass against a CUDA reference on Apple silicon, at
essentially the Linux numbers (`engine_render_parity`'s blit channel: 0.157%
of bytes on macOS against 0.152% on Linux, cap 0.2%).

`engine_render_parity` used to fail here on that channel, and the failure was
worth more than its number: the viewer's grid and frustum lines came out
*fragmented on macOS only*. It was not antialiasing, which is what this
section claimed for a while. `vis_blit`'s BVH descent read the popped node
inside a two-iteration child loop, and SPIRV-Cross re-materialized that
threadgroup read once per child instead of keeping it — so the second child
was read after the first child's push had overwritten the slot, and the
descent walked into the wrong subtree. The `[ForceUnroll]` on both child
loops is what keeps the pop a value; see the first MoltenVK rule in
`src/backend/vulkan/README.md`.

Three tools -- `msloss_parity`, `optimgeo_parity`, `meshing_parity` -- pass
only because `VulkanContext::init()` turns MoltenVK's default Metal fast-math
off. `SS_VK_FAST_MATH=1` puts it back, and they fail again; that is the knob
to reach for when measuring what the setting costs.

Speed is a separate question from parity, and macOS answers it differently. Two
kernel choices that cost nothing elsewhere cost an order of magnitude here, and
both are measured at run time rather than assumed: the GEMM tiling
(`OpGemm.cpp`, `SS_NN_GEMM_KERNEL` pins it) and the matcher's dot product
(`integerDotProduct4x8BitPackedUnsignedAccelerated`, `SS_SFM_NO_DOT4` pins it).
With those, an M2 runs SAM 3 image encoding at 12x an RTX 5070 (7.4 s vs 0.64 s,
was 140x) and brute-force matching at 22x (43 vs 1.9 ms per 8192x8192 pair, was
64x); the matcher's remainder is DP4A, which Apple has no instruction for. The
third is "slangc `[unroll]`" in `src/backend/vulkan/README.md`.

### Under the Vulkan validation layer

`SS_VK_VALIDATION=1` turns on `VK_LAYER_KHRONOS_validation` in all three
Vulkan contexts (engine, SfM, inference), so one variable covers a whole
`sam extract` → `sfm auto` → `geometry` → `train` → `mesh` loop. The layer
comes with the LunarG SDK; Ubuntu's `vulkan-validationlayers` predates
extensions the inference layer uses. The inference context logs through a
debug messenger (`[vk-validation]`); the other two print the layer's own
`Validation Error:` lines, errors only unless
`VK_KHRONOS_VALIDATION_REPORT_FLAGS=error,warn,perf`.

Three things that cost time:

- The inference context turns the layer's handle wrapping off
  (`unique_handles`): NVIDIA 595 reads `vkCmdDecodeVideoKHR`'s codec `pNext`
  again at `vkQueueSubmit`, by when the layer's copy is freed, so a wrapped
  decode segfaults at its first submit.
- The deprecated `VK_KHRONOS_VALIDATION_ENABLES` / `VK_LAYER_ENABLES`
  variables make the layer ignore every new-style setting, that one included.
  Ask for Best Practices with `VK_KHRONOS_VALIDATION_VALIDATE_BEST_PRACTICES=true`.
- Synchronization validation (`VK_KHRONOS_VALIDATION_VALIDATE_SYNC=true`)
  only sees descriptor-bound resources and copies. The engine and the
  inference layer reach memory through buffer device addresses, so a clean
  run there says nothing about their barriers; SfM binds descriptors and is
  covered.

### At wave64

AMD GCN runs every kernel 64 lanes wide, and RDNA runs the `kWave64Entries`
kernels that way. An RDNA device stands in for GCN: dump each test's
reference at `SS_VK_SUBGROUP=32`, then compare at `SS_VK_SUBGROUP=64` on the
same device, so only the width differs. On a Ryzen 7000 iGPU (RADV,
2026-10-08) every dump-compare and self-checking test passed at 64, with
errors at the level of a wave32 run compared against itself (float-atomic
order): raster_bwd_parity max_abs 9.8e-4 against 7.3e-4, engine_train_parity
loose rel_rms 1.3e-10 against 1.4e-10.

## 2. GUI / viewer checks

The web viewer can be driven headlessly over the Chrome DevTools Protocol.
Headless defaults to SwiftShader; to exercise a real GPU, run against a real
display (`DISPLAY=:0`).

A scripted run that serves the viewer needs **`--keep-viewer-alive 0`**, or
the process hangs at exit waiting on it.

### Desktop smoke checklist

Use a newly created scratch directory with isolated `APPDATA`/`LOCALAPPDATA`
(Windows) or `HOME`/`XDG_CONFIG_HOME`/`XDG_CACHE_HOME` (POSIX), and disable
unattended fetching. Do not point the smoke at the user's queue or private data.
Use the generated six-view scene from a retained integration fixture.

1. **D1 — graphics lifecycle:** launch the exact built `spirula` with the dataset
   directory as its argument. Observe a rendered frame with six camera frustums
   and the seed points. Close normally and verify exit code zero.
2. **D2 — actual input and scheduling:** through the real Batch form, choose that
   dataset, a short training configuration, explicit job GPU and scratch output.
   Submit; observe queue state and appended bottom-pane logs. Cancel an active
   attempt, verify its truthful stopped/interrupted state and no remaining child,
   then close normally. A first-frame screenshot does not satisfy this step.
3. Device-control changes additionally need a preview on A while a queued job
   targets B, with actual preview continuity—not merely the target label.

Capture the visible transition and process/state evidence. Canvas input that the
automation tool reports as delivered but that produces no visible change is not
successful interaction. Web-viewer CDP checks do not replace these desktop gates,
and the older scheduling/handoff acceptance backlog remains separate.

## 3. Deterministic application contracts

`dataset_parser_test` generates equivalent COLMAP text/binary, Nerfstudio and
Metashape scenes and checks canonical frame ordering, camera poses, intrinsics,
pinhole distortion, seed coordinates and train-frame scaling. Interval and
fraction train/eval splits must be disjoint and cover the complete source set;
both retain the same normalization. This is native coverage, not a replacement
for every historical lens/configuration golden.

`step_config_test` calls the shared training implementation around regularization,
supervision, median and distortion warmups, LR endpoints and an absolute resumed
midpoint. It also checks non-unit scene scaling and scale-agnostic mean updates.

`batch_process_test` checks preset/override resolution, frozen queued options,
independent foreground reservations, preflight errors and cancellation.
`scheduler_result_test` uses a test-only child executable to inject wrong
identities, malformed results and missing outputs; none may advance the workflow.
Real worker preparation remains covered by `scheduler_test`, while
`cli_training_smoke` covers real training. The protocol fixture is not a fake
successful compute workload. Rapid scheduler shutdown/pause cycles guard the
condition-variable lost-wake regression found by concurrent headless runs.

## What to run before calling a change done

| change | gate |
|---|---|
| any kernel | Vulkan build + relevant behavioral/numerical check on supported non-NVIDIA hardware |
| engine logic | Vulkan build + relevant real-engine workload on supported non-NVIDIA hardware |
| SfM BA math, shader flags or dispatch ownership | `sfm_ba_cpu_test`, then `sfm_bounded_schur_test --device uuid:<DF-capable-physical-GPU-UUID>` on fresh DF shaders from a DF-enabled build (`SS_SFM_REALS` including `df`; not the default); full application build and affected reconstruction gates remain separate |
| config field | add the row in `src/config/TrainConfig.h`; check `spirula train --help` and the GUI's All Options editor |
| training-loop logic | `step_config_test`, then `cli_training_smoke` on supported non-NVIDIA Vulkan hardware |
| build system | affected supported Vulkan modes in [build.md](build.md) |
| a comment you wrote | `python3 tools/check_comment_length.py` — the build runs it anyway ([lints](build.md#lints)) |
| `SS_FILE` or `SS_SOURCE_ROOT` | `source_path` on each supported host toolchain |
| a mesh format, or which colors it carries | `mesh_format_roundtrip` — writes every format and reads it back through the other implementation |
| the UV atlas | `uv_atlas_split` — tens of thousands of charts that fail to flatten and must split |
| a preset field, or a batch row's shape | `preset_roundtrip_test` + `batch_process_test`; actual form wiring also needs D2 |
| what a typed-in command line becomes, or what a message may carry into it | `command_argv_test` — message arguments stay JSON-safe and command lookup rejects directories |
| the home screen's recent list, or how `gui.conf` stores it | `recent_list_test` |
| a per-cell optimizer launcher (Vulkan) | `SS_OPTIM_SLICE_CELLS=2048` on `optim_parity` / `optimgeo_parity`, which forces the multi-slice path only an SH buffer past ~24M splats would otherwise take ([SH layouts](notes/sh-quant-layout.md)) |
| scheduler / worker protocol | `ctest -L worker`, including attempt-bound atomic publication at long Windows paths; supported Vulkan train lifecycle when affected |
| desktop rendering or input | D1 + the affected D2 interaction, on a real display |
| ordinary host-only change | focused headless behavior test, then the headless label |
| a launch through `dispatch_budgeted` (Vulkan), or a new one | its parity tool under `SS_SUBMIT_BUDGET_MS=0.01`, which splits every budgeted launch after its entry's first into ranges of one slice (`SS_VK_VERBOSE=1` prints the dispatch-base pipelines that ran them); compare against a dump made without it ([submit budget](notes/gpu-submit-budget.md)) |
| H.265 reference handling | `hevc_reference_retention_test` on a non-NVIDIA Vulkan video-decode device with `SS_ENABLE_PATENTED=ON` |
| H.265 encode dimensions or HEIF image correctness | `hevc_sps_crop_test` (CPU) and `heif_test` (non-NVIDIA Vulkan encode/decode); fixtures are generated at runtime |

## H.265 retained-reference regression

With patented decoding explicitly enabled, run `build_vulkan/hevc_reference_retention_test`
on a supported **non-NVIDIA Vulkan device** advertising H.265 Main and Main10
video decode (on Windows, use `build_vulkan\hevc_reference_retention_test.exe`).
Build with `build_develop.bat -DSS_BACKEND=vulkan -DSS_ENABLE_PATENTED=ON`
on Windows or the corresponding `build_develop.bash` command on Linux.
The committed 320×180, 72-frame fixtures in `src/video/tests/data/` are
synthetic FFmpeg `testsrc2` clips, not private recordings. The test checks
software-decoded RGB pixels in both the full run and after seeking backward
across GOP boundaries; an exit code alone is not a pixel-correctness check.
It requires an actual video-decode-capable GPU, not a CPU-only test runner.

To regenerate either `hevc_main_retention` (8-bit `yuv420p`) or
`hevc_main10_retention` (10-bit `yuv420p10le`), substitute `<format>` and
`<name>` in these commands; FFmpeg must have `libx265`:

```sh
ffmpeg -f lavfi -i 'testsrc2=size=320x180:rate=24:duration=3' -pix_fmt <format> -c:v libx265 -preset medium -crf 20 -x265-params 'keyint=24:min-keyint=24:bframes=4:ref=4:scenecut=0:pools=2:log-level=error' <name>.mp4
ffmpeg -i <name>.mp4 -vf 'select=eq(n\,22)+eq(n\,46)' -fps_mode passthrough -frames:v 2 -pix_fmt rgb24 -f rawvideo <name>.rgb
```

At POC 24, the short-term RPS retains four pictures marked unused by the
current picture; following pictures use them. The second GOP exercises
retirement and slot reuse. The Main10 test failed before the correction
(frame 22: 10.53 dB PSNR against software) and passes with retained references;
the threshold is 28 dB to allow host/GPU color-conversion differences.

## H.265 encode cropping and HEIF round trips

These regressions generate their inputs at runtime; no downloaded images,
binary fixtures, or FFmpeg installation are needed.

```bat
build_develop.bat -DSS_BACKEND=vulkan -DSS_ENABLE_PATENTED=ON
build_vulkan\hevc_sps_crop_test.exe
build_vulkan\heif_test.exe
```

On Linux, use `bash build_develop.bash` with the same options and run the
executables under `build_vulkan/` without `.exe`.
`hevc_sps_crop_test` is CPU-only and is also registered with CTest's
`headless` label. It checks crop arithmetic, preserved SPS syntax, sub-layer
profile/level records, emulation prevention, and rejected malformed inputs.
`heif_test` requires a supported non-NVIDIA Vulkan H.265 encode/decode device;
a skipped round trip is not GPU acceptance.

Keep the HEIF fixture's 256×160 tiles and its 32 dB PSNR threshold. On AMD
Radeon AI PRO R9700, the encoder's minimum width is 384: applying a 128-pixel
conformance crop before encoding produced a 256-wide CTB grid while the SPS
advertised 384. Encoding uncropped and setting the display crop only in the
returned SPS preserves the coded grid. The grid/rotated-tile checks measured
8.0/13.7 dB before this correction and 47.9/47.5 dB afterward. The same test
also checks grid assembly, crop, rotation, mirroring, dimensions, and EXIF.

## Profiling

`SS_PROFILE=1` enables the env-gated per-stage timing breakdown
(H2D / D2H / D2D / memset / device / host). Header-only, works on both
backends — the right first tool when a backend is unexpectedly slow rather
than wrong.

Each forward also emits one machine-readable `[spirula-profile-raster]`
key/value row on stderr after tile intersection: `primitive`, `packed`,
`cameras`, `width`, `height`, `projected_rows`, `intersections`, actual
`macro_log2`, `median`, `dist_rgb`, `dist_depth`, `dist_normal`, and
`screen_payload_bytes`. Rows count all cameras (dense rows are camera/splat
pairs); bytes sum the actual fp32 screen tensor shapes, not pool capacity.
For packed 3DGS this is `40 * projected_rows`; other primitives retain their
own layout. Inventory uses host metadata only, with no added GPU readback or
synchronization; aggregate observed maxima externally.

Above that table both backends print **GPU time by kernel**, so the two are
directly comparable without a profiler. Vulkan brackets each dispatch with
timestamp queries; CUDA does the same with a CUDA event pair, injected by
`-Wl,--wrap=cudaLaunchKernel` (`backend/cuda/KernelProfilerCuda.cu`) so no
launch site is instrumented by hand and CUB's kernels are covered too. Rows
aggregate over template arguments / specialization constants, which is what
makes a CUDA row and a Vulkan row the same thing.

Vulkan uses nonoverlapping bottom-of-pipe dispatch intervals. Their sum is GPU
work over the whole process, not training-loop or critical-path wall time.
It can exceed CPU device-wait time because GPU work also runs while the host
is busy; a negative `submit/queue lat.` residual is not a measured negative
latency. Exhausted timestamp queries omit dispatches and print a warning.
Atomic order also moves a training trajectory, so rasterization and sort can
see different scenes between runs. Use fixed-workload tools for kernel A/Bs:

```bash
./build_vulkan/raster_bench [num_splats] [iters] [macro_log2]   # raster fwd/bwd, binning
./build_vulkan/fpbo_bench   [num_splats] [iters]                # fused projection bwd + optimizer
```

A run that trains also prints a VRAM breakdown after the timing table: pool
capacity per `VramCategory` (`src/core/PoolSlots.h`), scratch, owned backing,
sampled device usage and every nonzero buffer. Pool capacities are allocation
high-water marks, not exact workload cardinalities or physical-residency peaks.
The CLI captures this report before engine teardown; the GUI emits it at exit.
