// Vulkan-only learned observation blur; all persistent and scratch storage is caller-owned.
#include <kernels/loss/ObservationBlur.cuh>
#include "backend/vulkan/kernels/KernelCommon.h"
#include <cmath>
#include <limits>

namespace {
struct ObservationTapParams {
    uint64_t u, rows, downscales, taps, dtaps;
    uint32_t B, radius, u_count, wgs_per_row;
    float max_variance;
};
static_assert(sizeof(ObservationTapParams) == 64, "Slang tap ABI");
struct ObservationBlurParams {
    uint64_t image, masks, taps, dtaps, output, norm, grad_output, grad_input,
             grad_u, rows, scratch, scratch_du;
    int32_t B, H, W, C, Bm, Hm, Wm, radius;
    uint32_t fmt, wgs_per_row, has_mask, has_du;
};
static_assert(sizeof(ObservationBlurParams) == 144, "Slang blur ABI");

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(std::string("observation blur: ") + message);
}

void image_shape(const TorchTensorView& image, bool input, int B, int H, int W, int C) {
    const auto& s = std::get<2>(image);
    require(std::get<0>(image) && s.size() == 4 && s[0] == B && s[1] == H &&
            s[2] == W && s[3] == C, "incompatible image/scratch shape");
    require(std::get<1>(image) == 4 || (input && std::get<1>(image) == 2),
            "only FP32 outputs and FP16/FP32 inputs are supported");
}

ObservationBlurParams params(const TorchTensorView& image, const TorchTensorView& masks,
                             DeviceTensor2D<float> taps, const TorchTensorView& norm,
                             const TorchTensorView& scratch) {
    const auto& s = std::get<2>(image);
    require(s.size() == 4 && s[0] > 0 && s[0] <= INT32_MAX &&
            s[1] > 0 && s[1] <= INT32_MAX && s[2] > 0 && s[2] <= INT32_MAX &&
            (s[3] == 1 || s[3] == 3), "expected [B,H,W,1 or 3]");
    require(s[0] <= INT32_MAX / 4 / s[1] / s[2], "image exceeds kernel index range");
    ObservationBlurParams p{};
    p.B = (int)s[0]; p.H = (int)s[1]; p.W = (int)s[2]; p.C = (int)s[3];
    image_shape(image, true, p.B, p.H, p.W, p.C);
    image_shape(norm, false, p.B, p.H, p.W, 1);
    image_shape(scratch, false, p.B, p.H, p.W, 4);
    require(taps.data_ptr() && taps.size<0>() == p.B && taps.size<1>() >= 2 &&
            taps.size<1>() <= 25, "expected taps [B,radius+1], radius 1..24");
    p.image = std::get<0>(image); p.fmt = std::get<1>(image) == 2 ? 2u : 0u;
    p.norm = std::get<0>(norm); p.scratch = std::get<0>(scratch);
    p.taps = (uint64_t)taps.data_ptr(); p.radius = (int)taps.size<1>() - 1;
    p.masks = vkk::or_fallback(nullptr);
    if (std::get<0>(masks)) {
        const auto& m = std::get<2>(masks);
        require(std::get<1>(masks) == 1 && (m.size() == 3 || (m.size() == 4 && m[3] == 1)) &&
                m[0] > 0 && m[0] <= p.B && m[1] > 0 && m[1] <= INT32_MAX &&
                m[2] > 0 && m[2] <= INT32_MAX && m[0] <= INT32_MAX / m[1] / m[2],
                "expected byte mask [Bm,Hm,Wm,1], Bm <= B");
        p.masks = std::get<0>(masks); p.Bm = (int)m[0]; p.Hm = (int)m[1]; p.Wm = (int)m[2];
        p.has_mask = 1;
    }
    const uint64_t fallback = vkk::or_fallback(nullptr);
    p.dtaps = p.output = p.grad_output = p.grad_input = p.grad_u = p.rows = p.scratch_du = fallback;
    return p;
}

void launch(const char* entry, ObservationBlurParams& p) {
    const int64_t n = (int64_t)p.B * p.H * p.W;
    const auto grid = vkk::fold_1d(n, 256);
    p.wgs_per_row = grid.per_row;
    vkk::dispatch_ring_budgeted(entry, backend::vk::SpecList{}, grid.per_row, grid.rows,
                               1, &p, sizeof(p), (double)n * (2 * p.radius + 1));
}

void adjoint(ObservationBlurParams& p) {
    launch("masked_blur.observation_adjoint_horizontal", p);
    launch("masked_blur.observation_adjoint_vertical", p);
}
}

