# Measurement, containment and readiness: full continuation record

Snapshot: 2026-11-01. This is a derived archival report, not an execution grant or a second mutable campaign ledger. The latest canonical state was `CPU_READINESS_CLOSED_UNQUALIFIED`; live authority was **NONE**. The training-time goal remains unresolved.

**Superseded 2026-11-02:** the owner retired this readiness harness and the master's correction limits; continue with [the execution plan](../training-parallelization-execution-plan.md).

## 1. Why the investigation moved back to measurement

The target is elapsed time for one complete, comparable-quality training job—not independent-job throughput, a faster kernel, a fixed camera loop, or a cheaper objective. Historical controls exposed several confounders:

- P22's fixed-input native profile covered 48 warm updates across two arms at input 847, 2880 × 2880. Raster backward averaged **47.324608 ms/update**, blur-tolerant SSIM backward **39.780779**, and appearance-grid backward **36.103509**. Profile-on completion averaged **228.385660 ms/update**. These prioritize inspection; they do not quantify exposed removable wall time.
- W6's matched native/candidate means were **216.021708/268.699000**, **234.272062/268.262746**, and **230.445183/258.516096 ms/update**. The tested candidate lost every pair and late window.
- Earlier native/frozen-single/frozen-two-device walls were **2614.295/1337.949/1323.576 s**. The large native/frozen difference is mostly a changed-workload comparison, not evidence that a second GPU removed that work. Frozen-single was one causal-control run.
- One physical card's roughly 780-MHz behavior followed it through role swaps, but not every concurrent independent-native run. Different 100-W native timings did not establish a cause, justify clock normalization, or permit power/role changes.

GPU timestamp sums overlap CPU submission, transfer and synchronization. Profile-on and profile-off arms have different submission behavior. None of those numbers can be subtracted into an invented idle-time budget.

Source: [training-time reduction plan](history/repository/training-time-reduction-execution-plan.md), original sections “Retained evidence,” “Existing timing and evaluation interfaces,” and “Findings that constrain the design.”

## 2. Native optimization avenues actually examined

The bounded discovery portfolio named raster backward first, then blur-tolerant SSIM and appearance-grid backward. That was an inspection order, not three completed audits or three authorized implementations.

| Avenue | Established work | What remains unproved |
|---|---|---|
| Raster R1 survivor-tail barrier | Read-only source argument for removing only the middle copy barrier, retaining surrounding/sweep synchronization. A CPU address analysis covered **130 count/drain combinations** and **19,840 cross-lane pairs**, with disjoint cross-lane accesses and matching opposite-order copies. | No shader change, emitted-code inspection, supported-device parity, race-freedom proof, kernel saving or whole-job saving. One removed barrier versus at least 64 sweep barriers per nonempty round is an operation count, not a latency bound. |
| Blur-tolerant SSIM | Identified native chain `ssim_bt_blur → ssim_bt_bwd → ssim_bt_blur_adj`, both objective branches, normalized masked blur/adjoint and additive destinations. | No completed optimization audit/candidate or attributable saving in this record. Dropping blur, masks or objective terms is not equivalent optimization. |
| Appearance-grid backward | Identified selected gather/interpolation/PPISP paths, both grid and RGB adjoints, q16/formats, masks, coordinate/clamp derivatives and dispatch constraints. | No qualified production optimization. The excluded v2 scatter route is not a shortcut around its watchdog risk. |

R1 also exposed oracle limitations: some packed/None/Avg fixtures were `strip_only`; comparing two paths sharing the same implementation is not an independent unchanged-kernel oracle. Existing comparisons could omit explicit finite rejection or skip nonfinite pairs. Those were source-review findings, not executed parity failures or permission to relax tolerances. `engine_train_parity` and synthetic `raster_bench` do not reproduce the complete ordinary production path.

The complete source-backed argument and smallest proposed rejection sequence remain in the archived plan, original lines 1490–1604. R1's audit authority was exhausted without implementation.

## 3. Measurement contract and instrumentation findings

The accepted endpoint became **fresh initialization through 30,000 completed updates, final checkpoint, evaluation, publication and complete owned-process/writer closure**. Restarting from the step-10000 diagnostic checkpoint would change that endpoint.

Important source facts in the later investigation tree:

