# Disposition: **REPAIR — retain route B with the repairs below**

This supersedes the original GO_DESIGN recommendation. Route B remains a defensible **prospective scope amendment**, not an equivalent replacement for ancestor provenance or independent supervision. Its implementation and qualification remain unproved.

This is the final advisory disposition, not approval. Existing hard refusal remains operative; the earlier “Do it” did not approve this subsequently specified residual risk.

## Blocking objections: accepted, rejected and repaired

### 1. B1/B2 and m1 — **accepted: correct custody and eliminate the supervisor’s containment gap**

The required topology is:

- **O is the actual invoking Eval/c0_parent execution-owner identity**, outside fresh Jguard but still within UNKNOWN ancestors. Do not introduce an uncontained bootstrap or another runner.
- O alone holds Jguard’s recorded, non-inheritable handle. Configure restricted custody, kill-on-last-close, disabled breakaway permissions and completion observation before creation; verify configured limits.
- O creates **S suspended and atomically inside Jguard**, using explicit `JOB_LIST` and an explicit inherited-handle list excluding job handles. No self-assignment, late assignment or fallback.
- S holds only separately recorded **inner-job** handles. Workers receive no job handles; all admitted descendants remain within Jguard. No broker/service/scheduler escape path is permitted.
- Before resume, reconcile retained creation identity, specific-Jguard membership, expected counts and capture acknowledgement. The S-only initial state requires total and active counts of one; unexpected helpers are not silently relabelled.

The original mapping failed to guard S itself. The reported source seams support reuse, **not proof that this corrected mapping exists**.

[Job Objects](https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects) makes **last-handle closure**, not intended ownership, decisive. “Unnamed” alone therefore proves neither exclusive custody nor protection against duplication. This is not an adversarial security sandbox.

### 2. B3/M2/M3 — **accepted, with repaired journal semantics**

Only O writes, under an exclusive lock retained throughout the attempt and final receipt. Lock acquisition and application waits must have finite deadlines.

Bind journal identity, genesis and expected current generation to the **existing master or separately retained activation**. A missing journal must never create a replacement genesis. Require fresh, generation-tagged artifact directories and reject conflicting existing artifacts.

The concrete progression is:

`PENDING(G, O identity) → JOB_READY → CREATED → RESUME_INTENT → RUNNING → TERMINAL_PREPARED → CLOSED_OBSERVED`

Records are versioned, checksummed and identity-bound. Flush each transition before its next dependent action. `PENDING` must be durable before owned creation; intent precedes action, and result states attest observed results.

**Reject “failed flush means unwritten.”** It means **AMBIGUOUS**: bytes may have reached storage. Torn, missing, unreadable, mismatched or ambiguous records refuse admission. If resources exist, attempt termination/cleanup using retained custody, preserve every fault, and do not resume further work.

Physical fit, replay interpretation, locking and bounded **application** waits require source proof. No bounded OS scheduling, filesystem I/O or flush completion is claimed.

### 3. Terminal ordering — **reject pre-close `CLOSED_VALID`**

Writing success while Jguard remains open can conceal a subsequent close fault.

Require:

1. Full identity, membership, count, capture and retained-exit reconciliation, including outer `ActiveProcesses=0`.
2. Durable `TERMINAL_PREPARED`, which is **not** a completed receipt.
3. Release every recorded execution-resource handle; witness the actual invoked-run return/raise through the existing parent seam.
4. Only then commit and flush final `CLOSED_OBSERVED`.

The journal/lock remains retained for that final commit. Source proof must cover its finalization tail and prevent premature success.

Any acquired close, finalize, witness or flush fault remains carried and prevents clean evidence. Receipts must distinguish **evidence completeness**, accumulated faults and expected scientific/test outcome. An expected negative test result is not itself incomplete evidence; a safety-invalid run is not a clean scientific failure.

O loss after resource release but before the final durable receipt remains **unproved**. This ordering claims no new loss-survival guarantee.

**Reject `DISPOSITIONED_LOST` or later process absence as admission-unblocking mechanisms.** Neither proves timely closure. Missing closure remains non-admissible and conservatively charged. A subsequent generation requires complete accepted closure, remaining authority and no terminal safety stop. An owner may separately authorize a future design/activation, but no journal disposition grants that authority. No automatic reset, retry or quiet reclassification.

### 4. M1 — **accepted; replace the unconditional sum equation**

The general requirement is:

`Jguard.TotalProcesses = |unique full creation-identity ledger|`

Every membership, retained exit and declared coverage domain must reconcile, with outer active count zero before final release.

