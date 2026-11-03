**Scope.** This covers only the six questions in the packet and is not a competing plan. Tags: **[F]** packet fact (including arithmetic on packet numbers), **[H]** hypothesis, **[R]** recommendation, **[U]** unknown. Nothing here is approval, permission or runtime evidence.

## 1. Minimum change from serial repair to an autonomous decision investigation

[R] Four changes:
1. **Success means a recorded decision**, not a working implementation. The allowed end states are:
   - **QUALIFIED**: a speedup confirmed on the full scientific contract.
   - **SELECTED-UNQUALIFIED**: a direction chosen, without a confirmed speedup.
   - **SCOPED NO-GO**: rejected for the declared hardware, with the conditions that would change the answer.
   - **DEFERRED**: the evidence could not be obtained.

   No-go and defer count as completions, not escalations.
2. **Budgets belong to decision points**, not to source versions or attempt counters. Source edits are free within engineering time; only launches are costed.
3. **Bound before build:** no implementation work on a family until its optimistic upper bound clears the useful-gain bar.
4. **Astra is the default escalation target.** The owner is asked only about the owner domains listed in the table.

Traps that would recreate approval loops or endless engineering:
- **Gates that need unavailable hardware** (for example, B runs on three or more devices, which are unavailable [F]) produce permanent escalation. "Not feasible on the declared hardware" must end as DEFERRED.
- **Escalation chains with no end:** once the top (Astra) escalation on a problem fails, that decision point closes as kill, reallocate or defer.
- **Fresh admission treated as a sign-off.** It should be a mechanical check the agent seals itself.
- **Completeness rules that invalidate every run.** Keep safety completeness (non-negotiable) separate from performance completeness (can be downgraded or repaired).
- **Harness work swallowing the science** (the H2 leak and forced cleanup; the packet035443 closure failure [F]). Give two-device closure its own bounded step; if that step fails, the result is DEFERRED.
- **Vague consultation triggers** ("material", "stalemate") turning into a second approval gate. List them explicitly (§3).
- **Open-ended waiting on the running producer** (see O5).

## 2. Decision graph and evidence products

`R0 → {E0→E1→E2 | C0→C1→C2 | A0+W6→A1→A2→A3 | B0(W6)→B1 | D0→D1→D2} → invest gate → qualification`. Any step may exit as NO-GO or DEFERRED.

**R0: upper-bound screen (offline, no hardware).**
- For each family, compute an optimistic speedup bound on total full-contract wall time.
- Inputs: exposed-cost profiles, a lower bound on transport cost, and how the workload changes over training.
- Use the sealed M1 profiled arm (D) when it exists. Until then use historical profiles, and treat any kill as provisional until rechecked.
- If the primitive count grows toward cap1M [H], early windows such as updates 3–8 from source10000 [F] misrepresent the full run.
- Bound below the bar: NO-GO for the declared hardware, recording the crossover point (needed bandwidth or parallel fraction).
- Bound below about 1.5× the bar: lower priority [R].
- [H] If parameters are 3DGS-like (about 59 fp32 values per primitive), a dense exchange at 1M primitives is about 236 MB per update. Staged through the host at 10–20 GB/s, assuming no portable peer copy, each transfer costs about 12–24 ms. Updates take about 216–313 ms [F].

**Families, roughly ordered by information per cost:**
- **E (auxiliary offload).**
  - E0: exposed evaluation, save and preprocessing stalls, from the sealed U0/U1 runs and the publication times.
  - Whether non-final evaluations count in production wall time is unknown [U], and that alone sets E's ceiling.
  - E1: a single-device control using async work or CPU overlap.
  - E2: two devices, only for whatever stall is left, counting copies, contention and final drains.
