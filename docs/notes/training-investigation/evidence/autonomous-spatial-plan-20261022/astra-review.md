## Verdict: accept with named fixes

**Fable’s original draft:** reject as written. Its “maximum saving” formula is not a physical upper bound; proportional native scaling does not account for occupancy, tiling, synchronization or halo accounting. It also assumes unavailable profiling granularity, overstates floating-zero exactness, and unjustifiably restricts independent projection to batch two. Its evidence-deletion policy is unacceptable.

**Integrated proposed section:** accept with the corrections below. It substantially resolves those issues and my original draft’s overly permissive native-equivalence route. This is a document review only; no execution or source inspection is claimed.

## Evidence-backed blockers and minimal corrections

### F1 — Make attribution prerequisites and denominators explicit

**Phrases:** S1, “If selection still needs scoped evidence”; S4, “compared to the two S1 row windows”; S1, “5% of the matched profiled native update interval.”

The confirmed facts establish that existing eight-update totals include setup/save/teardown and cannot supply warm-window or dependency attribution. The graph nevertheless permits S1 to advance without explicitly requiring the two comparable scoped observations S4 needs. “Native update interval” also needs a wall-time definition: cumulative GPU-entry totals are not additive elapsed time.

**Correction:**

> Admission requires two matching scoped native/row observations, either retained or obtained through the bounded 20-update pairs. Eight-update hotspot totals alone cannot admit a candidate. Normalize candidate device intervals over the measured 12 completed updates and compare against matched drained native elapsed time per update—not summed GPU-entry time. Baseline and intervention use the same instrumentation revision and scope.

For the instrumentation contract, add:

> At measured boundaries, collect completed, resolved timestamp results in both processes; report submitted/timed/invalid-or-missing counts for the relevant entries and phases. Dependency spans must identify the actual wait/join relationship and shared clock basis. Ambiguous coverage or dependency visibility means inconclusive.

This remains minimal instrumentation, not a tracing framework. The heuristic is responsibly labelled once these requirements are explicit. It prioritizes a plausible delaying operation; it does not establish counterfactual savings.

### F2 — Close retry and restart loopholes

**Phrases:** S2, “Build and implementation ready”; S3, “at most one repair cycle”; S5, “No extra pair”; later, “at most one replacement pair”; interruption section, “before continuing.”

The graph is finite conceptually, but the repair allowance is not explicitly portfolio-wide, and interruption could accidentally replenish measurement budgets. The “no extra pair” wording also conflicts with the infrastructure exception.

**Correction:**

> One initial implementation and at most one consolidated repair cycle cover profiler/runner extensions and candidate changes across the portfolio; there is no separate repair allowance per state. Unresolved instrumentation failure produces inconclusive attribution. Persist all attempted-run and repair counters across restart. S5 permits three valid comparison pairs plus at most one replacement pair for independently documented infrastructure interference; never replace a performance miss. Incomplete launches consume the applicable attempt budget.

Give the “one bounded recheck” an explicit finite timeout or delay. No routine approval pause is needed.

### F3 — Resolve diagnostic ordering and reference scheduling

**Phrases:** S3, “Never time a known failing candidate”; S6, “Four-update native/native-repeat/candidate triplet”; S4–S6, “If selector differences need an extra admitted native reference, bound it to one 32-update arm.”

Deferring the triplet does **not** itself violate the known-failure prohibition: unmeasured failure is not known failure. However, diagnostics already needed to resolve an S3 anomaly cannot be deferred merely because the full triplet is listed in S6. Nor should a fidelity reference required by S3 first become available after timing.

**Correction:**

> Resolve any observed source/operator/lifecycle anomaly before S4; unresolved anomalies retire the candidate. The full-update triplet may remain in S6 when no earlier anomaly requires it. Freeze each reference’s selector and purpose in S0. Schedule any additional admitted-path reference before the gate that requires it, within the single additional-arm allowance. It never substitutes for strongest-native timing.

If a repair occurs after profiling or timing, evidence from the previous candidate build cannot qualify the repaired build, and the original budgets do not reset.

## Answer to Fable’s reciprocal question

No, I do not accept `waste_k ≥ G` as an upper-bound rejection rule. Nor can the supplied evidence predict which family clears the integrated heuristic. Whole-empty-group PPISP elision is a plausible hypothesis, not a measured winner. SSIM/multiscale halo obligations do not prove spatial optimization incapable of reaching the timing gate. A failure to admit a target means **unsupported or inconclusive under this portfolio**, not physically impossible.

## Parent adjudications

I **agree with all listed adjudications**: one family/no replacement; feasibility-only architecture fallback; screen-only success; rejection of the waste bound; bounded profiler extension; strongest-native controls; actual architecture schemas rather than batch/byte assumptions; preservation of failed evidence; and valid aligned cuts with exact reduction/output checks.

This explicitly retracts my draft’s suggestion that a local transformation argument could offer an autonomous whole-native qualification route here. No disagreement remains on those decisions.

## Historical-plan precedence

The proposed top-of-file anchor is sufficient **if it explicitly says**:

> Follow only the linked Current execution graph. Earlier stop/approval clauses and campaign queues are historical and do not govern this continuation. Existing numerical acceptance criteria expressly retained by Current execution remain binding.

Also publish “jointly reviewed” with the actual verdicts and named fixes, not as a claim of unanimous approval of the uncorrected text. With these corrections, the graph reaches a truthful terminal report without hidden approval gates or renewed optimization searches.
