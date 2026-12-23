#pragma once

#include "config/TrainConfigJson.h"
#include "core/Sha256.h"
#include "data/DatasetParser.h"
#include "data/JsonWrite.h"

#include <string_view>

namespace spirula {

inline std::string training_calibration_key(const TrainConfig& config, const ParsedDataset& data) {
    JsonWriter settings(false);
    settings.object();
    for (const auto& [key, value] : train_config_json_pairs(config)) {
        const std::string_view name(key);
        if (name == "data" || name == "partition" || name == "partition_part" || name == "partition_budget" ||
            name == "cap_max" || name == "cache_images" ||
            name == "output_dir_prefix" || name == "output_dir_name" || name == "finish_command" ||
            name == "log_performance" || name == "disable_viewer" || name == "viewer_port" ||
            name == "viewer_host" ||
            name == "keep_viewer_alive" || name == "eval_align" || name == "eval_lpips" ||
            name == "save_eval_images" || name == "lpips_checkpoints") continue;
        settings.field_raw(key, value);
    }
    const auto encoded = settings.end().str();
    Sha256 sha;
    sha.update(reinterpret_cast<const uint8_t*>(encoded.data()), encoded.size());
    const uint8_t separator = 0;
    for (const auto& path : data.image_filenames) {
        sha.update(reinterpret_cast<const uint8_t*>(path.data()), path.size());
        sha.update(&separator, 1);
    }
    const auto add = [&](const auto& values) {
        if (!values.empty())
            sha.update(reinterpret_cast<const uint8_t*>(values.data()), values.size() * sizeof(values[0]));
    };
    add(data.c2w);
    add(data.intrins);
    return sha.hex();
}

}  // namespace spirula
