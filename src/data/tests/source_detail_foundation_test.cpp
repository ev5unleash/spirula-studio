#include "data/DatasetParser.h"
#include "core/CameraModel.h"
#include "checkpoint/DatasetIdentity.h"
#include "app/EvalMetrics.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace fs = std::filesystem;
namespace {
void require(bool value, const char* what) { if (!value) throw std::runtime_error(what); }
template<class F> void rejects(F f, const char* what) {
    try { f(); } catch (const std::runtime_error&) { return; }
    throw std::runtime_error(what);
}

void fixture(const fs::path& root) {
    fs::create_directories(root / "sparse/0");
    std::ofstream(root / "sparse/0/cameras.txt") <<
        "17 PINHOLE 192 160 150 150 96 80\n18 PINHOLE 192 160 152 152 96 80\n";
    std::ofstream(root / "sparse/0/images.txt") <<
        "1 1 0 0 0 0 0 5 17 root.png\n\n"
        "2 1 0 0 0 1 0 5 18 soft/a.png\n\n"
        "3 1 0 0 0 2 0 5 18 soft/b.png\n\n";
    std::ofstream(root / "sparse/0/points3D.txt") << "1 1 2 3 255 0 0 0\n";
}

void identities_and_selection(const fs::path& root) {
    fixture(root);
    DatasetParserConfig cfg;
    cfg.require_image_files = false;
    cfg.center_mode = "point-mean";
    const auto all = parse_colmap_dataset(root.string(), cfg);
    require(all.image_keys == std::vector<std::string>{"root.png", "soft/a.png", "soft/b.png"},
            "COLMAP lost relative ordered image keys");
    require(all.camera_ids == std::vector<int32_t>{17,18,18}, "COLMAP lost original calibration ids");
    require(all.source_groups == std::vector<std::string>{"","soft","soft"}, "source group is not first path component");
    const auto list = root / "heldout.txt";
    std::ofstream(list) << "# exact keys\nsoft/a.png\nsoft/b.png\n";
    cfg.eval_mode = "list"; cfg.eval_list = list.string();
    const auto train = parse_colmap_dataset(root.string(), cfg);
    cfg.split = "eval";
    const auto eval = parse_colmap_dataset(root.string(), cfg);
    require(train.image_keys == std::vector<std::string>{"root.png"} &&
            eval.image_keys == std::vector<std::string>{"soft/a.png", "soft/b.png"}, "holdout list did not select exact keys");
    for (const auto* part : {&train, &eval}) {
        require(part->center == all.center && part->train_frame_scale == all.train_frame_scale &&
            part->train_to_normalized == all.train_to_normalized && part->points.xyz == all.points.xyz &&
            part->points.rgb == all.points.rgb, "holdout changed canonical normalization or seed cloud");
    }
    std::ofstream(list) << "soft/a.png\nsoft/a.png\n";
    rejects([&]{parse_colmap_dataset(root.string(), cfg);}, "duplicate holdout key accepted");
    std::ofstream(list) << "unknown.png\n";
    rejects([&]{parse_colmap_dataset(root.string(), cfg);}, "unknown holdout key accepted");
    std::ofstream(root / "transforms.json") << R"({"camera_model":"PINHOLE","w":192,"h":160,
        "fl_x":150,"fl_y":150,"cx":96,"cy":80,"frames":[
        {"file_path":"images/root.png","transform_matrix":[[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]},
        {"file_path":"images/soft/a.png","transform_matrix":[[1,0,0,1],[0,1,0,0],[0,0,1,0],[0,0,0,1]]}]})";
    cfg.eval_mode = "all"; cfg.split = "train";
    cfg.center_mode = "none";
    const auto ns = parse_nerfstudio_dataset(root.string(), cfg);
    require(ns.image_keys == std::vector<std::string>{"root.png", "soft/a.png"} &&
        ns.camera_ids == std::vector<int32_t>{-1,-1} && ns.source_groups == std::vector<std::string>{"","soft"},
        "Nerfstudio physical identity defaults differ from contract");

