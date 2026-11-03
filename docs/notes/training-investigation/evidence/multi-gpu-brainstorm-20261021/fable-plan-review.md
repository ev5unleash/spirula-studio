**Reviewed as the Fable 5.1 critic, no tools per brief; file/owner claims in the plan (e.g. `g1_native_proof.cpp`, `EngineLoss.cpp` structure) are unverified here.**

## Verdict

Conditionally sound. Gate 0 is approvable after four revisions: a pre-declared decision rule with a noise floor, an exact block-boundary definition with drain accounting, device clock/thermal recording, and runner-only code scope. Gates 1 and 2 each conceal an implementation or instrumentation step that must be its own approval. Lane separation and the authority contract are correct; nothing expands scope without approval.

## Blockers (before Gate 0 approval)

**B1 — No noise floor in the Gate 0 decision ("Gate 0 … Decision").** "Strip lower in both completed blocks" admits a 0.3% delta as headroom. The only steady-state-adjacent evidence is the 1.91% last-update delta, which is the size of plausible run-to-run variation. Fix: pre-declare (a) the minimum per-block delta that counts and (b) the trend rule. Concrete: derive native-vs-native-repeat per-update spread over retained updates 6–8 (flattest segment); require strip lower in both blocks by >2× that spread and ≥1%; declare "unresolved trend" if either arm's block2/block1 ratio departs from 1 by more than the native arm's own departure +1%. Better: add a third arm (native repeat). That is an approval decision and I recommend it — one native arm yields zero inter-arm variance, and Gate 1's "minimum gain from Gate 0 variation" has nothing to draw from otherwise.

**B2 — Block boundary under-specified for strip ("Timing contract" 2–4).** "Drain all work required to complete the authoritative update" must name events: device-visible completion of A's optimizer update for step N (fence/queue wait on the engine's queues) plus the worker's last step-N submission acknowledged. If the worker pipelines any step-N+1 preparation before A's update completes, the boundary drain removes overlap native never had, biasing against strip; if it doesn't, state so. Fix: write the definition into the runner and JSONL (which fences/queues, which worker message), record each drain's own duration (last submit → completion) so the per-block bubble is quantifiable, and apply the identical definition to native.

**B3 — Clock/thermal state unrecorded ("Approval and resource rules").** Two sequential arms on boosting RTX 3060s with a ~2% expected effect: boost and temperature drift alone can set the sign. Fix: record per-GPU SM/memory clock, power and temperature before/after each arm (driver query, not CUDA — confirm it sits inside the NVIDIA-Vulkan authority), declared arm order and idle gap. Without this a 1–3% Gate 0 result is uninterpretable.

## Major

**M1 — Headline anchoring ("Evidence and limits" table).** Means/medians are dominated by the descending updates 3–5; the one steady-state-adjacent number (1.91%) is buried in prose. Add a "last update (8)" row for all three arms or replace the table with per-update values. State the hypothesis explicitly: the evidence is consistent with either ~17% or ~2% steady-state headroom and Gate 0 exists to discriminate. The plan currently reads as "headroom exists, confirm it."

**M2 — Gate 1 hides an implementation gate.** "Use the existing trainer's ordinary sampler" assumes the strip executor can consume ordinary views (variable shapes, per-step GT decode on both processes, prefetch). The plan's own wording ("variable-shape eligibility", "unsupported pass must refuse") implies it may not. Fix: split into 1a (fixed-input repeat, counterbalanced arms, measurement only) and 1b (ordinary-input eligibility audit of `ImageStripExecutor`; if unsupported, a scoped implementation approval naming owners). Causal point 1b tests: fixed input hides the worker's per-step GT decode/transfer and the parent's DataManager prefetch — costs strip pays twice and native pays once.

