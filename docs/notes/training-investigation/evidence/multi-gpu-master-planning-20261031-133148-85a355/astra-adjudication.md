## Recommended decision charter—not execution authorization

The orchestrator should adopt these rules without changing the seven settled owner answers. Master execution still requires explicit **Execute**, after the current campaign’s terminal sealed handoff and confirmed isolation. This advice neither redirects the producer nor clears inherited safety risk.

### 1. Endpoints: distinguish recommendation, qualification and incomplete evidence

Use three explicit delivery states:

- **DECISION_READY:** evidence supports a scoped recommendation, with tested configurations, uncertainty, costs and viable alternatives identified. Full qualification is not required.
- **QUALIFIED:** one finalist passes the prospectively frozen confirmation packet below. This does not authorize promotion or shipping.
- **UNRESOLVED / SELECTED_UNQUALIFIED:** evidence or resources cannot establish the required benefit. This is truthful closure, **not successful completion of the evidence goal**.

Freeze the best valid, compatible one-GPU baseline before comparative candidate testing; carry its optimizations into candidates. Independently bind the eight-native quality-reference sources before candidate outcomes. Preserve all supplied raw/CC, aggregate/per-view, zero-L1 and missing/nonfinite-data rules. If calibration variability violates the margins, the reference is inadmissible: do not drop arms or widen margins.

**Use time-to-quality as the common primary endpoint across exact and batching methods.**

- Time-to-quality is elapsed production time to the first production-available checkpoint on the frozen evidence grid satisfying every absolute-target condition. Final quality must also pass all required gates.
- Use a comparable cumulative-camera-sample grid, explicitly mapping samples, optimizer updates and topology events. Freeze any extension, stopping rule and evaluation cost before that experiment’s outcomes. No interpolation or retrospective checkpoint selection.
- Full-contract wall includes the declared complete training schedule, production evaluations, publication and closure. Batch schedules may differ prospectively; fewer updates alone are not evidence of equivalent completion.
- Qualification-only offline evaluations consume budget but are not invented production overhead or offload savings.

For each independent seed pair, calculate candidate/control latency ratios on the log scale. Let \(U_T\) and \(U_W\) be prospective one-sided 95% upper confidence bounds on the geometric-mean ratios:

\[
\text{Common qualification: } U_T\le0.85\quad\text{and}\quad U_W\le1.00.
\]

Thus “no regression” means demonstrated non-regression, not merely a nonsignificant slowdown.

An **exact-method whole-job speedup claim** additionally requires \(U_W\le0.85\), plus the mathematical same-step/ownership contract and frozen numerical tolerances. Exact methods passing only the common rule receive a qualified time-to-quality claim—not a 15% whole-job speedup claim. Batching remains a separate semantic class even when quality matches. Never switch the primary endpoint after results.

Confirmation is **one fixed packet**, using fresh paired controls and holdout seeds, serialized hardware and randomized within-pair order. Recommend 90% joint design power at declared alternatives strictly better than the acceptance boundaries. Determine sample size from independent baseline variability, justified conservative paired-log assumptions and complete fundability—not W6 short-screen variability. Freeze the packet before confirmation outcomes; no replacement/additional pairs, success-only exclusions or retrospective power repair. Missing required observations or unmet assumptions prevent qualification; an imprecise result is unresolved, not automatically rejection.

### 2. Budget and missing-baseline route

Adopt the proposed initial allocation:

| Resource | Initial allocation |
|---|---:|
| GPU-hours | 60 discovery/diagnostics/calibration; 64 confirmation earmark; 4 protected terminal allowance |
| Active engineering hours | 60 investigation; 4 protected read-only postmortem/reporting |
| Calendar | 30 days from master execution start, without resets |

Define engineering accounting as summed active contributor-hours, including advisory work and conservatively charged blocking adviser waits. Unoccupied waiting still consumes calendar time.

Maintain one monotonic ledger. Admission requires:

\[
\text{charged usage}+\text{outstanding reservations}+\text{protected remainder}
\le\text{total budget}.
\]

Do not double-count consumed portions of reservations. Charge every active GPU’s elapsed interval, including evaluations, failures and cleanup; two active GPUs for one hour cost two GPU-hours. Unresolved usage receives a conservative charge that is never retrospectively refunded. Release only genuinely unused reservation after identity-bound complete sealing.

Every launch needs a source-costed worst-case reservation covering its entire contract, evaluations, writes and bounded closure. The terminal allowance does not replace ordinary cleanup reservations or authorize a restart. Unknown performance bounds may justify measurement; unknown safety/resource liabilities may not justify launching to discover them.

**After handoff:**

1. Inventory compatible sealed producer evidence; assume nothing exists beforehand.
2. Identify missing reference, optimized one-GPU baseline, variability and checkpoint-evaluation evidence.
3. Cost those prerequisites before discretionary candidate spending.

