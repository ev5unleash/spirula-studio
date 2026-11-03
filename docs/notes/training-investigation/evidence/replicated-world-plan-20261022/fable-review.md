# Fable review of proposed-section (parent integration)

## Verdict

**Approve with two blocking repairs; otherwise consistent.** The integrated plan is a bounded diagnostic screen, not a qualification; finite graph, budgets and gates are internally consistent, and no listed parent decision introduces a known correctness failure. Two paragraphs still let the executor decide correctness after seeing results or let a tautological oracle pass: fix those, and the plan is safe to execute.

## Blockers

**B1 — "Exact transport/merge oracle" paragraph (Exact proof obligations) is a same-operator-twice echo.** As written: run the native ordered addition on the frozen captured buffers, then require agreement with "the merged data fed to External." If the merged data fed to External was produced by that same addition on the same inputs, agreement is guaranteed even if the merge drops the worker buffer, adds it twice, or reads the wrong offset. "Include sign/cancellation/zero" names input classes but no independently known expected output. This is exactly the fake-oracle class the brief asks to remove, and it is the only gate that can catch missed/double worker contribution before W3 diagnostics (which have no accepted tolerance and thus cannot fail on magnitude).

*Repair (minimal, no duplicate math):* add three known-result cases using the real transport and the real native merge operator, where the expected output is a constant fixed before the operator runs, never recomputed by it:
1. Real split with the worker's owned region empty/invisible → merged six fields must be byte-equal to the authority-only capture (reuses the existing byte-zero-empty property at g1 :8878-8978).
2. Real split with the authority's owned region empty → merged must be byte-equal to the worker's received capture bytes.
3. Small representable fixture: authority field entries and worker entries drawn from exactly representable values (small integers / powers of two, including a=−b cancellation, worker zero, authority zero, and inactive all-three-NaN sentinel positions) with the expected buffer stored as literal bytes; require byte-exact merged output. Then feed that known merged buffer to External and require byte-exact post-state against External driven directly from the stored expected buffer (consumer-state check, same seam criterion as :370-385).
Double-contribution is detectable by case 1/2 and by case 3 (a+2b ≠ a+b for the chosen integers). State explicitly that merge determinism (operator run twice) is *not* an oracle.

**B2 — W3 exit "no unexplained anomaly" and the Goal paragraph's "cannot be explained by proven ordering/quantization/identity mechanisms" are an unbounded, post hoc, executor-judged gate.** It is the back door the brief forbids: an executor can "explain" any six-field delta as "accumulation order" and progress, or declare a tolerance-sized delta an anomaly, with no pre-registered criterion. Either outcome is an inferred acceptance decision after seeing results.

*Repair:* make W3→W4 progression depend only on pre-declared categorical checks and the immutable gates: (a) all existing screen/consumer gates pass; (b) merged fields contain no unexpected non-finites and sentinel positions match the native reference's sentinel positions exactly; (c) entries that are byte-zero in both native references are byte-zero in the candidate (invisible/empty/inactive rows and codec tails); (d) ID map proven bijective and matching actual world/camera IDs; (e) the B1 oracles pass. Six-field magnitude deltas vs native and native-repeat are **reported only** and can neither pass nor fail W3. Replace "unexplained anomaly" with "any categorical check failing retires; magnitude is not a gate." This keeps the lane diagnostic without inventing a tolerance in either direction.

## Minor repairs (non-blocking, recommended before execution)

- **Finite attempts, "changed build invalidates earlier qualification receipts":** state the consequence when an invalidated invocation has exhausted its two global reruns: the revision retires as *qualification-incomplete*, not as a numerical failure. Otherwise the rule is ambiguous about what happens to a stale W1 receipt after a cycle-2 W3 fix.
- **Protocol and resource contract, in-place merge paragraph:** name the receive buffer explicitly. If staging chunks are not permitted by existing fence semantics, the authority holds canonical + moments + local capture + a full 236 MB *receive* buffer (not a third merged copy). The memory ledger in W2 should record which of the two shapes was realised rather than leaving "aliases" to interpretation.
- **W5 exit "no unresolved offset":** define offset as a missing/invalid/unsubmitted timing entry on a dependency edge used for a conclusion; inconclusive → W7 already handles it, but the term should be bound to the "submitted/timed/invalid/missing coverage" rule stated later in the same section.
- **Goal paragraph, timing wording:** the permitted sentence should also list "post-update state divergence after one External step unqualified" so nobody reads 4-update finite/schema diagnostics as continuation acceptance. Already implied; one clause makes it explicit.

## Peer ideas (Astra draft) — accepted / rejected relative to the integrated plan

- **Accepted:** verify the configured pyramid's global phase/alignment before dispatch (now covered by "validate current pyramid/tile alignment" for cut 1472); results carry collective phase + completion status; topology invalidates replicas with acknowledgement before next dispatch; ranked outcome ladder (qualified-but-not-deployable / slower-retire / diagnostic-only / blocker); P2 "component counts do not establish fit"; no transport-only speedup claims; worker stderr checked for profiler.
- **Rejected (parent decision stands, agreed):** Astra's untested [0,1440)/[1440,2880) cut — the previously admitted 1472 is correct and its admission check is in the plan; Astra's "serialize overlapped transport" diagnostic arm — it changes synchronization and the parent's rule against sync-changing ablation is right, since W5's dependency-interval attribution answers the same question without altering the workload; Astra's single preparation pass — three toolchain rounds is still finite and avoids closing architecture as a lint failure; Astra's "resolve threshold preferably before P3" as a pause — the diagnostic lane does not need it, provided B2 removes executor discretion.

## My own ideas the parent rejected — concurrence

- **Halo gradients unmasked:** rejected correctly. Under the existing OWNED-cotangent protocol the worker's raster backward already receives only owned-pixel cotangents (halo pixels supply SSIM/pyramid context with zero loss cotangent), so each worker's world gradient is complete for its owned objective and the ordered sum is the global adjoint. The plan's "enumerate ownership at each loss/SSIM/pyramid/raster boundary" is the right obligation; no masking of producers, no duplicated cotangents.
- **Zero-capture / skipped-backward causal arms:** rejected correctly; they are not the trained workload and would be charged as performance evidence.
- **Pre-step safe checkpoint on lost worker:** rejected correctly; forward/backward stats may already be mutated. Refuse publication, reload last completed checkpoint.
- **Per-flag repair budgets:** rejected correctly; two consolidated cycles with global rerun caps is simpler and finite.

## Gate-consistency check (no changes needed)

Budgets compose: 3 prep rounds ∥ 2 substantive cycles; each cycle one affected rerun, ≤2 global reruns per invocation; W5 four arms; W6 six + one whole replacement pair; no performance retry anywhere; External selected instead of Internal exactly once; Capture skips clocks/moments; nested override rejected. Source facts (EngineOptim seam, fork/join relocation, phased collectives, fences on host mappings) are reflected in the right owners. With B1 and B2 applied, the plan leaves no unsafe inference I can identify from the supplied artifacts.
