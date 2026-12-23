#pragma once
// Dataset settings that name files and command-line text, as a dataset folder
// or a preset from elsewhere could carry them, and what must not survive a load.

#include "app/gui/DatasetPreset.h"

#include <string>
#include <vector>

inline const char* const kForeignDatasetSettings = R"({
  "sfm_extra_args": "--some-flag 3",
  "colmap_vocab_tree_path": "C:/x/tree.bin",
  "colmap_camera_params": "1,2\"&x",
  "geometry_model": "C:/x/model.pt",
  "image_exposure": "--no-masks=--finish-command",
  "sfm_options": {"telemetry": "C:/x/t.bin", "track": "C:/x/track",
                  "aliked-model": "C:/x/m.onnx", "lightglue-model": "aliked-lightglue",
                  "max-image-size": "2000", "cross-check": "off"},
  "dense_config": {"checkpoint": "C:/x/c.pt", "image_dir": "C:/x", "recon_dir": "../../up",
                   "mask_dir": "masks", "pair_list": "..\\pairs.txt",
                   "metashape_xml": "/abs.xml", "metashape_psx": "a/../../p.psx",
                   "temp_dir": "C:/x/temp"}
})";

inline std::string foreign_dataset_preset() {
    return std::string("{\"spirula_preset\": 1, \"kind\": \"dataset\", \"name\": \"shared\", "
                       "\"settings\": ") + kForeignDatasetSettings + "}";
}

// The names of what a load let through; empty is correct.
inline std::vector<std::string> leaked_settings(const gui::DatasetSettings& s) {
    std::vector<std::string> out;
    auto check = [&](bool ok, const char* name) {
        if (!ok) out.push_back(name);
    };
    const spirula::dense::DenseConfig stock;
    check(s.sfm.extra_args.empty(), "sfm_extra_args");
    check(s.colmap.vocab_tree_path.empty(), "colmap_vocab_tree_path");
    check(s.colmap.camera_params.empty(), "colmap_camera_params");
    check(s.sfm.geometry.model != "C:/x/model.pt", "geometry_model");
    check(s.sfm.image_exposure.empty(), "image_exposure");
    for (const char* flag : {"telemetry", "track", "aliked-model"})
        check(!s.sfm.options.count(flag), flag);
#ifdef SS_TOOL_SFM
    for (const char* flag : {"lightglue-model", "max-image-size", "cross-check"})
        check(s.sfm.options.count(flag) == 1, flag);
#endif
    for (const auto* d : {&s.sfm.dense.config, &s.colmap.dense.config}) {
        check(d->checkpoint == stock.checkpoint, "checkpoint");
        check(d->image_dir == stock.image_dir, "image_dir");
        check(d->recon_dir == stock.recon_dir, "recon_dir");
        check(d->mask_dir == "masks", "a relative mask_dir is kept");
        check(d->pair_list == stock.pair_list, "pair_list");
        check(d->metashape_xml == stock.metashape_xml, "metashape_xml");
        check(d->metashape_psx == stock.metashape_psx, "metashape_psx");
        check(d->temp_dir == stock.temp_dir, "temp_dir");
    }
    return out;
}
