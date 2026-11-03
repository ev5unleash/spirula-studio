# Disposition: **REPAIR** — keep route B, but replace Astra's custody mapping

Route B is still the right prospective route. Astra's residual-risk framing, invariant table and bookkeeping stand: 13,246.312894600036 s plus the 7,200 s charge gives 20,446.312894600036 s. Astra's GO_DESIGN does not stand:

- its topology contradicts the reported seam;
- it leaves the supervisor in no owned job;
- it postpones the attempt journal to qualification instead of designing it.

With the minimal repair below, I find no unwaivable defect in the design. The source, identity, receipt and readiness proofs are all still missing. Nothing here approves or admits anything.

## Objections

**B1 [BLOCKING — custody is inverted].** Astra makes the supervisor S the sole holder of the job J, and the parent witness O holds nothing. That leaves S itself unguarded:
- If O is lost, whether S survives depends on unknown ancestor jobs.
- Stopping the workers then depends on S cooperating and noticing the loss.
- A hung S keeps J alive. Killing S by its process handle is not specified anywhere, and it would not reach anything S created outside J.

Adopt the execution owner's mapping instead. It matches the reported seam, though that is unverified: c0_parent owns the outer job and the supervisor owns the inner jobs.

**B2 [BLOCKING — uncontained interval].** S must be inside the outer guard job (Jguard) from the moment it is created. Reject all of these:
- S or any worker creating or joining its own enclosing guard after launch;
- assigning a process to a job after creation, even while it is suspended;
- any creation fallback that does not use `JOB_LIST`.

If c0_parent currently assigns S to its job after creation, fixing that is a counted source correction.

**B3 [BLOCKING — the journal is not designed].** Astra leaves the record's "persistence and fail-closed interpretation" to qualification. The gate has to be designed now (see Journal below).

**B4 [BLOCKING — governance].** There is no approved amendment, and the source still hard-refuses admission.

**M1–M3 [MAJOR]:**
- M1: there is no explicit closure equation.
- M2: partial receipts have no defined types.
- M3: defects in O's own liveness and handle custody are not addressed.

**M4 [MAJOR, science]:** the missingness controls have no decisive rule.

**m1 [MINOR]:** Astra says no non-waivable defect is established. That is false for its own mapping: an orphaned S running workers with no witness is a design defect.

**Minimal repair:**
- the custody swap, with S created atomically inside Jguard;
- the journal state machine;
- the closure equation;
- the adverse-imputation rule.

The rest of Astra's proposal stands, with "restricted custody" re-bound to O and Jguard.

## Mechanism

1. **O** is the actual invoking Eval/c0_parent process. It sits outside Jguard and is identified by PID plus creation time. O first:
   - takes an exclusive journal lock (bounded wait; failure means refuse) and holds it for the whole attempt;
   - passes the restart gate;
   - durably appends `PENDING(G)`.

   Only then does O create **Jguard**:
   - unnamed, with a non-inheritable handle;
   - kill-on-last-close;
   - neither BREAKAWAY_OK nor SILENT_BREAKAWAY_OK;
   - completion port associated.

   O reads the limits back; any mismatch aborts.
2. O creates **S** with `CREATE_SUSPENDED`, `JOB_LIST=[Jguard]` and an explicit handle list (capture and control handles only). O keeps the process and thread handles. Before resuming S, all of these must hold:
   - `IsProcessInJob(S,Jguard)` succeeds and returns TRUE (the specific-job query, not the any-job query);
   - Jguard total and active process counts are both 1;
   - S's identity is durably recorded;
   - capture is acknowledged.

   If creation fails, O closes Jguard, records the counts and `CLOSED_INVALID`, and does not fall back.
3. **S** creates recorded sibling inner jobs J_k (kill-on-last-close, no breakaway, completion port associated first) and holds only those handles. Workers are created suspended with `JOB_LIST=[J_k]` and handle lists that exclude every job handle, and they pass the same pre-resume checks (existing seam). Because breakaway is impossible, every descendant, recorded or not, stays in Jguard.
4. S enforces role deadlines through J_k. O enforces the envelope: at the work deadline (240 s minus the 60 s cleanup share) it terminates Jguard. ActiveProcesses must then reach 0.
5. O closes Jguard only after the terminal receipt is durable.

