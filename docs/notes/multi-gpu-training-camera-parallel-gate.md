# Camera-parallel training: quality gate (preregistered)

**Superseded 2026-11-02, never run.** Execute Track B of
[training-parallelization-execution-plan.md](training-parallelization-execution-plan.md)
instead: it amends this gate (`--split-batch 0`, fixed margins, staged launch,
scorer validity checks). Kept for history.

Written 2026-10-21. Decides whether a two-GPU **camera-parallel** mode is worth
a transport. It runs on **one** GPU of the development host — two NVIDIA
GeForce RTX 3060 (12 GiB), Vulkan backend, no CUDA — and changes no source.
The campaign that led here is recorded on branch `dull-baboon`
(`docs/notes/multi-gpu-training-brainstorm-handoff.md`, "Closing disposition").

## Why this and not another strip

Camera-parallel: each GPU renders a *different* training camera against the
same model, the two gradients are summed, one update is applied. Per step it
splits everything except the optimizer and densification (no halos, no pixel
merge, no shared statistics), and the exchange is model-sized, not image-sized.

The engine already does the arithmetic. With more than one camera per step,
`split_batch` loops the cameras into world-gradient buffers (quantized when
`quantization_level != 0`) and applies one optimizer pass with
`grad_scale = 1 / cameras` (`src/engine/EngineTrainStep.cpp`,
`_engine_train_step_split_one_per_camera`; `src/engine/Engine.h`,
`engine_train_step_managed`). Two GPUs computing one camera each and summing is
that path with a transfer in the middle. So the quality question — *does a
two-camera step at half the step count reach native quality?* — is answerable
on one GPU, before any transport work, with configuration only.

Two costs are inherent and the gate records them rather than hides them:

- A multi-camera step forces the non-FPBO path (`_resolve_split_vs_fpbo`,
  `src/engine/EngineDataManager.cpp`); the candidate loses FPBO's speed and
  accumulates quantized gradients. The preflight measures this on one GPU.
- The exchange. The only measurements are from the retired AMD host: pipe IPC
  moved 236 MB in ~1.49 s (dead); pinned copies ran 6–25 GB/s. On this host
  nothing is measured yet. fp32 gradients at SH3 and 1M rows are ~236 MB; the
  existing ~1 B/param quantized codec is ~60 MB. The throughput ceiling is
  about **1.6×**, and only if this gate passes.

## Arms

Both arms train **from scratch** on the retained 1,083-view reconstruction
(975 training / 108 held-out, `--eval-mode fraction`, default
`train_split_fraction 0.9`). The campaign's native configuration is the
built-in defaults plus `--eval-mode fraction --disable-viewer 1
--keep-viewer-alive 0`; nothing else differed except output and save settings.
Equal exposures: native 30,000 steps × 1 camera, candidate 15,000 steps × 2
cameras. The candidate's lr horizon and every step-keyed knob are halved so
each schedule sits at the same *exposure* position. Vector flags take three
space-separated tokens.

| | native (N) | candidate (C) |
|---|---|---|
| `--num-iterations` | 30000 | 15000 |
| `--max-batch-per-epoch` | default (800 → 1 camera/step at 975 views) | **488** (975/488 = 1.998 → 2 cameras/step) |
| `--split-batch` | default (true) | default (true); FPBO turns off automatically at batch 2 |
| `--refine-every` / `--refine-start-iter` / `--refine-stop-iter` / `--refine-stop-num-iter` | 100 / 500 / 14000 / 2500 | 50 / 250 / 7000 / 1250 |
| `--long-axis-split-opacity-k` | 0.5 0.6 15000 | 0.5 0.6 **7500** |
| `--sh-degree-warmup-every` | 1000 | 500 |
| `--background-noise-warmup` | 2000 | 1000 |
| `--distortion-reg-warmup` / `--normal-reg-warmup` / `--alpha-reg-warmup` / `--median-warmup` | 6000 / 6000 / 12000 / 6000 | 3000 / 3000 / 6000 / 3000 |
| `--bilagrid-lr-warmup` / `--bilagrid-depth-lr-warmup` / `--bilagrid-normal-lr-warmup` / `--ppisp-lr-warmup` | 1000 / 2000 / 2000 / 500 | 500 / 1000 / 1000 / 250 |
| `--steps-per-save` | 2000 | 1000 |
| six splat Adam rates and their `_final` values | default | **× √2** (see below) |

