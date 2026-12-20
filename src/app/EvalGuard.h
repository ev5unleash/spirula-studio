#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string_view>

namespace spirula {

enum class EvalRenderIssue { None, Blank, NonFinite };

inline uint8_t eval_png_byte(float value) {
    return (uint8_t)std::lround(std::min(std::max(value, 0.0f), 1.0f) * 255.0f);
}

inline EvalRenderIssue eval_render_issue(const float* pred, const float* gt, int64_t pixels,
                                         int channels, const uint8_t* mask) {
    if (mask && std::none_of(mask, mask + pixels, [](uint8_t v) { return v & 1; }))
        return EvalRenderIssue::None;

    bool constant = true;
    for (int64_t p = 0; p < pixels; ++p) {
        for (int c = 0; c < channels; ++c) {
            const float x = pred[p * channels + c];
            if (!std::isfinite(x)) return EvalRenderIssue::NonFinite;
            if (p != 0 && constant && eval_png_byte(x) != eval_png_byte(pred[c]))
                constant = false;
        }
    }
    if (!constant) return EvalRenderIssue::None;

    const float* first = nullptr;
    for (int64_t p = 0; p < pixels; ++p) {
        if (mask && !(mask[p] & 1)) continue;
        const float* pixel = gt + p * channels;
        if (!first) first = pixel;
        for (int c = 0; c < channels; ++c) {
            if (!std::isfinite(pixel[c]) || eval_png_byte(pixel[c]) != eval_png_byte(first[c]))
                return EvalRenderIssue::Blank;
        }
    }
    return EvalRenderIssue::None;
}

inline bool valid_eval_metric(std::string_view name, float value) {
    if (std::isfinite(value))
        return value >= 0.0f || name.size() < 2 || name.substr(name.size() - 2) != "l1";
    return value == std::numeric_limits<float>::infinity() && name.size() >= 4 &&
           name.substr(name.size() - 4) == "psnr";
}

}  // namespace spirula