**Custody and counts:**
- There is one Jguard handle, held by O, and K recorded J_k handles, held by S.
- No worker holds any job handle, and each worker is in exactly one J_k.
- The cited remark says a process cannot get a handle to its job without the job's name. Jguard is unnamed, so S can reach it only through inheritance or duplication from O. The source proof must exclude both.
- Given that, losing O makes the kernel kill S and every descendant, whether or not S cooperates. This is mitigation, not observed closure.
- If S leaks a J_k handle, the damage stays contained: processes still active after S exits force termination and an INVALID result.
- Jobs contain only process descendants. Work handed to brokers outside the job (services, COM/WMI or scheduler activation) is neither contained nor counted.

## Races

| Event | Result | Class |
|---|---|---|
| O lost before S is created | nothing to kill; PENDING persists | refused until owner disposition |
| O lost after creation, before S's identity is durable | suspended S killed by last-close | LOST, unobserved |
| O lost while running | kernel kills the subtree | LOST, mitigation only |
| O hung | S's bounded waits and deadlines end the work; no receipt; held lock blocks successors | environmental if O is starved; defect if O's own wait is unbounded |
| S crash | closing J_k kills workers; O observes exit and ActiveProcesses → 0 | OBSERVED_INVALID |
| S hang | O terminates Jguard | OBSERVED_INVALID |
| O and S both starved | no remedy; envelope can be overrun | environmental; a detected breach invalidates and stops |
| Concurrent O instances | lock → read → PENDING ordering; second instance refuses | defect if absent |

## Membership when notifications are not guaranteed

Queries are the authority; notifications only help capture identities. O polls Jguard's accounting and process-ID list, and S polls each J_k. A valid closure requires all of the following:

- Jguard ActiveProcesses is 0 while O still holds the only handle. Nobody can add members, so that reading is stable.
- Jguard TotalProcesses = 1 + the sum of the J_k totals = the size of the identity ledger. Each ledger entry has PID, creation time, image, job and observed exit.
- Every polled PID is reopened and reconfirmed with `IsProcessInJob(h,Jguard)`, which defeats PID reuse.
- Every grandchild is discovered with its identity.

Any count excess without an identity is an unobserved member, so the run is INVALID. It is never relabelled as a helper.

- *Hypothesis:* console-host or error-reporting helpers may join jobs. Either avoid them, or capture their identities and declare them in advance.
- O's outer count is independent of S's ledger, but not of the ancestors.
- The accounting and process-ID-list queries, `TerminateJobObject`, and the `JOB_LIST` nesting order are not on the four cited pages. The conformance package must cite them.

## Journal, generations and partial receipts

- **Writer and sequence.** Only O writes. The journal is append-only and checksummed, and each record is flushed before the next action: `PENDING(G, O identity)` → `JOB_READY` → `CREATED(S identity)` → `RESUMED` → terminal.
- **Failed flush.** A failed flush counts as unwritten: O terminates Jguard and stops, and the last durable record stays non-terminal.
- **Terminal records.**
  - `CLOSED_VALID`: equations hold, envelope respected, capture complete, and S's actual return or raise witnessed.
  - `CLOSED_INVALID`: records the primary fault; secondary faults are appended and never overwrite it.
- **Restart gate.** A torn, unreadable, missing (after the genesis record) or non-terminal journal means refuse. Generation G+1 requires G to be terminal.
- **Lost generations.** A lost generation stays non-terminal until the owner records `DISPOSITIONED_LOST`: charged fully, kill presumed but unobserved.
  - Before that, confirm no recorded identity is still alive (PID plus creation time). A live one means O is hung or custody leaked: escalate, never disposition.
  - A disposition may unblock admission. It never makes the attempt valid, never yields evidence, and never triggers an automatic retry.
- **Artifacts.** Each generation writes to a fresh directory, tagged with G, that must not already exist. Mismatched tags are rejected. S-side receipts are inputs, never terminal evidence.
- **Partial receipts.** Each of these is INVALID and stops the run: identity without closure, closure without complete capture, more than 16 MiB of output, or cleanup longer than 60 s.

## Informative missingness

Interference can correlate with the arm being tested, through memory, CPU, duration or thread count. Before any claim:
- a journal-derived ledger of all attempts;
- an interleaved or paired run order, declared in advance;
- loss rates reported per arm;
- a calibration sentinel at batch boundaries, with a tolerance declared in advance (deviation means the batch was interfered with);
- decisive TtQ and complete-wall tests that still pass when every non-valid attempt is imputed against the claim.

