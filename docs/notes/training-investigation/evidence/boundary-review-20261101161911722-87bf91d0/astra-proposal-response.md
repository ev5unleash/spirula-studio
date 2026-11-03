## Disposition: GO_DESIGN — propose route B for explicit owner approval

**This is an advisory design disposition, not contract approval or runtime admission.** The current master invariant and hard refusal remain binding.

Route B is defensible for **owned-workload containment and fail-closed evidence acceptance**, provided its reduced assurance is expressly approved. It does not establish independent supervision, complete ancestor accounting, or unconditional deadline enforcement. No non-waivable containment defect is established by the supplied facts, but several essential implementation and qualification proofs remain missing.

### Why B, rather than an asserted new root

The supplied APIs do not establish a gap-free, ancestry-proving construction for route A:

- Breakaway may leave nonbreakaway ancestors.
- A successful `IsProcessInJob(child,NULL)` returning `FALSE` before assignment establishes an unjobbed child at that instant—but leaves the stated suspended-orphan custody gap.
- Atomic `JOB_LIST` assignment removes that assignment gap, but an any-job result of `TRUE` cannot distinguish the intended job from additional ancestors.

These conclusions follow from the supplied [membership-query](https://learn.microsoft.com/en-us/windows/win32/api/jobapi/nf-jobapi-isprocessinjob) and [nested-job](https://learn.microsoft.com/en-us/windows/win32/procthread/nested-jobs) semantics. They do **not** prove that every possible atomic root construction is impossible.

The expert’s external L/W construction lacks the required operator and custody epoch. It cannot be treated as available evidence. B is therefore the concrete prospective proposal—not a reconstruction of historical provenance.

## Precise proposed mechanism

Reuse the reported `c0_supervisor.py` and `c0_parent.py` seams; do not introduce another runner.

1. **Single job custodian.** The supervisor creates fresh unnamed restricted job J, configures kill-on-last-close and its completion port before creation, and owns all J handles. Neither breakaway capability nor breakaway creation flags are enabled. Workers, the parent witness, and capture roles receive no J handle. Source proof must establish access restrictions and absence of unintended duplication or retention; “unnamed” alone is insufficient custody evidence.

2. **Creation-bound membership.** Every intended workload process is created suspended with atomic explicit `JOB_LIST` membership and an explicit inherited-handle list. Creation or assignment failure is terminal: no late assignment, alternate launcher, or fallback. Establish retained process/thread identity, intended-J membership, capture readiness, publication, and acknowledgement before resume.

   Suspension is not proof that no startup helper or third-party activity occurred; the supplied [creation-flags semantics](https://learn.microsoft.com/en-us/windows/win32/procthread/process-creation-flags) expressly limit that inference.

3. **Accounting beyond notifications.** Reconcile cumulative creation counts, active counts, membership observations, and the full bound-identity ledger. Completion notifications are supplemental because most are [not guaranteed](https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects). A missed short-lived member invalidates the packet even if the final active count is zero. Neither “all expected children exited” nor “the port became quiet” proves completeness.

4. **Loss handling without fictional independence.** While scheduled and operational, the supervisor treats loss of required parent/capture acknowledgement as terminal and initiates termination and cleanup. The parent witnesses the supervisor’s actual return or raise without holding J open. Supervisor death can trigger last-close termination only if custody is as proved. A hung or starved supervisor still holding J does **not** trigger last-close.

5. **No silent recovery.** Before creation, establish an outstanding-attempt record whose persistence and fail-closed interpretation are qualification obligations. Missing final closure, ambiguous loss, mismatched accounting, drift, or incomplete cleanup keeps subsequent admission closed. No automatic retry or conversion of “unknown” into “clean failure.” Normal accepted closure requires reconciled membership, terminal retained identities, completed capture/accounting, and the parent’s actual outcome.

This is a process-lifetime boundary for the stated cooperative workload, not an adversarial security sandbox.

## Invariant comparison

| Category | Proposed treatment |
|---|---|
| **Preserved as requirements—not yet proved** | Creation-bound owned-subtree membership; restricted custody; complete owned identities/accounting; capture before resume; observed closure for accepted evidence; compound-fault preservation; terminal safety stops; resource and scientific gates. |
| **Explicitly amended** | Complete inherited/ancestor root, ownership/accounting, effective-limit and custody evidence; observer independence from every enclosing job. These cease to be prerequisites **only for the approved prospective B boundary**. |
| **Still unknown** | Actual enclosing chain, shared ancestor totals, external ancestor changes, effective interference, and simultaneous observer-loss consequences. Historical PID14580 and prior closed outcomes remain unchanged. |

All actual owned operations—including supervision, creation, waiting, capture, and cleanup—remain charged. Unknown shared ancestor costs are not reported as zero or represented as equivalent accounting.

## Exact narrow owner choice

The required approval is an identified amendment to the master, substantially stating:

> For future controlled-subtree execution only, I accept fresh-job containment and fail-closed evidence acceptance instead of complete ancestor provenance/accounting and an independently surviving observer. I accept unknown enclosing-job limits and externally imposed changes, interference with duration, correlated loss of workload and local observers, possible absence of final closure, and delayed or unavailable local deadline enforcement during ancestor interference. Kill-on-last-close is mitigation, not an observed closure receipt. Unobserved intervals require conservative accounting; unresolved accounting blocks further admission. There is no automatic retry or successful reclassification after loss. Existing numerical resource limits and scientific thresholds remain unchanged. This amendment alone authorizes no fixtures, source correction, bootstrap, execution, host changes, or GPU activity.

This explicitly exposes the difficult residual: **B can constrain membership and configured work, but cannot promise an unconditional physical wall-time bound when unknown ancestors prevent the supervisor from running.** The 240-second limit remains a qualification and stop limit, not a guarantee of OS scheduling, I/O, or cleanup completion. Accepting that limitation neither enlarges the allocation nor permits continuation after a known breach.

If independent enforcement or complete ancestor totals are non-waivable requirements, this amendment cannot satisfy them. A model cannot decide that waiver.

## Safety versus statistical residuals

**Safety residual:** last-close depends on actual last-handle closure. Starvation, hangs, unintended handle custody, or unknown enclosing-job action can defeat timely local intervention or erase its observation. Qualification must establish the intended custody and fault responses; it cannot manufacture independent survival. Missing observations invalidate evidence rather than certify successful cleanup.

**Statistical residual:** merely discarding interfered runs—or scoring every crash as negative—does not address selection bias. Ancestor interference can affect candidates differently, alter complete-wall time, or make missingness treatment-dependent.

Before any performance conclusion, scientific acceptance needs predeclared comparison ordering/pairing, an all-attempt ledger, interruption and censoring rules, and a sensitivity argument for informative missingness and differential interference. These controls do not prove hidden throttling absent. Any remaining environment-dependent assumptions must be explicit; an ancestor-independent hardware claim is not supported merely by B.

No performance claim comes from an interfered packet. The existing TtQ upper-95% ratio ≤0.85 and complete-wall upper bound ≤1.0 remain necessary; boundary approval supplies neither.

## Blocking objections and cheapest complete next proof

1. **No approved amendment exists.** Until the owner approves the exact scope change, the current ancestor-evidence prerequisite still blocks admission.

2. **The source remains unqualified and hard-refusing.** Required evidence includes contract migration, custody and creation-bound membership, complete accounting despite notification loss, compound secondary-fault preservation, loss-state persistence, and correct parent return/raise witnessing. The reported seams are useful starting points, not completed proof.

3. **Physical time/output and regression qualification are absent.** The cheapest sufficient proof is a contract-to-source conformance package followed—only under separate authorization—by the smallest complete CPU-only qualification set using those existing seams. A one-child no-resume probe cannot substitute for it.

   Required coverage remains the original ten cases, compound/current-role/archive regressions, and CPU-only A0. Relevant scenarios must cover rejected creation/capture, unexpected or unobserved membership, owner/witness loss, incomplete cleanup, and aggregate output/time enforcement. Owner-loss tests must not promote mitigation-only observations into valid completed packets. A surviving local witness proves only that tested local-loss scenario, not independence from enclosing jobs.

   Every qualifying batch must fit **240 seconds total, including 60 seconds cleanup, and 16 MiB across all outputs**—not 240 seconds plus cleanup or a truncated principal log. Coverage that cannot fit the approved envelope remains incomplete.

4. **Resource reconciliation precedes correction.** Book the full 7,200-second review charge: cumulative engineering charge becomes **20,446.312894600036 seconds**. Reconcile the eight-hour/two-completed-correction blocker subledger, currently zero completed, before further source correction. Future readiness remains capped at the lesser of four contributor-hours and verified remaining capacity, with at most two complete CPU batches subject to all aggregate limits. No budget reset, rebalancing, or live grant follows from this recommendation.

**Exit:** only owner-approved scope plus complete source and CPU qualification can resolve this prospective boundary prerequisite. Other readiness and scientific gates remain separate. A missing proof, exhausted envelope, or ambiguous outcome retains hard refusal without renewed historical search or automatic retry.

### Evidence that would reverse this recommendation

B becomes indefensible if J custody or no-escape membership cannot be established, incomplete ledgers can pass, missing receipts can reopen admission, or the owner declines the explicitly reduced assurances. Independently attested external root/custody and observer-epoch evidence could instead remove the need for this amendment; none is currently supplied.

No code or system state was changed, and no runtime verification is claimed.