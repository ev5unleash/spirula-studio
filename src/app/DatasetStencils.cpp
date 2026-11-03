// DatasetStencils.cpp -- see DatasetStencils.h.

#include "app/DatasetStencils.h"

#include "app/FrameMaskSvg.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>
#include <set>

namespace fs = std::filesystem;

namespace app {

namespace {

// Whether any file `write_stencil_set` would make for `stem` is there already.
bool stem_taken(const fs::path& dir, const std::string& stem, const MaskSet& set) {
    std::error_code ec;
    if (!set.per_camera()) return fs::exists(dir / (stem + ".svg"), ec);
    for (const auto& [camera, shapes] : set.cameras)
        if (fs::exists(dir / (stem + "-" + name_file_stem(camera) + ".svg"), ec)) return true;
    return false;
}

}  // namespace

std::string name_file_stem(const std::string& name) {
    std::string out;
    bool dash = false;
    for (unsigned char ch : name) {
        if (std::isalnum(ch)) {
            out += (char)std::tolower(ch);
            dash = false;
        } else if (ch >= 0x80) {
            // Keep non-ASCII bytes: a Japanese or Russian name is a good file
            // name on every platform this runs on, and transliterating it
            // produces a name its author cannot find.
            out += (char)ch;
            dash = false;
        } else if (!dash && !out.empty()) {
            out += '-';
            dash = true;
        }
    }
    while (!out.empty() && out.back() == '-') out.pop_back();
    if (out.empty()) out = "preset";
    return out;
}

std::vector<StencilPreset> list_stencil_sets(const std::string& dir) {
    std::vector<StencilPreset> out;
    std::map<std::string, size_t> by_title;
    std::vector<fs::path> files;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && it->path().extension() == ".svg") files.push_back(it->path());
    std::sort(files.begin(), files.end());
    for (const fs::path& f : files) {
        std::vector<MaskShape> shapes;
        std::string title, camera, err;
        if (!load_mask_svg(f.string(), shapes, title, err, &camera)) continue;
        const std::string name = title.empty() ? f.stem().string() : title;
        if (camera.empty()) {
            out.push_back({name, f.string(), {}});
            continue;
        }
        const auto [it, fresh] = by_title.emplace(name, out.size());
        if (fresh) out.push_back({name, f.string(), {}});
        out[it->second].cameras.push_back(camera);
    }
    for (StencilPreset& p : out) std::sort(p.cameras.begin(), p.cameras.end());
    std::sort(out.begin(), out.end(), [](const StencilPreset& a, const StencilPreset& b) {
        return a.name != b.name ? a.name < b.name : a.cameras.size() < b.cameras.size();
    });
    return out;
}

bool write_stencil_set(const std::string& dir_in, const std::string& stem, const MaskSet& set,
                       const std::string& title, std::vector<std::string>& written,
                       std::string& error) {
    const fs::path dir(dir_in);
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (!set.per_camera()) {
        const fs::path f = dir / (stem + ".svg");
        if (!save_mask_svg(f.string(), set.shapes, title, error)) return false;
        written.push_back(f.string());
        return true;
    }
    for (const auto& [camera, shapes] : set.cameras) {
        if (shapes.empty()) continue;
        const fs::path f = dir / (stem + "-" + name_file_stem(camera) + ".svg");
        if (!save_mask_svg(f.string(), shapes, title, error, camera)) return false;
        written.push_back(f.string());
    }
    return true;
}

std::vector<std::string> save_dataset_stencils(
    const std::string& workspace, const std::vector<std::pair<std::string, MaskSet>>& inputs,
    std::string& error) {
    std::vector<std::string> written;
    const fs::path dir = fs::path(workspace) / kDatasetStencilDir;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->path().extension() == ".svg") fs::remove(it->path(), ec);
    const std::string dataset = fs::path(workspace).filename().string();
    std::set<std::string> used;
    for (const auto& [input, set] : inputs) {
        if (set.empty()) continue;
        // The input's own name; a folder called images/ says little, so its parent's too.
        fs::path in = fs::path(input);
        if (!in.has_filename()) in = in.parent_path();
        std::string stem = in.stem().string();
        if (stem == "images" && in.has_parent_path()) stem = in.parent_path().filename().string() + "-" + stem;
        const std::string base = name_file_stem(stem);
        std::string title = dataset + " - " + in.filename().string();
        std::string file = base;
        // Two inputs of one name get two stems, and two titles, or their
        // camera files would load back as one set.
        for (int k = 2; used.count(file) || stem_taken(dir, file, set); k++) {
            file = base + "-" + std::to_string(k);
            title = dataset + " - " + in.filename().string() + " (" + std::to_string(k) + ")";
        }
        used.insert(file);
        if (!write_stencil_set(dir.string(), file, set, title, written, error)) return written;
    }
    return written;
}

std::vector<StencilPreset> list_dataset_stencils(const std::string& workspace) {
    if (workspace.empty()) return {};
    return list_stencil_sets((fs::path(workspace) / kDatasetStencilDir).string());
}

}  // namespace app