void observation_blur_taps(DeviceVector<float> u, DeviceVector<int32_t> rows,
                           DeviceVector<float> downscales, float max_sigma,
                           DeviceTensor2D<float> taps, DeviceTensor2D<float> dtaps) {
    if (!taps.data_ptr() && !dtaps.data_ptr()) return;
    require(std::isfinite(max_sigma) && max_sigma > 0.0f && max_sigma <= 8.0f,
            "max_sigma must be in (0,8]");
    const int radius = (int)std::ceil(3.0f * max_sigma);
    require(u.data_ptr() && u.size() > 0 && u.size() <= INT32_MAX && rows.data_ptr() &&
            rows.size() > 0 && rows.size() <= INT32_MAX && downscales.data_ptr() &&
            downscales.size() == rows.size() && taps.data_ptr() && dtaps.data_ptr() &&
            taps.size<0>() == rows.size() && taps.size<1>() == radius + 1 &&
            dtaps.size<0>() == rows.size() && dtaps.size<1>() == radius + 1,
            "incompatible tap inputs/outputs");
    ObservationTapParams p{};
    p.u = (uint64_t)u.data_ptr(); p.rows = (uint64_t)rows.data_ptr();
    p.downscales = (uint64_t)downscales.data_ptr(); p.taps = (uint64_t)taps.data_ptr();
    p.dtaps = (uint64_t)dtaps.data_ptr(); p.B = (uint32_t)rows.size();
    p.radius = (uint32_t)radius; p.u_count = (uint32_t)u.size(); p.max_variance = max_sigma * max_sigma;
    vkk::dispatch_flat("masked_blur.observation_taps", backend::vk::SpecList{}, p.B,
                       256, &p, sizeof(p), &p.wgs_per_row);
}

void observation_blur_forward(const TorchTensorView& image, const TorchTensorView& masks,
                              DeviceTensor2D<float> taps, const TorchTensorView& output,
                              const TorchTensorView& norm, const TorchTensorView& scratch) {
    if (!std::get<0>(output)) return;
    auto p = params(image, masks, taps, norm, scratch);
    image_shape(output, false, p.B, p.H, p.W, p.C);
    p.output = std::get<0>(output);
    launch("masked_blur.observation_horizontal", p);
    launch("masked_blur.observation_vertical", p);
}

void observation_blur_adjoint(const TorchTensorView& grad_output, const TorchTensorView& masks,
                              DeviceTensor2D<float> taps, const TorchTensorView& norm,
                              const TorchTensorView& grad_input, const TorchTensorView& scratch) {
    if (!std::get<0>(grad_input)) return;
    auto p = params(grad_output, masks, taps, norm, scratch);
    image_shape(grad_output, false, p.B, p.H, p.W, p.C);
    image_shape(grad_input, false, p.B, p.H, p.W, p.C);
    require(std::get<0>(grad_output) != std::get<0>(grad_input), "adjoint buffers must not alias");
    p.grad_output = std::get<0>(grad_output); p.grad_input = std::get<0>(grad_input);
    adjoint(p);
}

void observation_blur_backward(const TorchTensorView& image, const TorchTensorView& masks,
                               DeviceTensor2D<float> taps, DeviceTensor2D<float> dtaps,
                               const TorchTensorView& output, const TorchTensorView& norm,
                               const TorchTensorView& grad_output, DeviceVector<int32_t> rows,
                               const TorchTensorView& grad_input, DeviceVector<float> grad_u,
                               const TorchTensorView& scratch, const TorchTensorView& scratch_du) {
    if (!std::get<0>(grad_input) && !grad_u.data_ptr()) return;
    auto p = params(image, masks, taps, norm, scratch);
    image_shape(output, false, p.B, p.H, p.W, p.C);
    image_shape(grad_output, false, p.B, p.H, p.W, p.C);
    p.output = std::get<0>(output); p.grad_output = std::get<0>(grad_output);
    if (grad_u.data_ptr()) {
        require(rows.data_ptr() && rows.size() == p.B && grad_u.size() > 0 &&
                dtaps.data_ptr() && dtaps.size<0>() == p.B && dtaps.size<1>() == p.radius + 1,
                "incompatible variance gradient buffers");
        image_shape(scratch_du, false, p.B, p.H, p.W, 4);
        p.has_du = 1; p.dtaps = (uint64_t)dtaps.data_ptr(); p.rows = (uint64_t)rows.data_ptr();
        p.grad_u = (uint64_t)grad_u.data_ptr(); p.scratch_du = std::get<0>(scratch_du);
        launch("masked_blur.observation_horizontal", p);
        launch("masked_blur.observation_variance", p);
    }
    if (std::get<0>(grad_input)) {
        image_shape(grad_input, false, p.B, p.H, p.W, p.C);
        require(std::get<0>(grad_output) != std::get<0>(grad_input), "adjoint buffers must not alias");
        p.grad_input = std::get<0>(grad_input);
        adjoint(p);
    }
}
