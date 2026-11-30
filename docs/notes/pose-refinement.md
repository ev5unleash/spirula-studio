# Anchored pose refinement

Pose refinement is an opt-in Vulkan training correction for small extrinsic
misregistration. It keeps source images, intrinsics and distortion unchanged.
It is not a replacement for SfM calibration.

Experimental: focused pose numerics, lifecycle and synthetic recovery passed,
but the combined package is not accepted. Blur/sharp-source synthetic controls
failed, and real-data comparisons remain blocked.

```bash
spirula train 3dgs --data dataset --pose-refinement image \
  --pose-anchor-groups sharp --eval-panel panel.txt --eval-camera-frame both
```

The default is `off`. There are two exclusive modes:

- `image`: one correction per physical image, shared by all virtual faces.
- `source_rigid`: one identical world-space correction per source group.

A source group is the first component of the canonical image key, relative to
`image_dir`; root-level images belong to the empty group. This is a folder
naming convention, not device identity inferred from resolution or lens.

## Coordinates, gauge and bounds

For base world-to-camera matrix `V`, the installed camera is
`V' = V * Exp(S * xi)`. The six-vector `xi` is normalized by
`S = diag(pi/180, pi/180, pi/180, .01*r, .01*r, .01*r)`, where `r` is the fixed,
recorded scene radius. A source-rigid correction is therefore the same world
transform for every camera in its group, not the same camera-local increment.

In `image` mode, the automatic gauge freezes three deterministic, spatially
spread physical cameras, or all cameras when fewer than three exist. Naming
anchor groups freezes every image in those groups instead. Anchors retain their
original matrices exactly. Zero-baseline data keeps translations and their
optimizer moments fixed while allowing rotation refinement on unanchored rows.

In `source_rigid` mode, at least two source groups are required. The reference
is either the single named anchor group or, by default, the group with the most
images among groups with a nonzero camera baseline. An invalid reference, empty
or unknown named group, or absence of an eligible reference is an error.

Corrections start at zero. Rotation-block norm is bounded by 3 degrees and
translation-block norm by `0.03*r`. The penalty is
`1e-4 * mean_rows(||xi_rotation||² + ||xi_translation||²)`; it is not divided by
six again.

## Optimization and camera installation

Pose learns from 5% through 30% of training updates, then freezes. Sparse Adam
updates only deduplicated observed, unanchored rows after the full step. Its
bias correction uses each row's count; learning rate decays from `0.1` to `0.01`
over a fixed nominal horizon. Unobserved and anchored rows retain their state.

Composition happens before sub-batch slicing. Base matrices and prefetch buffers
remain immutable, and forward, backward and fused optimization use one camera
snapshot throughout the step. Camera gradients include projection and colour
paths, including grad-quant, fused projection-backward optimization and 3DGUT.
Projective camera-centre caches on host and device refresh after pose updates;
projective-depth defaults are unchanged.

With [observation blur](observation-blur.md) also enabled, blur learns from 30%
through 60%, after pose freezes. Appearance parameters continue their existing
training schedule. With pose off, no pose parameters or per-step pose work are
required.

## Evaluation, summaries and resume

`--eval-camera-frame original` remains the default. `refined` or `both` requires
pose refinement; held-out and anchored images retain the original camera.
Panel renders always use canonical GT/masks and the sharp latent scene.
Original-camera scores remain the binding comparison; refined-camera scores are
diagnostics, not a substitute. See [panel output](../training-resume.md#fixed-evaluation-panels-and-holdout-lists).

`correction_summary.json` at saves and training end includes trained POST-camera
matrices and pose row counters. Matrix storage is row-major with 16 values per
camera; faces and source groups expose their shared row counts, and anchors have
zero updates. Pose summaries do not require observation blur to be enabled.

Full resume preserves correction parameters, moments, counters, horizons, fixed
radius, row mapping, gauge and schedule constants. Identity and correction
metadata must match; there is no row remapping. Checkpoint restoration is exact;
subsequent floating-point reductions follow the existing numerical continuation
convention. Legacy/feature-off checkpoints can initialize pose fresh, without
restarting its learning window. Enabling it after that window does not create
new pose-learning updates. Appearance-only import does not restore poses.
