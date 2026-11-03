#pragma once

// Saved "drawn areas" (app/DatasetStencils.h) in <config>/presets/stencil,
// listed by <title>. A dataset preset names one (DatasetSettings::frame_shapes),
// which is how a batch run gets them.

#include "app/DatasetStencils.h"

#include <string>
#include <vector>

namespace gui {

// The name, and a per-camera set's cameras after it: "Rig [cam0, cam1]".
std::string stencil_preset_label(const app::StencilPreset& p);

std::string stencil_preset_dir();
std::vector<app::StencilPreset> list_stencil_presets();

// By the name the list shows, or by a path to any .svg, with its set.
bool load_stencil_preset(const std::string& name_or_path, app::MaskSet& out,
                         std::string& error);
// Replaces every file of a saved set of the same name. `path` is the first
// file written.
bool save_stencil_preset(const std::string& name, const app::MaskSet& set, std::string& path,
                         std::string& error);

}  // namespace gui
