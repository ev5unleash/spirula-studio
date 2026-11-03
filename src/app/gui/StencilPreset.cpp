// StencilPreset.cpp -- see StencilPreset.h.

#include "app/gui/StencilPreset.h"

#include "app/FrameMaskSvg.h"
#include "app/gui/PresetFile.h"

#include <filesystem>

namespace fs = std::filesystem;

namespace gui {

std::string stencil_preset_label(const app::StencilPreset& p) {
    if (p.cameras.empty()) return p.name;
    std::string cams;
    for (const std::string& c : p.cameras) cams += (cams.empty() ? "" : ", ") + c;
    return p.name + " [" + cams + "]";
}

std::string stencil_preset_dir() {
    // The sibling of the dataset presets that name these.
    const fs::path d = fs::path(preset_dir(PresetKind::Dataset)).parent_path() / "stencil";
    std::error_code ec;
    fs::create_directories(d, ec);
    return d.string();
}

std::vector<app::StencilPreset> list_stencil_presets() {
    return app::list_stencil_sets(stencil_preset_dir());
}

bool load_stencil_preset(const std::string& name_or_path, app::MaskSet& out,
                         std::string& error) {
    std::string path;
    for (const app::StencilPreset& p : list_stencil_presets())
        if (path.empty() && p.name == name_or_path) path = p.path;
    std::error_code ec;
    if (path.empty() && fs::is_regular_file(name_or_path, ec)) path = name_or_path;
    if (path.empty()) {
        const fs::path by_file =
            fs::path(stencil_preset_dir()) / (app::name_file_stem(name_or_path) + ".svg");
        if (fs::is_regular_file(by_file, ec)) path = by_file.string();
    }
    if (path.empty()) {
        error = name_or_path;
        return false;
    }
    std::string title;
    return app::load_mask_svg_set(path, out, title, error);
}

bool save_stencil_preset(const std::string& name, const app::MaskSet& set, std::string& path,
                         std::string& error) {
    path.clear();
    const fs::path dir = stencil_preset_dir();
    std::error_code ec;
    // Every file of the old set goes, so a set drawn once per camera and saved
    // again as one list leaves no stale camera file to be read back.
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (it->path().extension() != ".svg") continue;
        std::vector<app::MaskShape> shapes;
        std::string title, err;
        if (app::load_mask_svg(it->path().string(), shapes, title, err) &&
            (title.empty() ? it->path().stem().string() : title) == name)
            fs::remove(it->path(), ec);
    }
    std::vector<std::string> written;
    if (!app::write_stencil_set(dir.string(), app::name_file_stem(name), set, name, written,
                                error))
        return false;
    if (!written.empty()) path = written.front();
    return true;
}

}  // namespace gui
