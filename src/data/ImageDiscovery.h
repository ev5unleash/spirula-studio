#pragma once

#include <algorithm>
#include <filesystem>
#include <string_view>

namespace image_discovery {

inline constexpr const char* kProgressiveCache = ".spirula-progressive";

inline bool generated_cache(const std::filesystem::path& path) {
    for (const auto& part : path)
        if (part == kProgressiveCache) return true;
    return false;
}

inline bool skip_cache(std::filesystem::recursive_directory_iterator& it) {
    if (!generated_cache(it->path())) return false;
    it.disable_recursion_pending();
    return true;
}

inline bool is_hidden(const std::filesystem::path& path) {
    const auto name = path.filename().native();
    return !name.empty() && name[0] == '.' &&
           !(name.size() == 1 || (name.size() == 2 && name[1] == '.'));
}

inline bool skip_hidden(std::filesystem::recursive_directory_iterator& it) {
    if (!is_hidden(it->path())) return false;
    it.disable_recursion_pending();
    return true;
}

inline constexpr std::string_view kCombinedMasks = "masks_combined";

// `base`, or `base`_<n>.
template <class Char>
inline bool numbered_name(std::basic_string_view<Char> name, std::string_view base) {
    if (name.size() < base.size() || !std::equal(base.begin(), base.end(), name.begin()))
        return false;
    name.remove_prefix(base.size());
    return name.empty() || (name.size() > 1 && name.front() == '_' &&
        std::all_of(name.begin() + 1, name.end(), [](Char c) { return c >= '0' && c <= '9'; }));
}

inline bool combined_masks_name(std::string_view name) {
    return numbered_name(name, kCombinedMasks);
}

inline bool combined_masks_path(const std::filesystem::path& path) {
    return numbered_name(std::basic_string_view<std::filesystem::path::value_type>(
        path.filename().native()), kCombinedMasks);
}

// A folder an earlier result was moved to (core/SetAside.h).
inline bool previous_result_path(const std::filesystem::path& path) {
    const auto file = path.filename();
    const std::basic_string_view<std::filesystem::path::value_type> name(file.native());
    for (const char* base : {"images_previous", "masks_previous", "depths_previous",
                             "normals_previous", "models_previous"})
        if (numbered_name(name, base)) return true;
    return false;
}

inline bool skip_ignored(std::filesystem::recursive_directory_iterator& it) {
    if (skip_cache(it) || skip_hidden(it)) return true;
    const auto name = it->path().filename();
    if (name != "masks" && !combined_masks_path(name) && !previous_result_path(name)) return false;
    it.disable_recursion_pending();
    return true;
}

template <class IsImage>
bool holds_images_outside(const std::filesystem::path& root,
                          const std::filesystem::path& nested, IsImage is_image) {
    namespace fs = std::filesystem;
    std::error_code walk, ec;
    for (fs::recursive_directory_iterator it(root, fs::directory_options::follow_directory_symlink, walk), end;
         !walk && it != end; it.increment(walk)) {
        if (skip_ignored(it)) continue;
        if (it->is_directory(ec)) {
            if (fs::equivalent(it->path(), nested, ec)) it.disable_recursion_pending();
            continue;
        }
        if (it->is_regular_file(ec) && is_image(it->path())) return true;
    }
    return false;
}

}  // namespace image_discovery
