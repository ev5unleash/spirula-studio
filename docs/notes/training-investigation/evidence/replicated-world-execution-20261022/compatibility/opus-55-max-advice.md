# Advice on making the dual-GPU candidate meaningfully faster

**Verdict.** The current evidence cannot identify the cause of the Root slowdown. It can rank the likely causes and define one diagnostic run pair that separates them. The SSIM clue is valuable, but it points to a Root-wide problem rather than an SSIM-specific one.

## 1. Ranked explanations

**Derived facts (arithmetic on your late-window numbers, per update):**
- **Root relative to native full frame:**
  - `ssim_bt_bwd`: 1.06× (38.4 vs 36.2 ms).
  - Blur: 1.07×.
  - Adjoint blur: 0.95×.
  - PPISP rgb: 1.07× (5.76 vs 5.39 ms).
- **Worker relative to native:** 0.42–0.46× on the same four kernels.
- **Expected share by rows:** about 0.51–0.53 for both roles. At T24, SSIM scale0 has 63 and 61 of 120 tile rows.
- **Result:** Root costs about 1.8–2× its row share on every one of these passes. The Worker costs about 0.85–0.9× its share.
- **Call counts match.** The SSIM passes run 2 per update on every role and PPISP rgb runs 1 per update. Repeated launches are therefore excluded. The SSIM passes do not depend on image content, so the gap is not a content effect.

**H1 (rank 1, hypothesis): Root's image-space work covers roughly the full frame at runtime.**
- **Possible causes:**
  - The window context is absent on the thread that launches the pass.
  - `full_height` is missing.
  - A span is computed against the full height.
  - B > 1.
  - A deliberate full-frame pass was kept on purpose.
- **Evidence for:**
  - The ~2× penalty is uniform across passes with different cost structures. That pattern looks like doubled work, not a slower variant.
  - Candidate minus native (28–53 ms) is about join plus mapping (~35 ms). That is what you would expect if Root's local phase did not shrink at all.
  - Passing qualification does not exclude H1, because owned-row clipping may happen downstream.
- **Evidence against:**
  - The SSIM code you inspected is bounded, although two functions were not expanded.
  - Root's PPISP-grid rejection fractions match the Worker's, so that kernel appears to be windowed.

**H2: Device, thermal or power asymmetry.**
- This is strong only if native did not run on Root's physical device. The packet does not say which device native used, so establish that first.
- It also fits if dual-GPU load throttles Root's card.
- Against it: a uniform 2× slowdown across different kernel types is atypical for throttling.

**H3: Role-specific specialization.**
- Candidates are T16 from wrong or default caps, different render/GT formats, or a different PPISP arm.
- This predicts kernel-specific ratios rather than a uniform 2×, so it ranks lower.
- The formats must be established anyway. A Root/native format mismatch would be a fidelity defect regardless of speed.

**H4: Profiler artifact.**
- Root's timestamp brackets might absorb host gaps after the profiling-on begin flush.
- That could distort attribution, but it cannot explain the unprofiled loss.

**Co-cause (inference): transport is PCIe-rate-bound and partly serialized.**
- 173 MB in 13.8 ms is about 12.5 GB/s, if "mapping" is the snapshot publish.
- 303 MB (173 MB snapshot + ~130 MB gradients) in ~24 ms of Worker collective is about 12.6 GB/s.
- That implies a structural 25–50 ms per update that survives any H1 fix.

**Overfocus:** the clue is valuable, but SSIM is the wrong unit of analysis.
- More SSIM source reading cannot settle a runtime question.
- Suppose Root ran at the Worker's per-row rate. The six profiled kernels would save only about 37 ms per update:

| Kernel | Saving (ms/update) |
|---|---|
| `ssim_bt_bwd` | 21.8 |
| PPISP grid (if the selected arms are comparable) | ~9.8 |
| PPISP rgb | 3.4 |
| Blur + adjoint blur | 1.7 |

- About 40–65 ms is needed. A control like pair 1 (216 ms mean, 201 ms late) requires a candidate of about 195–200 ms.
- SSIM parity alone cannot pass. H1 extending into forward/VJP rasterization could.

## 2. Smallest discriminating evidence packet

**Scope:**
- Use a standalone diagnostic build only. It is a separate artifact and is never eligible for acceptance or speed claims. The acceptance build stays unchanged.
- Run one unprofiled native run and one unprofiled candidate run, using the existing 32-update protocol.

**D1 – Launch receipts.**
- Logged by the CPU on the first call per launch site per role, and again on any change. No readback, submit or wait is added.
- Record the physical-device UUID and PCI bus for native, Root and Worker.
- For every per-pixel stage, record:
  - the actually dispatched row span and (x, y, z) group counts;
  - T and the caps value it read;
  - the actual render and GT `VkFormat`;
  - B;
  - the memory heap of the image inputs;
  - whether the window context is present, and the thread ID at launch versus at install;
  - the selected PPISP and bilagrid arm.
- Stages covered: raster forward/backward rectangle, PPISP rgb/grid, SSIM blur/adjoint/backward/reduce, and any L1 or mean-map pass.

