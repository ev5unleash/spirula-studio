#pragma once

#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <vector>

namespace sfm {

inline constexpr char kFeatureMagic[] = "VKFT";

inline bool hasFeatureMagic(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    char magic[sizeof kFeatureMagic - 1];
    return file.read(magic, sizeof magic) &&
           std::memcmp(magic, kFeatureMagic, sizeof magic) == 0;
}

inline bool isStoredFeature(const std::filesystem::directory_entry& entry) {
    if (entry.path().extension() != ".bin") return false;
    std::error_code ec;
    return std::filesystem::is_regular_file(entry.symlink_status(ec)) &&
           hasFeatureMagic(entry.path());
}

inline bool canWriteFeatureFile(const std::filesystem::path& path) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::file_status status = fs::symlink_status(path, ec);
    if (status.type() == fs::file_type::not_found)
        return !ec || ec == std::errc::no_such_file_or_directory;
    return fs::is_regular_file(status) && hasFeatureMagic(path);
}

inline void sweepStaleFeatures(const std::filesystem::path& dir,
                               const std::set<std::filesystem::path>& live = {}) {
    namespace fs = std::filesystem;
    std::error_code walk, ec;
    if (!fs::is_directory(fs::symlink_status(dir, ec))) return;
    std::vector<fs::path> stale;
    for (fs::recursive_directory_iterator it(dir, walk), end;
         !walk && it != end; it.increment(walk)) {
        if (!live.count(it->path()) && isStoredFeature(*it)) stale.push_back(it->path());
    }
    for (const fs::path& path : stale) fs::remove(path, ec);
    if (fs::is_empty(dir, ec)) fs::remove(dir, ec);
}

}  // namespace sfm
