# Observation blur

Observation blur is an opt-in Vulkan training model for differently softened
observations of one sharp latent scene. It does not sharpen source images or
change their calibration, sampling weights or reconstruction.

Experimental: revision 3's synthetic blur-recovery and sharp-source controls
failed. Numerical and lifecycle checks passing does not establish recovery;
real-data acceptance remains blocked.

```bash
spirula train 3dgs --data dataset --observation-blur gaussian \
  --observation-blur-max-sigma 8
```

The default is `off`. Maximum sigma must be in `(0, 8]` and is measured in loaded
observation pixels, before the per-step rendering downscale. Each native image
has one variance parameter; warped routes have one per virtual face. These are
effective display-domain kernels, not estimates of a physical sensor PSF.

## Model and loss

The appearance-corrected render is blurred once, before the RGB/perceptual loss
pyramid. The operator divides the masked blurred RGB by the blurred mask;
unsupported pixels produce zero output and gradient. Its transpose carries both
RGB gradients and the densification error map back to the latent render.
Colour regularization is applied after that RGB transpose. Depth, normal and
alpha supervision retain their existing paths.

Variance is `max_sigma² * u`, with `u` initialized to exactly zero and projected
to `[0, 1]`. Above variance `0.25`, taps are a normalized Gaussian. Below it,
taps interpolate between the identity and that Gaussian; the right derivative
at zero is nonzero. Fixed support is `±ceil(3 * max_sigma)`. Each observed row's
optimizer gradient adds `1e-3`, not weight decay, following the fixed per-row
rule. Data gradients retain the engine's batch averaging; the penalty is not
rescaled with physical batch size. Changing that size therefore changes the
relative penalty strength. The failed synthetic controls used batch size one.

With observation blur enabled, `ssim_blur_tolerant` resolves to plain SSIM so a
second, unpenalized blur cannot explain the same observation. PPISP and the
bilateral grid continue training. Exported scenes, viewers and evaluation
panels always render the unblurred latent scene.

## Schedule and state

Blur learns from 5% through 60% of training updates. When pose refinement is
enabled, it starts at 30%, after the pose window ends. The learned kernel is
still applied outside its learning window.

Only rows observed in the full step are updated, once after all sub-batches.
Sparse Adam uses each row's own update count for bias correction; unobserved
rows retain their values, moments and counters. Learning rate decays from `0.1`
to `0.01` over a fixed nominal row horizon derived from the learning-window
length and uniform observation probability. The checkpoint stores that horizon;
progressive or deficit sampling does not recompute it.

Full checkpoints preserve parameters, moments, counters and the fixed schedule.
Dataset identity, row mapping, correction mode and constants must match on
resume. A feature-off/legacy checkpoint can initialize blur fresh, but resuming
does not restart its learning window. Appearance-only import does not restore
blur. See [training resume](../training-resume.md).

`correction_summary.json` at saves and training end reports learned sigma and
row counters in POST-camera order. Sigma uses loaded-observation pixels, not
the current progressively downscaled render pixels.

## Scope of the model

Blur cannot repair a wrong camera, principal point or distortion model.
[Pose refinement](pose-refinement.md) handles bounded extrinsic corrections;
intrinsics and distortion remain an SfM responsibility. Synthetic checks are
implementation evidence, not a claim that a particular real capture improves.