Batch size is derived (`train_bs = round(num_train / max_batch_per_epoch)`,
`src/app/TrainerCore.cpp`) and not logged. The preflight confirms it.

Learning-rate scaling for the candidate, Grendel-GS's √batch rule for Adam
(Zhao et al., "On Scaling Up 3D Gaussian Splatting Training"; confirm the rule
against the paper before launch and record the citation in the result):
`--means-lr 0.000181 --means-lr-final 2.263e-6 --scales-lr 0.028284
--scales-lr-final 0.0070711 --quats-lr 0.0021213 --opacities-lr 0.035355
--features-dc-lr 0.0070711 --features-sh-lr 0.00035355`. AdaGrad rates
(`ppisp_adagrad_lr`, `bilagrid_adagrad_*`) and `noise_lr` stay at default.

Optional exploratory arm C1: the candidate with unscaled rates. Run only if C
fails; a C1 pass is a finding to confirm with three fresh repeats, not a gate
pass.

Three repeats per arm, fresh process and unique output directory each, one
process per GPU, no other GPU work on the host. Arms may run concurrently on
the two devices (independent jobs); record which device ran each repeat
(`--device uuid:94f229c65f9bdd9e1ca44b33fd0e4ed9` / `uuid:6fd345f7412111720f865c1655e51660`).

## Procedure

1. **Preflight, 400 steps each, one arm per GPU**: both exit 0 with finite
   losses; the candidate's splat count grows across its refine boundaries
   (250 + k·50); both write `metrics.json`; the candidate's step latency over
   the same step range is roughly twice the native's. The ratio is the batch-2
   cost on one GPU; record it. If the ratio is far from 2 or the candidate
   refuses, stop and report before the repeats.
2. **Six timed runs** (3 N, 3 C), complete wall recorded per run (launch to
   process exit) as informational context only — this gate is quality, not
   speed.
3. **Evaluate every endpoint the same way**: the end-of-run evaluation writes
   `metrics.json` with per-view lists for the 108 held-out views; keep
   `--save-eval-images 1` on one repeat per arm for the worst views.
4. **Score**:
   ```text
   python reference/python/quality_gate.py --native N1/metrics.json N2/metrics.json N3/metrics.json \
       --candidate C1/metrics.json C2/metrics.json C3/metrics.json --json gate.json
   ```
5. Record the result table, `gate.json`, the preflight latency ratio and the
   six walls under "Result"; keep the run directories with the other private
   evidence, not in the repository.

## Rule

Fixed here, before the runs; never widened after a failure. All constants are
the `RULE` block of `reference/python/quality_gate.py`.

- Six metrics on the 108 views: `psnr`, `ssim`, `l1` and their `cc_` variants.
- Aggregate: the candidate's median-of-run-means may trail the native
  median-of-run-means by at most max(native run-mean range, floor), floors
  0.10 dB / 0.003 SSIM / 0.001 L1. One failing metric fails the gate; no
  compensation across metrics.
- Per view: a view regresses when the candidate median trails the native
  median by more than max(that view's native range, 0.25 dB / 0.005 / 0.002).
  At most 10% of views may regress per metric.
- Any view more than 3 dB worse in raw PSNR fails the gate.

The retired campaign rule (no worse than the *worst* of three native repeats,
zero tolerance) fails an independent fourth native run on about 20% of
aggregate checks and 25% of per-view checks by construction, and its native
range was ~0.005 dB. This rule is the same comparison with a tolerance a
fourth native run passes.

## Decision

- **Pass** → the transport gate on this host: pinned H2D/D2H at 60 MB and
  236 MB on each device, then a shared-host-memory round trip between the two
  (host section + pinned import); pass below 30 ms. Only after both gates does
  any camera-parallel implementation start.
- **Fail** (C, and C1 if run) → camera-parallel is closed for this trainer and
  single-job multi-GPU training is parked with no open candidate.

## Result

Preflight: pending.
