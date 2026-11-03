# Replicated-world dual-GPU execution plan

Status: **Meaningful dual-GPU training goal ACTIVE and UNMET; current H100
campaign RETIRED. C0–C3/W0 and W1–W3 passed within bounded proofs;
W4/W5 bounded evidence passed. Original W6 is a valid FAILED speed screen,
with no winner. An open goal or W7 closeout is not execution authority.**

Owner-approved2026-10-29: the [H100 capped campaign is RETIRED](#h100-owner-approved-retirement-and-path-forward--2026-10-29).
**H0/H1 PASSED within the fixed bounded scope; r5 H2
FAILED_OR_INCONCLUSIVE_STOPPED; H3 NOT EXECUTED.** Native remains default.

## End goal and anti-drift contract

**Deliver reproducible two-device native-objective training that reaches the
same approved quality usefully faster than the matched native baseline**, on
explicitly approved hardware and the preserved workload/configuration/precision/
horizon. It must retain ordinary changing-camera training, active appearance and
topology, one authoritative native update per logical step, and usable checkpoint
continuation. A successful proof, transport optimization or fixed-input benchmark
is not this deliverable.

**GOAL MET requires all of the following, not a selection of them:**

1. **Correct training and continuation.** Meet the existing
   [mathematical/ownership contract](#mathematical-and-ownership-contract) and
   [actual-consumer proof obligations](#proof-obligations), including real
   transport/merge, native state updates, topology changes and checkpoint
   stop/save/resume. Mechanical exactness for identical captured inputs does not
   establish spatial-gradient, full-update or whole-training equivalence.
2. **Qualified output quality.** Use prospectively approved numerical and quality
   bounds, seeded paired native/candidate runs with at least two repeats per arm,
   all six metrics, and the same108 held-out views and named views. Bind the
   metric/view identities and assess the actual trained outputs; do not substitute
   fixtures, finite losses or visual reassurance. Preserve the
   [original full-qualification requirements](#completion-evidence-and-recommendation).
3. **Useful end-to-end benefit.** Demonstrate the prospectively required reduction
   in time to the same approved quality against the matched native control.
   Report uncontaminated whole-training and time-to-quality measurements with
   the full required staging, transport, synchronization and checkpoint work
   accounted for under a frozen timing protocol. Step latency, GPU-only timing,
   independent-job throughput and summed overlapping intervals cannot replace it.
4. **Reproducible, safe evidence.** Retain source/config/input/device identities,
   complete process/lifecycle and finite accounting receipts, required checkpoints,
   numerical/quality results and paired timing evidence. Unresolved disqualifying
   correctness or safety evidence blocks qualification. Goal completion does not
   itself authorize production/default promotion.

The final spatial-gradient/full-update tolerances, quality bounds, target quality,
minimum useful end-to-end gain and exact comparison protocol must be approved
**before qualification runs**, not selected after seeing results. Existing screen
thresholds and earlier hardware envelopes do not fill these gaps. Existing H2
comparisons and H3 every-pair thresholds remain unchanged; both are intermediate gates.

**Every proposed work item must name:** the unmet goal criterion it addresses,
the decision its evidence can change, existing evidence to reuse, the minimum new
evidence and finite resource allowance, and its pass/stop action. If it cannot
change that decision, do not do it. No replay of settled proofs, new cut/backend/
transport searches, diagnostic campaigns or infrastructure work merely to keep
the queue moving; necessary repairs must unlock a named acceptance gap.

The current terminal outcome is **H100 RETIRED / NO QUALIFIED SOLUTION; goal
UNMET**, not permission to iterate until something passes. The only next class
of work in the [approved retirement path](#h100-owner-approved-retirement-and-path-forward--2026-10-29)
is one bounded read-only/CPU decision review. It ends with either a defensible,
fully costed qualification proposal or a documented no-go and continued native
fallback; a proposal is not launch authority. A future proposal must cover the
path through full quality/end-to-end qualification, not just another H2/H3 screen.
The393-update/eleven-checkpoint arithmetic below funds only that screen, not the
end goal, and is not an approved allowance.

Stop the current line when its required evidence is unavailable, its complete
program is unaffordable, or a mandatory correctness/safety/performance gate fails.
Record the terminal reason and leave the goal UNMET. Any new candidate, resource
increase, acceptance change or execution campaign requires separate explicit owner
approval; old counters, failures and uncertainty remain visible.

## H100 — Heterogeneous workload compensation

**OWNER-APPROVED RETIRED —2026-10-29. H0/H1 PASSED; r5 H2
FAILED_OR_INCONCLUSIVE_STOPPED; H3 NOT EXECUTED.** The
[retirement and path forward](#h100-owner-approved-retirement-and-path-forward--2026-10-29)
supersedes execution authority for this capped campaign. Original protocol,
continuation permissions, schedules and gates below are **historical
specification, not live launch authority**; the closed failure dispositions
remain immutable. No retry, cap increase or event-policy relaxation is approved.

The retired finite package was a bounded owner-specific NVIDIA **Vulkan**
exception; CUDA remains forbidden and the general deprecated-NVIDIA policy is
unchanged. It granted no unbounded NVIDIA work or production scheduling feature.
Original W6 remains valid FAILED, W7 remains open, and the meaningful training
goal remains ACTIVE/UNMET. Old attempts/counters are not reset. D5's engine
timeout remains unresolved; D9's short pass does not exonerate it.

### H100 fixed workload and invariants

- Keep requested **and enforced100W on both selected physical UUIDs before,
  during and after** every arm. The existing persistent enforcer stays100W;
  its historical task name is not permission to restore130W. No other power,
  clock, fan, driver or scheduler policy change.
- Freeze physical **A=authority, B=worker** for both world arms, with no role
  sweep. For H=2880, A owns `[0,cut)`, B owns `[cut,H)`: control1472
  (51.1%/48.9%), candidate1280 (44.4%/55.6%), both interior cuts64-aligned.
  Candidate1280 is an **unverified seed**, from concurrent native means
  A229.955742ms/B184.657988ms, not optimality or world-rate evidence. Freeze1280
  before GPU launch; actual world critical-path evidence accepts/rejects it.
  No third-cut search or mid-run adaptation.
- Restore the same full protected source10000 independently for every arm,
  never the preceding endpoint; preserve original horizon30000, input847,
  full objective, precision, config and sampler, staged PPISP and bilagrid auto.
  No shrinking, frozen appearance/topology, larger batch or independent-job
  throughput substitute. Retain source NaN mean-map semantics and bind the new
  cut-dependent map context correctly.
- Own every global pixel exactly once; preserve global dimensions, intrinsics,
  masks, pyramid phase and existing blur halo. No per-card loss normalization
  or learning-rate compensation. **Sum complementary gradients, never average
  by rank**; authority alone owns optimizer, appearance, topology and checkpoint.
  Full replication, projection and transfer costs remain; a split does not
  reduce all bytes.

### H0 — Proof-runner plumbing and frozen preflight

**Plumbing, CPU checks and r2 watchdog readiness PASSED.** This is
small plumbing in the existing replicated-world proof path, not a new trainer/
runtime scheduler. World source proofs accept an explicit interior64-aligned cut
below2880; `image-strip-source-run` requires `--cut` with its explicit world
selector and refuses it for native/row/camera/grid modes before device work.
Native-map control uses the cut only as comparison metadata, not a partition.

Add explicit validated world-proof cut selection, invoking the existing executor
hook before first dispatch. Keep native/row/camera defaults unchanged and refuse
world-only options in wrong modes before device work. Bind requested **and
independently observed** authority/worker owned domains, full H, roles/device IDs,
source/input/generation identity and actual worker provenance; requested-only
receipts are not proof. Propagate cut-dependent native-map context/hash matching
and remove incorrect constant receipts. Native-map control has no executor:
its cut is context metadata, not an actual partition. No kernel, transport,
synchronization or math redesign; a newly required broader change needs separate
scope, not automatic expansion.

Before GPU work freeze actual final source/build/toolchain/protected-source/
config/input/device bindings and the complete manifest. Use the dev batch build
only if C++ changes; run affected CPU argument/refusal checks and the final
headless gate once on final code. Reuse valid unaffected historical evidence and
enumerate invalidated receipt dependencies. Preflight **all arms before first
launch**: fresh output directories with existing parents, disk≥10GiB after
worst-case planned growth, current VRAM headroom, and no killing foreign jobs.
Parent is sole build/GPU/check owner. Count every actual process, child, update,
reference, checkpoint, CPU proof and attempt. The frozen complete manifest is a
prerequisite, not another routine owner-approval loop for this bounded design.

### H0 execution — 2026-10-29

H0 installs the validated cut through the existing idle executor hook and binds
it to native-map context equality, comparison extents and source receipts.
Authority and worker ownership are observed from their process-local Vulkan
contexts before reset; receipts bind full height, generation, physical device
roles, actual worker PID and source/input identities. Shared metadata requires
**wire17/world schema2**; no kernel, numerical gate, transport algorithm or GPU
synchronization change was made. Old wire16 route receipts cannot qualify this
binary; a1472 native-map context cannot qualify1280.

The Windows Vulkan dev batch build passed in177.137s with GUI/patented support
off, MSVC19.44.35229, Slang2026.12.0.1 and Vulkan SDK1.4.363.0. Final proof binary
SHA256 is `951c52365774fb3bf5d38599c789c793b1e430eee2b50352d229734b0ec68b2d`.
CPU arm/cut/ownership checks passed; the finite validator passed261 cases with
zero failures; seven real CLI malformed/wrong-mode refusal cases passed without
opening source/output; the final headless gate passed17/17 in10.12s. One failed
unqualified batch lookup preceded the actual dev build and is retained separately.
Private receipts: `h0b-build-cpu-headless.json`, `h0-cli-refusals.json`.

The initial H0 attempt exercised the required existing watchdog before GPU work.
Readiness failed with Windows access denied for `LiveKernelReports/WATCHDOG`;
its owned worker exited0, cleanup completed and no forced termination occurred
(`h0-watchdog-admission.json`). The current token also cannot query the protected
power-enforcer task. Both cards independently reported requested/enforced100W;
no power policy or permissions were changed.

**Initial disposition: H100 GPU admission BLOCKED.** H1 source/finite invocations0,
completed updates0, native FWD/BWD references0, checkpoints0 and native CPU source
config proofs0. H0 separately ran two CPU proof fixtures and seven CLI refusal
invocations plus the17-case headless gate. H2/H3 are bypassed, not failed timing
screens. No performance bottleneck was measured; observed1280 GPU ownership,
numerical admission and compensation remain unverified. Historical23 preparation/
18 substantive repairs and the original W6 FAILED result are unchanged.
Continue only from a session with the required existing watchdog access, with
fresh binding/resource checks and labels; do not bypass safety or reset counters.

### H100 continuation — 2026-10-29, r2

After access was restored, the existing watchdog passed readiness and clean
shutdown. Fresh r2 labels, inherited protected identities, a complete31-spec
manifest and resource preflight were frozen without resetting historical counts.
Private runner checks exercised retained native config receipts, rejected changed
training settings/foreign checkpoints, preserved intentional unbounded config
`Infinity`, distinguished reference attempts from completed references, and
proved suspended owned-job launch/resume/accounting with a harmless command.
No training setting, native numerical gate, power policy or permission was changed.

The native CPU source-config proof and1280 native-map passed. The1280 real route
returned exit0/native `accepted=true`, completed one update, and observed A's
`[0,1280)` / B's `[1280,2880)` domains at full height2880 on the intended distinct
devices, with wire17/world schema2 and unchanged source/input hashes.
**H1 nevertheless STOPPED:** the route's Windows accounting job recorded three
processes rather than the frozen authority-plus-one-worker count of two.
Authority PID14164 and worker PID14148 are identified; the extra job member's
PID/image is not captured. The receipt's `other_native_children=1` is an aggregate
accounting classification, not proof that another native/GPU process ran.
All job members had exited; no owned termination was needed.
Read-only tracing through `ImageStripExecutor.cpp` and `Subprocess.cpp` found
one direct worker `CreateProcessW`, with no explicit shell/helper launch.
Historical job-member PID/image/parent/command-line evidence is unavailable;
source inspection cannot identify the excess process.

Actual campaign totals: **two completed updates, one native CPU config proof,
zero checkpoints, zero native FWD/BWD references**; two GPU authority invocations,
one CPU invocation, one identified worker and one unidentified excess job member.
No incomplete update/reference count is unknown. The numerical proof and all five
finite cases were not launched; H2/H3 were bypassed, with no retry or replacement.
The watchdog remained active60.0718s after the last native outcome and exited0
cleanly; no new dump or matching bounded System/Application fault event was
observed. Each card had1085 read-only100ms samples, no sampler error or gap>200ms;
requested/enforced caps remained100W in the retained power receipts.

Private r2 evidence: `h100-r2-h1.gate.json`, `h100-r2-h1.packet.json`,
`h100-r2-h1-route1280.result.json`, `private-plumbing-smoke.json`, `close.json`.
Close status is `FAILED_OR_INCONCLUSIVE_STOPPED`. Full1280 numerical/consumer
admission, compensation and performance bottleneck remain unverified. Native
remains default, original W6 stays FAILED and W7/the meaningful training goal
remain open/unmet. Any further GPU attempt needs explicit authority; this stop
does not authorize increasing the child cap or replaying the route.

### H100 accounting investigation — 2026-10-29, CPU-only

No native/GPU invocation was made and no r2 receipt, driver, manifest, counter or
cap was changed. The retained binary SHA256 and all1692 bound source identities
were checked: the only source-list mismatch was the already documented
post-closure Vulkan README, which matched its parent-close identity. All three
post-closure documentation identities matched before this plan amendment.
Security4688 had no events in the bounded route window; the Sysmon operational
log was absent. Historical identity of r2's excess member remains **UNKNOWN**.

A standalone Python/Win32 CPU fixture associated a completion port before
suspended authority assignment/resume, retained process handles, captured live
image/parent/command-line/creation-time/job-membership evidence, and reconciled
notifications against aggregate accounting and active PID-list snapshots:

| CPU-only case | Final total/active/terminated | Additional observed member |
|---|---|---|
| Solo authority | 1/0/0 | None |
| Authority + production-flags worker, outer job only | 3/0/0 | `conhost.exe`, PID9564, parent worker14760 |
| Same worker with inner kill-on-close job | 3/0/0 | `conhost.exe`, PID11712, parent worker9824 |
| Authority + flags-zero worker | 2/0/0 | None |
| Matched production-flags worker minus `CREATE_NO_WINDOW` only | 2/0/0 | None |

All five cases reconciled with complete live identities and zero errors; all
owned members exited and authorities were reaped without forced termination.
Both observed console helpers ran `conhost.exe 0xffffffff -ForceV1`. The paired
inner-job control did not duplicate accounting: three distinct PIDs were observed.
The matched console control demonstrates a console-helper cause for the excess
count **in this CPU fixture**; attribution of the historical r2 member to that
helper remains **[INFERENCE]**, not recovered identity evidence.

Fixture limits: Python console executables, no production handle-list/std-handle
plumbing, inherited environment, and no native/GPU execution. The flags-zero
case is not a proposed production launcher change. Detailed private receipts
are `job-accounting-proof.json`, `job-accounting-matched-proof.json` and
`historical-evidence.json` under the separate accounting-investigation label.
The standalone observer is verified, **not integrated into the frozen driver**.

Before any separately authorized native attempt, integrate identity capture into
a fresh runner and freeze it with fresh bindings. Windows job notifications are
[not guaranteed](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_associate_completion_port);
missing identities, notification/accounting mismatch or unreconciled membership
must fail closed. Do not subtract a presumed console helper, increase the
two-process expectation, or relabel r2 admission from these fixtures. Any launch
or gate-contract change needs explicit approval and its own CPU validation.
H1 remains stopped; H2/H3 remain unlaunched. Campaign consumption remains two
updates, one native CPU config proof, zero checkpoints and zero references.

### H100 helper-budget amendment — 2026-10-29

**Owner-approved: preserve the launcher; explicitly budget an identified OS
console helper. Preparation and CPU validation only; no native/GPU retry
authorized.** The existing worker-launch flags, native-worker allowance, native
objective/precision, power policy and numerical gates remain unchanged.
This amendment applies only to a future freshly bound packet; r2 remains closed
and its unidentified excess member is not retrospectively reclassified.

An eligible world arm may have authority + at most one native worker + at most
one separately counted OS helper. CPU-proof and solo arms allow zero workers
and zero helpers. No generic three-process allowance: each process needs a
complete live PID/creation-time/image/parent/command-line/job-membership identity.
The native worker must match its declared provenance and executable, with the
authority as parent. A helper must be the frozen canonical system `conhost.exe`,
with a valid Microsoft Windows signature and matching executable bytes/SHA256,
parented by the identified worker, with the observed console-host command
`conhost.exe 0xffffffff -ForceV1`. A matching basename is insufficient.

Unknown or extra native members, a second helper, wrong path/hash/parent/command,
missing identity or notification, PID reuse ambiguity, incomplete cleanup, or
aggregate/unique-member disagreement fails admission. Helpers are reported
separately from native workers and unknowns, never subtracted by assumption.
The original329-update/10-checkpoint/13-CPU-proof/two-reference caps are unchanged.
A fresh runner must seed the two updates and one CPU proof already consumed,
leaving at most327 updates and12 CPU proofs; the historical excess remains
unidentified in its retained accounting.

The fresh runner must bind its observer code, helper executable/signature and
historical baseline receipts. No old sealed manifest or post-closure hash may
be silently reused as a new freeze. Native entrypoints remain disabled during
this preparation; a separately authorized attempt still requires fresh source/
effective-config/resource/watchdog bindings and explicit finite execution scope.

The fresh private `helper-budget-20261029` runner integrates a completion-port
observer and identity-based process admission, including CPU-proof rows. It
binds the retained r2 closure exactly once, explicitly records separate worker/
helper/unknown counts, and checks observer/helper dependencies at future freeze
and admission. All campaign CLI actions and direct native execution entrypoints
currently refuse before process launch or ledger writes. No manifest was made
or frozen; the fresh runner is not native-execution authority.

Final CPU verification passed: real solo authority admitted; production-flags
nested worker with inherited handle-list/std-handle pipes admitted exactly one
worker and one real system console helper; an extra live `pythonw.exe` descendant
was captured and rejected. Forced owned-job cleanup reached active0 with
signaled retained handles/exit codes but remained rejected. Missing EXIT
notifications after forced termination were not waived. Fourteen negative
admission fixtures rejected missing identities/notifications, untrusted helper
bindings, foreign identity/ancestry/command and exceeded worker/helper budgets.
An injected incomplete authority identity refused before resume; the actual
suspended Python authority never wrote its execution sentinel and was cleaned
up through its owned job.

The runner integration harness passed20 checks covering real help/CLI refusals,
direct native-entry refusals, CPU contract validation, once-only historical
accounting, the runner's admission wrapper on captured live process evidence,
and conflicting worker-PID rejection. These are CPU/private-runner checks, not
new native source/config proofs, GPU admission or speed evidence. The first
cleanup-smoke failure is retained alongside passing final evidence.

Receipts: `cpu-smoke-002/smoke.json`, `runner-cpu-validation.json` and
`runner-integration-receipt.json` under the new private helper-budget label.
The source/effective-config/native-map provenance and finite continuation
schedule remain explicitly outstanding: omitted consumed rows are not fresh
successes, and r2's native `accepted=true` is not complete H1 admission.

### H100 r3 — Owner-approved finite continuation

**Owner-approved2026-10-29: the fresh source-numerical-proof requalifies route
admission; unchanged caps.** This supersedes the preparation-only restriction
for the finite continuation below, not the historical r2 disposition. The
standalone route is not replayed and r2 remains FAILED_OR_INCONCLUSIVE_STOPPED
with unidentified historical excess membership.

Freshly hash-bind the retained r2 CPU-source proof/result and1280 native-map
spec/result/metadata/binary as historical provenance, together with unchanged
native/source/toolchain/protected-config/input dependencies. Reuse does not
represent a new execution or consume another CPU proof/update. No literal
native-map context normalization or unexplained identity refresh is allowed.

Run the unexecuted source-numerical-proof once at1280, then the five existing
finite cases in their original order. The numerical command executes the real
source candidate route and must freshly pass its native ownership/device/PID
audit, external whole-job worker/helper identity admission, and every existing
numerical/native-repeat/consumer/reference gate. Its fresh route evidence is
explicitly accepted as the outstanding route qualification; the failed r2
packet is not used as process admission. Any missing evidence stops H1.

Remaining H1 allowance: **six GPU authority invocations, seven full updates,
two whole-native FWD/BWD references, zero new CPU-source proofs and zero
checkpoints**. With consumed r2 work, H1 remains eight GPU invocations/nine
updates/one CPU proof/two references. No standalone route, native-map or
CPU-source replay; no replacement or retry after failure.

Only complete H1 admission allows the original H2 and H3 schedule and gates
below. Remaining prospective total is327 updates, ten checkpoints, twelve CPU
proofs and two references; consumed work keeps the original H100 total caps
at329/10/13/two. Retain historical23 preparation/18 substantive repair counters.
Freeze fresh labels, driver/observer/helper/authorization/provenance identities,
current source/effective-config/resource bindings and watchdog readiness before
native launch. Keep requested/enforced100W, fixed device roles, full native
workload,100ms read-only observations and≥60s post-outcome watchdog retention.
Any failed/inconclusive gate stops downstream work without automatic retry.

### H100 r3 outcome — 2026-10-29

**FAILED_OR_INCONCLUSIVE_STOPPED.** Fresh readiness, provenance/resource checks,
final16-check CPU validation and sealed-manifest safety review passed. The
unchanged native binary ran only `replicated-world-source-numerical-proof`.
It exited0, completed one full update and two whole-native FWD/BWD references,
and emitted native `accepted=true` with source-consumer qualification. Its
fresh ownership audit observed A`[0,1280)` and B`[1280,2880)` at full height2880,
wire17/world schema2, unchanged protected/effective-config/input identities,
and no worker optimizer state. This is retained native numerical evidence,
**not complete H1/campaign admission**.

The external observer identified and reconciled all three job members:
authority PID11152, worker PID2564, and signed system `conhost.exe` PID15852,
parented by worker2564. Helper path/bytes/SHA256 matched the frozen Windows
binding. Its actual command was `conhost.exe 0x4`, not the CPU-fixture-derived
frozen command `conhost.exe 0xffffffff -ForceV1`; strict helper admission
therefore rejected it. The helper's identity is known. The receipt category
`unknown_processes=1` means **unadmitted identity/command classification**, not
an uncaptured PID. Historical r2 excess identity remains UNKNOWN.

All job members exited0, active count0, with signaled retained handles, complete
notifications, no observer errors and no forced cleanup. The watchdog remained
active60.2348s after the last native outcome, exited0 and reported no new dump.
Bounded System/Application queries completed without matching fault events.
Both cards had964 read-only100ms samples, no sampler errors and no gaps>200ms;
requested/enforced caps remained100W in the retained power receipts. These
observations do not resolve historical D5 stability or establish speedup.

The five finite cases and all H2/H3 work were bypassed. r3 consumed one update,
two references, one authority and one worker; no new native CPU config proof or
checkpoint. Cumulative H100 consumption is **three updates, one CPU proof,
two completed references, zero checkpoints**, four primary native invocations,
two identified workers, one historical unidentified excess and one currently
identified but unadmitted helper. Reference attempts are two; no reference
completion is unknown. Numerical caps were not exceeded. `within_caps=false`
and `unknown_actuals` in closure additionally encode the failed process
admission; they do not mean an unknown update/reference count.

Evidence under the private `replicated-world-h100-20261029-r3` label:
`manifest.frozen.json`, `manifest.seal.json`, `h100-r3-h1-numerical1280.result.json`,
`h100-r3-h1.packet.json`, `h100-r3-h1.gate.json`, `close.json`, and the original
native output's `replicated-world-route.jsonl`. No retry, allowlist widening,
retrospective relabeling or downstream GPU launch was performed. The two-reference
allowance is exhausted. Further native work requires a separately approved
contract/schedule; this closed packet cannot supply retry authority.

### H100 r4 — Owner-approved supplemental evidence admission

The owner selected **supplemental evidence reassessment; unchanged caps** after
the r3 stop. This is an explicit post-run acceptance amendment, not a claim that
r3 passed its original frozen contract. Preserve all r2/r3 failed receipts and
write a separate hash-bound supplemental decision. The Windows console-host
[parser](https://github.com/microsoft/terminal/blob/main/src/host/ConsoleArguments.cpp#L375-L400)
accepts `0x4` as a server-handle argument. Freeze only the two observed helper
forms: `conhost.exe 0x4` and `conhost.exe 0xffffffff -ForceV1`; all signed-image,
parent, identity, member-count, notification and exit-accounting gates remain.

Offline reassessment must recheck the complete original numerical/source-consumer
validator, not merely native `accepted=true`. Admit the captured r3 helper only
if every other process and native gate passes. Bind the original frozen packet,
raw receipts, reference completions, retained CPU/map proofs and protected source
identities. Record the original classification and its explicitly approved
effective helper classification; do not erase the historical r2 unknown member.

Only a passing supplemental decision permits five fresh finite H1 cases, then
the unchanged conditional H2/H3 schedule. No numerical, route, map or H1 CPU
replay; no new reference attempt. Already consumed: three updates, one CPU proof,
two references, zero checkpoints. Remaining:326 updates, twelve CPU proofs,
ten checkpoints, zero references. Total caps remain329/10/13/two; historical
23 preparation/18 substantive repair counters remain consumed.

Use a fresh r4 authorization, provenance/resource bindings, labels, helper
identities, watchdog readiness and sealed manifest. Preserve fixed roles,
requested/enforced100W, full native workload and all original timing gates.
Any failed/inconclusive gate stops downstream work without automatic retry.

### H100 r4 outcome — 2026-10-29

**FAILED_OR_INCONCLUSIVE_STOPPED.** Owner-approved supplemental reassessment
passed the original complete numerical validator and amended helper admission.
The original r2/r3 failed receipts remain immutable. Twenty helper/admission and
31 runner CPU checks passed, the scoped safety review found no blockers, fresh
watchdog/resource/source bindings passed, and the new r4 manifest was sealed.
No numerical/reference replay or native-source change occurred.

Finite `full_authority`, `full_worker` and `interior_odd` passed, two updates each.
The fourth invocation, `invalid_unaligned`, exited0 and emitted native
`world_fault_result accepted=true`: invalid cut65 was refused, with zero
dispatches, captures, publications or updates. Its process admission nevertheless
failed; `invalid_extent` was not launched and H2/H3 were bypassed.

All three fourth-invocation identities were captured: authority16372,
worker5404 and signed system conhost9092, parented by worker5404, with approved
`conhost.exe 0x4`. All three NEW notifications arrived, but only the authority
EXIT notification arrived before the bounded drain ended. Aggregate active count
reached0. Every retained process handle signaled; exit codes were0/1/1.
No owned cleanup was required, no process identity is unknown, and no update or
reference completion is unknown. Missing worker/helper EXIT notifications caused
strict reconciliation to fail. The original observer already accepts both
normal and abnormal exit notification types; exit status1 is not itself evidence
of an unhandled notification type.

Microsoft documents [job completion notifications](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_associate_completion_port)
as non-guaranteed except notification-limit messages. The retained evidence
cannot distinguish late delivery from non-delivery or another unobserved cause.
Do not replace the frozen notification gate or retrospectively admit this
packet without separate owner approval. The closed packet is not retry authority.

The watchdog remained active60.2396s after the last native outcome and exited0
with clean cleanup and no new dump. Bounded System/Application queries completed
without matching faults. Both cards had1404 read-only100ms samples, no sampler
errors or gaps>200ms; requested/enforced caps remained100W. Historical D5 remains
unresolved and no timing/speedup claim follows.

r4 consumed six updates, four authority invocations, four workers and four
verified helpers; no new CPU proof, reference or checkpoint. Cumulative H100:
**nine updates, one CPU proof, two completed references, zero checkpoints**,
eight primary native invocations, six workers, five classified helpers and the
one historical r2 unidentified excess. Remaining original numeric allowances:
320 updates, twelve CPU proofs, ten checkpoints and zero references.
Closure `unknown_actuals` names the failed process-notification admission,
not an unknown update/reference completion or excess numeric consumption.

Evidence under private `replicated-world-h100-20261029-r4`:
`supplemental_admission.json`, `manifest.frozen.json`, `manifest.seal.json`,
`h100-r4-h1-finite-invalid_unaligned.result.json`, `h100-r4-h1.packet.json`,
`h100-r4-h1.gate.json`, `close.json` and the raw finite JSONL.
No automatic native retry, notification-gate weakening or downstream GPU launch
was performed. Offline investigation may continue; new execution needs a fresh,
separately authorized contract and bindings.

Offline CPU fixtures then observed ordinary exit0, ordinary exit1 and abrupt
exit1 through the unchanged observer, exact worker flags and nested job. All
three delivered complete notifications and reconciled; the missing-event cause
was not reproduced. The CPU Python authority inherited its console, unlike the
native GUI authority; an initial `CREATE_NO_WINDOW` Python-authority fixture
created an additional authority-owned console helper and stopped before the
remaining cases. Both fixture versions and outcomes are preserved under private
`replicated-world-notification-20261029`; no native/GPU work or gate amendment
occurred in this investigation. Final source archives and receipt identities
are recorded in `parent-continuation-close.json`.

### H100 r5 — Owner-approved authoritative exit evidence

The owner selected **authoritative exit proof; supplemental evidence reuse**.
This explicitly amends the process-closure acceptance contract. Ordinary job
notifications remain diagnostic; their delivery is not mandatory when complete
independent closure proof exists. Require every historical member's captured live
identity, signed-image/parent/membership checks, exact aggregate-count coverage,
one signaled retained handle and known exit status per member, aggregate active
count0 and no forced cleanup. Unknown identity, capture failure, unsignaled or
missing/duplicate/extra handle evidence, inconsistent accounting, or an excess
worker/helper remains a failure. Never synthesize missing notifications.

After CPU behavioral validation and scoped safety review, separately reassess
all four retained r4 finite cases through the complete original native validator
and new process-closure contract. Only the explicitly superseded notification
delivery failure may be removed from the derived admission view. Preserve the
original failed r4 packet and closure, raw notifications and original errors.
Retain the accepted r3 numerical/reference supplement and historical CPU/map
proofs under their exact identities; no numerical or positive/refusal replay.

A passing supplemental decision permits only fresh `invalid_extent` to finish
H1, then the unchanged conditional H2/H3 schedule and timing gates. Before every
arm, bind the fresh r5 authorization, observer/closure policy, supplemental chain,
source/config/resources,100W caps, fixed roles, readiness and sealed manifest.
Consumed counts remain nine updates, one CPU proof, two references and zero
checkpoints; remaining320 updates, twelve CPU proofs, ten checkpoints and zero
references. Total caps329/10/13/two and historical23/18 are unchanged. Any
failed/inconclusive gate stops downstream work without automatic retry.

### H100 r5 outcome — 2026-10-29

**H1 PASSED; H2 FAILED_OR_INCONCLUSIVE_STOPPED; H3 BYPASSED.**
The owner-approved authoritative-exit supplement passed all four retained finite
validators and the inherited numerical/reference chain. CPU validation passed
45 closure/admission cases, three live Python process trees and33 runner cases;
scoped safety review found no blockers. Fresh source/resource bindings and the
r5 manifest were sealed. Fresh `invalid_extent` passed with zero updates.
Original r2/r3/r4 failures remain immutable; H1 admission is the separately
approved combined evidence, not retrospective relabeling of those packets.

H2 ran NativeA, then part of World1472. NativeA exited0, completed32 updates and
published checkpoint10032. Its continuous24 elapsed was5.9708018s, mean
248.783408ms; early12 was3.4469718s and late12 was2.5238285s. These are retained
CPU diagnostic measurements, not a qualified solo baseline or speedup claim.
The five postpacket native CPU config proofs were bypassed when the packet
failed. World1280, NativeB and every H3 arm were not launched.

During World1472 the frozen packet-wide event selector found Application/WER
event1001, record5349, `RADAR_PRE_LEAK_64`, at14:38:03.984656UTC, naming
`g1_native_proof.exe`. The wrapper executed owned `taskkill /PID 2352 /T /F`;
cleanup returned0 at14:38:04.853949UTC. Authority2352, worker15980 and signed
helper13376 subsequently had signaled retained handles and exit codes1.
`OwnedJob.required_owned_cleanup=false` only means the finisher found the tree
already exited; it does **not** mean no forced native termination occurred.

The exact retained event XML contains no target PID/creation identity, exception
code, allocation evidence or leak measurement. Its `System/Execution` PID4988 is
the event publisher, not demonstrated target attribution. NativeA PID3976 had
already exited0; delayed reporting from that process is not excluded. Three
report attachment paths were unavailable and `StorePath=NULL`. The report is a
memory-related diagnostic, not independent proof of a crash, leak or GPU reset;
it also does not establish absence of a leak. The frozen fatal gate remains
failed. No selector relaxation or native retry was performed.

Offline reconciliation found **23 consecutive completed World1472 callbacks**
through10023, paired with23 ownership records, despite the closed wrapper
reporting zero World updates. No terminal native receipt exists. Preserve the
incorrect original `close.json` count41 as evidence, never as a new consumed
seed. Confirmed cumulative completion is **at least64 updates**, with a
conservative frozen-row upper bound73 and additional unacknowledged completion
0–9 UNKNOWN. Do not call this an exact64-update measurement or assume the
interrupted update did not complete. No eligible World checkpoint10032 exists.

Cumulative known counts otherwise remain one CPU proof, two completed references
and attempts, one checkpoint, eleven primary native invocations, eight workers,
seven classified helpers and one historical r2 unidentified excess. Reference
completion is known; interrupted update completion is not. The original total
caps remain329/10/13/two. Remaining update allowance is an uncertain256–265,
not the closed receipt's288; CPU/checkpoint/reference allowances are12/nine/zero.
The unknown completion and fatal event block further admission.

The exception path also closed stdout/stderr destinations before pipe readers
finished, producing two `write to closed file` errors and empty logs. A separate
native-disabled prospective runner preserves consecutive callback lower bounds,
keeps missing-terminal accounting incomplete and stops/joins readers before
closing destinations. Two real CPU child fault fixtures, prefixes20 and23,
preserved262157 bytes on each output channel, joined every reader and produced
no closed-stream error. A scoped review found no blockers. Neither original
r5 code nor receipts were changed. This repair grants no execution authority.

H1 retained the watchdog60.7076s after outcome, no matching fault and1665 samples
per card. H2 retained it60.0348s with clean exit0 and no new dump;3494 samples
per card had no sampler errors or gaps>200ms. Requested/enforced100W remained in
the retained arm receipts. H2's repeated event observations refer to the same
WER record, not multiple demonstrated faults. Historical D5 remains unresolved.

Private evidence: `replicated-world-h100-20261029-r5` contains the sealed packet,
H1/H2 gates, raw outputs, `wer-record-5349.xml`, `close.json`, `cost-analysis.json`
and final `parent-continuation-close.json`. The separate
`replicated-world-runner-hardening-20261029/offline-consumption-reconciliation.json`
hash-binds the corrected lower bound and uncertainty; its verified decision was
appended once to the historical ledger without changing the failed campaign.
No complete World timing interval exists: compensation, exposed fixed/transport
critical-path cost, faster solo and every speed inequality remain UNKNOWN.
Native remains default, original W6 remains FAILED and the training goal unmet.

### H100 owner-approved retirement and path forward — 2026-10-29

**Current authority: retire this capped campaign; no further native/GPU work.**
The owner approved retirement and this documentation decision following the
Astra max consultation, not an execution, cap or fault-policy amendment.
H0/H1 remain passed within their bounded scope; r5 H2 remains
FAILED_OR_INCONCLUSIVE_STOPPED and H3 was not executed. Preserve every original
failed packet, closure, ledger entry and the separate immutable reconciliation.
Campaign-relative advisory evidence:
`replicated-world-runner-hardening-20261029/astra-max-consultation.json`
(consultation paraphrase plus parent adjudication of the canonical H3 schedule).

**The complete original program is unaffordable under the unchanged caps.**
Historical completion remains64–73, with additional0–9 UNKNOWN. A proposed
conservative charge73 is a budget reserve, not an exact completion count or an
already authorized resumption rule. Using that reserve leaves256 updates,
nine checkpoints, twelve CPU config proofs and zero references under the
original329-update/ten-checkpoint/thirteen-CPU-proof/two-reference caps:

- Even reusing NativeA would require three remaining H2 arms ×32 plus six
  H3 arms ×32 =288 new updates:73+288=361, exceeding329 by32.
  Even the optimistic lower bound64+288=352 exceeds329 by23.
  NativeA reuse is not recommended: its retained timing is not a qualified
  matched solo baseline.
- One complete fresh matched H2 requires128 updates and conditional original
  H3 requires192:320 new updates, hence73+320=393 conservatively
  (even64+320=384 exceeds329). Ten fresh checkpoints plus the existing one
  would total11, exceeding the original ten. The twelve fresh CPU config
  proofs plus the existing one can fit thirteen; references remain exhausted
  at two completed references/attempts. No new references are available.

These totals demonstrate infeasibility, **not approval of393 updates or eleven
checkpoints as new caps**. No H2-only consolation run, isolated World success,
recycling of failed packets, retry, counter reset, unqualified NativeA baseline
or exhausted-reference replay is authorized.

**Reachable next work is one bounded read-only/CPU decision review**, not a
new native campaign: review authoritative `RADAR_PRE_LEAK_64` semantics for the
relevant Windows build and correlate only retained report/process evidence.
Keep historical target identity, leak/crash/GPU-reset causality and D5 unresolved
where evidence is absent. Publisher PID4988 is not the target PID; the three
unavailable attachments and `StorePath=NULL` remain unavailable evidence, not
grounds for repeated missing-file queries or exoneration by a healthy new run.
The native-disabled pipe-drain/accounting repair was already exercised; do not
replay settled H0/H1, rebuild unchanged native code or rerun full gates.

Any prospective event design must distinguish **raw capture, process
attribution and disposition**. Potentially relevant unattributed RADAR reports
remain fail-closed; global driver faults cannot require a target PID to count.
This review does not whitelist an event name, relax the frozen fault gate or
retroactively change the r5 outcome.

**Any renewed campaign is a PROPOSAL requiring separate explicit owner approval
of a complete, affordable contract before execution.** Such a proposal must:

- Acknowledge unresolved WER/D5 evidence and historical completion64–73;
  reserve charge73 conservatively, reclaiming none of the uncertainty.
- Fund the entire fresh matched H2 and conditional **original** six-arm H3
  across every cap, including attempts, processes, children, updates,
  checkpoints, CPU proofs and references. Prefer one fresh matched H2 over
  reusing NativeA; no retries, replacement arms/pairs or sweeps. Every original
  correctness, source, lifecycle and speed threshold stays unchanged.
- Inherit the separately approved H1 evidence only while exact native/source/
  config/precision/input/device/wire bindings remain valid. References are
  exhausted; a binding-breaking native fix without funded requalification is a
  blocker, not permission to borrow old evidence or silently add references.
- Hash-bind CPU-validated runner, event and accounting contracts. Keep native
  execution disabled until fresh explicit authority, all bindings and the
  complete resource/manifest freeze exist. A decision review or runner repair
  alone supplies no such authority.

One disqualifying fault, identity, source, cleanup, qualification or latency
failure stops that campaign; no automatic continuation or replacement.
Even a passing H3 is only a fixed-input latency screen, not broad training,
stability, time-to-quality, production/default promotion or completion of the
meaningful dual-GPU training goal. Native remains default, original W6 remains
FAILED and that goal remains unmet.

**Bounded decision review — NO GO.** Microsoft documents
[Windows Resource Exhaustion Detection and Resolution](https://learn.microsoft.com/en-us/windows/client-management/mdm/policy-csp-admx-radar)
as detecting and troubleshooting resource-exhaustion problems, but that policy
description does not define the `RADAR_PRE_LEAK_64` report's trigger, target
identity or diagnostic certainty on this Windows build. A search for an
authoritative exact-event definition found no such definition. The retained WER
record names `g1_native_proof.exe`, not a target PID, path or creation time;
its publisher PID is not target attribution. The report preceded the forced
cleanup by approximately0.869 seconds, which establishes temporal proximity,
not process identity or leak causation. The unavailable attachments and D5 remain
unresolved; neither a leak nor its absence is proven. The frozen fault gate
and r5 failure stand.

The unchanged capped program cannot fund the original complete H2/H3 screen,
and no funded full-qualification program or approved final numerical, quality,
time-to-quality and comparison criteria exists. This review therefore produces
no defensible fully costed qualification proposal: retain native fallback and
the UNMET goal. No GPU execution, event-policy change, counter reset or new
allowance follows from this decision. A future candidate and complete contract
require separate explicit owner approval.


### H1 — Fixed correctness admission before timing

**Frozen acceptance; r2 stopped before complete admission.** After H0,
invoke each once at1280: `replicated-world-native-map-source` (one full native
update), `replicated-world-source-route` (one full candidate update), and
`replicated-world-source-numerical-proof` (one full candidate update plus two
whole-native FWD/BWD references). No checkpoints. Preserve existing categorical,
native-repeat and consumer thresholds; magnitude diagnostics are not broad
numerical qualification. Verify requested/observed1280 ownership and worker
provenance through the real route; a1472 receipt cannot qualify1280.

Invoke each existing `replicated-world-finite` case once: `full_authority`,
`full_worker`, `interior_odd`, `invalid_unaligned`, `invalid_extent`. The three
positive cases complete two updates each (six total); negatives complete zero,
refusing before Apply/checkpoint. These are five fixed cases, not an expandable
bundle or a new math oracle.

**H1 cap: eight native invocations, nine completed full updates, two additional
whole-native FWD/BWD references, zero checkpoints, at most one native CPU source
config proof.** Itemize worker children, expected-sum/External and other internal
native operations in the frozen manifest and actual receipts; update count must
not hide them. Dependency mismatch cannot borrow old results.

### H2 — Bounded cost and compensation diagnostic

**PLANNED / NOT EXECUTED; only after H1 passes.** Exactly four sequential
32-update arms in frozen order **NativeA, World1472(A/B), World1280(A/B), NativeB**.
Solo native arms run alone, not D9-style concurrent independent jobs; one
process/device, no foreign trainer. Cap128 completed updates, four checkpoints
10032 and five postpacket native CPU config proofs (source plus each available
checkpoint). Fresh source restore per arm; input847 every update, existing
`--completion-blocks 32`: warm8, early9–20, late21–32, drains8/20/32.
End-to-end estimator is **continuous warm24 CPU elapsed/24**, not summed windows.

Use identical read-only100ms power/clock/utilization/temperature/fault observation
across all arms and existing CPU/QPC per-rank/collective/wait/transfer receipts
where available; record actual coverage. No extra GPU query/event/submit/wait/
readback/fence, profiling, debug-sync, ETW or instrumented dispatch tracing.
Do not sum overlapping phases; incomplete attribution stays unknown.
Observer-perturbed times are diagnostic only, not speed certification.

**Frozen admission gate:**1280 must have lower continuous24 mean **and** lower
late12 elapsed than1472; its continuous24 mean must be **≤0.95 times the
faster observed solo NativeA/NativeB mean**, and its late12 faster than that same solo
control. Otherwise report failed/inconclusive compensation and stop GPU work;
analyze measured fixed/transport overhead offline, with no fallback cut, role or
power sweep. A pass only admits H3, not qualified speedup. Freeze the faster
observed solo device identity (B expected, not assumed) and candidate revision/
cut for H3. D9 concurrent controls cannot serve as this stronger baseline.

### H3 — Conditional matched-native latency screen

**PLANNED / NOT EXECUTED; only after H1 and H2 pass.** Use new H100 labels/
receipts, never reopen or relabel original W6. Exactly six fresh32-update arms,
three pairs **N/C, C/N, N/C**: N is the faster solo device frozen after H2;
C is fixed1280 A/B. Cap192 completed updates, six checkpoints10032 and seven
native CPU config proofs (source plus available checkpoints). Preserve identical
source/config/full objective/precision/input847/100W/environment/completion
boundaries/observation policy within and across arms. `SS_PROFILE` and its
deprecated alias are absent; timing GPU fields remain UNMEASURED off.
No calibration or refinement using qualification results.

Require **every pair≥5% lower continuous24 mean AND every candidate late12
strictly faster than its matched native control**, with all correctness/source/
lifecycle gates mandatory. No pooling, favorable-window selection, replacement
pairs, fault retry, optional long run, cut sweep or additional GPU campaign.
A miss retires this candidate revision. A pass is fixed-input latency-screen
evidence only, not broad trained numerics, stability, time-to-quality, ordinary
changing-camera cut support, production/default promotion or goal completion.
The broader original quality contract remains separate.

### H100 safety, finite accounting and closure

Maximum H100 allowance: **329 full updates (9+128+192), ten checkpoints
(0+4+6), thirteen native CPU config proofs (1+5+7)**, plus the two separately
recorded native FWD/BWD references. H1 includes fixtures; these are not329
source-only steps. Count attempted/incomplete invocations and all internal
children separately. These new prospective caps refill no historical allowance.

Have the existing read-only watchdog ready before each GPU packet and retain it
≥60s after the last native outcome. Retain bounded System/Application queries,
complete PID/exit/owned-cleanup/source/power receipts and failed artifacts.
Desktop disruption/TDR risk remains. Device loss, timeout, a new correlated
driver-fault event, source/binding mutation, cap drift, ownership/finite/numeric/
continuation failure or missing required evidence stops downstream admission.
No automatic retry, reset, policy change or silent native fallback inside a
failed step; stop and account for owned resources without killing foreign work.
Close truthfully with pass/fail/inconclusive, measured bottleneck, consumed
counts and next evidence/design required. Nothing executes or is cleaned up as
part of this documentation amendment; no new quality/stability/speed claim.

## Current evidence and limits — 2026-10-26

The bounded-proof candidate P22/S18 uses wire16/world schema2, a default-off
experimental replicated-world executor on two distinct physical devices. Native
single-device training remains default. The full native objective, precision,
config and original horizon30000 are unchanged. Root alone owns optimizer/state;
Worker computes native window VJP and returns six compact canonical gradient
fields for native float additions and the original NativeExternal update.
Shared-host import removes CPU payload copies, **not PCIe traffic**.

S18 requires a strictly increasing/in-bounds ID GPU prepass before six scatters;
invalid IDs suppress every scatter. Finite flags, minus-zero and the refusal
fence are retained; production CPU full scanning is removed, not independent
audit/cold diagnostics. PPISP v1 rejects group-uniform owned-empty work before
shared preload/barriers; full-frame/patched behavior and arithmetic are unchanged.
P22 respects the existing profiler enable flag: off emits no timing query events,
reports `gpu_clock_profiled=0` and both GPU durations as `-1` (UNMEASURED, not zero),
and retains the unconditional non-timing copied-event record/synchronize/check.
The timing-only begin flush is omitted off: submission boundaries are not claimed
identical. On reports real event timings and marker1. Native bilagrid auto is unchanged.

P22 built successfully. Bounded qualification completed101 actual full updates,
five checkpoint publications, eight native CPU config proofs, four Python state/
sampling inspections and41 native qualification invocations, including pre-GPU
refusals. Coverage includes C1/loss/formats/raster, native consumers, codec/
receiver refusals, Rows/Camera regressions, finite/topology/lifecycle and active
TinyKnown validation in both processes. Ordinary changing-camera CLI training
stopped10000→10003 and resumed→10007, both expected exit42, preserving original
config/horizon. Protected source was unchanged with `source_changes_during_run=[]`.
These are **not broad trained numerical-equivalence or long-horizon quality
qualification**; magnitude comparisons remain diagnostic, with no new tolerance.

W5's latest P22 profile completed four32-update arms (128 updates/four checkpoints),
N/C,C/N, plus five postpacket native CPU config proofs, with real finite timing/
coverage. Historical completed profiles total20 arms/640 updates/20 checkpoints/
25 CPU proofs across different preceding source identities; do not pool them as
same-source performance or acceptance evidence.

### W6 valid failed screen

Six frozen source-restored32-update arms ran N/C,C/N,N/C: warm8, early9–20,
late21–32, existing CPU completion drains8/20/32. The estimator is continuous24
CPU elapsed divided by24, **not the sum of separately measured windows**.
All six native exits were0, all six checkpoints reached10032, seven postpacket
native CPU config proofs passed, and source/protected/binary checks passed.
All96 candidate update receipts were profile-off with GPU milliseconds `-1`.

| Pair | Native24 (s) | Candidate24 (s) | Native/Candidate mean (ms) | Improvement | Early12 N/C (s) | Late12 N/C (s) |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 5.1845210 | 6.4487760 | 216.021708 / 268.699000 | −24.385184% | 2.7723275 / 3.3516280 | 2.4121925 / 3.0971476 |
| 2 | 5.6225295 | 6.4383059 | 234.272062 / 268.262746 | −14.509064% | 2.7395470 / 3.3537266 | 2.8829813 / 3.0845790 |
| 3 | 5.5306844 | 6.2043863 | 230.445183 / 258.516096 | −12.181167% | 2.7727078 / 3.1981017 | 2.7579757 / 3.0062844 |

Evaluation was `accepted=false` with only three speed-gate errors. The unchanged
gate requires **every pair ≥5% improvement AND every Candidate late12 strictly
faster**. No resampling or rerun erases this miss. No deployable, quality,
whole-training-speed or default-promotion claim follows.

### Exact Opus consult and D1–D3 findings

The user-requested actual Anthropic `claude-opus-5-5` consult completed at max
effort, verified by actual response `requestControls` topLevel/tail=max, with no
model fallback. Private advisory text and actual-model proof are retained.
Advice was to investigate the Root-wide runtime discrepancy before SSIM
micro-optimization: actual launch/specialization receipts, hardware sampling,
conditional role swap and CPU critical-path timeline. At the time of D1–D3,
transfer-queue overlap, calibrated GPU timestamp additions and a new cut were
unimplemented/unapproved proposals. Only the fixed1280 proof-path work now has
the narrow [H100 authority](#h100--heterogeneous-workload-compensation);
synchronization and acceptance gates are unchanged.

- **D1:** temporary CPU-only logging recorded actual Root/Worker/native launch
  windows/caps/T/formats/B, with no added GPU query/event/submit/wait/readback/
  fence or math change. Native and both roles used actualT24, scale0 format6,
  B1/caps49152. Root main120×63 and Worker120×61 versus native120×120 had correct
  halo33 and same-thread/TLS context lifetime. Blur/adjoint/scale bounds and
  actual PPISP keys/override tile were checked. Missing-window/dtype/tile/batch
  hypotheses were ruled out for observed launches; numeric format names remain
  unresolved (do not guess that2 is F16/F32). NativeControl used the same physical
  card A as normal Root, correcting an omission in the consult packet.
  N/C completed64 updates/two checkpoints/three postpacket CPU proofs.
- **D2:** same frozen diagnostic build/contract, owned read-only100ms NVML
  sampling; N/C64 updates/two checkpoints/three CPU proofs,1448 CSV records.
  For busy samples (`util>=30`), native A median SM1387MHz (780..1702), GPUutil99%,
  power72.94W, max core80°C; Candidate Root A780MHz (780..787),93%,46.96W,54°C;
  Candidate Worker B1957MHz (1792..1972),59%,86.75W,54°C. Rolling samples are not
  independent; whole-process intervals include load/save and are not benchmarks.
- **D3:** one swapped Candidate, Root B/Worker A,32 updates/one checkpoint/two
  CPU proofs,840 CSV records. A remained median780MHz (780..795),95%,48.2W,57°C;
  B1961MHz (1717..1972),47%,74.37W,54°C. The pattern followed the **physical card**,
  not training role. This discriminates hypotheses; it does not establish causal
  thermal/config/software/driver fault or an inevitable performance limit.
  Both130W limits, memory7501MHz and PCIeGen4×8 were unchanged; no clock/power/
  driver configuration changed.

D3 early/late Root CPU collective91.530/85.343ms and join_wait111.584/100.206ms,
Worker collective1.526/1.533ms; D2 normal Root collective10.315/13.117ms,
join_wait0.003/0.002ms, Worker collective24.272/19.566ms. Phases overlap: do not
sum them. Observer-perturbed diagnostic times are not acceptance evidence.
All D1–D3 native exits were0, protected source unchanged/source changes empty,
four independent diagnostic source hashes matched before/after, and owned samplers
stopped in `finally`. Temporary diagnostic sources/patch/five binaries were
archived, including all four diagnostic sources; the owned diagnostic header was
removed. Parent confirmed exact restoration of three accepted P22 source hashes
and five binary hashes. `Bilagrid.cpp` was restored from preserved preexisting
dirty source, not HEAD; no user changes were discarded. Restoration passed.
The final headless gate passed17/17, zero failures,83.96s real, including
`b1_merge_contract` (4.24s). Current W7 and the meaningful training goal remain
open; this does not establish a latency win or broad numerical/quality qualification.

At that D1–D3 closeout, no further blind SSIM/PPISP microtuning or acceptance
rerun was authorized, and hardware-policy/clock/power changes required a material
user decision. Later explicit packets and [H100](#h100--heterogeneous-workload-compensation)
are narrow subsequent authorities, not blanket policy permission. Consultation
and a valid speed failure do not complete the active goal; historical failed
closeouts and spent counts remain intact.

### D4/P23 causal packet and D5 concurrent native failure

D4/P23 added CPU-only diagnostics, with no added GPU commands or synchronization.
Four32-update arms NativeA, C_AB, C_BA, NativeB all exited0:128 updates/four
checkpoints/five native CPU config proofs, with protected source unchanged.
The128 timeline receipts (32 Root and32 Worker per candidate) had valid coverage,
ordering and QPC. All3032 sampled rows recorded both caps130W before/during/after.
Whole-process busy-filter median SM clocks were A780MHz in both dual arms,
B1950MHz in AB/1972MHz in BA, NativeA1425MHz and NativeB1882MHz. These
observer-perturbed diagnostics are **not speed qualification or clock causality**.

The128-exact-key memory table overflowed in six PIDs:768 retained rows plus six
overflow records; `d4p23-world-causal-analysis.json` exited1 and explicitly marks
memory evidence incomplete. All observed active SSIM operands (blur/main/adjoint,
both scales) reported `device_registry`, raw flags `0x1`, hostvisible0 and
importedhost0. This is **not residency or all-updates proof**. Key growth came
from changing alias allocation size/backing bytes despite fixed pointers, not
GPU OOM or hash collision. D4 was archived; `d4-restored-accepted-source-binaries.json`
proved exact restoration of two accepted P22 sources/five binaries. No permanent
diagnostic code remains.

D5 ran two independent native32 attempts concurrently on restored accepted P22,
with **no world exchange**. Selected arm A exited1 after restore, before its
first completed update: `densify.densify_clip_scale`, `vkQueueSubmit`,
VkResult−4 (`VK_ERROR_DEVICE_LOST`); zero updates/zero checkpoints. B exited0,
completed32 finite updates and published checkpoint10032. Source and B native
CPU config proofs passed (two total); A proof was unavailable because it produced
no checkpoint. No rerun occurred. All588 samples recorded both caps130W
before/during/after, the owned observer stopped, and protected source remained
unchanged for both attempts. `d5-concurrent-native-analysis.json` records the
outcome. **A's failure prevents a valid clock-causality result.**

System `nvlddmkm`153 records3382/3383 are temporally correlated, not proof of an
originating shader/device or TDR. Current Video9 registry mapping points to B,
but supplies no fault attribution. Source audit found no concrete out-of-bounds
bug; the named dispatch is only the submission-failure boundary and may report
an earlier asynchronous device loss.

Subsequent read-only Application query exited0 with no policy changes:
`d5-application-events-command-result.json` records Windows Error Reporting1001
records4614/4615, EventName `LiveKernelEvent`, P1=`141`, bucket
`LKD_0x141_Tdr:6_IMAGE_nvlddmkm.sys_Ampere`, naming
`WATCHDOG-20261024-1013.dmp`. This independently establishes a Windows-reported
GPU-engine timeout event in the interval, unlike the `nvlddmkm`153 correlation
alone; it does not establish the faulting shader, physical GPU attribution or
hardware-versus-driver-versus-application cause. The report names a WATCHDOG dump
no longer present at reported/archive locations: exact dump path, archive copy
and `Report.zip` returned WinError2/FileNotFound; WATCHDOG directory was empty.
The WER report is retained privately as `d5-existing-wer-report.zip`, with
read-only evidence in `d5-existing-timeout-evidence.json`. Available `cdb` cannot
analyze a missing dump; fault origin remains unresolved. Parent will request a
risk decision before any further GPU run; both caps130W/settings unchanged.

W6 remains the original valid FAILED screen with three speed misses: no new
winner or W7 closure. Native remains default; broader numerical/quality limits
are unchanged. Further GPU diagnostics may disrupt the desktop; the parent is
investigating offline and requesting a risk decision before any further GPU run.
No GPU settings changed; both caps remain130W.

D6 subsequently consumed explicit permission for **one concurrent one-update-per-
card experiment**, `SS_VK_DEBUG_SYNC=1`, accepted P22 source/binaries unchanged,
no world exchange or130W/clock/driver setting changes. Both native arms exited0,
each completing one finite-loss update10000→10001 and checkpoint10001 (two total).
Three CPU config proofs reported accepted=true/config_file_unchanged=true; actual
proofs retain num_iterations30000 (the initial relevantConfig subset in
`d6-config-proof-adjudication.json` omitted that field; retained
`d6-fault-localizing-native-adjudication.json` confirms source/A/B horizon30000).
Each arm had73 wrapped dispatch starts/73 `ok` completions, no non-ok
or unpaired dispatch. All808 sampled rows retained both130W caps before/during/
after. Read-only WatchdogCapture reached ready/stopped, worker exit0,
cleanup_complete=true, no forced termination/snapshots/failures; postpacket
System/Application queries exited0 with relevantEvents[] for14:52:30–14:54:30.
The outer private wrapper later raised KeyError for missing `native_arm_exit_codes`,
after native exits0, sampler stop, restoration/cap checks; retained
`d6-wrapper-postcheck-failure.json` is not an overall wrapper pass. No helper
overwrite/native rerun. Separate completed offline
`d6-fault-localizing-native-analysis.json` exited0/errors[] using actual receipts,
not the missing field. These successes **do not resolve or exonerate D5**:
debug synchronization and run length changed; two paired rolling busy samples
do not prove training-update overlap. No speed/quality/winner claim follows.
Offline Vulkan-spec review established transfer-write availability from the
successful copy submission signal and first shader-read visibility through the
successful host timeline wait before next queue submission; no explicit post-copy
barrier defect was established. Examined normal frees flush/wait before destroy,
stream-ring reuse waits its prior value, and dispatches use global compute/transfer
barriers. No concrete source fault is established in these examined lifetime/
barrier paths; bounded normal-path invariants do not prove all pool aliases/
kernels valid or explain D5. Do not ship a speculative barrier/sync fix.
One-run permission is consumed; no further GPU run or default debug-sync shipping
fix is authorized. Native remains default; W6's original FAILED result and
unmet goal/W7 disposition are unchanged.

D7 subsequently consumed explicit approval for one NativeOriginalMode packet:
D5-exact `--updates32 --completion-blocks`, no debug sync/profiling/world exchange,
unchanged accepted P22 code/binaries and protected source. Both actual native
arms exited0 with32 consecutive finite-loss updates10001–10032 each:64 total,
two resumable checkpoints10032, three CPU config proofs accepted=true/
config_file_unchanged=true/num_iterations30000. All1736 sampled rows and before/
after checks retained130W; clocks/driver/settings unchanged. Wrapper exited0/
meta errors[]; independent analyzer exited0/evidence_errors[]. Watcher ready/
stopped, worker exit0/cleanup=true/forced=false/failures[]/snapshots[]; its
60.000542s watch after both native outcomes was CPU-only, not extra GPU work.
Bounded System/Application queries15:37:23.231827–15:40:12.719329Z completed both
channels with zero records/events. Receipts:
`d7-original-mode-fault-capture-manifest.json`,
`d7-original-mode-fault-capture-sampler.json`,
`d7-original-mode-fault-capture-analysis.json` and
`d7-timeout-events-command-result.json`. No D5 fault reproduction or dump;
this does not establish resolution, stability, hardware cause, speed, quality
or a faster candidate. D6 debug sync was not required for D7 completion and is
not a shipping fix. Process-start skew bounds B−A[−0.0062095,+0.0063731]s do not
prove GPU overlap. Whole-packet busy-filter (`util>=30`) rolling SM medians were
A1410MHz (780–1807), B1830MHz (1762–1927), including initialization/waits, not
training-isolated clocks. No causal conclusion follows. D7 exhausted its then-current
GPU permission; native defaults, original W6 FAILED and meaningful training goal
UNMET/W7 open remained unchanged.

Offline `d7-original-mode-fault-capture-adjudication.json` retains18 A samples
with reason0x20, officially
[`nvmlClocksEventReasonSwThermalSlowdown`](https://docs.nvidia.com/deploy/nvml-api/latest/api/group__nvmlClocksEventReasons.html#c.nvmlClocksEventReasonSwThermalSlowdown)
([R550 numeric definitions](https://docs.nvidia.com/deploy/archive/R550/nvml-api/group__nvmlClocksEventReasons.html)).
Flagged core readings76–79°C/fan31–34%, unavailable memory temperature, and
read-only post-run max-operating93°C/target83°C on both GPUs do not identify the
triggering sensor, a cooler fault or D5 cause. D4 A780MHz near54°C/idlemask1
remains unexplained; D7 busy medians A1410/B1830MHz do not prove update overlap
or a global-concurrency cause. Existing Vulkan waits counter-poll/yield up to
100ms then require `vkWaitSemaphores`; no explicit15/30ms delay or measured host
wake cost justifies a polling fix. Root full-world snapshot already batches
direct imported-host async D2H plus CPU payload copy before one final release/
fence; “make async” is not a new candidate. BranchReadout adds device snapshot,
private pinned host and CPU copy, requires a copy lane, and is neither drop-in
nor a proven win. No interface/cut/packing/operator/policy change adopted.
At that point, further work awaited new fault/host-scheduling evidence or
source-backed transport design, with no GPU permission remaining.

Historical owner decision `d7-owner-pause-decision.json` on2026-10-24 paused
further GPU execution at130W: no proposed CPU/GPU-traced native32/world32 comparison
or ETW session was authorized or started. D7 children/sampler were terminal with
watchdog worker exit0/cleanup complete. This was not W6/goal closure.

The2026-10-26 request “Cap both at100w and retry” authorized only the bounded
original-mode native retry, not ETW or world-acceptance replay. Both selected caps
now remain100W. An existing scheduled task had reapplied130W; only its power-cap
action/checks/log name/description changed to100W, preserving the stable task
identifier and exactly the same Triggers/Settings/Principals. Clocks and all other
driver policies stayed fixed. The first prelaunch check refused130W before
training. D8 then failed both arms at `create_directory` because the new output
parent was missing: zero updates/checkpoints, but one successful source CPU proof.
That infrastructure failure is retained, not a GPU-training pass. After creating
the output parent, D9 used fresh labels for the actual case once.

D9 ran two concurrent independent NativeControl arms,32 updates each, without
world exchange/debug sync/ETW/profiling. Original source10000/input847,
horizon30000/full objective/precision, P22 five binaries and protected source were
unchanged. Both native exits0:64 finite consecutive updates10001–10032, two
resumable checkpoints and three accepted unchanged-config horizon30000 CPU proofs
(four CPU proofs across D8+D9). Wrapper/analyzer exited0, `evidence_errors=[]`.
Receipts: `d9-100w-original-mode-fault-capture-manifest.json`,
`d9-100w-original-mode-fault-capture-sampler.json`,
`d9-100w-original-mode-fault-capture-analysis.json` and
`d9-100w-original-mode-fault-capture-adjudication.json`.
All1764 sampled rows, before/after checks and final requested/enforced caps were
100W. Watcher ready/stopped/cleanup complete, no snapshot failures or dumps;
60.0001896s after both outcomes was observation, not extra GPU training.
Complete System/Application queries11:56:30.967907–11:58:56.687732Z found zero
records/events. Both cards had zero sampled SW/HW thermal reasons across882
rows/card, versus D7's18 A SW-thermal samples; this is not fault-cause/stability proof.

Warm24 native CPU-step means were A0.229955742/B0.184657988s, versus D7 at130W
A0.230333571/B0.169757829s: A essentially unchanged, B slower. These different-date
diagnostics are not a counterbalanced power trial, GPU-isolated timing or world
speedup/causality evidence. The historical D9 allowance is fully consumed;
the later [H100 package](#h100--heterogeneous-workload-compensation) alone adds
the finite prospective authority above. No automatic retries, ETW/debug-sync,
traced comparisons or unlisted GPU campaigns are authorized. Native default,
original valid FAILED W6 and ACTIVE/UNMET meaningful dual-GPU goal/W7 open remain
unchanged.

### Retained progression receipts

On the repair5-bound binary, C2A passed nine cases/18 updates/nine workers; C2B
passed eight cases/16 updates/eight workers plus32 full-native reference forward/
backwards and all original negative checks. Typed stage/raw16 exact audits,
max-weight history/tails and native-consumer gates passed. These are fixture
passes, not protected-source, quality or performance qualification.

**Diagnosis and decision:** native defaults are `cache_images=disk`,
`view_sampling=uniform`, `progressive_resolution=false`. The training schedule
constructs once-per-view epochs, but before repair4 ordinary DISK delivery queued
completed steps; only `independent_train_rng` used ordered schedule shells.
Completion order can therefore interleave sampled epochs and repeat a view before
the prior epoch finishes. No image-color mutation or witness-lifetime bug is
established; earlier sampler-provenance uncertainty remains a fact at that closeout.

Repair4 reuses ordered shell/ready delivery for all DISK training, as already
used by the CPU/replay path. This explicitly changes ordinary DISK delivery to
sampled schedule order, preserving RNG draws, config, selection policy, cache mode,
seed, workload and frozen C2 cases/tolerances. The before-substantive4 archive is
complete; preparation4/substantive3 remain historical spent counts. At the
pre-W4 closeout counts were preparation7/substantive15 (no reset). Repair4 built in39.6s and CPU native-default arming
passed. Two sampler-test launches never started: parent PATH lacked `cmake` then
`ctest`; neither failure changed source/gates or executed GPU updates.
`preparation6-sampler` passed `data_sampler_test` using the configured absolute
CMake/CTest tools; native/protected source remained unchanged.

Initial C2B passed `before_encode_f16_mask` and `after_encode_f16_mask` (four actual
updates). Third case `postgrid_f16_mask` failed the invalid-native-GT-or-stage-format
guard after two full-native references: one fork, zero joins/input audits for that
case. That failed receipt remains intact. Repair5 confirmed a fixture-only `arm()`
omission: native postgrid reference backward promotes `fwd.image_fmt` to F32;
prepared-pixel forward restores the captured format for each reference, but the
common fixture rearm omitted it while already restoring three appearance fields.
The common rearm now unconditionally restores `state.fwd.image_fmt` from
`prepared.image_format` before fork. Production code, the live-format guard and
frozen matrix are unchanged. `substantive5-build` passed in26.0s with no source
changes during the run. Repair5 native arming passed in5.49s with protected source
unchanged. All three C1 executables and the native executable are byte-identical
between builds4/5; bound source hash maps differ only in the proof fixture source.
The six build4 C1 passes are retained by that exact dependency closure, not rerun.
`substantive5-c2-ingestion` and `substantive5-c2-native-lanes` now pass the complete
frozen bundles; C2B final result is accepted with eight cases. All failed receipts
remain. `initial-c3-admission` passed on the repair5-bound binary: exit0 in23.4867s,
accepted, zero logical updates/checkpoint publications/worker dispatches, protected
source unchanged and no source changes during execution. It reached actual managed
native forward/backward immediately before every optimizer at input847,
2880×2880/cut1472. Resolved GT U8/staging F16, blur enum3 with **two** scales,
fusion requested/allowed/dispatched and raw16 true; PPISP in-forward false,
after-encode true, actual position2. Depth/median/score outputs false, distortion0;
max-weight base10000/half-life800/scale1.

This admits C3/W0, not a world update, continuation or useful-benefit result.
W1 implementation/proof code landed; `w1-native-seam-build` passed in164.29s with
no source changes during the run. All ten manifest commands passed: six fixed C1
and fixture/source seam modes on both devices. All four seam results accepted;
source A/B took25.50s/22.21s, fixture A/B8.65s/1.02s. Protected source unchanged
and no source changes during these runs. Historical W0 rejection/bypasses and
all measurement and numerical/consumer gates remain intact.

**Frozen W1 runtime scope:** `replicated-world-seam-fixture` and
`replicated-world-seam-source`, each on A/B: combined six forwards/ten backwards,
18 successful Captures and12 world-only seam update calls, zero full trained
updates/children/checkpoint publications;8 MiB output cap per command. Runtime
proved all-state-bytes-exact native Internal/External from identical captured
fields/restored prestate, once-only clocks/uint32 visits and changed world values;
truly absent moments/false flags Capture, External refusal before effects,
zero/tail/invisible bytes and nested-override preservation/exception reset passed.
Source mode used ordinary managed `TrainerSession` before optimizer with actual
q1/two-scale blur/F16/PPISP position2/max-weight, not a frozen helper. Saved
`split_batch=true` resolves to effective false for native batch1 (ordinary975/800
rounded batch1); no semantic override was needed.

W2 is implemented: `Cut::ReplicatedWorld`, `SS_REPLICATED_WORLD_WORKER_DEVICE`,
wire13/world schema1, persistent full refresh of five F32 fields and native q16 SH
codecs, independent optimizer-free worker Capture of six fields, and root GPU
`float_add_into` plus one External update. A stays resident; B uploads once; CPU
sums only small raw-statistic tables. The pre-W2 archive is complete.

The first W2/W3 build failed at two observer `DeviceVector.numel` expressions;
substantive6 replaced them with `size()*sizeof(float3)` and the rebuild passed.
W2 `source-run-arm-check` and the real persistent-world fixture passed. The fixture
completed two full native updates, four actual A/B projections/binnings/forwards/
backwards/Captures, two External updates and one persistent worker; worker
optimizer storage/initialization/fused state and prepared/diagnostic screen bytes
were zero. Views2 then0, changed world values, once-only clocks and uint32 visits
passed. This is fixture routing evidence, not protected-source fit or training.

Active-source W2 rejected before projection or any worker request, with zero
completed source updates: `invalid canonical world values camera or full capacity
shape`. Protected source hashes are unchanged. Repair7 fixed the protocol guard's
unconditional rejection of raw saved `cfg.optim.split_batch` despite ordinary native
one-camera effective nonsplit resolution. Its build, CPU arming and persistent fixture
passed again; the next source attempt rejected before projection with zero completed
updates: `canonical world SH degree outside [0,3]`. Source hashes remained unchanged.

Repair8 fixed two executor predicates to accept the native uncapped SH warmup
counter without changing saved config. `TrainerCore` supplies counter9 and
`EngineForward` installs9 before fork; native projection's `color_spec` caps evaluation
to stored15 coefficients/effective degree3. The actual pre-fork argument is9, not3;
config maximum SH degree3 stays unchanged. Repair8 built in39.383s; CPU arming and
the persistent fixture's two full native updates passed. Raw-degree9 admission now
passed, but source reached an actual worker and reported a generic nonfinite
gradient/raw-statistic failure before authority application, zero completed updates/
source hashes unchanged. Substantive9's failure-only diagnostics preserved validation;
its build passed in34.675s, CPU arming and two-full-update fixture passed. The precise
source rejection is phase0 `world.input.means`, component42/row14, bits `FFC00000`,
**not a gradient**. Original source has17438 all-three-NaN mean rows/52314 NaN
components, all `FFC00000`; the other982562 mean rows and all quaternions/scales/
opacities/DC are finite. Native Adapt mask7 identifies original inactive rows;
packed projection's invalid AABB excludes them and Capture is zero. No explicit
native `isnan` branch/initializer is established; External does not skip these rows,
which still undergo native optimizer/regularization evolution.

Repair10 permits finite means or an all-three-NaN mean tuple, preserving raw bytes;
mixed NaN, Inf, other fields, bounds and all outputs remain strictly finite-checked.
The real G1 fixture adds NaN-map and actual zero-Capture checks for A and received-B
gradient rows, not a fictitious optimizer skip. At this stage source fit remained
unadmitted with zero source updates/hashes unchanged; W3 remained unrun.
The first substantive10 build exited1 in2.091s at the mandatory comment gate,
before compilation/GPU work: executor prose exceeded the three-line budget.
After archival (34 source paths/five substantive9 binaries), preparation7 replaced
the four-line comment with one cross-file invariant rationale, no semantic change
or skipped gate. The preparation7/substantive10 build passed in40.683s, as did CPU
arming and the two-update NaN fixture. Source `train_step` returned after **one
actual full A/B update**, then the new initial→final NaN-map assertion failed
(17438→0 rows). The old failure's `completed_updates=0` counted only after gates:
correct accounting is actual full updates1/gate-accepted0; protected hashes unchanged.
W1 proves Internal/External post-state equivalence, not unchanged initial NaN maps.
Whether native also makes this transition requires an independent control.

Substantive11 adds one bounded full Native Internal source/input847 update (no
child/Capture/External/checkpoint), its actual3M-byte final map and strict source/
context provenance. W2/W3 compare candidate AFTER to native AFTER; the fixture's
unchanged-map/actual-zero-Capture checks remain. Actual-update counting advances
immediately after train return, gate-accepted counting is separate, and live-mean
change requires finite before values. Worker exception cleanup explicitly drains
while pinned buffers/events/maps remain alive; failed drain terminates the owned
worker with exit44, success adds no wait. Existing pinned-free flush/wait/fail-retain
behavior means a use-after-free is **not demonstrated**.

Observed source audit: each rank661226 projected/1247240 intersections, world values
148048920 bytes/gradients236000000 bytes, worker optimizer0/false, owned backing
peaks1980035728/1512365328 bytes (not residency). Substantive11 build41.480s,
CPU arming and two-update fixture passed. Genuine Native Internal control returned
one full update and confirmed native NaN-map17438→0, then failed the post-full-step
bias+1 assertion (accepted0); candidate11 was unlaunched. Native densification
follows world optimization/appearance and relocation resets bias/visits, so exact
once-only clocks must be checked at the optimizer boundary, not after the full step.
The before-optimizer hook is correct; backward only stashes, with no inline optimizer
or established lazy reset.

Substantive12 adds default-null `managed_step_after_world_optim` at actual Internal/
External full-training world application before appearance/densification, not Capture,
worker/oracle/skipped/error paths. The proof moves existing clock/visit readbacks
(no extra copies), retains strict native exact-once and External actual-opacity-sum
visit checks, and observes native-control visits without a fabricated predicate.
Final map/active count/capacity compare to matched native AFTER topology, not immutable
initial state. Detailed clock failure metadata preserves actual/accepted accounting.
At that stage cumulative source actuals were one world/one Native control, accepted0,
fixtures12 actual. Substantive12 build47.313s passed; all four W2 rows passed:
CPU arming4.610s, fixture two updates1.510s, Native control one update18.265s,
source one actual full dual update11.208s. W2 source fit is admitted at active/capacity
1M with full canonical q1/raw codecs, both GPUs' real projection/bin/FWD/BWD/Capture,
worker optimizer0, exact post-world/pre-topology clocks/native-opacity-sum visits,
finite-before live-mean change, and final NaN-map17438→0 matching actual native AFTER
with active/capacity1M. Root completion owned backing peak2008293824 bytes; previous
worker audit1512365328 bytes is owned backing, not driver residency.

W3 known-answer passed in1.456s: actual B transport, mixed known sums and External
versus full opaque native oracle (one full fixture update/one world-only oracle).
W3 source12 failed17.830s at `strip proof named array layout changed`, before a
candidate full update (actual0/accepted0); its exact location was uninstrumented,
so the earlier native-repeat attribution was inference, not demonstrated native
nondeterminism or numerical mismatch. Substantive13 build26.555s passed (proof only;
production native binary hash unchanged from12). Source13 failed23.432s, actual0/
accepted0/source unchanged. Both native FWD/BWD/Capture references explicitly passed
all nine consumer gates:661226 identical IDs, screen[661226,10],1247240 bins,
macro3,2880²/raw SH10, exact RGB/IDs/loss and valid raster/appearance. Then executor
join rejected a guard conflating no pending request with wrong six-versus-one arity;
actual pending/arity were not recorded. This does not resolve source12's exact site.

Substantive14 fixes a statically established proof-hook lifetime defect:
EngineForward directly invokes the global owned callable; its capturing handler's
native replay replaces/restores that same callable while executing. Deep-copy backup
does not retain the original executing target. The proof now owns `forward_hook` in
root scope before the cleanup guard and installs `std::ref(owner)`; owner survives
replay/continuation and cleanup precedes destruction. Executor failure-only pending/
arity/shapes/IDs diagnostics leave normal wire/math/synchronization unchanged.
Replay SH10 differs from loaded9, no clamp; stored15/native effective cap unchanged.
Substantive14 build40.355s passed; source failed25.576s, full0/accepted0/protected
unchanged. Stable callable empirically reached actual world dispatch/transport/GPU
merge: diagnostic29093944 bytes/661226 rows/stride10. Native repeat nine gates passed;
actual eight of nine consumer fields passed (screen/density/IDs/bilagrid/loss/owned
RGB/last IDs); only PPISP35100 bytes/nine elements differed, maxabs.0025928989,
relative RMS.9999695.

Confirmed proof transient contamination: native-reference descriptor PPISP copy is
shallow; source/shared snapshots preserve params/g1/g2/accum_f but not gradients.
Replay2 leaves native full PPISP gradients, initialized `ensure` does not zero,
and actual shader atomic-add accumulates A+B into them. Approximate2× is inference,
not observed values; no32768 scaling implementation was found, old scaling hypothesis
withdrawn. Substantive15 snapshots actual original gradient bytes once
(`numel*sizeof(float)`) and uploads on every replay/final/error restoration, including
retained-byte accounting. The approved extra35100-byte source-proof readback adds no
native operators; no zero assumption/boundary/scaling/math/config/gate/production change.
Reuse12 W2/known-answer/native-control schema16. Substantive15 build26.499s passed;
W3 source passed27.709s, protected source unchanged: one accepted full native update,
four project/bin/FWD/BWD/Captures (two full native references plus actual A/B), one
root External, one child, zero checkpoint publications. All nine actual consumer
gates, exact B transfer/sum, clocks/visits and matched native final-map/topology shape
passed. Diagnostic screen29093944 bytes is explicit-proof-only; normal screen0.
Root owned backing peak2020022320 bytes includes proof readbacks, not driver residency.
Cumulative source world3 actual/2 accepted, Native controls2 actual/1 accepted,
fixtures15 actual. No quality, speed or useful dual-training-benefit claim follows.

The before-W4 implementation archive retained34 paths/five binaries. W4's
subsequent bounded qualification and ordinary CLI checkpoint chain passed as
recorded in the current evidence above; W5 bounded profiling passed and W6 failed
validly. Earlier preparation7/substantive15 counts and failed receipts remain
historical spent work, not current totals or reset allowances.

### Implemented W2/W3 proof commands

Use the bound Windows Vulkan proof binary, distinct current device UUIDs and a
fresh output directory with an existing parent for each invocation. These commands
document interfaces, not permission to bypass the active manifest or pending W2
source repair. Preserve `SOURCE` and its original config/horizon unchanged.

```bat
build_vulkan\g1_native_proof.exe replicated-world-route-fixture --device uuid:A --worker-device uuid:B --output NEW_OUTPUT
build_vulkan\g1_native_proof.exe replicated-world-source-route --resume SOURCE --device uuid:A --worker-device uuid:B --output NEW_OUTPUT --input-index 847 --cut 1472
build_vulkan\g1_native_proof.exe replicated-world-known-answer-fixture --device uuid:A --worker-device uuid:B --output NEW_OUTPUT
build_vulkan\g1_native_proof.exe replicated-world-source-numerical-proof --resume SOURCE --device uuid:A --worker-device uuid:B --output NEW_OUTPUT --input-index 847 --cut 1472
```

Each invocation has one worker, zero checkpoint publications and an8 MiB output
cap. W2 fixture scope is two full updates/four A/B projection/binning/FWD/BWD/
Capture operations/two External updates. W2 source scope is one full update/two
A/B operations/one External; earlier failed invocations remain history, while
substantive12 passed one actual protected-source update.
W3 known-answer scope is one full update/two A/B operations plus one world-only
expected-sum External (two External calls total). W3 source scope is two full-native
FWD/BWD references plus candidate A/B (four operations), one full candidate update
and one External. Known-answer and substantive15 source passed; earlier failures remain.
All categorical, numeric and consumer gates remain mandatory, with no quality or
speed qualification.

### General completed-step stop and continuation

`SS_STOP_AT_STEP` applies to every ordinary `TrainerSession::train()` session,
without `SS_B1_OWNER`; `SSPLAT_STOP_AT_STEP` is only the deprecated central
environment-prefix spelling. The obsolete B1-specific stop aliases have no shim.
At train entry the integer target must satisfy
`start_step <= target < num_iterations`. The original schedule horizon and config
are unchanged. The loop stops before the next update after exactly `target`
completed steps; equality with `start_step` performs zero updates and saves at that
boundary. Ordinary non-refresh training uses the existing stop-and-save flow,
publishing the current full resumable native checkpoint (including optimizer
state), and the CLI returns saved-stop exit42. It does not export a replacement
PLY or truncate the schedule. Clear both general spellings for a full-horizon run.

The ordinary changing-camera10000→10003→10007 stop/save/resume completed with
expected native exit42 both times and original horizon/config preserved. This is
bounded continuation evidence, not broad quality or numerical qualification.

### Active authority amendment — 2026-10-23

The user's **“Continue until we have a meaningful dual gpu training solution”**
authorizes necessary correctness and preparation work without per-repair stop/ask
loops. The goal is actual two-device native-objective training with correct world
transport/merge, authority-once updates, checkpoint continuation and measured useful
benefit—not fixture success alone. Report evidence and unresolved gates as work
proceeds; short diagnostics establish no broad training-quality claim.

Prior W7 closeouts and terminal sections remain unchanged historical facts.
Preparation4 and substantive3 stay spent in the append-only ledger; no allowance,
failed receipt or attempt count is erased or reset. This amendment supersedes
historical requirements for a new per-repair allowance and repair-exhaustion stops
for necessary correctness/preparation work only. Record subsequent work and
dependency-invalidated receipts explicitly; it grants neither silent reruns nor
unbounded benchmarking. Preserve source/objective/precision, native default,
resource/source safety, numerical/consumer gates and all profiling/timing validity
requirements and caps. Original W1–W6 interfaces/design remain unchanged;
[H100](#h100--heterogeneous-workload-compensation) separately authorizes only
its fixed1280 proof-path extension. C1 receipts require matching dependencies;
C2A's failed coverage gate still blocks downstream admission.

This is the current plan. The [execution ledger](multi-gpu-training-execution-plan.md)
retains earlier results; its closed campaigns are not a pending queue.
**NVIDIA Vulkan only. CUDA is forbidden. Native remains default.**

## Decision and scope

Test one architecture: **replicate current model values, split one camera's pixel
work, independently project/bin on each GPU, reduce world gradients, and perform
one authoritative native update.** Reuse the existing persistent executor and
native math. Do not create another trainer, optimizer implementation or transport.

The first implementation targets two RTX 3060 12 GiB devices on Windows. More
than two ranks, peer-memory/imported-host-memory transport, gradient compression,
camera compaction and cut sweeps are separate designs, not automatic fallbacks.
No stale weights, independently normalized crops, larger batches, frozen
appearance/topology or independent-job throughput substitutes.

Prototype priority, **not a predicted speed ranking**:

1. Replicated-world same-camera split: this plan; existing native Capture/External
   seams make it the most concrete untested ownership change.
2. Compact projected-camera payloads, only after a measured critical-path case;
   fewer bytes alone do not justify another implementation.
3. New host-memory/transport ownership, after a separate synchronization and
   complete-route design; no demonstrated cross-card peer shortcut.

Native is the recommended production path until a candidate qualifies.

### Evidence ceiling

The bounded diagnostic/latency screen below is an intermediate lane toward the
active training goal, not full training qualification or its completion criterion.
It preserves existing mechanical and consumer gates without inventing a six-world-
gradient or full-update equivalence tolerance.

A passing timing result means only:

> Repeatable fixed-input latency improvement under the listed mechanical and
> consumer screens. Spatial world-gradient, post-External state, continuation and
> training-quality equivalence remain unqualified.

Any violated immutable gate, known objective/ownership/update invariant,
unexpected nonfinite or demonstrated implementation error blocks progression,
even if its cause is understood. Concrete evidence that a required invariant is
unproved stops progression if bounded verification cannot resolve it. Magnitude
differences in six-field or decoded-state comparisons alone have no acceptance
threshold and can neither pass nor fail this diagnostic lane. Report them only;
ordering/quantization explanations are not equivalence certificates. These limits
apply through W6, not just the first proof, and never excuse an established bug.

The missing broader numerical contract does not stop this diagnostic lane.
Numerically qualified or deployable claims require a prospective explicit contract;
the autonomous goal does not supply missing tolerances or quality evidence.
No default promotion or long quality campaign follows from a short diagnostic pass.

### Upstream reconciliation — 2026-10-22

On `continue/nvidia-vulkan-strip-proof`, local merge
`18be06c56239e986e4009775f1aa082d5e6a099b` incorporates upstream
`9a24f09927944a795e7ba1bd8243a625bf419479`. The investigation's dirty delta
was preserved: the merge commit alone is not the current source/build identity
or a clean-source-only qualification. The private integration receipt index
records passing GUI and headless Vulkan builds, 20 unique CPU fixtures,
10 GPU fixture modes per card on two RTX 3060s, CLI/prep checks and merge-worker
smokes. GUI startup/responsiveness/exit were observed; rendering remains
**visually unqualified**. These generated-component checks are not protected-source
native controls, replicated-world implementation, dual-training qualification,
quality evidence or speed evidence.

The reconciliation CPU-only `source-run-arm-check` exited 0 for `native_auto`,
`native_off`, `native_batch2`, strip, RGB-grid, camera-parallel, conflicts and
activation. It opened no device or checkpoint and does **not** implement a
replicated-world arm. The existing executor remains wire v10, `Rows`/`Camera`
only; a world mode, explicitly versioned schema and actual runner commands are
still required.

No source artifacts were inspected in this reconciliation. Next is **W0:
preserve and bind the current dirty source/build, original selected source/config
and effective native-loader/forward-context admission receipt**. Reuse a receipt
only with its dependency closure and matching identities. Integration preparation
and repairs stay in their own historical ledger, separate from future world
attempts; neither history nor finite-attempt budgets are silently reset.

## Starting point and workload

The previous spatial portfolio closed at its preparation/build gate. It did not
measure a new candidate, disprove the architecture or establish a speedup. Its
restored native build and arm-check passed. Reuse valid receipts when identities
are unchanged; do not rerun them merely to confirm them.

Earlier RGB-grid offload, prepared-camera, raw-camera and raw-row trials did not
produce a qualifying repeated latency win. They justify changing ownership, not
rerunning unchanged transports or assuming every image-space method is impossible.
See the ledger's [latest result](multi-gpu-training-execution-plan.md#execution-result--2026-10-22-spatial-portfolio).

Preserve the full native step-10000 checkpoint and associated original config,
1M source capacity and original 30000-step horizon. Historical source descriptors
are packed, non-antialiased 3DGS/FPBO, SH16 values, SH8 Adam, non-SH16 Adam,
active nine-parameter PPISP and q16 RGB grid/AdaGrad, active topology, and
1083 views (975 training / 108 held-out). They are preservation targets, **not
current admission receipts**. W0 must establish the actual saved layout and
effective lane, including PPISP type/count/order; do not force these historical
descriptors onto a differently resolved source. Original W1–W6 keep diagnostic
input847 at2880×2880/cut1472; [H100](#h100--heterogeneous-workload-compensation)
alone admits the fixed1280 candidate subject to its checks. No reconstruction or
source replacement.

Private identities, locations and commands remain in the private evidence index.
Media formerly on Z: is on Y:; Z: contains other runs. Historical remote shares
are unavailable; do not treat their paths as current artifact access.
Checkpoint-local config takes precedence. Preserve the original config bytes and
identity; record the selected checkpoint-local/run config, all present/missing
keys and native-loader effective values. Saved values stay saved: only omitted
fields inherit current defaults, except native-loader compatibility (notably
missing `scene_center` retains `none`). Bind requested presets and explicit flags
in their actual application order, not an inadvertently reapplied preset.
Prefer path mapping. Any path/layout/semantics adaptation must preserve the
original, carry a separate identity and record exact changes. An unsupported
objective needs faithful implementation/an explicit contract decision or a named
blocker, never disabled lanes, forced old defaults or a weakened oracle.

**W3, W5 and W6 are fixed-input diagnostics:** input 847 at every update. Each
32-update arm restores the same full source and sampler state and records the
ordered sequence `[847] × 32`, source/config and selected native operators.
Ordinary changing-camera STOP/resume is a separate W4 smoke, not a timing arm.
There is no ordinary-sampler latency or whole-training speedup claim.

Use staged PPISP and the strongest applicable native bilagrid **auto** selection
in both timing arms. A separately labeled admitted-off fidelity reference may
support an oracle, but must not handicap native timing. Resolve device UUIDs on
the receiving host; old UUIDs/ordinals are provenance, not assignments.

W0 binds the complete dirty source delta and executed binary/build identity,
selected original source/config identities, missing-key/effective-value manifest,
presets/explicit flags, resolved native operators and `PreparedForwardContext`,
dataset ordering/input847/cut1472 (or the explicit H100 cut binding), capacity/horizon, current devices/resources,
and the dependency closure of every reused receipt. Record warmup-dependent
activation rather than inferring it from coefficients alone. The execution below
rejected source/config admission before forward-context resolution; integration
fixtures cannot fill the unexecuted gates.

## Mathematical and ownership contract

### Reused-executor lane admission and authorized compatibility

The table separates historical rejection boundaries from the authorized target.
**Current protected-source admission and W1–W5 bounded evidence passed; broad
numerical/quality qualification remains unestablished and W6 speed failed.**
The world mode inherits no admission from an old strip result. See
[strip admission](../testing.md#experimental-same-view-image-strips) and
[camera admission](../testing.md#experimental-camera-parallel-batch-2) for reference
procedures, not evidence that the protected source is admitted.

| Lane | Historical boundary / authorized compatibility target |
|---|---|
| Objective | Historical plain `ssim` only; native `ssim_blur_tolerant` subsequently passed C1 and bounded integrated admission/consumer evidence. S-CIELAB/FLIP remain refused; preserve absent saved key/native default. |
| Image precision | Native U8/F32 prepared GT and F16 stage level1 passed bounded compact/typed worker audits. Raw uint16 is not PixelFormat F16; q16 world/grid codecs unchanged. |
| Appearance | Bind actual PPISP type/count/order/preimages. Native fused paths have bounded real IPC/native-consumer evidence, not broad trained equivalence; no assumed nine-parameter/default placement, disabled lane or forced staged fallback. |
| Geometry and outputs | Depth/normal GT/grids, median/distortion and learned-score output remain refused. Native max-weight passed bounded raster/real IPC/source evidence; protected step10000 tracking remains active. |
| Density and loss maps | Permitted maps are `auto`, `none`, `loss_full`, `ssim_full`, `ssim_cs`, `ssim_structure`, with Max/Sum/Avg reductions; freeze resolved `auto`, scales and collective phases. Edge-aware/NMS/perceptual maps, learned scoring and luminance normalization are refused. |
| Background and regularization | Fixed black background and native `ppisp` RGB-grid type only; nonzero color-shift/overexposure image regularization and scheduled distortion/depth-normal lanes are refused. Preserve actual source settings rather than zeroing them to fit. |

Other table refusals remain in force. Report any remaining native unsupported lane
at W0 re-admission; do not disable fused appearance, max-weight tracking or any
other native lane to fit. Compatibility approval is not permission to weaken a
source, oracle or admission guard.

For original W1–W6, use the previously admitted cut at row **1472** for the
2880-row source. [H100](#h100--heterogeneous-workload-compensation) additionally
admits only its fixed1280 candidate through H0/H1, not a general cut search.
Validate each cut's current tile/pyramid alignment before dispatch; a mismatch
stops admission, not an automatic move to another cut. Plain SSIM keeps
`(11 << (scales - 1)) - 1` for scales 1–4. The authorized blur-tolerant contract
is implemented with C1 operator evidence, not integrated qualification: at level `l`, `sigma=1.5/2^l`,
`r_l=min(6,ceil(3*sigma))`; base halo is
`max_l((11+2*r_l)*2^l-1)`, namely **20/33/59/103** for scales 1–4.
Depth-normal context adds two rows; this does not admit otherwise unsupported
geometry lanes. Keep global dimensions, intrinsics, mask totals, pyramid phase
and grid coordinates. An ownership cut is never an image boundary.

Reuse native normalized masked blur `B(mask*render)/B(mask)`, the unblurred
reference, original/blurred radius-five SSIM branches and native temperature-50
smooth log-mean-exp/softmax cotangents. Count each scalar/map center once,
recompute overlap producers, retain intermediate blur adjoints through
owned rows ± `r_l`, and commit final render gradients only on owned rows.
Preserve global objective reductions, masks and native phase/scale order.

Reuse the existing owned/work-row and raw-statistic/adjoint protocol. Halo
producers can be necessary for correct owned cotangents; context overlap does
**not** grant duplicated cotangent ownership. Enumerate ownership at each
loss/SSIM/pyramid/raster boundary. Neither sum duplicated halo cotangents nor mask
away producers needed for the full native derivative.

- Sum complementary spatial contributions; never average ranks.
- RGB normalization remains global `max(MaskTotal, 1)`.
- SSIM retains `-w/(3*logicalB*Hscale*Wscale)`, `1/S` scale weights and native
  `4^-scale/S` coarse VJP factors; logical batch remains one.
- Preserve interleaved raw-loss, SSIM and optional loss-map collectives. A final
  gradient sum alone cannot replace those dependencies.
- Reduce PPISP gradients and grid `image_grad` using the current preimages/order;
  authority alone performs PPISP/grid optimization, TV and regularization.
- Apply world regularizers once, at the authority. Density uses
  `exp(max(logscale))*norm(merged_mean_gradient)`, not a sum of local norms.
- Preserve density Max/Sum/Avg, including Avg numerator/denominator, radii,
  accumulators, clocks and supported oversize statistics.
  Include uint32 per-splat `optim.visit_counters` in exact state and once-only
  mutation, distinct from camera `VisitStats`. Native's rendered predicate after
  merge is `g.v_opacity != 0`; it controls visits and rendered-only regularization.
  No OR of rank visibility may substitute for that predicate.
- One authority performs optimizer, appearance, topology and publication. Worker
  owns no model optimizer, sampler, topology decision or checkpoint publication.

## Implementation slices

Settle snapshot/result schemas and engine contracts before parallel writers.
One integration owner; one writer per shared file. Delegated writers implement
without running builds, tests or formatters mid-flight; parent integrates checks.

| Owner | Primary files / seam | Deliverable |
|---|---|---|
| Engine seam | `src/engine/EngineOptim.cpp`, engine API declarations, `src/backend/vulkan/kernels/FusedProjectionBwdOptim.cpp`, existing `B1Ownership.h` | Capture-only validation and launch assembly without worker moments/clocks/optimizer flags; strict authority External validation; reuse native FPBO and override RAII. |
| Protocol/executor | `src/app/ImageStripExecutor.cpp/.h` and worker protocol | Explicit replicated-world mode in the same persistent process, transport, ingestion, collective and failure machinery. World snapshots, six-field results and required density/raster-score, max-weight and appearance sidechannels replace this mode's screen payloads; six fields alone are not the complete transport. |
| Integration | `src/engine/EngineTrainStep.cpp`, `EngineForward.cpp`, `EngineLoss.cpp`, `EngineState.h`, `src/app/TrainerCore.cpp` | Before-projection dispatch, mode-specific join placement, authority-only update/publication; owns shared integration headers. |
| Proof/evidence | `src/backend/tests/engine/g1_native_proof.cpp`, existing profiler and private receipts | Named proof modes in the existing runner, consumer-visible regressions, scoped measurements and persistent finite ledger. Integration owner owns shared profiler edits. |

The process-global engine singleton requires a separate worker process, not a
second engine thread. Authority restores the full source before executor
construction; initialize worker values from authority snapshots, not a second
`TrainerSession` or optimizer-loading checkpoint path.

Current engine APIs are `engine_fpbo_capture_data_gradients` and
`engine_fpbo_step_from_data_gradients`. W1 now separates Capture validation and
launch assembly from optimizer moments: no fake initialized flags, absent moment
assembly or moment-dependent specialization; real SH value codecs are retained.
Capture exposes six full-capacity zero-initialized outputs, while authority
External retains strict native optimizer-state checks. Override lifetime/nesting
safety is implemented. Capture must not advance clocks/visits or mutate moments,
regularizers or density scores; the frozen W1 runtime proofs passed on both devices.
Ownership/Capture shader semantics remain unchanged (Capture already disabled
ownership); native Internal/External ownership semantics are unchanged.

Current fork is after projection/binning in `EngineForward.cpp`; current join
merges screen gradients before their stash in `EngineLoss.cpp`. For this mode:

1. Dispatch immutable values/camera/appearance before `forward_3dgs` in
   `_engine_step_fwd_bwd_only`. Worker independently invokes native projection,
   binning and pixel forward/backward, not prepared-screen input installation.
   Preserve resolved `PreparedForwardContext`: PPISP before/after encode, depth,
   median and score outputs, and distortion selection. One-shot flags consumed
   into this context are part of identity, not recoverable from config alone.
2. Disable the old post-projection fork and screen join for this mode only.
3. After screen backward/stash, capture local native world data gradients;
   receive and merge worker world/density/appearance contributions.
4. At `_engine_step_optim_and_densify`, select **External instead of Internal**.
   Never invoke External and then the ordinary Internal update. Keep downstream
   authority appearance optimization, density and topology exactly once.

Existing native Capture returns before regularization/optimization and skips
clock advancement. Existing External still needs initialized native forward,
camera/radii and optimizer context; it is not a context-free update function.

## Snapshot, result and memory contract

One immutable in-flight snapshot per logical step. Bind:

- Source/config/build/schema identity; full step, snapshot generation and topology
  epoch; capacity/live count, stored K and active SH degree.
- Codec block/padding/layout, exact world-ID map and actual camera IDs.
- Global camera/intrinsics/appearance identity; owned/work rows, halos and
  collective phase sequence.
- Resolved forward-context fields (PPISP placement, depth/median/score and
  distortion), typed raw-ingestion metadata and distinct prepared GT/stage formats.
- Exact authority replay state including uint32 `optim.visit_counters`, clocks
  and density/statistics; visits are also part of B1 context identity.

Results echo identities, all six field sizes, density/appearance schemas,
phase coverage and explicit completion. Reject stale, duplicate, truncated,
nonfinite, mismatched or lost results before update/publication. Check mapping
sizes/offsets and arithmetic. Never equate projected positions with world IDs.
The existing wire v10 Rows/Camera packets do not carry this world contract.
Define an explicitly versioned world schema, mode and runner/proof commands;
reject incompatible old packets/sidecars. Old proofs cannot qualify a new schema.

Replicate canonical non-SH FP32 and padded, pair-transposed SH q16 plus float2
bounds **byte-for-byte**, not decoded/reencoded substitutes. Refresh current
values/bounds and selected appearance each update. Topology requires complete
replica/world-ID-map refresh and new-epoch acknowledgement before next dispatch.
The previous authority update/topology must complete before snapshot creation.

Six full-capacity FP32 capture fields need explicit live/unused semantics;
clear empty outputs and unused tails. Preserve exactly the native inactive
parameter sentinel convention, including legitimate inactive all-three-NaN means;
do not sanitize it. Reject unexpected parameter nonfinites and every nonfinite
gradient/result. Buffer ownership lasts through upload/readback fences; pool views
are not ownership. Audit arena phases and poison/reuse behavior.

Prefer authority-local capture plus an in-place ordered addition of the worker
return, after full result/identity/finite validation. Bounded reusable staging
chunks are allowed only with proven fence/lifetime semantics. Avoid a third full
merge copy; account for any staging actually required. A partial/failed merge
poisons the step: refuse publication and abort, with no silent native retry.
Do not fabricate a safe pre-step checkpoint from partially changed statistics.
Preserve the last already-completed full checkpoint; recovery requires reset and
reload. Ordinary STOP saves only a completed joined boundary.

If bounded staging cannot satisfy existing fences, budget an explicit full
236,000,000-byte device receive buffer alongside the local capture; that is not a
separate merged copy. Record which shape actually ran, including host pinned and
shared-mapping buffers. Do not hide receive storage in an alias assumption.

Historical source component sizes, **not current peak VRAM or fit receipts**:

| Component | Bytes |
|---|---:|
| Canonical world values | 148,048,920 |
| Authority FPBO moments | 148,392,736 |
| One six-field FP32 capture | 236,000,000 |
| Worker values plus one capture | 384,048,920 |

Recalculate current peak before launch, including visit counters, resolved
forward context, typed ingestion/prepared images and staging, not just the
historical components above. Measure both devices' full live/retained pool and
arena peaks: images/warp, loss/pyramids, projection/sort/intersections/raster,
appearance/density, capture/merge and optimizer lifetimes. The **10 GiB
after-growth reserve is disk**, not free VRAM. Record the actual 12-GiB device
budget and competing usage separately. Do not infer fit from components or peer
access from extensions.

Count duplicated full-world projection/binning on both devices, and authority
Capture-plus-External launches/traffic versus fused native Internal. None is
automatically halved. Measure the complete GPU→pinned→shared-host→pinned→GPU route,
not mapping creation alone. A 236-MB return is a cost fact, not an impossibility
proof. Report exposed dependency cost separately from overlapping work; do not
sum overlapping stage intervals or extrapolate time from byte fractions.

## Faithful compatibility prerequisite — authorized 2026-10-23

The user authorized faithful blur-tolerant objective and compact prepared-image
support, then explicitly approved **“Expand compatibility prerequisite”** to
faithful native max-weight tracking and fused appearance when active. This remains
one initial implementation, not a second trainer, transport, optimizer or math
oracle. **Prior C2A failures and W7 closeouts remain historical; subsequent
C0–C3/W0 and W1–W5 bounded evidence passed, W6 validly failed, current W7 is
pending. Integrated support is experimental, not broad numerical/quality qualification.**
Preserve the full original checkpoint/config, absent `perceptual_loss` resolving
to native `ssim_blur_tolerant`, saved `quantization_level=1`, source capacity,
30000 horizon, active appearance/topology, native defaults and every preexisting
dirty source change. No forced SSIM/F32, disabled native lane or weakened gate.
NVIDIA Vulkan is authorized; CUDA is forbidden.

Reuse native ingestion, warp and color conversion. The expanded implementation
targets executor **wire v12** (v11 was an untested intermediate), with separately validated `prepared_gt_format`
(native U8/F32), `stage_format` (F16/F32) and `audit_format` (native final-stage
F16/F32). **Integrated build passed; runtime admission remains unverified.** Raw decoded uint16
channel-byte metadata remains unchanged, never half. Verify native F16 stage
allocation/format plus aligned `pixel_buffer_bytes`; gradients remain F32.
Typed audits compare logical image bytes, excluding allocation padding, exactly
against the authority's matching native representation; widened-F32 readouts are
diagnostic only. No obsolete wire shim or world/grid codec change is authorized.

Additional real blockers were identified before the first build/check:
max-weight tracking is active at protected step10000; fused appearance engagement
remains conditional until native context/operator resolution. Both are now in
the authorized compatibility scope, not reasons to disable native lanes.
The settled max-weight/fused contracts below and their bounded actual-lane
fixture manifest must be frozen before C1. The existing 34 loss cases,
12 pixel-format cases/device and nine ingestion cases are retained. This scope
expansion did not reset any budget or constitute a new repair cycle:
original preparation is3/3 used (0 remaining), substantive2/2 used (0 remaining).
Final build/C1 passed; C2A preparation failed and the prior traversal closed at W7.
The preparation-only extension did not reopen semantic repairs; the later explicit
third-cycle authorization below is the sole additional correctness allowance.

- **Max-weight:** each worker request clears observations for `N=current world
  rows`, receives the authority's finite positive `step_scale`, returns N floats,
  and maps actual `gaussian_ids` to
  world IDs. Authority joins `max(old,A,B)`; only authority initializes, rebases
  metadata or applies topology changes. Preserve the capacity tail. No rank-local
  ID assumption or sum reduction replaces native max semantics.
- **Fused appearance:** use the same native forward/backward and raw16 replay,
  snapshot resolved `appearance_fusion`/`appearance_allow`/`appearance_transient`
  and PPISP placement, and record actual activation separately from pending flags.
  Worker uses authority policy, not child process-latched environment, skips PPISP
  optimizer initialization, validates preallocated gradient extent/no moments,
  and retains native F16 preimages, parameter order and authority-only update;
  no staged-only fallback to evade an active fused lane.
- **Admission:** use `managed_step_before_optim` at the first statement before
  any update, not preview-forward approximation. Expose actual resolved prepared
  context/operator activation and stop before optimizer/update or publication
  on every outcome. Matching sentinel proof remains required.

| Gate | Fixed work and receipt | Success / failure |
|---|---|---|
| **C0 — Preserve and freeze** | Bind preserved originals, full dirty delta, prior binaries and persistent attempts; freeze precise fixture subcases, devices, commands and child counts before launch. | C1; unresolved preservation/environment failure → W7. |
| **C1 — Compatibility build and manifest** | One integrated Vulkan build after all writers land; one fixed compatibility manifest invocation per device with native-vs-strip blur loss/map/VJP, ownership/halo, compact-format and actual-ID/max-weight raster checks at unchanged gates. | C2; bounded shared repair or W7. |
| **C2 — Native ingestion/actual-lane bundle** | One fixed bundle: C2A nine-case ingestion plus C2B eight-case real IPC native-lane fixture, typed GT/mask and native compact stage/raw16 exact audits, native max-weight/fused witnesses and unchanged consumer gates. | C3; bounded shared repair or W7. |
| **C3 — Protected admission only** | One protected-source invocation resolving native config/context/operators and reporting remaining unsupported lanes; stop before optimizer/update and publish no trained checkpoint. | W0 re-admission only if all prerequisites hold; otherwise named blocker → W7. |

The frozen command manifest below is part of C0; it is not a passing receipt.
No GPU invocation starts before its exact subcases/child counts are fixed.
Successful compatibility proceeds automatically to W0 and, only when admitted,
W1–W7. There is no per-phase approval loop and no activation of historical queues.
Broader spatial world-gradient/full-update numerical equivalence and quality
qualification remain excluded.

### Frozen initial compatibility command manifest

Run from the selected worktree after the integrated Windows Vulkan dev build.
Use the verified Ninja single-config `build_vulkan` executable layout, not a
`Release` subdirectory; bind actual binary hashes/toolchain/devices in its receipt.
Resolve A/B locally to two
distinct authorized devices; placeholders below are not stored assignments.
Use fresh output directories and the preserved original full source/config.
No CUDA, source-setting override, fallback or hidden retry.

```bat
cmd /d /c call "%CD%\build_develop.bat" -DSS_BACKEND=vulkan -DSS_BUILD_GUI=OFF
rem Common CPU guard fixture once, no Vulkan initialization.
build_vulkan\g1_native_proof.exe image-strip-finite-check
rem C1: one fixed manifest/device; these three children on A, then B.
set SS_VK_DEVICE=uuid:A
build_vulkan\msloss_parity.exe strip
build_vulkan\pixel_format_parity.exe
build_vulkan\raster_bwd_parity.exe strip
set SS_VK_DEVICE=uuid:B
build_vulkan\msloss_parity.exe strip
build_vulkan\pixel_format_parity.exe
build_vulkan\raster_bwd_parity.exe strip
rem C2: one fixed two-device bundle, exactly C2A then C2B.
build_vulkan\g1_native_proof.exe image-strip-ingestion-fixture --device uuid:A --worker-device uuid:B --output FRESH_INGEST
build_vulkan\g1_native_proof.exe image-strip-native-lanes-fixture --device uuid:A --worker-device uuid:B --output FRESH_NATIVE_LANES
rem C3: one admission-only invocation, never a training/source-proof command.
build_vulkan\g1_native_proof.exe image-strip-source-admission --resume ORIGINAL --device uuid:A --worker-device uuid:B --output FRESH_ADMISSION --input-index 847 --cut 1472
```

Bind staged PPISP, native bilagrid auto and isolated SS environment as required
by the workload contract; remove inherited worker/debug/B1/B2/profile selectors.
Run each gate only after its predecessor passes. The commands are frozen planned
invocations, **not executed receipts**. C1 has six GPU test children total;
C2A has one controller/nine sequential worker children,18 updates; C2B has one
controller/eight sequential worker children,16 updates plus32 whole-native
reference forward/backwards. C3 has one authority process, no worker process,
zero worker dispatches and zero optimizer updates, but real GPU forward/backward.

- **C1 loss:** exactly 34 subcases: `{plain,blur}` × nine F32-render/F32-GT
  cases plus eight F16-render/U8-GT cases. Names are `even_boundary`,
  `odd_four`, `scaled_mask`, `all_masked`, `empty_top`, `empty_bottom`,
  `odd_nms`, `tiny_pyramid`, `scalar_reduction`; compact omits only
  `scalar_reduction`. Retain existing numeric/zero/phase/collective/owner-zero
  gates and same-native-dtype oracle. Compact random half mantissas exercise
  inexact pooling; no second math implementation.
- **C1 pixel format:** retain four prior exact-pooling F16/F32 cases and add
  eight native-F16 repeat/inexact-pooling cases:
  `{plain,blur}` × `{masked,unmasked}` × two cuts. No new tolerance.
- **C1 raster/max-weight:** `raster_bwd_parity strip` retains 25 cases:
  macros0–4 × five native 3DGS configurations, 125 forwards, 150 successful
  backwards and 25 unaligned refusals. Ten max-weight-active cases add exact
  old/A/B observations, 17-element capacity tail preservation and packed
  shuffled/repeated/boundary IDs, with original gradient/density gates unchanged.
- **C1 complete internal bounds:** loss fixture has238 loss evaluations,
  28 pointwise pipelines (five native operators each) and six invalid-context/
  scale refusals. The pixel-format executable retains ten named loss/map modes
  and all half-stage/PPISP checks, not just pooling:84 loss evaluations,
  61 other primitive calls and92 printed comparison gates. Half stages use nb2
  and nb1 with26 calls each; half-strip PPISP has eight forwards. Output is
  stdout only, fixed summaries and bounded mismatch diagnostics; no files.
- **Common finite guard:** run `image-strip-finite-check` once, not per device.
  Exactly261 deterministic cases cover signed zero/normal/max-finite/min-normal/
  subnormal/Inf/quiet and signaling NaNs, lengths0/1/3/17/257 and first/middle/
  last/all/mixed positions. It exercises production `require_finite_strip_values`,
  creates no GPU child and emits one JSON summary to stdout, no files.
- **C2 ingestion:** retain nine row cases `u8_nomask`, `u8_mask`,
  `u8_mask_flip_boundary`, `u8_partial_mask_synth_white`, `u16_mask`,
  `u8_image_color`, `u16_image_color_mask`, `u8_redistort_mask`,
  `u16_redistort_image_color`, two distinct ordinary sampled updates each.
  Keep native blur/level1 defaults; compare native typed prepared GT bytes and
  mask exactly. No two-face row claim. Outputs are fixed tiny fixture datasets
  and session artifacts, not protected-source endpoints.
- **C2B native lanes:** exactly eight masked cases:
  `{before_encode,after_encode,postgrid,inactive}` × `{f16,f32}`, each name
  suffixed `_mask`, each65×193 (12545 pixels), two ordinary sampled updates.
  All cases retain native black background; the unsupported-background guard
  remains intact. Six active cases use native clamp PPISP plus color-space
  transform, seeding exposure column0 with log2 gain4 in native nine-parameter
  `no_crf_no_vig_clamp` layout. Assert actual first-update native white plateau
  and interior coverage, not a formula oracle. Inactive uses no PPISP/color-space,
  native empty chain: requested fusion true/allow true/actual fusion false,
  never forced fusion off.
  Each update runs two whole-native prepared forward/backward references then
  one real authority+worker pipeline. Retain same-native loss/appearance/raster/
  gradient gates; exact seeded `max(old,A,B)` and tail checks pass through real
  IPC. Require exact owned typed stage/raw16, worker witnesses for actual fusion,
  raw16 and max-weight scale, no worker PPISP moments, and authority parameters/
  moments unchanged before optimizer. No dumps or checkpoint-save calls.
  Before each update, validate real prepared state then six no-dispatch negative
  cases: nonzero overexposure regularizer, wrong stage format, consumed/transient
  policy mismatch and max-weight `step_scale` zero/+Inf/NaN. Exactly96 negative
  validator calls total. C2A/C2B generated roots enforce64 MiB per invocation,
  logs≤8 MiB each, with rejection of any `state.tar` publication. No save calls;
  retained snapshots are bounded≤16 MiB.
- **C3 admission:** the native session executes one fixed-input847 `train_step`
  forward/backward, native fork observer and mandatory
  `managed_step_before_optim` sentinel before all optimizers. No executor/worker
  construction, dispatch, save or optimizer update; no completed training update.
  Preview approximation is not admission evidence. Nonzero refusal names
  lane/reason. Original step10000, horizon30000, active capacity1M,
  2880×2880, cut1472/scales and source-file hashes are bound.
  Receipt binds original config text (bounded to 1 MiB), all effective native
  config pairs, source/state/horizon/capacity/type/operator identities and
  resolved context. Plan a hard 2 MiB log cap, no checkpoints. Preserve source
  identities and report any remaining fused/max-weight or other unsupported lane.

C1 output is finite summaries for the fixed cases/vectors and bounded worst
mismatch details, with no dumps. Freeze exact child/process counts and output
growth bounds in C0 before launch; include retained outputs from all allowed
repairs and later W states in disk admission. C3 success does not prove world
routing, fit, numerical equivalence or W0 admission on its own.

## Autonomous execution graph

Every state has a pass receipt or a terminal disposition. Failed/bypassed is not
passed. C0–C3 precede W0 re-admission; all terminal branches reach W7.
Resource waits do not become polling loops. The historical W0 rejection below
remains immutable and supplies no new admission receipt.

| State | Work and admission gate | Success / terminal branch |
|---|---|---|
| **W0 — Re-admit and prepare (active PASSED; historical rejection/bypass retained)** | C0–C3 prerequisites passed; `initial-c3-admission` accepted the actual protected native context and operators before optimizer, with zero updates/publications/worker dispatches. Historical third-cycle bypass and original W0 rejection remain facts, not the current admission. | Active W1; this is admission, not a world-training proof. |
| **W1 — Native seam (PASSED)** | Six fixed C1 and all four fixture/source seam commands passed; exact native Internal/External state, optimizer-free Capture, zero/tail/invisible and override safety established within the frozen scope. No full trained update or dual route proved. | Active W2; all numerical/consumer gates retained. |
| **W2 — Integrated route and fit (PASSED)** | Substantive12 arming, two-update fixture, one-update Native control and one actual full protected-source dual update passed. Active/capacity1M, independent A/B work, optimizer-free worker, exact optimizer-boundary clocks/visits, and matched native AFTER map/topology established within this bounded proof. | W3; no continuation, quality or speed qualification. |
| **W3 — One-update source proof (PASSED)** | Known-answer and substantive15 protected-source proof passed: nine actual consumer gates, exact B transport/sum, clocks/visits, matched native final map/topology shape; one full candidate update/four reference-plus-A/B operations/one root External/one child/zero publications. Existing magnitude comparisons remain diagnostic, not equivalence qualification. | W4; no continuation, quality or speed qualification. |
| **W4 — Continuation and failure safety (bounded PASSED)** | P22 qualification:101 full updates/five checkpoint publications/eight native CPU config proofs/four Python state-sampling inspections;41 native invocations including refusals, finite/topology/lifecycle and active TinyKnown. Ordinary changing-camera10000→10003→10007 stop/resume returned42 both times with original config/horizon. | W5; bounded evidence, not broad numerical/quality qualification. |
| **W5 — Scoped cost and causality (bounded PASSED)** | Latest P22 four32-update profile arms N/C,C/N,128 updates/four checkpoints/five postpacket native CPU proofs; real finite timing/coverage. Historical different-source profile totals are not pooled as acceptance evidence. | W6; profiled wall is not an unprofiled baseline. |
| **W6 — Unprofiled latency screen (valid FAILED)** | Six restored arms N/C,C/N,N/C, six exit0/checkpoints10032, continuous24 CPU elapsed/24, all96 candidate updates profile-off. Pair improvements −24.385184%, −14.509064%, −12.181167%; every candidate late12 slower. Evaluation accepted=false, only three speed-gate errors. | Unchanged every-pair≥5% AND every-candidate-late12-faster gate missed: no winner. No rerun to erase failure. |
| **W7 — Current closeout (PENDING)** | Temporary diagnostic sources/patch/five binaries archived, owned header removed; parent confirmed exact accepted P22 three-source/five-binary restoration, preserving preexisting dirty source. Final headless gate passed17/17, zero failures. Prior completed closeouts remain historical, not this traversal's closeout. | Goal remains active/unmet; native default, no quality/speed/default promotion. Hardware-policy changes require authority. |

W5 changes the actual architecture, not the objective. No zero-gradient,
skipped-backward, skipped-return or synchronization-changing training ablation.
Use existing completion boundaries; no new query pools or per-kernel waits.
Worker kernel scope may remain cumulative-only if accurate window deltas would
require new waits. Any scope used in a conclusion needs submitted/timed/invalid/
missing coverage; missing worker time is unknown, not zero. Profiled wall is not
an unprofiled speed baseline.

## Proof obligations

### Native seam and actual consumers

Reuse native operators; no duplicate math oracle. The established all-bytes-exact
Internal/External criterion applies to **identical captured fields and restored
prestate**, including values, moments, codes/bounds, clocks, uint32 visits,
density/statistics and resolved forward context (also visit-inclusive B1 identity).
Prove it on each device in bounded fixtures and on the protected active source.
Old G1 fixtures with frozen appearance/topology remain regressions, not active
source qualification. Capture-only fixtures must have no worker moments/clocks;
Capture succeeds without mutation, External refuses, and throw/reset cannot leak
an override. Check actual authority state change and once-only clocks/visits.

Through real allocated buffers, transport, ingestion, merge and External consumer,
use independently specified, exactly representable sums across all six fields and
valid world-ID/tail positions: authority-only, worker-only, unequal nonzero,
cancellation and zero. Examples: `1+2=3`, `0+4=4`, `4+(-4)=0`. Expected answers are
fixed, **not generated by the merge operator under test**. This catches omitted
or doubled worker contributions without a second FP implementation.

Also exercise real empty/invisible owner partitions and the native byte-zero
capture contract. For the known-answer buffers, compare the actual External
consumer state against External driven directly by stored expected sums from the
same restored prestate, alongside the native Internal/External seam criterion.
Moment/code/bounds/clocks and meaningful changed-state checks must detect a
missing or doubled contribution; repeated External alone is insufficient.
Explicitly compare cancellation and invisible/zero cases against native's
post-merge `g.v_opacity != 0` visit and rendered-only-regularization behavior.
Rank visibility OR is not the oracle; if cancellation exposes an unresolved
native invariant, progression stops rather than changing the predicate.

For real captured fields require byte-exact transfer and correct field/ID routing.
Retain deterministic replay/application evidence, but repeated calls to the same
merge/External operator prove repeatability, not correctness. Use the established
Internal/External consumer criterion where prerequisites apply. Do not add
permanent mock-echo, wiring or source-text tests.

### Unchanged source consumer screens

Re-establish prerequisites for independent projection; do not assume transfer:

- Owned RGB and last-intersection IDs exact against both full native references.
  If packed order differs, use a proved bijective canonical world/camera ID map,
  not a weaker oracle or index-equals-world-ID assumption.
- Loss/appearance: maxabs ≤1e-6 **and** relative RMS ≤1e-3.
- Raster: maxabs ≤`1e-4 + 1e-4*referenceL2` **and** relative RMS ≤5e-4.
- Existing exact-zero and native-repeat rules unchanged.

Report all six world-gradient native/repeat/candidate comparisons, including
nonfinite and zero behavior. Do not repurpose independent-image averaging's .003
threshold, invent an RMS-derived band or assert all spatial sums must be byte
identical. Four-update decoded state is diagnostic, not full-update equivalence.

W3 categorical checks are fixed before launch: existing consumer gates; finite
six-field results; exact snapshot inactive-sentinel map; byte-zero gradients for
structurally empty/invisible/inactive rows and unused tails; proved actual-ID
mapping; and the independent known-answer/consumer oracles above. Do not infer
structural zero support from accidental floating-point cancellation in a native
reference. Parameter sentinels are not permission for NaN gradients. Six-field
magnitude comparisons supply no pass/fail threshold in either direction.

### Boundaries, topology and lifecycle

Freeze deterministic subcases before launch: full/empty ownership, top/bottom and
interior valid aligned cuts, odd image/tile extents, admitted scales including
maximum halo, invisible rows, codec/block tails and alias poison/reuse. Invalid
cuts must still refuse. Use applicable existing 10-camera/9-row ingestion cases
and legacy row/camera checks when shared machinery changes; no full suite.

A small real-native topology fixture must trigger prune/grow/reorder, complete
replica refresh and stale-epoch refusal. Do not change the protected source's
schedule to force an event. Record whether its four updates actually cross one;
four updates do not guarantee topology coverage. Never use positional cohorts as
stable identity evidence without proving the ID mapping.

Exercise lost worker/controller/parent, in-flight and idle failure, interrupted
upload, incomplete collective/result, stale/duplicate generation, post-teardown
save refusal and no orphan. Ordinary CLI STOP/resume runs10000→10003→10007 with
changing cameras, active appearance/topology and unchanged horizon. Four-update
native/native-repeat/candidate arms end10004, followed by CPU schema/horizon/state/
unexpected-nonfinite diagnostics. Lifecycle smokes do not contribute timing data.

## Finite attempts and recovery

Persist an append-only private ledger of attempts, repairs, child PIDs, source/
build identities, gates and dispositions across restarts. No budget resets.

- **Preparation:** initial checks plus at most **three consolidated repair
  rounds total** for launcher/lint/toolchain/compile/link issues. Run lint before
  compile; use the resolved absolute dev script and real exit code. No bypass.
  Failures before child launch consume preparation allowance, not a GPU arm.
- **Substantive correctness/safety:** initial compatibility implementation plus
  **two consolidated repair cycles total**, shared by compatibility and W1–W4.
  No per-phase/per-flag refill. Semantic changes count here even if discovered
  at build time. Batch findings; archive prior patch/build/evidence before edits.
- **Receipt validity:** before each repair, enumerate affected tests and the
  prerequisite closure invalidated by its new build identity. Every required
  receipt must be valid for the executed source/binary. Each invalidated named
  invocation may rerun once in that cycle, consuming its global allowance; at
  most two repair reruns per initial invocation. Unrelated receipts survive only
  with explicit dependency evidence. If restoring prerequisite validity exceeds
  any budget, W7 is budget-exhausted/incomplete even if the patch itself worked.
- Freeze bundle subcases/counts **before the initial launch** and retain them
  across repairs. No random search or newly refilled suite.

Current persistent accounting: original preparation **3/3 used, 0 remaining**;
separate user-authorized preparation extension **1/1 consumed** (preparation4 total);
substantive **2/2 used, 0 remaining**; W1–W6 qualification/profile/timing **0 used**.
The historical admission process completed zero updates and is not a reset.
Compatibility adds only the initial bounded C1 manifest invocation per device,
one fixed C2 ingestion bundle and one protected C3 admission-only invocation.
Except for the explicit replacement C2A allowance below, those initial invocations
and affected prerequisite reruns retain the same global repair rules; no separate
repair pool. W1–W6 initial caps below are unchanged. Record compatibility invocation
counts separately without relabeling them as passed W1–W6 qualification.

**Compatibility preparation receipt — retained history:** the five frozen C0 shell/
font static gates passed on unchanged source; the real index was unchanged
(`initial-static.json`). Before the first GPU invocation, the initial read-only
resource subprocess was refused by PowerShell
execution policy; the initial `cmd` build invocation used slash paths and failed
syntax before entering the dev script. Both failure receipts are retained.
They were batched into **one consolidated preparation repair, ordinal2**,
recorded in the persistent ledger: reuse the previously proven backslash
absolute dev-batch command and process-only `ExecutionPolicy Bypass` for the
read-only resource script. Corrected resources passed
(`preparation2-resources.stdout.log`): no foreign native process, desktop-only
contention, both GPUs0% with359/242 MiB in use; free disk38.45 GB/230.96 GB.
The fixed144 GiB output-volume plus8 GiB system-volume growth envelope leaves
over10 GiB on both. This resource receipt is not VRAM fit or source admission.

The corrected integrated build reached243 tasks and failed only three proof
enum references missing `backend::MemcpyKind`. The parent archived19 changed
source paths, patch and binary identities before qualifying those three tokens.
This mechanical compile fix consumes **preparation repair ordinal3** under the
preparation rule above; substantive remains0/2. Prep3 integrated dev build
**passed, exit0 at13:24:05**, with source/binary binding in
`preparation3-build.bound.json`; native source remained unchanged during build.
The five initial static receipts survive with explicit unaffected-pattern
dependency closure; compulsory comment-length/Windows-macro gates passed through
the actual dev batch. CPU finite guard **passed261 cases** (`initial-finite.json`).
Fresh13:25 resources showed no foreign native jobs, GPUs0%, disk reserve holding.
C1's first GPU child, **initial-loss-A, failed**; execution halted before the
other five children and C2/C3.
The blur/F32 `scalar_reduction` case at H=W2880, cut1472, scales2 returned
`.999946296` against native reference `.99993825`, delta`8.04662704e-6` >
the unchanged `1e-6` scalar gate. RGB/depth/T/map/routed-raw comparisons were
exact. All smaller F32 cases reached passed; compact cases were not reached.
The loss owner identified14,400 native F32 atomic scalar contributions versus
plain SSIM pairwise reduction. A shared native pairwise reduction repair is
authorized with no objective/oracle/tolerance change, not an explained-error pass.
Before **substantive cycle1**, source/patch/all five binaries were archived;
preparation remains3/3, substantive is1/2. Cycle1's affected loss-A rerun was used;
unlaunched children retain their initial allowance. CPU finite receipt survives
by unchanged classifier/test dependency; no CPU-guard rerun. No numerical/
compatibility support or source-admission pass is claimed. No attempt reset.

**Substantive1 rerun:** the repair build passed with a new bound receipt. Loss-A
rerun passed the original scalar case, then failed newly reached compact blur
`scaled_mask`: H193/W67/cut64/scales2, F16 render/U8 GT, `combined_map` at
y129/x33 returned`.177414015` versus`.177415729`,
delta`1.71363354e-6` > unchanged`1e-6`. RGB-gradient max error was`4.36e-11`,
depth/T errors zero, map relative RMS`1.36e-7`; these do not waive the max gate.
Execution halted before all other C1 children/C2/C3; no full C1 pass.
Two bounded read-only investigations ruled out global statistics, pooling and
up-map dependencies, and established native tile/thread/register-slot
displacement: bad pixel129/33 is native k1/tid238 versus strip k1/tid0;
coarse native k2/tid223 versus strip k0/tid191. The fixed final C1 gate subsequently
passed after global tile-phase alignment; this is not broader equivalence proof.
No diagnostic GPU run or tolerance change was added.

**Final substantive repair2 is authorized, recorded and parent-implemented.**
Before editing, all source/patch/five binaries were archived. The repair aligns
native global COV16/blur16/SSIM tile phase while retaining original work bounds
and leading-padding guards. Host tile counts are `ceil(end/t)-floor(begin/t)`,
empty ranges0; native full-image origin0 is unchanged. No ABI/schema/test/oracle/
tolerance change. Final build passed; the one affected loss-A cycle2 rerun passed.
The five remaining named C1 children passed their initial invocations.
CPU finite receipt survives. Preparation3/3 and substantive2/2 leave **no repairs**.
Any further unresolved gate failure must terminate at W7, not gain another cycle.
No protected-source admission, broader numerical/quality or speed qualification.

**C1 final receipt:** `substantive2-build.bound.json` binds the passing final
build. `substantive2-c1-loss-a.json` records34 passing loss-A cases on the final
rerun; `initial-c1-{format-a,raster-a,loss-b,format-b,raster-b}.json` records the
five initial passing children. Exact frozen manifest retained, no extra test or
GPU diagnostic run. Global tile-phase alignment resolved the newly reached
compact gate at unchanged thresholds. C2A then failed preparation as recorded
below; C2B/C3/W0/W1–W6 remain unlaunched, not passed.

**Terminal C2A disposition — 2026-10-23:** `initial-c2-ingestion.json` exited1
at13:51:12Z, empty stdout/162-byte stderr:
`create_directory: The system cannot find the path specified`.
The planned bulk output parent had not been created; failure at runner line5205
preceded fixture logging/session setup. This is parent infrastructure/preparation
oversight, **not implementation or numerical failure**. C2 produced no GPU
training update/checkpoint. C2B native lanes/C3/W0/W1–W6 were not launched.
With preparation3/3 and substantive2/2 exhausted, the graph requires W7:
no fourth preparation repair, new GPU invocation or budget reset.
Unchanged final source/build is retained as diagnostic work, not qualified
feature support. Terminal archive preserves19 changed source paths/full patch/
all five binaries. Final source/native-binary binding matches substantive2.
`terminal-native-arm.json` exited0: `source-run-arm-check` passed `native_auto`,
`native_off`, `native_batch2`, strip, RGB-grid, camera-parallel, conflicts and
activation; `protected_source_unchanged=true`. This was a CPU-only arm smoke,
not integrated worker/source admission, and original source was not trained.
`terminal-resources.json` exited0: no native jobs, both GPUs0%,359/250 MiB in
use; free disk37.58 GB/230.95 GB. The output bulk root was never created;
C2 produced zero training updates/checkpoints.

**W7 closeout COMPLETE:** `closeout.json`, sealed2026-10-23T13:59:55Z,
verifies all four protected-source hashes and the real index unchanged. HEAD
remains `18be06c56239e986e4009775f1aa082d5e6a099b`. All compiled/codegen/test
sources and five binaries match substantive2 binding; the broad source binding's
Vulkan README difference is prose-only with explicit dependency closure.
Nine task-owned Python/PowerShell helpers and bytecode cache were archived in
`compatibility-helper-evidence-final.zip` and removed. Two artifact-sealing
bookkeeping assertions (README included by broad binding; Windows ZIP separator
mismatch) were corrected metadata-only, with earlier helper archive retained:
no native/build/GPU retry. No further native checks or GPU invocation.
This completes cleanup/evidence closeout, **not the campaign**: preparation-
budget-exhausted/INCOMPLETE, integrated compatibility UNQUALIFIED. Native default.

### Bounded preparation continuation — authorized 2026-10-23

After the completed terminal closeout, the user's **“Continue”** authorizes only
the proposed preparation extension: **one directory-creation repair** for the
missing planned bulk output parent and **one replacement C2A invocation** using
the unchanged frozen nine-case ingestion manifest. This is a new active traversal
from the retained receipts, not a rewrite of the failed initial invocation or
the historical W7 closeout. The preparation repair passed as recorded below;
replacement C2A failed and this continuation terminated at W7.

- **Accounting:** original preparation3/3 stays spent; extension1/1 is consumed
  solely by the missing-parent repair. Substantive2/2 remains exhausted. The
  single replacement C2A allowance is additional to its retained failed initial
  invocation, not a new C2 suite or a semantic retry.
- **C1 reuse:** retain the final C1 receipts only under matching compiled,
  codegen and test source dependencies plus all five bound binary identities.
  The broad native binding includes the Vulkan README; its recorded prose-only
  closeout change has explicit dependency closure and does not invalidate C1.
  No README edit during invocations, native source edit, rebuild, new diagnostic
  or confirmatory C1 rerun is authorized by this extension.
- **Conditional continuation:** only replacement C2A success permits the still
  unused initial C2B invocation; only C2B success permits initial C3. W0
  re-admission and W1–W6 remain conditional on every existing prerequisite and
  unchanged initial cap. No allowance is refilled, including the separate
  W1–W4 infrastructure replacement allowance.
- **Stop rule:** any further unresolved preparation or semantic failure goes to
  W7 under the exhausted budgets; no second extension or replacement is implied.
  Record actual repair/invocation evidence and disposition before claiming
  progress. Native remains default; NVIDIA Vulkan only, no CUDA.

**Continuation preparation receipt:** `continuation1-preparation.json` passed:
the missing output parent was created at14:27:09Z and was initially empty.
Compiled/codegen/test sources and all five binaries matched; protected checkpoint/
config, real index and HEAD were unchanged. `continuation1-build.bound.json`
records explicit README-only prose dependency closure. No C1 rerun is needed.
The frozen `continuation1-gpu-manifest` retains the original C2A arguments and
counts; `preparation4-c2-ingestion` is explicitly a replacement of the failed
initial invocation. `continuation1-resources` exited0: no native jobs, both GPUs0%,
359/250 MiB in use, free disk37.586 GB/230.951 GB, fixed growth plus reserve fits.
No README changes occurred during the invocation.

**Replacement C2A failure — terminal W7, closeout COMPLETE:**
`preparation4-c2-ingestion` exited1 at2026-10-23T14:27:28.651759Z after2.09s,
without timeout or log cap. The parent repair worked: the first `u8_nomask`
synthetic96-seed fixture reached real-worker ready (PID5996). Worker stderr:
`[image-strip-worker] image strip worker: DevicePool: eng.appearance.post.transient is arena-backed in phase tile-isect but the open phase is none -- see POOL_ALIAS_TABLE in core/PoolSlots.h`.
The controller reported pixel-worker exit1/outcome0. This is a concrete native-
worker phase/lifecycle defect, not the historical directory failure or a numerical
gate rejection. Fixture JSONL records views4, dtype`uint8`, width64/height192;
step0 input index3, accepted`false`, dispatched_forks1, joins0, input_audits0.
The failure preceded join/optimizer: **zero completed updates/checkpoints**.
This was a synthetic fixture, not a protected-source checkpoint load. Retain the
failed fixture/report logs under the created parent; do not delete failures.
The prior CPU-only `terminal-native-arm` receipt is reused under unchanged
compiled-code/five-binary identity, with no redundant CPU/GPU rerun.
The sole replacement is consumed and
substantive2/2 is exhausted: no semantic repair, source edit, check or retry.
C2B/C3/W0 re-admission/W1–W6 are bypassed, not passed. The earlier W7 closeout
remains immutable COMPLETE history; this continuation has its own closeout below.

**Continuation W7 closeout COMPLETE:** `continuation1-closeout.json` sealed
2026-10-23T14:31:55.604397Z with disposition **correctness-budget-exhausted /
INCOMPLETE**. Protected source/config, real index and HEAD are unchanged.
Compiled/test/codegen sources and all five binaries match the continuation
binding. The19 changed source paths/full patch were archived; the prior
five-binary archive is retained with matching hashes. The failed synthetic
fixture's eight files (151863 bytes) were archived as
`continuation1-failed-fixture.zip` and retained under the created output parent;
no `state.tar` was produced. Three restored helpers, preparation/finish helpers
and bytecode cache were archived in `continuation1-helper-evidence.zip` and
removed. Read-only resource inventory at14:29:41Z exited0: no native jobs,
both GPUs0%,359/250 MiB in use, free disk37.584 GB/230.950 GB. The prior CPU
native-arm pass was reused by unchanged dependencies; no extra CPU/GPU run.
Original preparation3 plus extension1 (**four total**) and the single C2A
replacement are consumed; substantive2/2 is exhausted. The current blocker is
the native pool phase/lifetime defect, not missing output infrastructure.
Any next repair requires **explicit additional correctness-repair allowance**;
no new attempt is authorized. Native remains default, NVIDIA Vulkan only.

### Additional correctness cycle — authorized 2026-10-23

The user's typo **“Cibtbuye”**, followed by **“Continue”** after the explicit
request for an additional pool-phase/lifetime correctness allowance, authorizes
**ONE** cycle: substantive ordinal3 (previous2 spent + extension1 now consumed).
These are one approval, not two cycles. Reopen the active traversal without
rewriting either completed W7 closeout or either failed C2A invocation.

- **Accounting:** preparation remains4 spent (original3 + directory extension1),
  with no further preparation allowance. The directory repair and consumed C2A
  replacement remain history; retain the created parent and failed fixture.
  This is a scoped exception to the original two-cycle correctness cap and its
  affected-receipt rerun limit, not a refill of any other allowance.
- **Code-evidence repair contract:** the worker bypasses the native intersector
  that opens `TileIsect`. Open a fresh `TileIsect` immediately before prepared
  forward on **every request**, including first request from `None` and subsequent
  requests after `RasterBwd`. Preserve native `Loss`, `ImageBwd` replay and
  `RasterBwd` transitions, phase ownership and existing completion/lifetime fences.
  Any affected manual native-reference path must obey the same ownership contract.
  No alias/fusion disabling, replacement math, changed fixtures or weaker gates.
- **Evidence and dependency closure:** preserve the pre-edit source/binaries and
  failure evidence before repair; bind the final source/build identity before
  using receipts. C1 reuse requires explicit matching compiled/codegen/test and
  five-binary dependency closure; if rebuilt binary identities differ, requalify
  all six frozen C1 commands. Prior passes do not bind an unbound new build.
- **Frozen traversal:** rerun full C2A, all nine cases and18 updates, not only
  the first failed case. Only C2A success permits the unused initial C2B; only
  C2B success permits initial C3. W0–W6 retain all original caps and gates,
  including the separate unchanged infrastructure replacement allowance.
  Enumerate affected receipts before repair; each affected frozen invocation
  gets at most one rerun in this cycle. Unresolved failure returns to W7;
  no fourth correctness cycle or additional preparation repair is implied.

**Repair application receipt:** the pre-edit archive completed19 source paths,
full patch and all five binaries before either edit. Exactly two code changes
open fresh `TileIsect`: worker prepared-forward entry, and C2B's native-lanes
`arm()` shared by both manual whole-native references and the final authority
continuation after those references. This covers first `None`, repeated
`RasterBwd` and wrong-epoch ownership. Existing native phases/fences, source API,
math, fixtures, gates, aliasing/fusion and native default are unchanged.
The added correctness cycle is consumed; no more repairs are authorized.
The CPU finite/classifier receipt retains its unchanged dependency closure;
no extra CPU guard is planned. Full C2A uses a fresh output; C2B/C3 stay conditional.
**Build receipt:** `substantive3-build` passed exit0 at14:50:01.556273Z,
elapsed42.45s; no native/source changes occurred during the run. The real dev
batch ran mandatory comment/Windows-macro checks; the other five initial static
gate closures remain unaffected by these source edits.
`substantive3-build.bound.json` bound the final build at14:50:51Z. All three
operator binaries changed after relink; all six affected frozen C1 reruns passed
on the new bound build, unchanged cases/gates. Receipts:
`substantive3-c1-{loss-a,format-a,raster-a,loss-b,format-b,raster-b}.json`.
Fresh `substantive3-c2-resources` passed exit0 at14:52:16Z: no native jobs,
both GPUs0%,359/250 MiB, free disk37.297 GB/230.312 GB.
**Third-cycle C2A failure:** `substantive3-c2-ingestion` exited1 at
14:52:50.811835Z, elapsed16.927s, without timeout/log cap. The worker phase repair
survived first and second requests across six workers. `substantive3-c2-summary.json`
confirms five accepted cases: `u8_nomask`, `u8_mask`, `u8_mask_flip_boundary`,
`u8_partial_mask_synth_white`, `u16_mask` (10 updates). Sixth `u8_image_color`
completed two further train steps before the post-loop assertion:12 updates total.
All12 input audits had zero differing RGB bytes and zero reference/worker
nonfinites; native GT/mask exact guards passed. Sixth-case diagnostic decoded-
batch identity`[3]` repeated across its two completed updates, failing the frozen
distinct-view gate. The witness reads `DecodedBatch::indices` from
`engine_diagnostic_ppisp_input()->subs[0]` inside the strip fork, not primary
sampler/RNG selection. JSONL ends `image_strip_ingestion_failure`:
`row ingestion fixture did not sample two distinct views or did not reach a synthesized mask`.
This is a fixture sampling-coverage failure, not an alias or numerical mismatch;
it does not pass the full nine-case gate. Whether native sampling actually repeated
is unestablished; no RNG-flakiness or native-sampler-defect conclusion follows.
The remaining source-evidence chain is selection/RNG → decoded-batch indices →
image-color staging/cache → witness publication/lifetime; any repair requires a
new explicit correctness allowance. C2B/C3/W0–W6 were not launched.
Preparation4/substantive3 are spent: no resampling, forced input, tolerance change,
repair or retry. Every failed fixture is retained; current W7 closeout is COMPLETE.
NVIDIA Vulkan only, native default, no CUDA, numerical/quality/performance claim.

**Terminal receipts and completed closeout:** `substantive3-terminal-arm` passed
exit0 at14:57:45.909912Z on the actual new binary: `native_auto`, `native_off`,
`native_batch2`, strip, RGB-grid, camera-parallel, conflicts and activation.
`protected_source_unchanged=true`, with no source changes. This is CPU arm
selection coverage, not source training or a GPU rerun. The prior finite CPU
guard receipt remains dependency-valid and was not rerun.
`substantive3-terminal-resources` exited0 at14:57:46Z (inventory only).
`terminal-substantive3` archives19 source paths/full patch and all five new
binaries matching the final binding. Worker phase entry survived12 actual
updates; the C2B manual-reference/authority rearm remains **unexercised** because
C2B was not launched.

`substantive3-closeout.json` sealed COMPLETE at15:00:20.823700Z with disposition
**distinct-view-identity-gate-failed / correctness-budget-exhausted / INCOMPLETE**.
Current native/source and all five binary identities match the final binding;
all four protected-source hashes, real index and HEAD are unchanged. Post-run
resources show no native jobs, both GPUs0%,359/250 MiB, free disk37.012 GB/
230.309 GB. The56 failed-fixture files (1,232,791 bytes) are archived in
`substantive3-failed-fixture.zip` and retained; no `state.tar` exists. Seven
helpers and bytecode cache were archived in `substantive3-helper-evidence.zip`
then removed. No additional GPU rerun was used for closeout.
Next trace/repair of identity provenance requires an additional explicit
correctness allowance; no reseeding, forced input, weakened gate or silent retry.
Integrated C2 remains UNQUALIFIED, not a numerical or performance rejection.

Initial qualification invocation caps:

| State | Initial allowance |
|---|---|
| W1 | Three: one bounded seam suite/device, plus one protected active-source roundtrip. |
| W2 | One valid actual-route/memory proof. |
| W3 | One complete one-update source proof, including its two named native references. |
| W4 | One boundary/topology/protocol bundle; one applicable legacy regression bundle; one failure/liveness bundle; two ordinary continuation runs; three four-update diagnostic arms; one CPU comparison. |

Each invocation's manifest enumerates internal subruns and actual GPU children;
“bundle” does not hide unbounded retries. Incomplete attempts consume allowances.
At most **one documented infrastructure replacement invocation** across W1–W4;
not for semantic mismatch. Substantive repair reruns remain subject to their
existing global cap, including invalidated prerequisites.

W5 permits **four profile arms maximum**, no replacement profile pair or optional
hotspot extension. W6 permits six initial timing arms and **one whole replacement
pair maximum** for independently documented infrastructure interference, including
incomplete launches. Never replace a performance miss. Before the affected oracle,
one additional 32-update admitted-off fidelity reference is allowed only if source/
runtime evidence shows a distinction from strongest native auto; it never replaces
the optimized control. No sweep, longer run or favorable window selection.

Before each GPU batch inspect foreign compute/trainer/proof jobs without killing
them. Record normal desktop contention. A blocking foreign job gets one recheck
after60 seconds, then external-blocked W7, not indefinite polling. Preserve at
least10GiB disk after all planned growth; calculate worst-case allowed output/
checkpoint growth before admission. Measure actual VRAM headroom separately.
Do not delete failures to recover space. Use one process/device.

Restore protected source per arm; never use a prior endpoint as starting state.
Audit and clear inherited debug/worker/B1/B2 settings and deprecated aliases.
`SS_PROFILE` is presence-latched: remove both `SS_PROFILE` and `SSPLAT_PROFILE`
for unprofiled timing, explicitly select staged PPISP, and verify **authority and
worker** output has no profiler tables. Record effective environment, UUIDs and
operators. Use fresh output directories; retain complete stdout/stderr, exit codes,
JSONL and full step10032 endpoints with unchanged30000 horizon.

## Completion, evidence and recommendation

The [end goal and anti-drift contract](#end-goal-and-anti-drift-contract) defines
success. W7 campaign closeout, a passing screen or a new proposal does not close
the meaningful training goal.

W7 reports every traversed, failed and bypassed gate; attempts/repairs; final
source/build/input identities; actual memory/bytes/routes/dependencies; both timing
blocks/all pairs; numerical diagnostics and all limits. Classify separately:

1. Repeated latency-screen improvement under stated unqualified numerics.
2. Valid screened implementation, but slower/mixed: retire this revision.
3. Correctness/lifecycle/memory failure: not a performance result.
4. Inadequate attribution or numerical evidence: inconclusive.
5. Preparation/external blocker: reachable work complete, missing prerequisite named.

Archive failed own patches/binaries and protected originals; never revert unrelated
preexisting work. Remove task-created scaffolds and resources only. Leave the
existing worktree/corpus in place. If retaining unchanged final source, reuse its
valid final build/smoke receipts; if restoring code, use the Vulkan dev script and
exercise the affected actual command on restored source. No full suite, CUDA,
commit, push or PR is automatic.

Rank future paths from the evidence, with native fallback for future runs, not
silent fallback inside a partially executed step. Camera compaction and new
transport ownership remain proposals, not an automatically authorized second
implementation.

Full qualification later needs prospectively approved spatial world-gradient/
full-update numerics and quality criteria, seeded paired native/candidate runs
with at least two repeats/arm, all six metrics, the same108 held-out views and
named views, and uncontaminated whole-training/time-to-quality measurements.
Earlier AMD envelopes and this fixed-input screen create no new tolerance.

## Expert consultation and adjudication

Astra (`openai-codex/gpt-6-astra`) and Fable5.1
(`anthropic/claude-fable-5-1`) independently drafted the design, then each reviewed
both drafts, the integration and source facts. Consultation was read-only/no-tools;
source seams were separately inspected. Full model receipts, frozen cross-review
packets, drafts, findings and adjudication remain private.

Shared recommendations: existing executor/native FPBO, capture-only workers,
authority-only update, phased collectives, actual route/peak-memory receipts and
bounded screening without promising a win. Both reviews required replacing the
self-referential merge oracle and post-hoc “explained anomaly” rule. Astra also
required executable receipt-invalidation/rerun rules. The final plan applies those
repairs, distinguishes fixed-input timing from ordinary continuation, and counts
duplicated projection plus Capture/External overhead.

Rejected draft proposals: an untested cut of1440; unmasked duplicated halo
cotangents; worker clocks/moments; an invented RMS-derived world-gradient tolerance;
a10GiB VRAM reserve; zero-gradient/skipped-work or synchronization-changing arms;
per-flag repair refills; guaranteed source topology in four updates; and saving an
assumed-safe pre-step checkpoint after partial mutation. Both experts accepted the
diagnostic lane without a new tolerance. This is conditional design agreement,
not a second review of final prose or numerical qualification.
The 2026-10-22 upstream reconciliation records source/component findings only;
these experts did not review this reconciliation or qualify the merged source.

## Execution result — 2026-10-22 W0→W7

**Disposition: W0 admission REJECTED → W7 terminal closeout complete.**
W1–W6 were explicitly bypassed: no native-seam implementation, integrated
world route, source proof, continuation qualification, profile or timing screen
was invoked. The replicated-world architecture remains untested, not disproved;
there is no numerical, quality, memory-fit or speed claim.

The production native `spirula.exe train --resume` admission smoke used the
explicit, separately identified path-adapted full step-10000 checkpoint/config,
an isolated SS environment, the requested row worker, staged PPISP and
`BILAGRID_BWD=auto`. Only output/viewer controls were overridden; no preset,
objective or quantization override was applied. The CLI enumerated two RTX 3060s
and exited 1 in `TrainerSession::check_config`, before dataset/engine setup:

> image strip supports only perceptual_loss=ssim; blur-tolerant SSIM, S-CIELAB, and FLIP have no strip halo contract

The selected saved config **omits `perceptual_loss`**, so the unchanged native
default resolves to `ssim_blur_tolerant`. It **contains `quantization_level=1`**
(not a missing-key default), independently outside the F32 prepared-stage lane.
The objective refusal occurred first; this smoke did not exercise a second
runtime precision refusal. Resolved `PreparedForwardContext`, native operators,
runtime input847/cut1472, actual route/peak-memory fit and worst-case disk-growth
qualification were not reached. Resource inventory is not those qualifications.

Original and adapted state/config identities were freshly hashed; the adaptation
changes only `data` and `output_dir_prefix`. Protected identities and directory
members remained unchanged, with zero updates and no new session publication.
The full step-10000 source, original config, 1M capacity, 30000 horizon and
preserved appearance/topology settings were not replaced by an endpoint/PLY or
weakened to admit the executor.

The current source snapshot matched the retained integration hashes except the
two execution documents; all preexisting dirty work was preserved. HEAD remains
`18be06c56239e986e4009775f1aa082d5e6a099b`, incorporating upstream
`9a24f09927944a795e7ba1bd8243a625bf419479`. The final headless Vulkan build
receipt was reused for identical executable sources and binary SHA256
`a99d570aff2320685df73fa3c544814e0432a8b45131226813b25463b5a019fd`;
the current real CLI smoke establishes the reported admission rejection only.
No fresh build, CUDA, commit, push or PR was performed.

The persistent attempt ledger records **one preparation repair**: nested-shell
PowerShell resource-list quoting was replaced by a `.ps1` launcher, before any
qualification child. There were **zero substantive correctness/safety cycles,
zero qualification invocations and zero training/profile/timing arms**; the one
CLI admission process completed zero updates. Historical portfolio/integration
repairs and budgets remain separate; no finite allowance or gate is reset.
Private evidence: `admission.json`, its stdout/stderr logs,
`protected-source.json`, `source-snapshot.json`, `attempt-ledger.jsonl` and
`resources.json`.

**Ranked recommendation:** (1) retain native default with the preserved settings;
(2) before a new replicated-world campaign, provide faithful blur-tolerant
objective and compact prepared-image support, or an explicitly approved contract
resolving both blockers. Do not force plain SSIM/F32 or disable preserved lanes.
Camera compaction and new transport ownership remain separate proposals, not
fallback implementations or an activated historical queue.
