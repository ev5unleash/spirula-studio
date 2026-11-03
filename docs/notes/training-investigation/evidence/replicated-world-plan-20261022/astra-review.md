## Verdict

**Approve the architecture and bounded diagnostic-screen lane, subject to the repairs below before execution approval.** The integration resolves the major draft disagreements correctly: capture-only workers, cut1472, owned-cotangent halos, authority-only updates, checkpoint refusal after poisoned steps, separate disk/VRAM accounting, and global repair budgets.

An undeclared spatial-equivalence tolerance need not prevent collecting bounded diagnostic/performance evidence. However, **“unqualified” must never excuse an established correctness failure**, and the current exact merge oracle remains partly self-referential.

This review uses only the supplied artifacts; no inspection or experiments were performed.

## Blocking repairs

### 1. The merge oracle can certify the same bug twice

**Location:** “Exact proof obligations and limits,” paragraph beginning **“Exacttransport/merge oracle.”**

Calling the same native merge operator on the same frozen inputs and comparing its outputs establishes repeatability and routing consistency—not correct addition. An operator that consistently omits or doubles the worker contribution could pass. “Include sign/cancellation/zero” does not specify an independent expected result. Exact repeated External replay likewise proves determinism, not that the intended update was applied.

**Minimal repair:** Retain the real captured-buffer receipt/replay test, but add:

> Through the actual allocated-buffer, transport, ingestion, merge and External-consumer path, run small fixtures with independently specified, exactly representable expected sums. Include authority-only, worker-only, unequal nonzero contributions, exact cancellation and zeros, distributed across all six fields and valid world-ID/tail positions. Expected results are fixed known answers, not produced by the merge implementation under test. No duplicate floating-point implementation is required.

For example, `1+2=3`, `0+4=4`, and `4+(-4)=0` expose omission, duplication and cancellation errors.

For consumer checks, compare the resulting state against the existing **Internal/External same-captured-gradient criterion where its prerequisites apply**, and assert authority clock advancement once, expected state mutation, and no worker optimizer state. Repeating External alone must not discharge those obligations. These are behavior/invariant tests, not wiring or mock echoes.

### 2. “Explained anomaly” is not a correctness exemption

**Locations:** “Goal and acceptance ceiling,” final sentence; **W3** successor requiring “no unexplained anomaly”; **W4–W6** progression.

The current wording can admit an incorrect result once its mechanism is understood. A missing halo contribution or duplicate regularizer is entirely explainable by an ownership mechanism. Conversely, merely attributing a difference to FP32 ordering does not establish its quantitative acceptability.

**Minimal repair:** Replace the anomaly rule with an explicit precedence rule:

> Any violated immutable gate, known objective/ownership/update invariant, unexpected nonfinite, or demonstrated implementation error blocks progression regardless of whether its cause is understood. Only differences not shown to violate those requirements may remain unqualified diagnostics. An explanation based on ordering or quantization is not an equivalence certificate or a tolerance. Unresolved suspected correctness errors retire the revision.

Apply this throughout W3–W6, including ordinary continuation and profiling—not only the one-update proof. Preserve the existing ceiling: a timing result is conditional evidence about this screened implementation, not performance at equivalent training quality.

This requires **no new numerical threshold** and does not pause the diagnostic lane for broader owner authorization.

### 3. Receipt invalidation and finite reruns need one executable rule

**Location:** “Finite attempts and automatic recovery,” paragraphs beginning **“Privateledger persists…”** and **“Initialqualificationinvocations…”**

“Changed build invalidates earlier qualification receipts” is broader than “rerun only affected named qualification invocations.” Without reconciliation, an executor could either retain invalid receipts or discover that required prerequisite reruns were not authorized. The current successor table also does not explain that budget exhaustion closes the run even when a repair itself succeeded.

**Minimal repair:**

> Before each substantive repair, enumerate affected tests and the prerequisite/dependency closure invalidated by the new build identity. Those invocations may each rerun once in that cycle and consume their existing global allowance; unrelated tests are not repeated except where the stated build-identity policy invalidates their receipts. Progression requires valid receipts for every prerequisite. If restoring them exceeds any allowance, close W7 as budget-exhausted/incomplete, not passed.

Freeze bundle subcase counts before the **initial** launch and retain them across repairs. Add no new allowance.

## Material clarifications

### Explicitly account for architectural overhead

**Locations:** **W5** and “Protocol and resource contract.”

The plan measures relevant stages but does not state the cost comparison sharply enough. Add:

> Count full-world projection/binning separately on each GPU; it is duplicated, not automatically halved. Count authority Capture plus External launches/passes and traffic against fused native Internal. The authority optimizer remains one full authoritative update. Report exposed critical-path cost separately from overlapping work.

The 236 MB return is a cost fact, not an impossibility proof. Missing profiler visibility must remain “unknown,” not a zero-cost entry.

### Define the timing input sequence

**Locations:** “Settled source…” and **W6**.

“Fixed-input latency improvement” must not accidentally imply 32 repetitions of input847 while ordinary continuation changes sampler inputs. State that each matched pair restores the same complete checkpoint and sampler state and verifies the same **ordered camera/input sequence and configuration**. Input847 remains the designated one-update diagnostic. This changes neither source scheduling nor the workload.

## Peer ideas accepted and rejected

**Accepted from Fable:** clean capture/update validation separation; in-place authority reduction subject to measured lifetimes; phased loss/appearance collectives; actual transport receipts; strict separation of screen evidence from numerical qualification.

**Rejected from Fable:** universal impossibility of spatial byte equality; unmasked return of duplicated halo cotangents; worker clock allocation; proposed RMS-derived tolerances; 10 GiB VRAM reserve; zero-gradient/skipped-backward interventions; per-flag repair refills; guaranteed topology events in four source updates; and writing a supposedly safe pre-step checkpoint after partial mutation.

**Superseded from my draft:** cut1440, smaller repair budgets, and the synchronization-changing intervention. The integrated fixed cut, global budgets and valid complete-workload profiling are preferable.

With the three blocking repairs, the plan supports a finite, honest diagnostic experiment without inventing numerical acceptance or reopening the retired portfolio.