- **C (camera-parallel batch of two).**
  - C0: an exchange-cost model giving the per-update exchange cost tₓ.
  - C1: first reconcile where the serial multi-camera code comes from [F: possibly another checkout]. Then run serial batch-two on one device, with checkpoint evaluations, to find the number of updates needed to reach quality (N₂). Use a small preregistered set of FPBO/optimizer/topology schedules.
  - First-order go rule: (N₁/N₂)·t/(t+tₓ) ≥ 1+bar, where N₁ is native updates-to-quality and t is native update time.
  - C2 (two-device transport) only if C1 passes.
- **A (exact pixel partition).**
  - A0: upper bound, plus the shared W6 cost breakdown.
  - A1: one two-device timeline with real payload sizes and completion boundaries.
  - A2: one revision justified by a diagnosed cause.
  - A3: a late-window screen with repeated arms on both sides. That is exactly where the 16.7%-mean / 1.91%-last-update strip screen [F] was weakest.
- **B (distributed ownership).**
  - B0: use the W6 breakdown. W6 cost a net +28 to +53 ms per update [F, arithmetic]; split that among exchange, duplicated projection, the authority update and sync, if the sealed artifacts break phases out [U].
  - B is worth building only if the costs it removes dominate, and the routed visible-only payload is much smaller (including state, VRAM, sorting and migration costs).
  - Otherwise B is DEFERRED to three-or-more-device hardware, with its crossover point recorded.
  - If motivated, B1: a small synchronous-step correctness and communication prototype.
- **D (spatial/local).**
  - D0: a written, materially new mechanism.
  - D1: a single-device control that keeps everything owned but applies the same restrictions. If the restrictions alone lose quality, D is killed without any hardware.
  - D2: the partitioned run.

**Invest gate (choosing a direction).**
- Pass condition: a matched-control screen effect at or above the bar, measured on the late window or over the whole run.
- Exactness, or the quality trajectory, must be preserved, and closure must be safe.
- Record the winner and the runner-up with intervals. The result is SELECTED-UNQUALIFIED: a direction to invest in, not a speedup claim.

**Qualification (frozen before any outcomes).**
- Run the full contract against the best single-GPU baseline current at that time, built from the same source.
- Use fresh, interleaved controls rotated across both devices, since lanes and thermals may differ [U].
- Use one primary endpoint, powered to detect the bar.
- Fix the sample size from calibration variability, or use a preplanned group-sequential design with alpha spending. That is the only legitimate way to peek at results early.
- Requiring non-inferiority on all six quality metrics is an intersection–union test: each metric is tested at α and no Bonferroni correction is needed. Any superiority claim does need adjustment.

**If nothing wins.** The NO-GO names the binding constraint. That still gives a direction ("invest in single-GPU work") plus the triggers for revisiting.

**Unknowns that drive decisions:** payload layout, PCIe topology, whether two devices are currently available, access to non-NVIDIA hardware, whether non-final evaluations count, whether the W6 artifacts resolve phases, and the producer's timeline.

## 3. Astra's decision contract and Opus's role

[R]
- **When Astra decides:** technical direction within the owner-granted semantics and budget. That applies:
  - at each decision point in the graph;
  - on surprises outside preregistered bounds;
  - at the 25/50/75% budget-burn checkpoints;
  - on the second failure of the same problem.
- **What Astra gets and returns:** it receives the question, hypotheses, sealed evidence hashes, enumerated options, costs and expected information. It returns one option, a confidence level, and the evidence that would reverse the call.
- **The execution lead** carries out decisions within agent authority. It may refuse only on safety or authority grounds, and records the refusal. Anything in an owner domain is packaged for the owner, not acted on.
- **When Opus challenges:** before any family kill or go, before the confirmation protocol is frozen, before any action spending more than 20% of the remaining budget, and in stalemates.
  - At a kill, Opus's job is to argue the result is an artifact. The "75.4% slower" strip comparison was contaminated [F], and a false kill costs as much as a false go.
  - Opus has no veto. Each objection is either answered or accepted as a risk in the ledger; then Astra decides, unless it is an owner-domain issue.
- **Reopening a decision** happens only on new sealed evidence or a discovered error. Re-asking, relabelling or switching models does not count.

