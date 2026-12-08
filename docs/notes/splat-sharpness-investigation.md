# Improving splat sharpness and detail

## Scope and conclusion

Investigation of the current working-tree implementation and primary research sources, 2026-11-16. The checkout contains pre-existing staged changes; source references describe that working tree, not necessarily the current executable. No training, rendering, benchmarks or product changes were performed. Historical measurements below are documented results, not new verification.

**Recommendation: first locate where detail disappears, then improve allocation at a fixed splat budget.** More splats are useful when representation capacity is the limit, but cannot recover detail absent from input pixels or undo a low-resolution preview. Three separate outcomes matter: faithful texture, resolved geometry/thin structures, and preservation of both in the delivered renderer.

The most promising new implementation directions are **less aggressive viewer culling**, **selective recycling at capacity**, and **residual-directed splitting**. They remain hypotheses until matched images demonstrate improvement.

## What is already implemented

| Mechanism | Current behavior | Consequence |
|---|---|---|
| Quality macro | Medium: 1M splats / 30k steps; high: 3M / 50k; ultra: 10M / 80k. Explicit field overrides win. | Quality changes capacity and duration, **not image resolution**. [Source](../../src/config/TrainConfig.h#L624-L671) |
| Base image resolution | Default divisor 0 and maximum resolution 0 add no reduction/cap. Parser first uses the per-axis minimum of camera metadata and decoded image dimensions. | Neither default nor divisor 1 guarantees original capture resolution. [Source](../../src/data/parsers/DatasetCommon.cpp#L1123-L1185) |
| Progressive resolution | Off by default. When enabled, default start divisor is 4, full resolution is requested at 30% of training, and staged splat budgeting is enabled. | “Full” means the fitted base resolution; switches round to epochs. [Defaults](../../src/config/TrainConfig.h#L153-L162), [schedule](../../src/app/TrainerCore.cpp#L1607-L1666) |
| Image objective | Default **0.8 L1 + 0.2 blur-tolerant SSIM**, one actual loss scale. | Blur tolerance already exists, but ordinary L1 still fits blurry observations. [Defaults](../../src/config/TrainConfig.h#L247-L257), [normalization](../../src/app/TrainerCore.cpp#L640-L685) |
| Densification | Revised stochastic residual-guided long-axis splitting; default map is blur-tolerant SSIM contrast/structure. | This is not vanilla 3DGS signed-gradient thresholding. AbsGS is not a missing drop-in fix. [Map selection](../../src/app/TrainerCore.cpp#L570-L576), [allocation](../../src/engine/EngineDensify.cpp#L429-L647) |
| Corrections | Calibration warp, bilateral appearance grid and PPISP are enabled; calibration mode is basic. | First test whether corrections are adequate or over-flexible rather than implementing them again. [Defaults](../../src/config/TrainConfig.h#L319-L365) |
| Rendering compatibility | Viewer-kernel fraction 0.3, SH degree 3, SH regularization 0.025. | Older viewer notes quote different defaults; current source wins. [Source](../../src/config/TrainConfig.h#L182-L194), [SH regularization](../../src/config/TrainConfig.h#L302-L315) |

Refinement does **not** stop at 14k with the normal 30k run. The actual gate is `step < max(refine_stop_iter, total_steps - refine_stop_num_iter)`, with cadence/start checks. Defaults therefore allow refinement through step 27,400, followed by a settling tail. Increasing total training length extends that opportunity. [Runtime gate](../../src/engine/EngineConfig.h#L301-L304), [caller](../../src/engine/EngineDensify.cpp#L290-L294).

## 1. Rule out detail lost after training

This is the cheapest first check: use an existing model, not a retraining campaign.

- **Native web preview is not a lossless reference.** Its resolution slider initializes to 4, which maps to 480p although the initial label says 720p; JPEG quality defaults to 75. Its sizing uses CSS/viewport dimensions rather than a device-pixel-ratio-adjusted reference. Compare exact camera/intrinsics and explicit pixel dimensions using lossless renders at 100% display scale. [Controls](../../src/app/webviewer/viewer.html#L480-L494), [size mapping](../../src/app/webviewer/viewer.html#L661-L683), [render request](../../src/app/webviewer/RenderWorker.cpp#L214-L262).
- **Standalone viewer drops small projected splats.** `dot(be,be) < 4` rejects support quads whose axis-aligned bounding-box half-diagonal is below 2 pixels. For circular axis-aligned support this is a diameter below approximately 2.83 pixels, not simply “splats smaller than two pixels.” It is an unconditional size cull after support calculation, with no exposed threshold control in the inspected renderer. **[INFERENCE]** This can discard useful fine-scale energy; compare a diagnostic no-cull render before deciding whether its speed benefit justifies the loss. [Shader](../../viewer/js/shaders.js#L402-L429), [program specialization](../../viewer/js/renderer.js#L604-L607).
- **Separate export fidelity from viewer fidelity.** Checkpoint PLY stores float attributes/dequantized coefficients but filters invalid, very faint and dead-scale splats. The standalone renderer then uses half-float geometry/color components and snorm8 SH coefficients, with possible SH-degree reduction under memory pressure. Compare native checkpoint → native PLY reload → standalone PLY → intended compressed format, preserving camera, exposure, color transfer and basis. [PLY output](../../src/engine/EngineCheckpoint.cpp#L300-L389), [viewer packing](../../viewer/js/renderer.js#L195-L236), [fallback](../../viewer/README.md#L35-L47).
- **Preserve primitive and appearance metadata.** PLY marks Mip but not 3DGUT in the inspected writer; native loading can prefer accompanying config. Unsupported spherical-beta viewers show base color only. Higher angular appearance capacity is not a substitute for spatial detail. [PLY metadata](../../src/checkpoint/SplatPly.cpp#L186-L203), [native loader](../../src/app/gui/SplatViewer.cpp#L371-L406), [SB portability](spherical-beta.md#L105-L113).

## 2. Preserve trustworthy input detail

**Resolution:** inspect selected image files, reconstruction dimensions and effective fitted training sizes. If training is reduced, compare that configuration against divisor 1 / no maximum cap with the same cameras and seeds. If it already uses the full fitted base, changing divisor 0 to 1 does nothing. Repair inconsistent camera/image exports rather than enlarging metadata blindly. Evaluation must use a common pixel domain: the built-in evaluation parser otherwise inherits the run's divisor/cap, so scores from different training resolutions are not directly comparable. [Parser](../../src/data/parsers/DatasetCommon.cpp#L1123-L1185), [evaluation config](../../src/app/TrainerCore.cpp#L2353-L2384).

**Capture and frame selection:** retain genuinely focused, well-exposed observations and sufficient overlap/parallax. Existing window selection chooses the sharpest candidate but does not reject a wholly blurry window. The thumbnail Laplacian score is not an absolute optical-quality metric. Existing adaptive spacing/blur rejection/similarity controls and skipped-frame reports should be tried before a new scoring system; preserve coverage and registration, not just a higher sharpness score. [Window behavior](../datasets.md#L889-L895), [score](../../src/app/FrameSharpness.cpp#L51-L76), [blur rejection safeguards](../../src/app/FramePick.h#L34-L106).

**Wide-angle inputs:** source-to-face warping is already fused, not a needless two-stage resample. Test supported native camera projection against pinhole warping in the same original-image domain where relevant; more samples on an already soft face do not create detail. Existing GoPro MAX per-lens extraction avoids treating a parallax-bearing seam as one camera. [Warp path](../../src/engine/EngineSetupWarped.cpp#L109-L113), [face density](../../src/data/CameraMath.cpp#L482-L502), [360 extraction](../datasets.md#L789-L835).

**Seeding:** aligned dense versus sparse seed clouds are an existing experiment, not a new feature. Hold cameras and final cap fixed to distinguish improved coverage from calibration changes. JPEG downscale caches use quality 95; disable caching for a pixel-faithful control when a downscaled cache would otherwise be used. [Seed input](../datasets.md#L195-L223), [cache](../../src/data/DownscaleCache.cpp#L25-L26).

## 3. Spend splats on persistent fine detail

### Existing controls worth testing

1. **Medium versus high quality**, after the input/output checks. High supplies 3× the nominal cap and 50k rather than 30k steps; that is not a prediction of runtime or image-quality gain. Check measured memory and stop increasing capacity when held-out detail plateaus. Ultra is not the first experiment.
2. **Progressive off versus staged training**, only if progressive is in use or needed for cost. Keep progressive splat budgeting enabled, and ensure full-resolution stages occur while refinement remains active. A seed cloud already at cap leaves no reserved growth headroom. Moving full resolution earlier is a diagnostic, not an automatic improvement. [Budget behavior](../progressive-resolution.md#L61-L112).
3. **At fixed cap, compare `densify_accum_mode=sum` with `avg`**, then separately test a milder `densify_loss_map_power` such as 1 instead of 2. Sum accumulates residual over contributing pixels; average changes the footprint preference. These are alternative allocation hypotheses, not interchangeable or proven upgrades. [Accumulation](../../src/backend/vulkan/shaders/rasterize_bwd.slang#L345-L353), [defaults](../../src/config/TrainConfig.h#L220-L235).
4. **Protect thin detail.** Inspect whether low-opacity detail is repeatedly killed or barred from splitting before relaxing opacity regularization or the split-opacity floor. Do not globally crank up PCA/surface regularizers: spatial neighborhoods can cross thin surfaces. PCA is disabled by default. [Donor eligibility](../../src/backend/vulkan/kernels/Densify.cpp#L840-L858), [shape penalties](../../src/shaders/per_splat_losses.slang#L25-L58), [PCA](../../src/shaders/pca_reg.slang#L439-L454).

### Stronger implementation hypotheses

**A. Selective recycling at capacity.** At cap, dead-slot relocation already splits live high-error donors. However, the dedicated oversize-priority quota only applies during additions. **[INFERENCE]** Conservatively replacing persistently low-utility live splats could free capacity for unresolved, multiview-supported detail without increasing count. First use existing peak-contribution/staleness criteria; do not blindly prune faint thin structures or rarely seen surfaces. [Relocation/growth](../../src/engine/EngineDensify.cpp#L579-L647), [dead criteria](../../src/backend/vulkan/shaders/densify.slang#L489-L496).

**B. Residual-directed split placement.** Current children move along the largest covariance axis, which halves while the other axes shrink by 0.85; appearance is copied. Donor selection knows the error, but split placement does not know where the error lies. **[INFERENCE]** Residual spatial moments could position children toward separate persistent error regions rather than always following the longest axis. Require agreement across views so highlights, blur and miscalibration do not attract invented geometry. [Current split](../../src/shaders/densify.slang#L75-L94), [child creation](../../src/backend/vulkan/shaders/densify.slang#L582-L612).

Learned residual ownership already exists behind `densify_learned_score`; the recorded study changed allocation without establishing a perceptual improvement. Test it, do not reimplement or promote it by name alone. [Study](learned-densify-score.md#L9-L45).

## 4. Reduce supervision that rewards softness

Blur-tolerant SSIM already softly chooses direct versus blurred-render comparison; the blur is 1.5 full-resolution pixels and its contrast/structure map guides densification. It does not deconvolve the images. [Kernel](../../src/backend/vulkan/shaders/fused_ssim.slang#L1455-L1472), [scale handling](../../src/backend/vulkan/kernels/PerPixelLoss.cpp#L1271-L1285).

The existing synthetic-degradation study is useful evidence: on blurry garden, LPIPS-A improved from 0.175 to 0.116 at 10k steps, and 0.170 to 0.128 in the longer 30k study. Clean-scene gains were small. Those results support the **existing default**, not a further improvement already available to every current run. Increased SSIM weight and additional loss scales were not reliable upgrades in that study. [Results and limitations](ssim-blur-tolerance.md#L94-L168).

For residual softness:

- Compare calibration **basic versus accurate**, with an off control if needed. Accurate adds depth-dependent parallax and a 15×15 rather than 9×9 grid; it is not a defocus model. Check warp drift and unaligned renders, not just corrected metrics. [Macro](../../src/config/TrainConfig.h#L701-L708), [limitations](calib-warp.md#L125-L153).
- For spatially varying photometry, compare current corrections with PPISP-only or a coarser/stronger-regularized appearance grid. **[INFERENCE]** Excess flexibility can absorb contrast that geometry should explain; removing all correction can instead bake exposure inconsistency into splats. [Grid application](../../src/engine/EngineBilagrid.cpp#L348-L400).
- If blur is demonstrably limiting, research confidence-conditioned photometric residuals or a spatial/anisotropic blur model. The remaining 0.8 L1 term is still blur-sensitive. **Changing `l1_weight` alone has no effect while it is the only nonzero RGB weight**, because normalization cancels it; `ssim_lambda` changes the L1/perceptual balance, but is not a targeted blur fix. [Normalization](../../src/app/TrainerCore.cpp#L640-L655).

Avoid treating unsharp masking, aggressive denoising or generative super-resolution as recovered geometry. They can increase apparent edge contrast while corrupting cross-view agreement.

## 5. Relevant research, mapped to this implementation

| Primary source | What it contributes | Applicability here |
|---|---|---|
| [AbsGS](https://arxiv.org/html/2404.10484) | Absolute per-pixel gradient accumulation avoids signed-gradient cancellation that hides large under-detailed splats. | Current primary residual score is already nonnegative. More relevant to optional gradient-based scoring than to replacing the default strategy. |
| [Pixel-GS](https://pixelgs.github.io/) | Pixel-coverage-weighted gradients improve growth with weak initialization; distance weighting suppresses nearby floaters. | Current sum accumulation already introduces coverage dependence, although it is not Pixel-GS's estimator. Compare normalization before adding another footprint bias. |
| [ResGS](https://openaccess.thecvf.com/content/ICCV2025/html/Lyu_ResGS_Residual_Densification_of_3D_Gaussian_for_Efficient_Detail_Recovery_ICCV_2025_paper.html) | Residual splits add a downscaled Gaussian while preserving coarse representation, with progressive supervision. | Worth comparing against the current symmetric shrinking split after simpler allocation experiments. Its reported gains against other baselines do not establish gains here. |
| [Mip-Splatting](https://niujinshuchong.github.io/mip-splatting/) | Camera-sampling-derived 3D smoothing plus a 2D Mip filter improves scale consistency. | Inspected local `mip` path provides 2D covariance dilation/opacity compensation, not the paper's camera-derived 3D smoothing. Full filtering is a scale/aliasing project, not a universal sharpening knob. [Local filter](../../src/shaders/primitive_3dgs.slang#L538-L565) |
| [Deblurring 3D Gaussian Splatting](https://benhenryl.github.io/Deblurring-3D-Gaussian-Splatting/) | A learned view-dependent covariance deformation models blurred observations separately from sharp scene rendering. | A substantially larger option for genuinely blurred captures; not the first response to preview softness or insufficient capacity. |

## Recommended experiment order

Run these sequentially, stopping when the bottleneck is explained; do not launch a Cartesian sweep.

1. **No retraining:** compare an existing checkpoint and exported PLY at identical camera/pixel dimensions, losslessly; isolate preview resolution, small-splat culling, quantization and basis loss.
2. **One scene with sharp held-out views:** freeze cameras, image files, masks, seed cloud and an explicit nonzero sampling seed. Use a real holdout: default `eval_mode=all` disables evaluation. For example, interval mode with every eighth view held out; use a harder viewpoint holdout too if adjacent video frames are near-duplicates. [Defaults](../../src/config/TrainConfig.h#L163-L166), [eval guard](../../src/app/TrainerCore.cpp#L2353-L2355).
3. **Fix reduced input resolution if present**, then compare medium/high under the same image-resolution policy. Separate practical quality-preset benefit from fixed-cap allocation experiments.
4. **Choose the remaining failure mode:** allocation (`sum`/`avg`, map power), alignment (`basic`/`accurate`), or blur/appearance. Change one axis at a time. Repeat only promising differences across seeds to distinguish them from run variation.
5. **Only then implement one candidate:** viewer culling if delivery loses detail; selective recycling if capped allocation is poor; residual-directed splitting if large splats persist over real high-frequency error.

Score saved sharp held-out crops and complete images with PSNR, SSIM and LPIPS when available; inspect thin-edge survival, halos, floaters and novel-view stability. Keep raw, color-corrected and aligned scores separate: alignment is diagnostic and must not hide geometry errors. The current native evaluator supports LPIPS hooks and writes paired images when requested; check that LPIPS actually appears in results rather than assuming availability. [Metric path](../../src/app/TrainerCore.cpp#L2471-L2485), [image output](../../src/app/TrainerCore.cpp#L2624-L2638), [alignment](../../src/app/TrainerCore.cpp#L2725-L2744).

Record splat count, full-resolution exposure, training time, peak memory, export size and target-viewer frame time alongside quality. Reject a “sharper” result that only adds aliasing/noise or improves corrected metrics while damaging raw geometry. Use supported non-NVIDIA Vulkan hardware for any future GPU experiment.

### Relative effort and decision

Rough engineering estimates, not measured run times: existing-model matched-render diagnosis, a few hours; viewer-cull diagnostic/fix, roughly half to one day; selective recycling, roughly 1–3 days; residual-directed splitting, roughly 3–7 days; a general learned blur model, one to several weeks. Actual training costs must come from a representative baseline, not these estimates.

**First recommendation:** perform the matched-render diagnosis, then a controlled resolution/capacity experiment. **Best training-code research bet:** fixed-budget recycling and better split placement, rather than importing another generic densification method or increasing sharpness filters. No default changes or implementation are justified by this source investigation alone.
