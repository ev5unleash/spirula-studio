# Stopping and resuming training

A training run can be stopped and continued later, in the GUI or on the command
line. Nothing about the result differs from an uninterrupted run except the
wall-clock gap: the optimizer state, step counter and learning-rate schedule
all carry on from where they stopped.

## In the desktop app

1. While training, press **Stop** and choose **Stop and Save**. The current
   step finishes and a checkpoint is written into the run's output folder, for
   example `outputs/<run>/step-000012000.ckpt/`, next to its `config.json`.
2. Later, choose **File > Resume Training...** or **Resume Training...** on the
   Home screen, and pick that run folder. You can also pick a specific
   `step-*.ckpt` folder inside it.
3. The run's dataset opens on the training screen with the run's own settings,
   and the seed line reads that the Gaussians come from the checkpoint. Press
   **Start** to continue from the saved step toward the run's original step
   count. New checkpoints, logs and evaluation images go into the same run folder.

If a folder cannot be resumed, a dialog explains why. Typical reasons are a
checkpoint saved without optimizer state (see below), a missing `config.json`,
or a dataset folder that has since been moved or deleted.

Opening a different dataset clears the pending resume, so a checkpoint is never
applied to the wrong scene. Settings can still be changed before pressing
Start. Layout changes such as a different SH degree, lobe count or splat cap
are adapted on load, as with `--resume`; a lobe the checkpoint lacks starts
fresh.

## What a save contains

A checkpoint written **when a run is stopped before its last step** always
holds everything needed to continue: the world parameters, optimizer state and
`full_resume` marker. That is true whatever **Save resumable checkpoints**
(`save_full_checkpoint`) is set to, because stopping early means you intend to
come back.

While only the newest checkpoint is kept (`save_only_latest_checkpoint`, the
default), each periodic checkpoint holds the optimizer state too, so a run that
crashed or was killed continues from its last save. It is replaced by the next
one, so this costs disk space only until the run ends: with a 1M-splat cap it
is about 330 MB, since it stores every splat slot.

The final checkpoint of a run that reached its step count, and the older
checkpoints kept when only the newest is not, follow `save_full_checkpoint`.
With it off they are smaller, without optimizer state: they hold the finished
splats for viewing, export and meshing, but cannot continue training.

**Stop without saving** writes nothing, and `steps_per_save = 0` disables
checkpoints entirely, including the one on stop.

## Dataset identity and learned corrections

New checkpoints record ordered image keys, original calibration IDs, calibration
hashes and split-face descriptors. Full resume rejects mismatches before changing
engine state; it does not remap learned rows. Keys are relative to `image_dir`
with `/` separators, so relocating an otherwise unchanged dataset is supported.
Image bytes are not hashed: do not replace images under an existing checkpoint.

Enabled correction modes also record their constants, schedule and row mapping.
Full saves include their parameters, optimizer moments, row-local counters and
horizons. A correction-bearing archive missing identity or correction metadata is
rejected. Genuine legacy/feature-off checkpoints remain loadable; enabling a new
correction initializes its state fresh without restarting the training schedule.
The appearance-only import below does not restore correction state.

## Fixed evaluation panels and holdout lists

`--eval-mode list --eval-list heldout.txt` holds out exact canonical image keys,
one per line. Blank lines and `#` comments are ignored; unknown or duplicate keys
are errors. Selection preserves the full catalog's world frame and seed points.

`--eval-panel panel.txt` selects trained or held-out images independently:

```text
sharp/frame.png
soft/frame.png detail 16 24 144 112
```

A region uses native, half-open `x0 y0 x1 y1` pixel coordinates. The default
`--eval-camera-frame original` evaluates latent renders without observation blur.
Panel evaluation does not replace the training data manager or alter persistent
training state.

At saves and training end, `eval_panel/step_<n>/<frame>/` receives
`<key>.render.png`, `<key>.gt.png` and `<key>.mask.png`.
`eval_panel/step_<n>/metrics.json` contains all requested frames.
Canonical keys outside `image_dir` can contain `..`; output components encode
`..` as `%2E%2E` and literal `%` as `%25`, without changing ordinary paths.
Metrics retain the original `key` and expose the encoded `output_key`.
They contain masked PSNR and native DoG-band gain, correlation and normalized
error for whole images and regions. Insufficient or degenerate bands have
`valid: false`, not a passing score.

## Internal forward-only import

`TrainerSession::setup_engine(const SplatCloud*)` accepts raw exported Gaussian
arrays after dataset loading. The default null input retains ordinary seeding.
The supplied world must match the configured SH degree/lobes and array shapes;
it uploads directly without seed augmentation, color conversion, quaternion
normalization or SH re-quantization. A supplied world cannot also request resume.
Output overrides and `write_config_json` remain the caller's responsibility.

`engine_load_appearance_checkpoint(const std::string&)` then restores only the
allocated splat color matrix, RGB and normal grid values/bounds, and PPISP
parameters from `state.tar`. It preflights component metadata, grid codec,
the production writer's canonical flat NPY v1 headers and allocated byte layouts
before writing, rejects missing,
duplicate or other payloads (including depth/background/world/optimizer slots),
and byte-compares device readback with the archive using bounded host scratch.
Its return value is the restored payload count, not a training step.

This API neither allocates optimizer state nor imports world counts, Gaussian
arrays, optimizer layout/moments/counters or training position. Restore failure
is fatal to the import; callers must not render a partially restored engine.
Per-image table ordering must be established independently by the caller; equal
table lengths do not prove identity. This is exported-world inference with
archived appearance, not recovery of the original session. Ordinary resume
still uses `ckpt::check_resumable` and rejects `full_resume=0`.


## On the command line

```text
spirula train --resume outputs/<run>
spirula train --resume outputs/<run>/step-000012000.ckpt
```

The first form picks the latest checkpoint in the run. Settings come from the
run's `config.json`; any flag given explicitly on the command line overrides
them, and `--preset` re-applies a preset's overrides. The GUI uses the same
code path (`ckpt::build_resume_config`, `src/checkpoint/Resume.h`).

Ctrl-C during `spirula train` works like **Stop and Save**: the current step
finishes, a resumable checkpoint is written and the command prints the line
that continues it. A second Ctrl-C quits at once without saving. With
`steps_per_save = 0` there is nothing to save, and Ctrl-C quits at once.