**"Stay until disproved" versus comparing alternatives:**
- The offline checks run for every family.
- Hardware steps are ranked by P(pass) × gain-if-pass ÷ cost to the next gate.
- The current lead family is protected from mid-step switching on noise.
- At a gate, a family closes when it is disproved, out of budget, or **dominated**: its upper bound is below another family's demonstrated lower bound. No one pays to disprove a family that is already dominated.

## 4. Owner choices to settle up front (defaults are suggestions, not approvals)

**O1 Semantics.**
- Options:
  - (a) exact only (A, B, E);
  - (b) also allow trajectory-changing work, including the update count and optimizer/topology schedules, behind a quality gate (adds C);
  - (c) also allow spatial semantic changes (adds D).
- Suggested default: (b), with D admitted only through the D1 control.
- Define "exact" as equivalence on the quality metrics within native repeat variability, not bitwise identity.

**O2 Hardware.**
- Options:
  - (a) none, in which case hardware-dependent families may end DEFERRED;
  - (b) two local RTX3060s [U: whether both are currently available], portable Vulkan, no CUDA, never at the same time as the producer, and no power, clock, fan, driver or scheduler changes;
  - (c) (b) but running at the same time as the producer;
  - (d) (b) plus the target non-NVIDIA multi-GPU hardware [U: whether it exists].
- Suggested default: (b), adding (d) if that hardware exists.
- The owner should also say whether RTX3060 evidence is good enough to choose a direction only (suggested) or also to ship.

**O3 Endpoint.**
- Metric options:
  - (a) wall time-to-quality for a single job;
  - (b) throughput per device-hour versus two independent jobs;
  - (c) report both, decide on (a).
- Bar options: ≥5%, ≥10%, ≥15% or ≥25%.
- Suggested default: (c) at ≥15%. Reasons:
  - The W6 native arms alone span 5.18–5.62 s, about 4% CV [F, arithmetic].
  - Confirmation pairs scale with (σ/δ)², so a 5% bar needs about 9× the pairs of a 15% bar.
  - Doubling the hardware makes small latency gains hard to justify.
- Approve the quality rule now; the numbers get filled in from sealed calibration.

**O4 Budget and storage.**
- Options:
  - (a) offline only;
  - (b) screening only;
  - (c) screening plus one qualification;
  - (d) staged, where qualification unlocks automatically if the preregistered invest gate passes.
- Suggested default: (d), plus a calendar deadline at which the ledger closes on the best-supported end state.
- Sizing [H]: historical updates took 0.216–0.313 s [F]. That suggests about 1.8–2.6 h of training per full run, or roughly 5–8 device-node hours per native/two-device pair before evaluation.
- Storage [F, possibly stale]: the last recorded free space was 74.4 GiB. The producer's first-device gate needs 71 GiB free, which leaves about 3.4 GiB. Master writes on that volume could block the live producer.
- Suggested default: a separate volume, or no master writes there before handoff.

**O5 Handoff and producer failure.**
- Options:
  - (a) read-only adoption of sealed outputs only;
  - (b) also take over devices, but only at a sealed end or pause point declared by the producer, with fresh admission;
  - (c) if sealed M1/calibration results are missing by an owner-set date, or the producer ends without them, the master runs its own minimal native baseline after handoff;
  - (d) defer instead.
- Suggested default: (b) and (c).

**O6 Safety.**
- Options:
  - (a) any genuine new fault ends the master's hardware authority permanently;
  - (b) a fault ends hardware authority, offline work continues, one read-only postmortem is allowed, and only the owner can resume;
  - (c) the agent resumes after a fix it has attributed to the cause (not recommended).
- Suggested default: (b), plus an agreed list of what counts as a fault: unknown-ownership process, leak-radar alert, forced cleanup, device reset or loss, VRAM or disk floor breach.

## 5. Budget mechanics