`1 + Σ(inner totals)` is valid **only** where source proof establishes that inner membership domains exclude S, are disjoint and cover every descendant. Otherwise nested totals can double-count: [nested-job accounting aggregates descendants](https://learn.microsoft.com/en-us/windows/win32/procthread/nested-jobs).

Reopening a PID verifies a currently accessible process object; it cannot reconstruct a missing short-lived creation identity. Completion notifications supplement reconciliation, but most are not guaranteed. Missing identities, unexpected members and count mismatches invalidate evidence and stop admission.

Subtree accounting does not establish unknown shared-ancestor totals.

### 5. B4 and M4 — **governance blocker accepted; scientific concern accepted, proposed extra arms rejected**

No approved amendment exists. Existing source remains incomplete and hard-refusing.

Reject new calibration/sentinel GPU arms and resource reallocations in this governance amendment. Scientific acceptance remains unresolved until a **predeclared, funded and independently satisfied** all-attempt, ordering/pairing and adverse missing-data sensitivity protocol exists. It must address treatment-dependent missingness, not merely omit interrupted packets or score safety-invalid attempts as ordinary scientific failures.

Strict STOP_LIVE may preclude every later arm. No performance claim follows incomplete closure. Preserve ≥15% TtQ improvement with upper-95% ratio ≤0.85, complete-wall upper bound ≤1.0, and all quality gates. Claims remain conditional on the measured host environment, not ancestor-independent.

## Exact amendment scope requiring owner choice

The owner must explicitly choose whether, **for prospective CPU-readiness packets only**, to replace complete inherited/ancestor root, ownership/accounting, effective-limit, custody and universally independent-observer prerequisites with the corrected controlled-subtree requirements above.

That choice must expressly accept:

- Unknown enclosing-job limits, shared accounting and external actions.
- Ancestor interference with duration and correlated loss of O, S and workload.
- Potentially absent final closure.
- Delayed or unavailable local enforcement when O is starved or otherwise unable to act; a held Jguard handle does not trigger last-close.
- Kill-on-last-close as mitigation, never observed closure.
- Numerical deadlines as stop/admission/validity limits, not unconditional OS guarantees.

**Preserved:** exclusive intended custody, creation-bound containment, complete owned accounting, fault preservation, terminal safety stops and every numerical resource/scientific gate. Application unbounded waits, custody leaks, brokered work and fail-open evidence are not waived.

Historical PID14580 remains unknown; prior stopped activations and exhausted old2+2+2 remain closed. Adoption alone authorizes **no source correction, fixtures, bootstrap, execution, host changes, hardware or GPU work**. Separate bounded authority remains necessary.

## Source, CPU and resource gates

The cheapest complete next evidence is one contract-to-source conformance package using the existing `c0_parent.py` and `c0_supervisor.py` seams—not another provenance search or a one-child probe.

The supplied supervisor locations cover job setup (`776–838`), retained identities/creation (`1412–1550`), capture/acknowledgement (`958–978`, `1591–1629`) and closure (`1009–1105`). They are reported starting points, not verified compliance.

The package must establish:

- Actual O identity/topology, restricted handle custody, every creation path/helper and legal creation-time nesting.
- Contract/current-authority migration; complete accounting; compound secondary-fault preservation; actual return/raise witnessing.
- Journal generation/fencing/replay and the complete terminal/finalization path.
- Source-costed physical time/output fit and finite application waits.
- Missing authoritative semantics for `JOB_LIST` nesting/order, accounting/process-list queries, termination, locking and durable writes.

**Unproved hypotheses:** current ancestry permits the required nesting, helpers are fully identifiable, and the complete qualification matrix fits. [CREATE_SUSPENDED](https://learn.microsoft.com/en-us/windows/win32/procthread/process-creation-flags) is not proof of no startup helpers. An [any-job membership query](https://learn.microsoft.com/en-us/windows/win32/api/jobapi/nf-jobapi-isprocessinjob) is not ancestor-chain evidence.

Only separately authorized qualification may follow: **at most two complete CPU batches**, each **240 seconds total including 60 seconds cleanup**, and **16 MiB across all outputs**. Coverage remains the original ten cases plus compound/current-role/archive regressions and applicable route-B cases: ownership, descendants/missing identities, notification loss, O/S loss or hang, journal deletion/corruption/concurrency, and close/finalize/witness/flush faults. Owner-loss observations demonstrate only tested mitigation, not a clean receipt or independent observer.

The existing caller must accommodate wrapper and finalization time inside the source-proven envelope; silently extending 240 seconds is forbidden. All owned operations count toward wall time and charges.

**CPU-only A0 remains separately bound and subsequent to complete qualification**, not a substitute silently bundled into the two-batch matrix. It grants no hardware/GPU admission.

Reject counting every draft or discovered gap as a completed correction. Only **completed causal source-correction attempts** consume the TWO total; all contributor effort still consumes engineering. Global escalation remains intact.

Carry forward the conservative ledger:

- `13246.312894600036 + 7200 = 20446.312894600036 seconds`.
- Attribute all master preparation to the eight-hour fresh-readiness cap: **8353.687105399964 seconds remain at most**.
- Future readiness is capped by the lesser of four contributor-hours and that verified remainder, including all contributors, source proof, qualification and closure.
- **0 completed corrections; 0 CPU batches; GPU 0/128 h.**
- Overall 64 engineering hours, protected four terminal hours, allocations and original calendar anchor remain unchanged. No reset.

Failure to prove containment, custody, fail-closed reconciliation or physical fit leaves refusal in place; exhaustion or ambiguity does not justify another retry. Independently attested external root/custody and observer-epoch evidence could remove the need for this waiver; none is supplied.

No source or system changes were made, and no runtime verification is claimed.