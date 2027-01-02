#pragma once
// How far the camera turned while each video frame was exposed, from the gyro
// and shutter the file recorded. shake.txt beside a model holds these, and
// training's drop_shaky_fraction sorts by them (docs/datasets.md).

#include <algorithm>
#include <cmath>
#include <vector>

#include "sfm/core/Telemetry.h"

namespace sfm {

struct FrameShake {
    double t = 0;         // when the frame's readout starts, on the file's clock
    double degrees = 0;   // mean turning rate over the readout times the shutter
};

// One entry per exposure the gyro covers, by time; empty without both logs.
inline std::vector<FrameShake> frameShake(const Telemetry& tel) {
    std::vector<FrameShake> out;
    if (tel.gyro.size() < 2 || tel.exposure.empty()) return out;
    std::vector<TelemetryVec> w = tel.gyro;
    std::stable_sort(w.begin(), w.end(),
                     [](const TelemetryVec& a, const TelemetryVec& b) { return a.t < b.t; });
    // The per-axis median is the gyro's bias, and drops a steady pan with it.
    std::vector<double> axis(w.size());
    double bias[3];
    for (int k = 0; k < 3; k++) {
        for (size_t i = 0; i < w.size(); i++) axis[i] = k == 0 ? w[i].x : k == 1 ? w[i].y : w[i].z;
        std::nth_element(axis.begin(), axis.begin() + axis.size() / 2, axis.end());
        bias[k] = axis[axis.size() / 2];
    }
    const auto rate = [&](size_t i) {
        return std::hypot(w[i].x - bias[0], w[i].y - bias[1], w[i].z - bias[2]);
    };
    std::vector<double>& turned = axis;   // radians since the first sample
    turned[0] = 0;
    for (size_t i = 1; i < w.size(); i++)
        turned[i] = turned[i - 1] + 0.5 * (rate(i - 1) + rate(i)) * (w[i].t - w[i - 1].t);
    const auto turnedAt = [&](double t) {
        const auto hi = std::upper_bound(w.begin() + 1, w.end() - 1, t,
                                         [](double v, const TelemetryVec& s) { return v < s.t; });
        const size_t i = (size_t)(hi - w.begin());
        const double dt = w[i].t - w[i - 1].t;
        return dt > 0 ? turned[i - 1] + (turned[i] - turned[i - 1]) * (t - w[i - 1].t) / dt : turned[i];
    };
    for (const TelemetryExposure& e : tel.exposure) {
        if (!(e.shutter > 0)) continue;
        const double span = tel.frame_readout > 0 ? tel.frame_readout : e.shutter;
        if (e.t < w.front().t || e.t + span > w.back().t) continue;
        const double radians = (turnedAt(e.t + span) - turnedAt(e.t)) / span * e.shutter;
        out.push_back({e.t, radians * 180.0 / 3.14159265358979323846});
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const FrameShake& a, const FrameShake& b) { return a.t < b.t; });
    return out;
}

// The entry nearest `t`, or null when none is within `tolerance` seconds.
inline const FrameShake* shakeAt(const std::vector<FrameShake>& log, double t, double tolerance) {
    auto it = std::lower_bound(log.begin(), log.end(), t,
                               [](const FrameShake& s, double v) { return s.t < v; });
    if (it == log.end() || (it != log.begin() && t - (it - 1)->t < it->t - t)) {
        if (it == log.begin()) return nullptr;
        --it;
    }
    return std::fabs(it->t - t) <= tolerance ? &*it : nullptr;
}

}  // namespace sfm
