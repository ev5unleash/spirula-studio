#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

#include "core/BufferedFile.h"

namespace sfm {

inline constexpr char kFeatureMagic[] = "VKFT";

inline bool hasFeatureMagic(const std::filesystem::path& path, bool strict = false) {
    std::ifstream file(path, std::ios::binary);
    char magic[sizeof kFeatureMagic - 1];
    file.read(magic, sizeof magic);
    if (strict && (!file.is_open() || file.bad()))
        throw std::filesystem::filesystem_error("read feature header", path,
                                                 std::make_error_code(std::errc::io_error));
    return file && std::memcmp(magic, kFeatureMagic, sizeof magic) == 0;
}

inline constexpr uint64_t kFnvBasis = 1469598103934665603ull;

inline uint64_t fnv1a(uint64_t h, const void* data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        h ^= static_cast<const unsigned char*>(data)[i];
        h *= 1099511628211ull;
    }
    return h;
}

// The image or mask a v7 feature file was made from; all zero is none.
struct FileStamp {
    uint64_t size = 0;
    int64_t mtime = 0;
    uint64_t hash = 0;
    bool present() const { return size || mtime || hash; }
};

// v7 ends with the image's stamp and then the mask's.
inline constexpr size_t kStampBytes = 2 * sizeof(FileStamp);

inline bool statFile(const std::filesystem::path& path, FileStamp& out) {
    std::error_code se, te;
    out.size = (uint64_t)std::filesystem::file_size(path, se);
    out.mtime = (int64_t)std::filesystem::last_write_time(path, te).time_since_epoch().count();
    return !se && !te;
}

inline bool hashFile(const std::filesystem::path& path, uint64_t size, uint64_t& hash) {
    static thread_local std::vector<char> buffer;
    const size_t want = (size_t)std::clamp<uint64_t>(size, 1, spirula::kFileBufferBytes);
    if (buffer.size() < want) buffer.resize(want);
    std::ifstream file(path, std::ios::binary);
    hash = kFnvBasis;
    uint64_t done = 0;
    while (file) {
        file.read(buffer.data(), (std::streamsize)buffer.size());
        hash = fnv1a(hash, buffer.data(), (size_t)file.gcount());
        done += (uint64_t)file.gcount();
    }
    return file.eof() && done == size;
}

// None if the file cannot be read, or is no longer what `before` saw.
inline FileStamp stampFile(const std::filesystem::path& path, const FileStamp& before) {
    FileStamp now;
    if (!statFile(path, now) || now.size != before.size || now.mtime != before.mtime ||
        !hashFile(path, now.size, now.hash))
        return {};
    return now;
}

inline FileStamp stampFile(const std::filesystem::path& path) {
    FileStamp before;
    return statFile(path, before) ? stampFile(path, before) : FileStamp{};
}

// Same size, and the same date or else the same bytes.
inline bool sameFile(const FileStamp& recorded, const std::filesystem::path& path) {
    FileStamp now;
    if (!recorded.present() || !statFile(path, now) || now.size != recorded.size) return false;
    return now.mtime == recorded.mtime ||
           (hashFile(path, now.size, now.hash) && now.hash == recorded.hash);
}

inline bool isStampedFeature(std::istream& file) {
    char magic[sizeof kFeatureMagic - 1];
    uint32_t version = 0;
    file.read(magic, sizeof magic);
    file.read(reinterpret_cast<char*>(&version), sizeof version);
    return file && std::memcmp(magic, kFeatureMagic, sizeof magic) == 0 && version >= 7;
}

// Whether a v7 file was made from `image` and `mask` ("" is none) as they are
// now. No answer for an older file, which records neither.
inline std::optional<bool> featureStampCurrent(const std::filesystem::path& feature,
                                               const std::filesystem::path& image,
                                               const std::string& mask) {
    std::ifstream file(feature, std::ios::binary);
    if (!isStampedFeature(file)) return std::nullopt;
    FileStamp recorded[2];
    file.seekg(-(std::streamoff)kStampBytes, std::ios::end);
    file.read(reinterpret_cast<char*>(recorded), sizeof recorded);
    if (!file || !sameFile(recorded[0], image)) return false;
    return mask.empty() ? !recorded[1].present() : sameFile(recorded[1], mask);
}

