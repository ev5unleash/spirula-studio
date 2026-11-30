#include "app/TrainerCore.h"
#include "config/TrainConfigJson.h"

#include <cstdio>
#include <string>

static int failures = 0;

static void check(bool ok, const char* what) {
    if (ok) return;
    std::fprintf(stderr, "FAIL: %s\n", what);
    ++failures;
}

static void presets() {
    check(spirula::train_config_error(TrainConfig{}).empty(), "default config is valid");
    for (const auto& preset : kTrainPresets) {
        TrainConfig cfg;
        check(train_apply_preset(cfg, preset.name), "built-in preset exists");
        check(spirula::train_config_error(cfg).empty(), preset.name);
    }
}

static void saved_config() {
    TrainConfig cfg;
    train_config_from_json(json_parse(R"({
        "use_bvh": false,
        "use_camera_optimizer": false,
        "deblur_training_images": false,
        "optimizer_offload": "",
        "train_frame": "points",
        "cache_images": "cpu",
        "num_iterations": 1234
    })"), cfg);
    check(spirula::train_config_error(cfg).empty(), "old config still loads");
    check(cfg.cache_images == "cpu" && cfg.num_iterations == 1234,
          "supported settings survive loading an old config");
    for (const auto& [key, value] : train_config_json_pairs(cfg)) {
        const std::string name = key;
        check(name != "use_bvh" && name != "use_camera_optimizer" &&
              name != "deblur_training_images" && name != "optimizer_offload" &&
              name != "train_frame", "retired fields are absent from saved configs");
    }

    train_config_from_json(json_parse(R"({"cache_images": "gpu"})"), cfg);
    const std::string error = spirula::train_config_error(cfg);
    check(error.find("--cache-images") != std::string::npos &&
          error.find("gpu") != std::string::npos,
          "GPU cache in a saved config is rejected with the flag and value");
    cfg.cache_images = "disk";
    check(spirula::train_config_error(cfg).empty(), "disk cache is valid");
    cfg.primitive = "unknown";
    check(!spirula::train_config_error(cfg).empty(), "unknown saved primitive is rejected");
    cfg.primitive = "3dgs";
    cfg.quantization_level = 2;
    check(!spirula::train_config_error(cfg).empty(), "quantization validation is preserved");
}

static void correction_and_panel_config() {
    TrainConfig cfg;
    check(cfg.observation_blur == "off" && cfg.pose_refinement == "off" &&
          cfg.observation_blur_max_sigma == 8 && cfg.eval_camera_frame == "original",
          "corrections default off and fixed panel defaults to original");
    cfg.eval_mode = "list";
    check(!spirula::train_config_error(cfg).empty(), "list holdout requires an explicit key file");
    cfg.eval_list = "heldout.txt";
    cfg.eval_panel = "panel.txt";
    check(spirula::train_config_error(cfg).empty(), "key-list holdout and panel rows are accepted");
    cfg.eval_camera_frame = "refined";
    check(!spirula::train_config_error(cfg).empty(), "refined panel without P2 must fail");
    cfg.pose_refinement = "image";
    check(spirula::train_config_error(cfg).empty(), "refined panel with P2 is accepted");
    cfg.eval_camera_frame = "both";
    cfg.pose_refinement = "source_rigid";
    check(spirula::train_config_error(cfg).empty(), "both panel frames with source-rigid P2 are accepted");
    cfg.observation_blur = "anisotropic";
    check(!spirula::train_config_error(cfg).empty(), "unsupported observation model is rejected");
    cfg.observation_blur = "gaussian";
    cfg.eval_camera_frame = "unknown";
    check(!spirula::train_config_error(cfg).empty(), "unknown panel camera frame is rejected");
}

int main() {
    presets();
    saved_config();
    correction_and_panel_config();
    if (failures) return 1;
    std::puts("train_config_test: OK");
    return 0;
}
