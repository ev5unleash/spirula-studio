# Fable reciprocal review — Astra draft + proposed-section.md

## 1. Verdict

**Accept with named fixes.** Astra's draft is sound; the integrated section is finite, truthfully labelled, and better grounded in the confirmed profiler facts than either original draft. Six corrections below, none requiring a rewrite.

## 2. Blockers (proposed-section phrase → issue → fix)

**B1 — S1, "exceed 5% of the matched profiled native update interval in both observations".** "Native update interval" is undefined. Given cumulative, non-resetting totals, an eight-update profile cannot supply it. Fix: define it as the per-update mean of the same scoped 12-update window (after eight warmups) in the native arm of the *same* pair; eight-update cumulative totals and reused records are hotspot inventory only, never admission inputs. Consequence: once any hotspot is worth pursuing, the two scoped pairs are mandatory — which also guarantees S4 has its "two S1 row windows" baseline (currently S4 can be reached from a reuse/eight-update-only S1 with no scoped baseline).

**B2 — S1, "minimally extend the existing profiler and proof runner … (20 updates/arm)".** The 20-update scoped mode must be named as a new runner option distinct from `--completion-blocks` (which requires 32). Bound "minimal" explicitly: (a) snapshot/difference of the *existing* cumulative counters at existing drain boundaries, no new query pools or host waits; (b) worker boundary signalled by an existing step-complete/drain message only — if none is reusable without protocol change, worker entries are recorded cumulative-only and their attribution is **inconclusive**, not a reason to add protocol; (c) env-gated, zero code path when unset; (d) warnings/coverage (pool exhaustion, invalid pairs, missing timestamps) are mandatory fields, and a window with incomplete coverage of the candidate entry is inconclusive.

**B3 — S2/S3, "unresolved implementation failure -> S7" and "at most one repair cycle".** Implementation attempts are not counted; S2 could loop. Fix: one initial implementation plus one repair, total, across S2–S3, with build failures counting against that budget.

**B4 — S5, "unset both SS_PROFILE and SSPLAT_PROFILE".** Because the worker inherits the parent environment and latches by presence at static init, the unprofiled claim needs a receipt: assert neither variable exists in the authority process before spawn and that neither authority nor `[image-strip-worker]` stderr contains a profile table. Add this to the S5 identity checks.

**B5 — S0/S1 reuse criteria, "source, config, build, devices, staged PPISP, raw row cut and interval scope match".** Add selector identity. Profiling-facts states prior matched trials used `SS_BILAGRID_BWD=off`; prior native arms are therefore ineligible as S5 controls, and the historical row deficit (my draft's 4.8% figure) must not be cited as expected or required gain against the strongest-selector baseline.

**B6 — S5 outcome labelling, "screen fails/inconclusive".** Define: all three pairs <5% → fail; mixed pairs or a late-block reversal with positive paired means → inconclusive. Both go to S7; the report must distinguish them.

## 3. Answer to Astra's question

No contract available inside this plan qualifies a row winner for native equivalence or quality. The only defensible claim is **transformation equivalence**: exact defined outputs/partials of candidate-row versus unpatched-row for an index/launch-only change, which transfers the existing row's acceptance status — whatever it is — unchanged. Native equivalence would need an exact state-transition argument covering the authoritative optimizer update, which cross-device reduction reassociation and halo/global statistics defeat unless merge order is made native-identical (an architecture change, not this portfolio). Quality preservation needs a pre-registered, owner-approved tolerance and a seeded paired campaign (≥2 repeats/arm, matched held-out); the plan should deliver that *specification* in the report, not execute it. So Astra's three-claim separation and the "timing winner, correctness-screened, quality unqualified" ceiling are correct and the section already states them.

## 4. Parent adjudications

- Scope (one family, no replacement, one repair, automatic S7): **agree**; my S3 replacement candidate is withdrawn.
- Strongest outcome is screen-level: **agree**.
- Reject waste_k as an upper bound: **agree**. Linear row-fraction scaling ignores occupancy/tiling and can double-count halo; I accept the 5% admission heuristic plus exact work-elimination argument. I retain only the caveat that the heuristic never licenses an impossibility claim — which the section already states.
- Warm-window granularity absent; confirmed facts authoritative; S1 structure: **agree**, subject to B1/B2.
- Reject native off-selector handicap: **agree**, subject to B5.
- Reject batch-2/row-bytes/peer-access assumptions: **agree**. My residual point survives only in the narrow form the section keeps: *if* a design is batch-two it must beat native batch-two; same-camera spatial decomposition is not bound by that.
- Preserve all evidence: **agree**. My "delete profile logs over 10k tokens" was read-discipline phrasing; correct form is extract ranges, keep originals.
- Odd/aligned cuts, no assumed zero-elision bit-exactness, poison/reuse: **agree**.

## 5. Answers to the four review questions

1. **S1 heuristic**: responsibly labelled ("admission heuristic, not a promised net saving or a hard bound"; "never scale native time by row/byte fractions"). It does not double as a critical-path claim provided B1 defines the interval and "observed delaying dependency path" is read as "reuse existing fork/join/drain boundaries on a common host clock; otherwise unknown". Instrumentation is bounded and sufficient only with B2's explicit limits; role separation by stderr provenance is adequate.
2. **Autonomy**: the graph is finite — one recheck, one eight-update pair, two scoped pairs, one implementation+repair (after B3), two S4 runs, three S5 pairs plus one interference replacement, one optional admitted-native arm, one triplet, one CPU-only sizing probe. No ask-later gate found; the only halts are the enumerated external blockers, each with "finish reachable S7/report".
3. **Ordering**: no contradiction. S3 gates precede any candidate measurement; S4 is intervention profiling on a passed candidate, not timing of a failing one; S6 STOP/resume is conditioned on "if not already exercised on the identical candidate build". Strongest-native control is prospective; one fix: state that a post-repair source change invalidates prior S3 receipts and the full dev build/identity must be re-established before S4.
4. **Anchor**: necessary but not sufficient. The anchor should additionally state: "Approval, pause and stop clauses in historical sections are superseded for this section's scope; only this section's external-blocker definition halts execution. Historical numerical ledger values remain in force exactly where this section cites them." Without that sentence, a historical "stop for approval" clause reads as policy rather than retired gate.

## 6. Minimal corrections to apply

- S1: insert B1 definition; insert B2 bullet list; name the 20-update mode as a new option.
- S2/S3: "one initial implementation plus one repair cycle, total, including build failures".
- S0 reuse criteria: add "selector identity"; add "historical deficits are not targets".
- S5: add profiler-absence receipt (B4); add fail/inconclusive definitions (B6).
- S3→S4: add "repair invalidates prior receipts; rebuild and re-run gates once".
- Report: add "quality-campaign specification (owner-approved tolerance, seeded, ≥2 repeats/arm, matched held-out) delivered, not executed".
- Anchor: add supersession sentence from Q4.
