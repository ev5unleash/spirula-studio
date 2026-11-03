## Verdict

**Revise once before presenting this as an approval-ready execution plan.** The direction is sound: completion-aligned timing first, native controls, exact-objective work separated from ownership and algorithm changes, and no execution authorized by the document.

The main weaknesses are conditional sequencing that can prematurely park a useful optimization, insufficiently explicit preservation of existing acceptance, and an experiment design that cannot isolate fusion’s contribution. No new runs are needed to repair these plan-level issues.

## Major findings

### 1. Baseline speedup is an unnecessarily strong prerequisite for engineering
**References:** “Gate 1 — repeatability and ordinary-input relevance”; “Gate 2 — one engineering candidate: collective fusion”; “Completion and reporting”

Gate 1 requires a promising Gate 0 result; Gate 2 then requires Gate 1 evidence, including repeatable representative-workload gain. This means the unoptimized strip implementation must already win before an overhead-reduction candidate can be considered.

A baseline loss can instead identify the overhead an optimization must overcome. It does not establish that fusion, another transport, or ownership redesign cannot improve single-model training time. The draft acknowledges this verbally but does not give it an executable decision branch.

**Concrete fix:** Separate two routes after Gate 0:

- **Observed headroom:** proceed to repeatability and ordinary-input relevance.
- **No headroom or inconclusive:** park the current implementation, or request one bounded causal investigation. A candidate may subsequently be approved if that investigation supports a credible net saving; baseline speedup is not mandatory.

Keep all eventual numerical, representative-workload and quality gates. This changes plan sequencing, not the objective or acceptance contract.

### 2. Existing acceptance must be carried forward explicitly, not appear negotiable at Gate 3
**References:** “Goal and decision”; Gate 1’s “all admitted numerical checks”; Gate 3’s “approve … quality and full-update acceptance”

The draft promises unchanged numerical gates but does not identify the authoritative acceptance record. “All admitted numerical checks” is especially ambiguous: it could mean only the checks feasible for the current experiment. Gate 3’s wording could also be read as allowing the current-contract lane to define replacement acceptance later.

The supplied evidence establishes one-update proof only. A completed 32-update timing arm must not acquire an equivalence claim merely because it reached step 10032.

**Concrete fix:** Add a compact acceptance ledger identifying:

- The authoritative existing objective, numerical and ownership contract.
- Which existing checks each gate exercises.
- Which obligations remain untested after each gate.
- That defining workloads, views and run budgets does not relax existing acceptance.
- That any replacement threshold or semantic relaxation requires explicit user approval.

Gate 0 can remain a measurement experiment without becoming a full qualification campaign. Its disposition should state **“32-update equivalence unassessed”** unless the required comparison actually occurs.

**Approval distinction:** Selecting existing diagnostics is routine. Revising acceptance is not.

### 3. The fusion experiment needs an unfused-strip control
**Reference:** “Gate 2 — one engineering candidate: collective fusion”

A fresh native-versus-fused-candidate screen determines whether the candidate beats native. It does not determine whether fusion helped: Gate 1’s strip result comes from an earlier build and execution batch.

This matters because the plan explicitly seeks a causal engineering decision, and native may also receive shared optimizations.

**Concrete fix:** Include a matched unfused-strip control in Gate 2’s bounded approval packet. Prefer the same final build with a narrowly scoped experimental selection mechanism, or otherwise identify matched source revisions and their exact differences.

Report separately:

1. Fused versus unfused strip: the candidate’s incremental effect.
2. Fused strip versus equally optimized native: the actual training-time opportunity.

Do not require a large sweep. One predeclared bounded comparison can answer both questions. Any temporary selection mechanism must not become a permanent obsolete compatibility path.

### 4. Gate 0 variation cannot establish Gate 1’s repeat uncertainty
**References:** Gate 0 decision; Gate 1’s “using Gate 0 variation”

Gate 0 has one native arm and one strip arm, each with two sequential blocks. Their variation contains within-run warm-up and workload evolution; it does not estimate between-run variability or isolate execution-order effects.