// Records `image` and `mask` as they are now in a v7 file; false for any other.
inline bool restampFeature(const std::filesystem::path& feature,
                           const std::filesystem::path& image, const std::string& mask) {
    std::fstream file(feature, std::ios::binary | std::ios::in | std::ios::out);
    if (!isStampedFeature(file)) return false;
    const FileStamp stamps[2] = {stampFile(image), mask.empty() ? FileStamp{} : stampFile(mask)};
    file.seekp(-(std::streamoff)kStampBytes, std::ios::end);
    file.write(reinterpret_cast<const char*>(stamps), sizeof stamps);
    file.close();
    return !file.fail();
}

// The feature file of each image, both relative: <stem>.bin, or <name.ext>.bin
// for all images whose stems differ at most in case.
inline std::vector<std::filesystem::path> featureFileNames(
    const std::vector<std::filesystem::path>& images) {
    using Char = std::filesystem::path::value_type;
    const auto key = [](const std::filesystem::path& p) {
        auto s = p.native();
        for (Char& c : s) c = (Char)std::towlower((std::wint_t)(std::make_unsigned_t<Char>)c);
        return s;
    };
    std::vector<std::filesystem::path> names = images;
    std::map<std::filesystem::path::string_type, int> uses;
    for (auto& p : names) uses[key(p.replace_extension())]++;
    // A full name can in turn be another image's stem, so repeat until none is.
    std::set<std::filesystem::path::string_type> taken;
    std::vector<char> full(images.size());
    for (bool more = true; more;) {
        more = false;
        for (size_t i = 0; i < images.size(); i++) {
            const auto stem = key(names[i]);
            if (full[i] || (uses[stem] < 2 && !taken.count(stem))) continue;
            names[i] = images[i];
            full[i] = 1;
            taken.insert(key(images[i]));
            more = true;
        }
    }
    for (auto& p : names) p += ".bin";
    return names;
}

inline bool isStoredFeature(const std::filesystem::directory_entry& entry, bool strict = false) {
    if (entry.path().extension() != ".bin") return false;
    std::error_code ec;
    const auto status = strict ? entry.symlink_status() : entry.symlink_status(ec);
    return std::filesystem::is_regular_file(status) && hasFeatureMagic(entry.path(), strict);
}

inline bool canWriteFeatureFile(const std::filesystem::path& path) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::file_status status = fs::symlink_status(path, ec);
    if (status.type() == fs::file_type::not_found)
        return !ec || ec == std::errc::no_such_file_or_directory;
    return fs::is_regular_file(status) && hasFeatureMagic(path);
}

inline bool isFeatureDirectoryLink(std::filesystem::file_status status) {
    namespace fs = std::filesystem;
#ifdef _MSVC_STL_VERSION
    if (status.type() == fs::file_type::junction) return true;
#endif
    return fs::is_symlink(status);
}

inline void sweepStaleFeatures(const std::filesystem::path& dir,
                               const std::set<std::filesystem::path>& live = {}) {
    namespace fs = std::filesystem;
    if (!fs::exists(dir)) return;
    std::vector<fs::path> stale;
    for (const auto& entry : fs::recursive_directory_iterator(dir)) {
        if (!live.count(entry.path()) && isStoredFeature(entry, true))
            stale.push_back(entry.path());
    }
    for (const fs::path& path : stale) fs::remove(path);
}

inline void clearWorkspaceFeatures(const std::filesystem::path& dir) {
    namespace fs = std::filesystem;
    if (isFeatureDirectoryLink(fs::symlink_status(dir))) {
        fs::remove(dir);
    } else {
        sweepStaleFeatures(dir);
        if (fs::is_directory(fs::symlink_status(dir)) && fs::is_empty(dir))
            fs::remove(dir);
    }
}

}  // namespace sfm
