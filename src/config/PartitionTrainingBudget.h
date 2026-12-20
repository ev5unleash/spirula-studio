#pragma once

#include "config/TrainConfig.h"
#include "data/ResolutionSchedule.h"
#include "data/ScenePartition.h"

namespace spirula {

inline constexpr std::pair<const char*, int TrainConfig::*> kPartitionStepSchedules[] = {
    {"--refine-start-iter", &TrainConfig::refine_start_iter},
    {"--refine-stop-iter", &TrainConfig::refine_stop_iter},
    {"--refine-stop-num-iter", &TrainConfig::refine_stop_num_iter},
    {"--refine-every", &TrainConfig::refine_every},
    {"--sh-degree-warmup-every", &TrainConfig::sh_degree_warmup_every},
    {"--background-noise-warmup", &TrainConfig::background_noise_warmup},
    {"--alpha-reg-warmup", &TrainConfig::alpha_reg_warmup},
    {"--distortion-reg-warmup", &TrainConfig::distortion_reg_warmup},
    {"--median-warmup", &TrainConfig::median_warmup},
    {"--pca-reg-start-iter", &TrainConfig::pca_reg_start_iter},
    {"--pca-reg-refresh-every", &TrainConfig::pca_reg_refresh_every},
    {"--erank-reg-warmup", &TrainConfig::erank_reg_warmup},
    {"--erank-reg-s3-warmup", &TrainConfig::erank_reg_s3_warmup},
    {"--bilagrid-lr-warmup", &TrainConfig::bilagrid_lr_warmup},
    {"--bilagrid-depth-lr-warmup", &TrainConfig::bilagrid_depth_lr_warmup},
    {"--bilagrid-normal-lr-warmup", &TrainConfig::bilagrid_normal_lr_warmup},
    {"--ppisp-lr-warmup", &TrainConfig::ppisp_lr_warmup},
    {"--calib-warp-start-iter", &TrainConfig::calib_warp_start_iter},
    {"--color-shift-reg-ema-period", &TrainConfig::color_shift_reg_ema_period},
    {"--validation-every", &TrainConfig::validation_every},
};

// The manifest guarantees 0 < part <= full; split the product for int64_t keys.
inline int64_t partition_step(int64_t step, int part, int full) {
    if (step <= 0) return step;
    return std::max<int64_t>(1, step / full * part + (step % full * part + full / 2) / full);
}

inline void scale_partition_progressive(TrainConfig& cfg, const PartitionBudget& budget,
                                        const PartitionPartBudget& part) {
    if (!cfg.progressive_resolution.value_or(true)) return;
    auto& resolution = cfg.progressive_resolution_schedule;
    auto& splats = cfg.progressive_splat_budget_schedule;
    const bool has_splats = cfg.progressive_splat_budget && !splats.empty();
    const bool keyed_splats = has_splats && splats.find(':') != std::string::npos;
    auto resolution_keys = resolution.empty() ? progressive::Setpoints{}
                                              : progressive::parse_setpoints(resolution);
    std::vector<std::string> stages;
    if (keyed_splats) {
        auto keys = progressive::parse_budget(splats, part.cap, budget.full_cap);
        for (auto& key : keys) key.first = partition_step(key.first, part.steps, budget.full_steps);
        progressive::keep_last_at_step(keys);
        splats = progressive::format_schedule(keys);
    } else if (has_splats) {
        stages = progressive::stage_budget_items(splats,
            resolution_keys.empty() ? std::string::npos : resolution_keys.size());
        int64_t previous = 0;
        for (auto& entry : stages) {
            const auto count = progressive::stage_budget_override(entry, part.cap, budget.full_cap);
            if (count == 0) {
                entry.clear();
                continue;
            }
            if (count < previous)
                throw std::runtime_error("progressive_splat_budget_schedule may only grow: a later stage's budget is smaller");
            previous = count;
            if (count == 1 && part.cap > 1) {
                std::ostringstream fraction;
                fraction << 1.0 / part.cap;
                entry = fraction.str();
            } else {
                entry = std::to_string(count);
            }
        }
    }
    if (!resolution_keys.empty()) {
        for (auto& key : resolution_keys) key.first = partition_step(key.first, part.steps, budget.full_steps);
        size_t kept = 0, kept_stages = 0;
        for (size_t i = 0; i < resolution_keys.size(); ++i) {
            if (i + 1 < resolution_keys.size() && resolution_keys[i].first == resolution_keys[i + 1].first) continue;
            if (i < stages.size()) {
                if (kept_stages != i) stages[kept_stages] = std::move(stages[i]);
                ++kept_stages;
            }
            resolution_keys[kept++] = resolution_keys[i];
        }
        resolution_keys.resize(kept);
        stages.resize(kept_stages);
        resolution = progressive::format_schedule(resolution_keys);
    }
    if (has_splats && !keyed_splats) {
        splats.clear();
        for (size_t i = 0; i < stages.size(); ++i) {
            if (i) splats += ", ";
            splats += stages[i];
        }
    }
}

inline bool apply_partition_training_budget(TrainConfig& cfg, const PartitionBudget& budget) {
    if (cfg.partition_budget == "full" || cfg.partition_schedules_effective) return false;
    const auto& part = budget.parts[cfg.partition_part];
    const auto scale = [&](int step) { return (int)partition_step(step, part.steps, budget.full_steps); };
    scale_partition_progressive(cfg, budget, part);
    for (const auto& [flag, member] : kPartitionStepSchedules) cfg.*member = scale(cfg.*member);
    if (cfg.max_steps) *cfg.max_steps = scale(*cfg.max_steps);
    float& split_warmup = cfg.long_axis_split_opacity_k[2];
    if (split_warmup > 0)
        split_warmup = (float)std::max(1.0, std::round((double)split_warmup * part.steps / budget.full_steps));
    cfg.num_iterations = part.steps;
    cfg.cap_max = part.cap;
    cfg.partition_schedules_effective = true;
    return true;
}

}  // namespace spirula