- The ordinary CLI had no general `--config` ingestion option. A fresh run needed a typed, fully resolved argument vector from the admitted **251-field** configuration. A preset subset loses fields; `--resume` changes initialization.
- Initial splat seed 42 does not seed the whole job. Native sampler seed zero resolves from a steady clock, and scheduling/prefetch may consume shared RNG state. Configuration-matched controls are not automatically trajectory-matched.
- `SS_PROFILE` is enabled by **presence**: `SS_PROFILE=0` still enables profiling. Both the current and legacy spelling must be unset for a profile-off control. Native sampled GPU timing also remains every tenth zero-based step even when performance logging is disabled.
- `SS_TRAIN_PERF=1` can enable the performance CSV independently. Its `step_s` includes `save_s` and data waiting; these are not additive buckets. Rows aggregate until a tick, with the added final partial flush at the ordinary loop boundary.
- `training_time` ends before final checkpoint/evaluation and is not process end-to-end wall. `eval_interval=8` governs the dataset split, not evaluation every eight optimizer updates. Ordinary final evaluation does not happen after an intentional saved stop.
- The six required native metrics are raw and color-corrected PSNR, SSIM and L1, including ordered per-view `{image, face}` identities. LPIPS remains a production final-evaluation cost where required, not a substitute for those six metrics.
- A general checkpoint-only evaluation CLI was not established. Proposed glue had to use the existing `TrainerSession` setup/eval path with **zero training updates**, independently matched to ordinary final evaluation. It was not permission for a second trainer.
- Profiler transfer categories mix host recording/staging/synchronous work; GPU timestamps and device waits overlap. Timestamp capacity/coverage must be accounted for.
- Existing host recorders and performance scripts were not accepted as process-isolated supervision; some automatically invoke NVIDIA-specific telemetry. Do not run them merely because they appear in old instructions.

Historical M0 records report a Vulkan build and **17/17 headless** results, then a config failure involving `--convert-initial-point-cloud-color`, followed by separately approved U0/D config proofs and **6/6 CPU** cases. These were preparation evidence, not completed training. Proposed U0/D/U1 production work—**90,000 updates and 45 checkpoint publications**—was never reached. No new build or native test was run to compile this report.

The historical measurement arm `D` is the native profiling control, not the master's later analysis-only spatial family `D`.

## 4. Storage and audit progression: October 30

| Stage | Observation and disposition |
|---|---|
| Initial storage admission | Available local capacity was insufficient. No launch was admitted from a capacity estimate. |
| Named archival relocation | A separately authorized closed campaign was copied, verified and removed only within its approved ownership scope. That did not grant deletion of other history. |
| Post-cleanup check | Capacity improved; the complete source-proven peak was still unknown. Free space was not a fit proof. |
| Footprint/source audit | Serialization, checkpoint consumers, temporary files, metadata and external caches became explicit liabilities. |
| COLMAP S1 | Hash-bound inspection established the retained model bound **M ≤ 1083**. It did not resolve the production-intent 1104-view/108-held-out contract, native split/order, or all later storage gates. |
| S2–S4 | Enforcement, physical metadata and external-cache closure remained unresolved. Proposal/document/vendor follow-up did not establish implementation or admission. |
| Owner choices | Strict bounds were first retained. A later, separately bounded readiness packet explicitly accepted monitored shared-volume/cache risks. That did not retrospectively pass prior stops or waive every later packet's physical-fit requirement. |
| Actual A0 | The CPU audit lacked the required timestamped **200-ms monitoring / 1000-ms maximum-gap** proof. Its provisional pass was superseded by a mandatory incomplete-safety-evidence stop. |
| A0r1 | The real observer fixture failed census/ownership handling. The historical mismatch stayed unknown. |
| CPU observer r2 | **8/8** actual diagnostic cases passed. They did **not** admit A0. |
| Integration r3 | Could not bind the intended orchestrator context. No alternate terminal was accepted as equivalent. |
| Current-session r4 | Preparation exceeded its **1520-s** ceiling: **1536.7240462999907 s**, `within_caps=false`. This was a deadline stop, not a pass with a small overrun. |

The original audit is not a harmless read command: it hashes assets, runs three Git subprocesses and can create output/control files. It must not be replayed from a report. The later A0 adaptation still needs a distinct frozen audit action/output graph, current full source/config/assets/storage compatibility, qualified subprocess custody or equivalent fresh evidence, persistent observer coverage and complete fit.

## 5. CPU supervision progression: October 31

| Activation | Outcome | Preserved meaning |
|---|---|---|
| 02:35 readiness | Local volumes failed a **396,210,733,056-byte** first-device threshold; **189 s** charged. | No runtime admission. |
| 03:09 rolling retention | Fresh capacity passed, but conservative smoke proof required **40,007 checkpoint slots**; RGB arrays alone were **13,549,890,816 bytes**, over the 10-GiB envelope. **418.4762844 s** charged. | A prospective source envelope, not measured output. Stopping at step five does not bound what can be written before interruption. |
| 03:33 fixture preparation | Supervisor versions 2/3 were consumed; independent timing, monitoring and closure proof remained incomplete. **1118.7639227 s** charged. | No counted complete batch. |
| 03:54 continuation | Two additional versions were consumed; the counted batch failed `TERMINAL_INCOMPLETE_PARENT_THREAD_CLOSURE`. **3280.499911 s** charged. | Parent seal had `evidence_complete=false` and `KeyError:14580`. Historical PID **14580** identity, membership and cause remain **UNKNOWN**. Later absence or numeric exit status cannot repair it. |
| 12:40 standing mandate | **2 primary + 2 expert + 2 expert-max** same-problem corrections exhausted; zero standing batches. | Pre-reconciliation evidence could be lost; a completion-port drain could exceed the deadline; the remaining identity path could discard a stream-close failure simultaneous with an image-read failure. Source stayed hard-refused. |

