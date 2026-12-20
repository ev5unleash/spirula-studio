#include "data/PartitionCalibration.h"

#include "core/AtomicFile.h"
#include "core/Sha256.h"
#include "data/Json.h"
#include "data/JsonWrite.h"

#include <cmath>
#include <filesystem>
#include <limits>
#include <stdexcept>

namespace spirula {

void PartitionCalibration::observe(int64_t splats, double seconds) {
    if (!std::isfinite(seconds) || seconds <= 0) return;
    if (splats >= cap) {
        ++mature_steps;
        mature_seconds += seconds;
    } else if (mature_steps == 0) {
        ++growth_steps;
        growth_seconds += seconds;
    }
}

bool PartitionCalibration::usable() const {
    return !device_uuid.empty() && !settings_hash.empty() && !scene.empty() &&
           (loader_mode == "cpu" || loader_mode == "disk") && cap > 0 && images > 0 &&
           growth_steps >= 0 && mature_steps >= 100 &&
           std::isfinite(growth_seconds) && std::isfinite(mature_seconds) &&
           (growth_steps == 0 ? growth_seconds == 0 : growth_seconds > 0) && mature_seconds > 0;
}

std::string partition_calibration_scene(const std::vector<std::string>& names) {
    Sha256 sha;
    const uint8_t separator = 0;
    for (const auto& name : names) {
        sha.update(reinterpret_cast<const uint8_t*>(name.data()), name.size());
        sha.update(&separator, 1);
    }
    return sha.hex();
}

std::string partition_calibration_path(const std::string& bench_path) {
    auto path = std::filesystem::path(bench_path);
    return path.replace_extension(".calibration.json").string();
}

PartitionCalibration read_partition_calibration(const std::string& path) {
    const auto json = json_parse_file(path);
    if (json.get_double("version", 0) != 1)
        throw std::runtime_error(path + ": unsupported calibration format");
    const auto count = [&](const char* key) {
        const double n = json.get_double(key, -1);
        if (!(n >= 0 && n <= std::numeric_limits<int>::max()) || n != std::floor(n))
            throw std::runtime_error(path + ": invalid " + key);
        return (int)n;
    };
    const auto read_phase = [&](const char* key, int steps) {
        if (steps == 0) return 0.0;
        const double mean = json.get_double(key, -1);
        if (!(mean > 0) || !std::isfinite(mean * steps))
            throw std::runtime_error(path + ": invalid " + key);
        return mean * steps;
    };
    const auto text = [&](const char* key) {
        const JsonValue* value = json.find(key);
        return value ? value->as_string() : std::string{};
    };
    PartitionCalibration record;
    record.device_uuid = text("device_uuid");
    record.settings_hash = text("settings_hash");
    record.scene = text("scene");
    record.loader_mode = text("loader_mode");
    record.training_settings_hash = text("training_settings_hash");
    record.cap = count("cap");
    record.images = count("images");
    record.growth_steps = count("steps_to_cap");
    record.mature_steps = count("mature_steps");
    record.growth_seconds = read_phase("growth_seconds_per_step", record.growth_steps);
    record.mature_seconds = read_phase("mature_seconds_per_step", record.mature_steps);
    return record;
}

void write_partition_calibration(const PartitionCalibration& record, const std::string& path) {
    JsonWriter w;
    w.object().field("version", 1).field("device_uuid", record.device_uuid)
        .field("settings_hash", record.settings_hash).field("scene", record.scene)
        .field("training_settings_hash", record.training_settings_hash)
        .field("loader_mode", record.loader_mode).field("cap", record.cap)
        .field("images", (long long)record.images).field("steps_to_cap", record.growth_steps)
        .field("mature_steps", record.mature_steps)
        .field_raw("growth_seconds_per_step", record.growth_steps > 0
            ? json_number_exact(record.growth_seconds / record.growth_steps) : "null")
        .field_raw("mature_seconds_per_step", record.mature_steps > 0
            ? json_number_exact(record.mature_seconds / record.mature_steps) : "null").end();
    const auto text = w.str();
    if (!write_file_atomic(path, text.data(), text.size()))
        throw std::runtime_error(path + ": failed to write calibration");
}

}  // namespace spirula