    auto post = bake_post_split(all, false, false);
    const auto identity = ckpt::dataset_identity(all, post);
    const auto state = json_parse("{\"dataset_identity\":" + identity + ",\"corrections\":{}}");
    ckpt::validate_dataset_identity(state, identity, "{}");
    auto reordered = all;
    std::swap(reordered.image_keys[0], reordered.image_keys[1]);
    rejects([&]{ckpt::validate_dataset_identity(state, ckpt::dataset_identity(reordered, post), "{}");},
        "reordered physical images accepted on strict resume");
    auto calibration = all; calibration.intrins[0] += 1;
    rejects([&]{ckpt::validate_dataset_identity(state, ckpt::dataset_identity(calibration, post), "{}");},
        "changed calibration accepted on strict resume");
    auto faces = post; faces.post_faces[0] = 2;
    rejects([&]{ckpt::validate_dataset_identity(state, ckpt::dataset_identity(all, faces), "{}");},
        "changed split descriptor accepted on strict resume");
    ckpt::validate_dataset_identity(json_parse("{}"), identity, "{}");
    ckpt::validate_dataset_identity(json_parse("{}"), identity, "{\"blur\":{\"mode\":\"gaussian\"}}");
    const auto correction = json_parse(R"({"full_resume":1,"corrections":{"buffers":["eng.blur.u","eng.blur.m","eng.blur.v","eng.blur.counts","eng.blur.horizons"]}})");
    rejects([&]{ckpt::validate_correction_payloads(correction, {"eng.blur.u.npy"});}, "missing correction moments/counts accepted");
    ckpt::validate_correction_payloads(correction,
        {"eng.blur.u.npy", "eng.blur.m.npy", "eng.blur.v.npy", "eng.blur.counts.npy", "eng.blur.horizons.npy"});
    for (const char* payload : {"eng.blur.u.npy", "eng.pose.twists.npy"}) {
        rejects([&]{ckpt::validate_dataset_identity(json_parse("{}"), identity, "{}", {payload});},
            "correction-bearing archive without metadata accepted");
    }
    rejects([&]{ckpt::validate_dataset_identity(state, identity, "{\"schedule\":2}");},
        "changed correction schedule accepted");
    auto sphere = all;
    sphere.camera_models[1] = (int32_t)CameraModelType::EQUIRECTANGULAR;
    sphere.widths[1] = 320; sphere.heights[1] = 160;
    const auto split = bake_post_split(sphere, false, true);
    require(split.K_per_camera[1] > 1, "spherical fixture did not split");
    for (size_t i = 0; i < sphere.image_keys.size(); ++i)
        for (int k = 0; k < split.K_per_camera[i]; ++k)
            require(split.physical_indices[(size_t)split.post_offsets[i]+k] == (int32_t)i,
                    "virtual face lost physical-image identity");

    const auto panel = root / "panel.txt";
    std::ofstream(panel) << "root.png\nsoft/a.png rug 16 16 100 100\nsoft/a.png chair 20 20 120 120\n";
    const auto entries = spirula::read_eval_panel(panel.string(), all);
    require(entries.size() == 2 && entries[1].regions.size() == 2, "panel did not resolve trained/heldout canonical keys and regions");
    std::ofstream(panel) << "unknown.png\n";
    rejects([&]{spirula::read_eval_panel(panel.string(), all);}, "unknown panel key accepted");
    std::ofstream(panel) << "root.png roi 0 0 999 100\n";
    rejects([&]{spirula::read_eval_panel(panel.string(), all);}, "out-of-native-bounds panel region accepted");
    std::ofstream(panel) << "root.png\nroot.png\n";
    rejects([&]{spirula::read_eval_panel(panel.string(), all);}, "duplicate panel entry accepted");

    const std::array<float,16> native{1,0,0,2, 0,1,0,3, 0,0,1,4, 0,0,0,1};
    const std::array<float,16> face{0,-1,0,2, 1,0,0,3, 0,0,1,4, 0,0,0,1};
    auto refined = face; refined[3] -= .2f; refined[7] += .1f;
    const auto mapped = spirula::refined_panel_view(native.data(), face.data(), refined.data());
    require(std::abs(mapped[3]-2.1f) < 1e-6f && std::abs(mapped[7]-3.2f) < 1e-6f,
            "refined native camera did not share face's right SE3 delta");
    require(native[3] == 2 && face[3] == 2, "refined camera mapping mutated originals");
    require(spirula::refined_panel_view(native.data(), face.data(), face.data()) == native,
            "anchor fallback changed original native camera bits");
}