Otherwise the result is non-decisive, neither negative nor positive, so heavy loss on its own produces no claim. Hidden throttling of valid runs remains unprovable, and claims hold only for this environment.

## Owner-acceptable risk vs unwaivable defect

**The owner can accept these by explicit amendment (environmental):**
- unknown ancestor limits, accounting and changes;
- an ancestor slowing or killing O, S and the workload together;
- no receipt after a correlated loss;
- the OS starving O;
- I/O or cleanup overrunning in practice (detected, then invalid and stop);
- a third-party same-user process duplicating handles out of O;
- third-party driver or service behaviour outside the job;
- remaining throttling that cannot be detected.

**Unwaivable defects (must be proven absent):**
- any execution outside Jguard;
- breakaway permission or breakaway flags;
- a Jguard handle held anywhere but O, or closed early (for example by a Python wrapper's finalizer);
- unbounded waits in O (waiting for pipe EOF, blocking reads);
- an Eval host timeout or cancellation shorter than the envelope plus the journal flush;
- workload use of brokers outside the job;
- journal or receipt handling that fails open;
- a count mismatch that passes;
- mitigation reported as closure;
- automatic retry or reclassification;
- non-valid attempts left out of the ledger or used for performance claims;
- undercharging.

**Optional [MINOR]:** kernel limits on Jguard (active process count, job memory, job CPU time) are backstops that do not depend on any observer. CPU time is not wall time, and any limit trip is OBSERVED_INVALID. Qualify them first, because helper processes could trip the count limit.

## Exact owner approval

> **Amendment B (prospective controlled subtree).** For future execution only, I replace the complete inherited/ancestor-job provenance, accounting, effective-limit, custody and independent-observer requirements with this boundary: the invoking Eval/c0_parent process O sits outside a fresh, unnamed, kill-on-last-close, no-breakaway job Jguard; O is the sole holder of its single non-inheritable handle and the outcome witness, and creates supervisor S suspended and atomically inside it; S and every descendant remain inside Jguard; S holds only recorded inner-job handles. No root independence, ancestor-equivalent accounting or independently surviving observer is claimed. I accept unknown ancestor limits, accounting and actions; ancestor interference with duration; correlated loss of O, S and the workload without a final receipt; kill-on-last-close after O loss as mitigation, not observed closure; no independent remedy for a hung or starved O; and 240 s/16 MiB as stop-and-invalidate limits, not OS guarantees. Every pending, lost, partial or unreconciled attempt is invalid, charged in full and recorded, and blocks admission until I record a per-attempt disposition, which can never validate it or retry it automatically. Scientific claims must survive adverse imputation of all non-valid attempts or are non-decisive. I do not waive uncontained execution, breakaway, Jguard custody outside O, fail-open journals or receipts, or unreconciled counts. Resource limits, thresholds and other gates are unchanged. This authorizes no source change, fixture, bootstrap, execution, host change or GPU use.

## Cheapest complete next proof and exit

1. The owner decides on the text above.
2. Book the 7,200 s and reconcile the blocker subledger (0 of 2 corrections used, 8 h).
3. Build a read-only conformance package that maps every mechanism item and journal state to lines in c0_parent and c0_supervisor, and adds the missing API citations. Each gap is a counted correction.
4. Only under separate authorization: at most two CPU-only batches, each 240 s including 60 s cleanup and 16 MiB in total. They must cover:
   - the original ten cases;
   - the compound, current-role and archive regressions;
   - A0;
   - the route B cases:
     - S's membership confirmed by the positive check;
     - grandchild discovery;
     - an anonymous count excess giving INVALID;
     - S crash and S hang each giving OBSERVED_INVALID;
     - refusal on a PENDING or torn journal and on a concurrent O;
     - an O kill watched by a fixture-only process holding SYNCHRONIZE process handles. This shows last-close fired in that configuration; it is never a valid packet.

**Exit:** if everything passes, the route B prerequisite is resolved for future runs, and the other gates are unchanged. Any gap, exhausted envelope or ambiguity → PARK_UNRESOLVED, with no retry and no historical search.

## Evidence that would reverse this

- S cannot be created atomically into Jguard (including the environment refusing nesting), exclusive custody cannot be proved, or any member survives the O-kill test → PARK.
- An unavoidable anonymous count excess makes route B impossible to qualify → PARK.
- The owner declines → route C or park.
- Attested external root and custody evidence would shrink this waiver; none exists, and none is presumed.