**M3 — Gate 2 ceiling and attribution.** State the arithmetic: 13.39 ms median collective interval ≈ 4.5–5% of a 250–300 ms update; fusion removes per-round fixed cost only, not bytes, so its ceiling is a fraction of that. The interval also contains peer-wait (imbalance), which fusion cannot touch. Fix: the critical-path map must split transport/sync from peer-wait and be its own bounded, approved instrumentation step (2a) before protocol design (2b). Do not rank fusion above routing/balance/host-copy before the map; the map ranks. "All pyramid levels are constructed before the scale loop" is stated as fact — mark it to-be-verified in 2a.

**M4 — Gate 3 lacks an exactness criterion matching the lane-1 contract.** Endpoint quality metrics can mask drift under an exact-objective contract. Fix: pre-declare a multi-update state/gradient envelope as native-vs-native-repeat spread at declared steps (e.g. 1, 8, 32 of the Gate 3 run), strip required inside that spread or a declared multiple. Retain Gate 0 endpoints now as diagnostic material. Declare before viewing candidate endpoints, as the plan already requires for trajectory thresholds.

**M5 — "Timing/schema changes must not alter ordinary training" is unenforced.** If the drain seam needs anything outside the test runner (a `TrainerSession` hook, an engine sync export), ordinary training is touched. Fix: declare Gate 0 code scope as runner-only; any engine/`TrainerCore` edit returns to approval. A missing sync primitive at the seam is a finding, not an implementation licence.

## Minor

- **m1** Gate 4 executability: name the ≥3-GPU host or mark "deferred pending hardware"; the current host has two.
- **m2** Smoke hardware: state the runner smoke runs on NVIDIA Vulkan and what "smallest supported fixture" is; a CPU-only smoke of a Vulkan runner is unlikely.
- **m3** Host confounds: record CPU model, power plan, affinity; strip's two processes contend for host memcpy bandwidth under WDDM.
- **m4** GPU timestamps (`vkCmdWriteTimestamp` + calibrated timestamps) give true completion boundaries without fences; correctly deferred as an engine change, but name it as the follow-up if Gate 0 is inconclusive by host timer.
- **m5** "Promising Gate 0 result" (Gate 1) is undefined; replace with the B1 rule outcome.
- **m6** Record driver version per arm; Gate 1 controls are invalid if the driver changes between gates (implied, not stated).
- **m7** Gate 2 memory: say whether exchanged statistics are scalars/row reductions or full-resolution maps — at 2880² a float map is ~33 MB/scale, which changes the VRAM answer on a 12 GB card.

## Missing acceptance / causal reasoning

- No hypothesis for why the advantage shrinks from 16.7% to 1.9% (native warm-up, strip pipeline fill, pool growth). Per-update legacy timing in Gate 0 can discriminate; say it will be used for that.
- Gate 4's mechanism is unstated: A performs the authoritative update for all Gaussians and all prepared-data fanout originates from A, so scaling is bounded by A's own step. State it so the design gate has a target.
- Lane-1 exit condition: the floor below which lane 1 is parked (e.g. <5% repeatable on ordinary input) should exist before results, even if the exact number lands in the Gate 1 packet.

## Approval-needed vs routine

Approval: Gate 0 as revised; third native arm; any engine edit; Gate 1b implementation; Gate 2a instrumentation; thresholds in B1/M4; clock monitoring if judged outside Vulkan authority; Gate 4 host. Routine: timer type, JSONL field names, fence vs queue-wait given the B2 definition, smoke fixture, output naming, drain-duration recording.

## Sound

- Three-lane separation with no implicit authorization; lane-1 acceptance unrelaxed; parked result a valid outcome.
- Completion-aligned blocks with legacy per-step timing retained; refusal to sum overlapping intervals; no Amdahl claim from an unprofiled run.
- Independent source restores, UUIDs, protected source, no resume from experimental endpoints, one gate per approval.
- Gate 2's "not on the critical path → don't build it" and applying native-benefiting optimizations to the control.
- Separate-process Gate 4 start; no capability probe implied; no CUDA, no shims, no second trainer.