void outside_image_directory(const fs::path& root) {
    fs::create_directories(root);
    std::ofstream(root / "transforms.json") << R"({"camera_model":"PINHOLE","w":192,"h":160,
        "fl_x":150,"fl_y":150,"cx":96,"cy":80,"frames":[
        {"file_path":"train/a.png","transform_matrix":[[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]},
        {"file_path":"images/%2E%2E/train/a.png","transform_matrix":[[1,0,0,1],[0,1,0,0],[0,0,1,0],[0,0,0,1]]}]})";
    DatasetParserConfig cfg;
    cfg.require_image_files=false; cfg.center_mode="none"; cfg.eval_mode="all";
    const auto catalog=parse_nerfstudio_dataset(root.string(),cfg);
    const std::string parent_key="../train/a.png", escaped_key="%2E%2E/train/a.png";
    require(std::find(catalog.image_keys.begin(),catalog.image_keys.end(),parent_key)!=catalog.image_keys.end() &&
        std::find(catalog.image_keys.begin(),catalog.image_keys.end(),escaped_key)!=catalog.image_keys.end(),
        "supported Nerfstudio layout changed the image-directory identity root");
    const auto panel=root/"outside-panel.txt";
    std::ofstream(panel) << parent_key << "\n" << escaped_key << " native 0 0 192 160\n";
    const auto entries=spirula::read_eval_panel(panel.string(),catalog);
    require(entries.size()==2 && entries[0].key==parent_key && entries[1].key==escaped_key,
        "panel rejected or rewrote supported canonical parent-relative keys");
    require(spirula::eval_panel_output_key(parent_key)=="%2E%2E/train/a.png" &&
        spirula::eval_panel_output_key(escaped_key)=="%252E%252E/train/a.png" &&
        spirula::eval_panel_output_key("soft/a.png")=="soft/a.png" &&
        spirula::eval_panel_output_key("../../50%/a.png")=="%2E%2E/%2E%2E/50%25/a.png",
        "panel output encoding is not collision-free or changed ordinary layout");
    const auto frame_root=root/"eval_panel/step_3/original";
    std::set<std::string> outputs;
    for (const auto& entry : entries) {
        const auto base=frame_root/fs::path(spirula::eval_panel_output_key(entry.key));
        const auto relative=base.lexically_relative(frame_root);
        require(base.lexically_normal()==base && !relative.empty() && !relative.has_root_path() &&
            *relative.begin()!=".." && outputs.insert(base.generic_string()).second,
            "canonical panel output escaped the frame root or collided");
    }
    rejects([&]{spirula::eval_panel_output_key("../train/./a.png");}, "noncanonical output key accepted");
    rejects([&]{spirula::eval_panel_output_key("/absolute/a.png");}, "absolute output key accepted");
    rejects([&]{spirula::eval_panel_output_key("train\\a.png");}, "backslash output key accepted");
    auto invalid=catalog;
    for (const auto& bad : {std::string("../train/./a.png"),std::string("/absolute/a.png")}) {
        invalid.image_keys[0]=bad;
        std::ofstream(panel) << bad << "\n";
        rejects([&]{spirula::read_eval_panel(panel.string(),invalid);}, "noncanonical catalog panel key accepted");
    }

    // COLMAP's supported dataset-root fallback has the same parent-relative identity.
    const auto colmap=root/"colmap";
    fixture(colmap);
    fs::create_directories(colmap/"train");
    std::ofstream(colmap/"train/a.png").put('\0');
    std::ofstream(colmap/"sparse/0/images.txt") << "1 1 0 0 0 0 0 5 17 train/a.png\n\n";
    const auto fallback=parse_colmap_dataset(colmap.string(),cfg);
    require(fallback.image_keys==std::vector<std::string>{parent_key},
        "COLMAP fallback changed the image-directory identity root");
    std::ofstream(panel) << parent_key << "\n";
    require(spirula::read_eval_panel(panel.string(),fallback)[0].key==parent_key,
        "panel rejected the supported COLMAP fallback identity");
}
}

int main() {
    const fs::path root = fs::temp_directory_path() / ("ss_source_detail_" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try { identities_and_selection(root); outside_image_directory(root/"outside"); }
    catch (const std::exception& e) { fs::remove_all(root); std::fprintf(stderr,"%s\n",e.what()); return 1; }
    fs::remove_all(root);
    std::puts("source_detail_foundation_test passed");
}