The producer's **11264.5853914-s** cumulative charge and old balances are historical and nontransferable. A closed packet cannot be restarted by renaming its version, changing hosts or copying its runner.

The full registered `cli_training_smoke` was not shortened to solve storage. Direct 12/resume 24 and both 100,000-step interruption horizons remain. A prospective latest-only option applies only to synthetic interruption jobs; stop readiness should observe committed checkpoint names rather than race pruning by reading payloads. The full cases, post-exit resume/state checks, publication counts and all physical liabilities still need admission.

## 6. New master, provenance investigation and reviewed boundary

The new master was separately planned after producer closure. Its documentary launch-provenance investigation connected historical session records and a possible current Node spawn path, but did not prove the complete creation/assignment/root/ownership/handle-lifetime chain. An immediate `IsProcessInJob` result does not enumerate enclosing jobs or establish ownership.

A subsequent actual Astra → Opus → Astra design/review cycle rejected creating a suspended uncontained process and assigning it later: creator death leaves an orphan interval. Owner approval adopted a **reduced-assurance CPU-only controlled subtree**, not strict-root equivalence:

- Actual persistent invoking Eval/parent **O** stays outside a fresh **Jguard**, still inside unknown ancestors. O alone holds the recorded noninheritable guard handle.
- Supervisor **S** is created suspended **atomically inside Jguard** through `JOB_LIST`, with explicit inherited handles excluding job handles. Identity, membership, capture and journal intent precede resume.
- S owns declared inner jobs. Every workload descendant remains in the guard. No breakaway, service/broker/scheduler escape, alternate parent or elevated fallback is permitted.
- Unknown ancestor limits, correlated termination, absent independent survival/final closure and delayed enforcement during blocking OS operations are accepted residual risks. Unbounded application waits, leaks, lost acquired faults or fabricated closure are not accepted.
- Kill-on-last-close mitigates O loss; it is not independent proof of final closure. Completion notifications are not universally guaranteed, and aggregate totals must still match complete retained creation identities/exits.
- O exclusively owns a retained, checksummed durable journal: `PENDING → JOB_READY → CREATED → RESUME_INTENT → RUNNING → TERMINAL_PREPARED → CLOSED_OBSERVED`. Failed flush is ambiguous. No replacement genesis, retrospective repair or “later absent” disposition reopens admission.
- Reconcile before releasing execution handles; witness the actual invoked run's return/raise; only then publish final closure and observe journal-lock finalization. A prepared seal or termination API success alone is insufficient.

The fixed process profile uses detached suspended creation and explicit NUL stdio. It is a source choice requiring current-context qualification, not proof that all helpers disappear on another host.

## 7. Latest bounded attempt: November 1

The original supervisor/parent seams were extended with fault preservation, bounded locks, fresh current-role capture, atomic guarded creation, read-back limits, journal replay checks, full accounting and finalization witnessing. No new trainer or generic runner was introduced.

The required full qualification graph remains **ten original cases / 17 original role closures**, plus **four actual probe processes**, giving **22 outer creation identities** including S:

1. `normal_blocking_ready`
2. `real_parser_failure`
3. `early_observer_exit`
4. `stale_gap_read_error`
5. `missing_sample`
6. `descendant`
7. `low_space`
8. `real_writer_overflow`
9. `publication_worker_shutdown`
10. `observer_shutdown_seal`

Additional actual probes cover surrogate owner loss, supervisor-target exit and target hang/declared termination. Injected low-level observations do not substitute for those real lifecycle cases. Every admitted batch must fit **240 s total, including 60 s closure, and 16 MiB all owned outputs**.

### What actually passed

- Syntax and source binding checks; fresh no-process owner/session capture.
- **19** covering serialization witnesses after the targeted repair.
- Four production-function read/stream-close combinations, each also carrying a distinct process-close failure; preserved acquired fault counts were **1, 3, 3, 4**.
- Conversion/archive checks for retained evidence, explicit incompleteness, unsupported details, too-small serialization refusal and unknown historical closure.
- Actual missing-source-admission refusal before any job/process creation.
- Final evidence readback and **27 artifact bindings**; disposable helpers/payload were byte-verified into an archive and removed.

The first executed covering witness failed: a successful compact reference was incorrectly modeled with an impossible failure-reference payload. Exact first-version source was recovered, checked against its original hash and preserved. The second correction fixed witness/producer correspondence, not a demonstrated production record-capacity defect. No capacity or acceptance relaxation was used.