[R]
- **Units:** engineering hours, device-node hours (one hour on two devices counts as 2), and storage peak/retention.
- **No laundering:** the master's budget is new. It never funds replays of retired campaigns. Historical used-up counters come in as evidence and are never reset.
- **Split:**
  - about 60% portfolio pool, which Astra reallocates at gates;
  - about 25% confirmation reserve, locked until the invest gate passes and returned if unused;
  - 10–15% diagnostic envelope, only for runs whose performance data is invalid;
  - a closure reservation on every launch;
  - a protected read-only postmortem reserve.
- **Reserve the maximum, refund at seal:** each launch deducts its preregistered maximum, including cleanup, and gets the unused part back after sealed closure. That prevents overruns without per-version caps.
- **Drawing on the diagnostic envelope** requires a written diagnosed cause and a change linked to that cause. Running out of it, or overrunning engineering time on a step, triggers a decision (kill, reallocate or defer), not an owner request. Safety faults never draw on any envelope.
- **Sharing the host:** quality-only runs (C1, D1) can run in parallel on separate devices, assuming no schedules depend on wall-clock time [H]. Timing screens need the host to themselves.
- **Fundability check at each checkpoint:** if the remaining budget cannot pay for the confirmation sample size for any surviving family, spend only what choosing a direction still needs. Then record SELECTED-UNQUALIFIED or DEFERRED. Finite resources may not produce enough data, and the ledger should say so plainly.

## 6. Strongest objections

- **Selection bias:** adaptive screening across families and revisions inflates the winner's apparent effect.
  - Fresh, frozen confirmation fixes the inference but not the expectation.
  - Report screening and confirmation results separately, and log every branch taken.
- **Baseline drift:** the producer's P4 and candidate work may shrink the share of work that can be parallelized [H].
  - Recompute the upper bounds against each sealed baseline.
  - Multi-GPU candidates must carry the same single-GPU optimizations.
- **No real multi-GPU data:** no current multi-device dataset exists [F]. The history is:
  - valid failures: W6 on timing, and the frozen/refresh1000 spatial variants on quality;
  - one inconclusive screen;
  - one contaminated comparison;
  - one incomplete campaign.

  Hardware-dependent families may honestly end DEFERRED. B's scaling case can barely be tested on two devices [H].
- **Isolation and cleanup:**
  - A shared host CPU, PCIe bus and disk would contaminate the M1 wall times.
  - Master processes running alongside the producer make process ownership harder to attribute, and attribution is already unresolved for PID14580 [F]. A misattribution could end the live authority.
  - The producer's CPU and single-device closure proofs are not evidence of two-device closure.
  - Keeping the two separate in time may leave hardware work idle; that is the price.
- **Authority creep:** "helping" with the PID14580 diagnosis, borrowing quotas, or adopting outputs the producer later invalidates. Re-verify sealed hashes at decision time.
- **The question may be ill-posed:** for throughput, independent jobs probably win [H]. "Invest in single-GPU work" must be a first-class outcome.

| Decision | Owner (up front) | Agent (lead + Astra) |
|---|---|---|
| Semantics classes; definition of "exact" | Decides | — |
| Hardware grant; whether RTX3060 counts as a proxy | Decides | — |
| Endpoint, bar, quality rule | Decides the rule | Fills in values from sealed calibration |
| Budget totals, split, storage, deadline | Decides | Allocates within the pool |
| Handoff point; producer-failure date | Decides | Executes the trigger |
| Fault list; resuming after a fault | Decides | Classifies, stops, runs the postmortem |
| Family order, kill/go, reallocation | — | Decides (Opus challenges) |
| Repairs, instrumentation, cause-linked revisions | — | Decides |
| Freezing the confirmation protocol | Sets constraints only | Freezes it (Opus challenges) |
| Adding a family within approved semantics | — | Decides (Opus challenges) |
| Wider semantics; more hardware or budget | Decides | Makes one request, logged in the ledger |
| Live producer authority, quotas, runs | Producer owner only | Never |