If all eight native calibration arms are missing, their stated caps total **24 GPU-hours**, excluding separately required offline evaluations and other missing work. If 112 checkpoint evaluations are also required and missing, reserve their individually proven invocation costs. Do not assume these fit inside either 24 or 60 hours. Imported compatible evidence is not charged again; new adoption-related GPU work is.

At each gate, recompute remaining prerequisites and the cost of a statistically valid confirmation packet. The 64-hour earmark is neither a promised sample size nor permission to launch an incomplete packet. Astra may recommend reallocating the 124 nonterminal hours, but cannot spend encumbered reservations or terminal protection.

Before spending away the last fundable qualification route, require an explicit reviewed disposition explaining why the remaining evidence is more valuable and recording **selected-unqualified** as the resulting limitation. If mandatory baselines cannot fit, close unresolved rather than reduce calibration requirements or quietly change the baseline.

Admission also requires full remaining storage liability, the 36-GiB floor and inherited headroom safeguards. Archive only eligible new sealed evidence with hash/readback verification; release local copies only after frozen consumers finish. Preserve partial, unknown, historical and producer data.

### 3. Direction, escalation and termination

**Authority split**

- The execution owner controls launches, accounting, receipts and safety admission.
- Under an adopted delegation, Astra supplies scientific dispositions within scope; it cannot issue safety clearance or reopen exhausted implementation problems.
- Opus challenges materially new architectures, avenue-level rejection/dominance claims, confirmation protocols and major reallocations.

Define “major reallocation” as any reduction of the confirmation earmark, or cumulative transfers of at least 8 GPU-hours or 4 engineering hours since the last reviewed allocation. This prevents splitting one consequential transfer into nominally minor ones.

For each mandatory review, allow one Astra proposal, one Opus challenge and one evidence-backed Astra disposition. Reserve at most one active engineering-hour and 24 elapsed hours for that review cycle. An incomplete mandatory review at its cap yields **PARK_UNRESOLVED**, not automatic approval. New material evidence can open a new gate; repeated opinion is not new evidence.

Use the proposed dispositions consistently:

- **GO:** advance only to the next bounded evidence stage.
- **REPAIR / MEASURE_NEXT:** name the causal question, expected discriminating evidence and complete reservation.
- **PARK_UNRESOLVED:** uncertainty or constraints prevent resolution.
- **REJECT_WITHIN_SCOPE:** a demonstrated violation or valid bound rejects the stated configuration/scope—not merely an inconclusive confidence interval.
- **SELECT_FOR_CONFIRMATION:** choose the sole finalist, subject to complete packet admission.

Priority changes do not reject untested families. Preserve viable alternatives and state coverage gaps; make no universal-best claim.

**Implementation escalation remains:** primary/task—two failures; expert—two; expert-max—two; then terminal for the affected problem. Expert-directed implementations count at that rung. Track the problem across agents, branches, versions and renaming. A causally different ordinary experiment may be funded; the same blocker does not acquire a fresh retry allowance.

**Failure taxonomy**

- **Scientific/engineering failure:** incorrect gradients, quality failure, slowdown or instrumentation failure with complete, clean operational closure. It may support repair or another causally distinct experiment within remaining resources.
- **Operational safety failure:** missing SAFETY evidence, unknown ownership, unexpected forced cleanup, relevant RADAR/reset/OOM/device loss/corruption or resource-floor breach. Immediately **STOP_LIVE**: no new live tests, builds or GPU restart. Only bounded independently safe read-only analysis and already-authorized terminal closure remain.

Safety stops preempt every engineering and advisory ladder. Budget availability, new hardware labels and adviser agreement cannot convert a safety incident into an ordinary failed screen.

### 4. Prospective bindings still required

The remaining choices should be bound in the adopted charter/protocol, not repeatedly sent to the owner:

1. Named execution owner; Astra’s scientific/reallocation delegation; Opus review obligation; charter version referenced by Execute.
2. The endpoint and accounting rules above, including timeout/missing-data treatment.
3. Exactness tolerances; quality-source identities; sample/update/topology grid; stopping contract; seed allocation; design alternatives and sample-size rule.
4. STOP_LIVE recipient and terminal disposition, with **no implied restart authority**.

Astra can settle the scientific details prospectively within the approved semantics. Fresh hardware identity, availability, source-derived invocation costs and storage proofs are evidence to establish—not additional owner preferences. Their absence still prevents admission. This packet is therefore not execution-ready merely because the governance recommendation is complete.

### 5. Strongest remaining owner-prompt risk

The principal authority dead end is **inability to establish safe admission under the inherited fail-closed policy, or a subsequent STOP_LIVE without an authorized recovery path**.

Default to terminal unresolved closure. Another owner-level disposition is necessary only if continuation beyond that boundary is sought; owner consent alone cannot substitute for missing safety proof. Do not ask merely to “try again.”

Weak gains, exhausted budgets, unavailable qualification power and adviser disagreement do **not** require another prompt: the bounded dispositions above already cover them.
