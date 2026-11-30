#pragma once

// Image metrics for the eval pass. All host-side, all on [0,1] float RGB in
// HWC order, matching torchmetrics. LPIPS has a model behind it and is
// src/lpips/, which the eval reaches through TrainerCore's LpipsHooks.

#include <cstdint>
#include <array>
#include <vector>
#include <string>

struct ParsedDataset;

namespace spirula {

// Masks have one nonzero/zero byte per pixel; C maps channels to that pixel.
float image_l1(const float* a, const float* b, int64_t n,
               const uint8_t* mask = nullptr, int C = 3);

// Peak signal-to-noise ratio, data_range = 1 (torchmetrics PeakSignalNoiseRatio).
float image_psnr(const float* a, const float* b, int64_t n,
                 const uint8_t* mask = nullptr, int C = 3);

// SSIM: 11x11 Gaussian (sigma 1.5), reflect padding, full-image average.
// A mask normalizes window statistics by valid support and excludes masked centers.
float image_ssim(const float* a, const float* b, int H, int W, int C,
                 const uint8_t* mask = nullptr);

// Iterated quadratic least-squares color correction, excluding saturated pixels.
// Both inputs are [H*W*C] in [0,1]; the result is clipped to [0,1].
std::vector<float> color_correct(const float* img, const float* ref,
                                 int64_t num_pixels, int C,
                                 int num_iters = 5, float eps = 0.5f / 255.0f);

// Same, writing into a caller-owned buffer. Scoring a 4K view otherwise spends
// more time faulting in fresh scratch than doing the arithmetic, so the eval
// pass reuses one buffer per worker across views.
void color_correct_into(const float* img, const float* ref,
                        int64_t num_pixels, int C, std::vector<float>& out,
                        int num_iters = 5, float eps = 0.5f / 255.0f,
                        const uint8_t* mask = nullptr);

struct BandMetric {
    bool valid = false;
    double gain = 0, correlation = 0, normalized_error = 0;
    int64_t support = 0;
};

// RGB and masks use PNG bytes; mask >127 means kept.
// Grayscale quantization and reflect101 borders match the stored OpenCV comparator.
std::array<BandMetric, 4> image_band_metrics(
    const uint8_t* gt, const uint8_t* prediction, int H, int W,
    const uint8_t* mask = nullptr, int erosion_size = 65);

struct EvalPanelRegion {
    std::string name;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};
struct EvalPanelImage {
    int32_t index = -1;
    std::string key;
    std::vector<EvalPanelRegion> regions;
};
std::vector<EvalPanelImage> read_eval_panel(const std::string& path,
                                           const ParsedDataset& catalog);
// Relative PNG base: escape '%' as '%25' and parent components as '%2E%2E'.
// The canonical identity key remains unchanged in metrics and checkpoints.
std::string eval_panel_output_key(const std::string& key);
// Vnative * inverse(Vface) * Vface_refined; shared right SE(3) delta.
std::array<float, 16> refined_panel_view(const float* native_original,
                                        const float* face_original,
                                        const float* face_refined);

}  // namespace spirula