### What blocked admission

| Blocker | Exact state |
|---|---|
| Physical metadata | Observed allocation unit **4096 B**. **275 output reservations + 122 regression paths = 8,282,112 B rounded**, before controls, finalization and metadata. No genuine prospective owner-attributable NTFS metadata upper bound was established. Geometry, free-space and current MFT measurements do not supply it. |
| Correction counter | `preparation_contract` requires `completed_corrections < 2`, rejecting the truthful completed total **2** despite maximum **2**. There is no encoded prior-only/active-correction lifecycle allowing a truthful freeze at one. This is an unrepaired admission-contract defect. |
| Downstream A0 | Full CPU qualification did not run. The distinct full audit action is also unsupported; a renamed tiny CPU case is not A0. |

**Two of two fresh completed correction attempts are consumed.** No third correction, counter decrement, draft reclassification or guard bypass was authorized. The complete CPU matrix/probes, A0, native build, device query and GPU work were **not run** in this activation.

Canonical derived evidence: [close](evidence/cpu-boundary-20261101170300071-d511bc26/close.json), [final verification](evidence/cpu-boundary-20261101170300071-d511bc26/closure-verification.json), [counter review](evidence/cpu-boundary-20261101170300071-d511bc26/counter-admission-review.json). Original close SHA-256: `78e643f396b1a4dec33a2a62dead52b9340aae36948bad7492a5a610fcf1c990`. Original master SHA-256: `09361614a2f76d76c86aa55c94d33bde1212f814595fdfe933507fe17f15769c`. Redacted portable bytes have separate manifest hashes and cannot be checked against those original hashes.

## 8. Accounting that survives a host change

| Dimension | Closed master state |
|---|---|
| Engineering charged | **27,120 s / 64 contributor-hours**; conservative charge, not measured active usage |
| Most recent charge | **6673.687105399964 s**: full source 3600 + parent 2400 + seal/contingency 673.687105399964; delegated research/review included within parent allocation |
| Readiness sublimit | 8 h total; **1680 s unspent** CPU/A0 reservation, outstanding reservations **0**, fresh correction allowance exhausted |
| Overall engineering arithmetic | 203,280 s remain inside 64 h, including the protected four-hour terminal allocation; this is not execution permission |
| GPU | **0 / 128 GPU-hours** under the new master; historical campaign usage is separate |
| Confirmation | **0 / 1** consumed under the new master |
| Calendar | Original anchor **2026-10-31T18:31:11.230472+00:00**, 30-day ceiling; no host-change reset |
| Runtime authority | **NONE**; closed activation, CPU/A0 unadmitted, M1 not ready |

## 9. What another host may conclude and what it still needs

A fresh pull of the published report can carry the documentary history, redacted derived receipts, helper source for inspection, and exact native/build-input overlay described in [source recovery](source/README.md). It cannot carry a valid old process/session identity, current capacity observation, qualified driver, license acceptance or scientific data by implication.

Before any resumed execution, obtain an explicit owner disposition of the exhausted correction allowance/counter defect and the physical-bound prerequisite. Do not silently implement a third correction because the edit is small. A different OS needs a separately reviewed platform boundary; Windows job-object evidence is not Linux containment proof. Repository policy, amended 2026-11-02, excludes only CUDA work; Vulkan on any vendor, NVIDIA included, is supported.

Then qualify the newly bound source, current owner/session, complete process/output graph, failure serialization, accounting, journal and physical controls. Run the full CPU matrix only after admission, then the distinct full A0 audit only after qualification. Build/native/hardware/scientific gates remain downstream and separately authorized. A new dataset, baseline, acceptance rule or resource grant must be recorded prospectively, not substituted into old receipts.

```text
Execution handoff
Goal: Continue the documented training-time investigation from its actual closed M0 state on a newly bound host; no old activation is live.
Done when: Portable files and reconstructed source verify; owner dispositions resolve the counter/physical prerequisites; full source, CPU and A0 gates pass before any separately authorized native/scientific work.
Authority and boundaries: This report authorizes documentation, inspection and offline source reconstruction only. No correction-count reset, historical replay, GPU/native/build/hardware or host configuration change is granted.
Prerequisites: Published report packet; compatible base/source reconstruction; separately provisioned and hash-matched assets/config/toolchain; explicit owner disposition; genuine physical bound; platform-specific containment and complete CPU/A0 admission.
Stop/escalate when: Required evidence is missing, redaction is mistaken for original-byte verification, a bound is invented, a closed counter/identity is reused, or current policy/authority is absent.
Readiness: Ready for portable documentary inspection/source recovery only. Runtime NOT READY; CPU/A0 unadmitted, M1 not ready, no qualified speedup.
```