The restriction against declaring steady state is good, but “using Gate 0 variation” still risks giving the repeat rule more statistical support than it has.

**Concrete fix:** State that Gate 0 informs runtime budgeting and trend diagnosis only. Set the practical minimum gain from the intended benefit, not observed noise. Predeclare Gate 1’s bounded repetitions, counterbalancing and decision rule; estimate repeat variability from those repetitions. If the result remains unresolved within that budget, return inconclusive.

No additional Gate 0 arms are necessary.

### 5. Short-run gain must remain a screening criterion, not the final training-time definition
**References:** “Goal and decision”; Gates 1 and 3; “Completion and reporting”

Gate 1 calls representative completion-aligned gain a pass, while Gate 3 requires reporting complete-wall time and quality. Gate 3 does not explicitly say that the **final success decision** requires a meaningful complete-wall reduction at the applicable accepted quality and work budget.

A candidate can improve update blocks yet lose after setup, worker initialization, checkpointing or other run costs. Reporting that loss is necessary, but the decision rule should also reject a final speedup claim.

**Concrete fix:** Make final acceptance conjunctive:

- Existing numerical/objective obligations satisfied.
- Accepted quality conditions satisfied without metric compensation.
- Meaningful complete-wall reduction under the predeclared comparison.
- Lifecycle acceptance satisfied within the claimed scope.

Keep Gate 1 and Gate 2 explicitly provisional. The final comparison must not silently replace the exact-objective lane with changed-semantics time-to-quality acceptance.

## Minor findings

### 6. Bound the timing smoke in the Gate 0 approval packet
**Reference:** “Gate 0 — measurement correctness and persistence”

The two real arms are bounded; the “smallest supported fixture/throwaway scenario” is not yet identifiable.

**Fix:** Before requesting execution approval, name the fixture, whether it needs GPUs, maximum attempts/update count, and what observable proves final-work completion and failure publication. Boundary timestamps alone do not prove that the boundary waited for the required work. This is an approval-packet prerequisite, not grounds for a new test campaign.

### 7. Define the limited scope of inter-block timing exclusions
**Reference:** Gate 0 timing steps 3–6

The plan records callback/logging policy but leaves the interval between stopping one block timer and starting the next underspecified. Differential bookkeeping must not disappear from all reported timing.

**Fix:** Define the permitted boundary bookkeeping and retain elapsed time across the entire measured 9–32 interval alongside the two block measurements. Any exclusions should be explicit. This is a routine instrumentation decision.

### 8. Do not make ownership design contingent on qualifying the current executor
**Reference:** “Gate 4 — three or more GPUs / ownership redesign”

Its numbering suggests ownership redesign follows successful qualification, although the text correctly permits redesign when current authority or fanout limits scaling.

**Fix:** State that Gate 4 is an independently approvable design branch after sufficient causal evidence, including a parked two-device result. No capability probe or implementation is thereby authorized.

## What is sound

- The NVIDIA timing evidence is presented without claiming steady state, equivalent completion boundaries, or an Amdahl ceiling.
- Overlapping intervals and the 13.39 ms collective observation are not treated as additive or guaranteed savings.
- Native remains default; NVIDIA Vulkan authorization does not permit CUDA.
- Independent source restores, protected originals, UUID selection, matched PPISP and retained failed attempts support interpretable comparisons.
- Fusion risks include scratch lifetime, global normalization, producer dependencies, protocol coherence and finite validation.
- Ownership redesign correctly includes optimizer state, codec alignment, topology, shared appearance and coherent checkpoints—not merely raster distribution.
- Changed-semantics alternatives remain available without claiming sequential Adam equivalence or treating historical B2 failures as algorithmic disproof.
- Gate-specific approval and a valid parked outcome prevent an inconclusive screen from becoming an unbounded campaign.

**Recommended revision:** repair the decision branches, pin the existing acceptance authority, add the unfused control, and make final complete-wall success explicit. The remaining implementation details can stay in per-gate approval packets.