**D2 – Coarse unprofiled timeline.**
- Take QPC stamps at the existing phase boundaries in both processes. QPC is system-wide, so the two processes are comparable.
- Add a few calibrated GPU timestamps (`VK_EXT_calibrated_timestamps`) into existing command buffers, read back at the existing drains:
  - Root optimizer end;
  - publish begin and end;
  - Worker snapshot ready, local begin and end, payload published;
  - Root local begin and end;
  - join start, payload visible, receive end;
  - `NativeExternal` begin and end.
- Output: the critical path, `join_wait` versus receive work, and idle time per GPU.

**D3 – External NVML sampling** at about 100 ms on both GPUs:
- SM and memory clocks;
- P-state;
- power versus limit;
- temperature;
- clock-event reasons;
- PCIe generation and width.

**D4 – Conditional.** Run this only if D1 shows matching extents and specializations and D3 shows no Root-card limit.
- One run with the Root and Worker devices swapped.
- One tight bracket around Root `ssim_bt_bwd`, with both timestamps in the same command buffer.
- If the slowdown follows the device, it is H2. If it follows the role, H3 or H4 remain.

**Decision rules:**
- Any of these confirms H1:
  - Root shows about 120 SSIM tile rows instead of 63;
  - Root shows a full-height raster rectangle;
  - Root shows B > 1.
- A format mismatch means fixing fidelity first.
- Then compute the bound from unprofiled D2 spans. Use the existing profile only to split native time into per-pixel and per-splat parts.
  - `T_pred = O + max(Root local at measured per-row rate, publish + Worker local + return) + non-overlappable receive tail`.
  - O is the native optimizer (`NativeExternal`) time.
- Implement only if T_pred is about 190–195 ms or lower.
  - The controls spanned 216–234 ms, with late windows of 201–240 ms.
  - Profiled N2L showed a 2× native PPISP swing.
  - A predicted margin of 5–8% would therefore fail some pair.

## 3. Directions (at most two, each conditional)

**A – Root per-pixel parity (if H1 or H3 is confirmed).**
- Make every Root image stage use the same window and specialization as the Worker and native.
- Keep the following bit-identical:
  - global normalization;
  - mean-map handling;
  - the halo;
  - owned-row cotangents.
- Prove it with the existing qualification plus the D1 extent receipts.
- Ceiling: about 37 ms from the profiled kernels, more if D1 shows forward or VJP rasterization is also over-extended.

**B – Take transport off the critical path, with numerics unchanged (if D2 shows serialized transfer).**
- Publish the snapshot on a transfer queue concurrently with Root's local forward.
- Stage the return payload into device-local memory concurrently with Root's VJP.
- Keep these unchanged:
  - ID validation before any canonical write;
  - the same six additions;
  - the refusal fence;
  - draining before unimport.
- This revisits the current "no extra submit" property, so it needs explicit approval.
- Ceiling: the serialized transfer time that D2 measures.

**Partition change:** yes, it is legitimate only after both conditions you named, and only with explicit approval. Specifically:
- H1 and H3 are fixed or excluded first, because rebalancing around a defect only masks it.
- Unprofiled per-role rates and Root-only duties are measured.
- The exact native objective is proven at the new cut:
  - global denominators;
  - even dyadic alignment;
  - halo at least as large as the stencil;
  - tile anchoring;
  - mean-map handling.
- The user explicitly approves a pre-registered new cut. It is chosen from the D2 model, not from acceptance sweeps.

What a partition change can and cannot do:
- It can balance the `max()` term but cannot recover transport time.
- Root's optimal share could exceed 50% if the Worker path carries the serialized transfers.
- The current FAILED result stands either way.

## 4. Falsifiers and stop rule

**A is falsified if:**
- D1 shows Root extents, T, formats and B equal to the Worker's, yet the tight bracket still shows about 2× per row;
- the device swap moves the slowdown with the physical device;
- halving Root image-kernel GPU time leaves the D2 critical path unchanged.

**B is falsified if:**
- D2 shows publish and receive are already overlapped, with less than about 5 ms on the critical path;
- Worker compute becomes the long pole after A;
- concurrent DMA drops per-link throughput well below about 12 GB/s.

**If H2 is confirmed,** no software fix applies. Any cooling or power-mode change must apply equally to native and candidate and be declared before acceptance.

**Stop polishing when either of these holds:**
- the D2-based bound, with A and B fully realized, is above about 195 ms;
- one fresh, pre-registered acceptance after A and B fails.

**Then:**
- Record the result as "correct, slower, transport-bound".
- Take the architecture decision to the user. Each step sends about 173 MB out and 130 MB back, and each payload crosses PCIe twice through host memory. That is the structural floor of this design.
- The levers beyond it, such as a deterministic replicated update resident on the Worker, change "Root alone owns optimizer/state" and need new authorization.

**Meanwhile, do not:**
- rerun acceptance;
- average across pairs;
- micro-tune PPISP or the adjoint blur;
- claim a win from profiled timings.