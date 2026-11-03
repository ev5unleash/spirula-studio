#pragma once

// Drawn areas as SVG files (app/FrameMaskSvg.h): a set drawn per camera is one
// file per camera sharing a title, each naming its camera. A run keeps each
// input's set beside the dataset, so the drawing outlives the session -- or
// the scheduled worker -- that drew it. The fitted fisheye border is never in
// one. User presets of the same format live in gui/StencilPreset.h.

#include "app/FrameMask.h"

#include <string>
#include <utility>
#include <vector>

namespace app {

// A name as a file stem: lower-case letters and digits, other ASCII runs as
// one '-', non-ASCII bytes kept; "preset" when nothing is left.
std::string name_file_stem(const std::string& name);

struct StencilPreset {
    std::string name;
    std::string path;                   // its file, or one of a per-camera set's
    std::vector<std::string> cameras;   // a per-camera set's, sorted
};

// Every set in `dir`: a file naming no camera on its own, and the files
// naming one grouped by title.
std::vector<StencilPreset> list_stencil_sets(const std::string& dir);
// `set` into `dir` as <stem>.svg, or <stem>-<camera>.svg per camera with
// shapes, all titled `title`. Appends the files written.
bool write_stencil_set(const std::string& dir, const std::string& stem, const MaskSet& set,
                       const std::string& title, std::vector<std::string>& written,
                       std::string& error);

inline constexpr const char* kDatasetStencilDir = "frame_stencil";
// (input path, what it draws) per input: <input>.svg, or <input>-<camera>.svg
// for each camera of a per-camera set. The folder is rewritten, so it holds
// exactly what this run drew. Returns the files written; nothing drawn, none.
std::vector<std::string> save_dataset_stencils(
    const std::string& workspace, const std::vector<std::pair<std::string, MaskSet>>& inputs,
    std::string& error);
std::vector<StencilPreset> list_dataset_stencils(const std::string& workspace);

}  // namespace app
