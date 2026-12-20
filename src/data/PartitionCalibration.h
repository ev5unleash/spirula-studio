#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace spirula {

struct PartitionCalibration {
    std::string device_uuid, settings_hash, scene, loader_mode;
    int cap = 0, growth_steps = 0, mature_steps = 0;
    int64_t images = 0;
    double growth_seconds = 0, mature_seconds = 0;
    std::string training_settings_hash;

    void observe(int64_t splats, double seconds);
    bool usable() const;
};

std::string partition_calibration_scene(const std::vector<std::string>& names);
std::string partition_calibration_path(const std::string& bench_path);
PartitionCalibration read_partition_calibration(const std::string& path);
void write_partition_calibration(const PartitionCalibration& calibration, const std::string& path);

}  // namespace spirula
