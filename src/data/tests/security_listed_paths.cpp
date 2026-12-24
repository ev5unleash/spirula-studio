// A path listed inside a file is never a network or device path, and a save
// never lands outside the dataset folder. The UNC host is unresolvable.

#include "checkpoint/SplatFormats.h"
#include "data/DatasetParser.h"
#include "data/Json.h"
#include "data/LabelField.h"
#include "data/SparseEdit.h"
#include "external/miniz.h"
#include "i18n/catalog/Data.h"
#include "mesh/MeshImport.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    std::fflush(stdout);
    failures += !ok;
}

const std::string kUnc = "\\\\spirula-test.invalid\\share\\";

std::string device(const fs::path& p) {
    return "\\\\?\\" + fs::absolute(p).lexically_normal().make_preferred().string();
}

std::string full(const fs::path& p) {
    return fs::absolute(p).lexically_normal().generic_string();
}

std::string json_str(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '\\' || c == '"') out += '\\';
        out += c;
    }
    return out + "\"";
}

void write(const fs::path& p, const std::string& bytes) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << bytes;
}

template <class Fn>
void loads(const std::string& what, Fn fn) {
    try {
        fn();
        check(true, what + " loads");
    } catch (const std::exception& e) {
        check(false, what + " loads: " + e.what());
    }
}

template <class Fn>
void refused(const std::string& what, const std::string& listed, Fn fn) {
    const std::string want = spirula::i18n::format(
        spirula::i18n::msg::data::listed_path_network, {listed});
    try {
        fn();
        check(false, what + " refused: it loaded");
    } catch (const std::exception& e) {
        check(e.what() == want, what + " refused: " + e.what());
    }
}

// `write_listing(value)` puts `value` where the reader finds a path to `target`.
template <class Listing, class Read>
void reader_case(const std::string& what, const fs::path& base, const fs::path& target,
                 Listing write_listing, Read read) {
    const fs::path inside = base / "data";
    const fs::path sibling = base / "sibling" / target.filename();
    fs::create_directories(sibling.parent_path());
    fs::copy_file(target, sibling, fs::copy_options::overwrite_existing);
    const std::pair<const char*, std::string> local[] = {
        {"relative", target.lexically_relative(inside).generic_string()},
        {"sibling", sibling.lexically_relative(inside).generic_string()},
        {"absolute", full(target)}};
    for (const auto& [kind, value] : local) {
        write_listing(value);
        loads(what + " " + kind, read);
    }
    for (const std::string& value : {kUnc + target.filename().string(), device(target)}) {
        write_listing(value);
        refused(what + " " + value.substr(0, 4), value, read);
    }
}

std::string cloud() {
    return "ply\nformat ascii 1.0\nelement vertex 2\nproperty float x\nproperty float y\n"
           "property float z\nproperty uchar red\nproperty uchar green\nproperty uchar blue\n"
           "end_header\n0 0 0 1 2 3\n1 1 1 4 5 6\n";
}

std::string transforms(const std::map<std::string, std::string>& frame,
                       const std::string& ply) {
    std::string out = R"({"camera_model":"PINHOLE","w":64,"h":48,"fl_x":50,"fl_y":50,)"
                      R"("cx":32,"cy":24,"ply_file_path":)" + json_str(ply) +
                      R"(,"frames":[{"transform_matrix":[[1,0,0,0],[0,1,0,0],[0,0,1,0]])";
    for (const auto& [key, value] : frame) out += "," + json_str(key) + ":" + json_str(value);
    return out + "}]}";
}

void spellings(const fs::path&) {
    for (const char* p : {"\\\\host\\a", "//host/a", "/\\host/a", "\\/host/a", "\\\\.\\pipe",
                          "\\\\?\\C:\\a", "\\??\\C:\\a", "/??/C:/a"})
        check(dsparse::is_network_path(p), std::string("network: ") + p);
    for (const char* p : {"", "a.png", "../a", "/tmp/a", "\\a", "C:\\a", "/?/a"})
        check(!dsparse::is_network_path(p), std::string("local: ") + p);
}

void nerfstudio(const fs::path& base) {
    const fs::path data = base / "data";
    write(data / "images" / "a.png", "x");
    write(data / "aux" / "a.png", "x");
    write(data / "cloud.ply", cloud());
    DatasetParserConfig cfg;
    for (const char* key : {"file_path", "mask_path", "depth_file_path", "normal_file_path"}) {
        const bool image = std::string(key) == "file_path";
        reader_case(std::string("nerfstudio ") + key, base,
                    data / (image ? "images" : "aux") / "a.png",
                    [&](const std::string& value) {
                        std::map<std::string, std::string> frame = {{"file_path", "images/a.png"}};
                        frame[key] = value;
                        write(data / "transforms.json", transforms(frame, "cloud.ply"));
                    },
                    [&] { parse_nerfstudio_dataset(data.string(), cfg); });
    }
    reader_case("nerfstudio ply_file_path", base, data / "cloud.ply",
                [&](const std::string& value) {
                    write(data / "transforms.json",
                          transforms({{"file_path", "images/a.png"}}, value));
                },
                [&] { parse_nerfstudio_dataset(data.string(), cfg); });
}

void colmap(const fs::path& base) {
    const fs::path data = base / "data";
    write(data / "images" / "a.png", "x");
    write(data / "sparse" / "0" / "cameras.txt", "1 PINHOLE 64 48 50 50 32 24\n");
    write(data / "sparse" / "0" / "points3D.txt", "1 0 0 0 1 2 3 0.5\n");
    DatasetParserConfig cfg;
    // Names are relative to the image folder, one level below the dataset.
    const fs::path image = data / "images" / "a.png";
    const fs::path sibling = base / "sibling" / "a.png";
    write(sibling, "x");
    const auto list = [&](const std::string& name) {
        write(data / "sparse" / "0" / "images.txt", "1 1 0 0 0 0 0 5 1 " + name + "\n\n");
    };
    const auto read = [&] { parse_colmap_dataset(data.string(), cfg); };
    for (const std::string& name : {std::string("a.png"), std::string("../../sibling/a.png"),
                                    full(image)}) {
        list(name);
        loads("colmap " + name, read);
    }
    for (const std::string& name : {kUnc + "a.png", device(image)}) {
        list(name);
        refused("colmap " + name.substr(0, 4), name, read);
    }
}

void zip(const fs::path& path, const std::string& xml) {
    fs::create_directories(path.parent_path());
    fs::remove(path);
    if (!mz_zip_add_mem_to_archive_file_in_place(path.string().c_str(), "doc.xml", xml.data(),
                                                 xml.size(), nullptr, 0, MZ_BEST_SPEED))
        throw std::runtime_error("cannot write " + path.string());
}

void metashape(const fs::path& base) {
    const fs::path data = base / "data";
    write(data / "images" / "a.png", "x");
    const fs::path project = data / "scene.files" / "project.zip";
    const fs::path chunk = data / "scene.files" / "0" / "chunk.zip";
    const fs::path frame = data / "scene.files" / "0" / "0" / "frame.zip";
    const fs::path points = data / "scene.files" / "0" / "0" / "cloud" / "cloud.zip";
    const fs::path targets[] = {project, chunk, frame, points};
    const char* names[] = {"psx path", "chunk path", "frame path", "point cloud path"};
    std::string photo = "a.png";
    std::string links[4] = {"{projectname}.files/project.zip", "0/chunk.zip", "0/frame.zip",
                            "cloud/cloud.zip"};
    const auto build = [&] {
        write(data / "scene.psx", "<document path=\"" + links[0] + "\"/>");
        zip(project, "<document><chunks><chunk id=\"0\" path=\"" + links[1] +
                         "\"/></chunks></document>");
        zip(chunk,
            "<chunk><sensors><sensor id=\"0\" type=\"frame\"><resolution width=\"64\" "
            "height=\"48\"/><calibration class=\"adjusted\"><f>50</f></calibration></sensor>"
            "</sensors><cameras><camera id=\"0\" sensor_id=\"0\" label=\"a\"><transform>"
            "1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1</transform></camera></cameras><frames>"
            "<frame path=\"" + links[2] + "\"/></frames></chunk>");
        zip(frame, "<frame><cameras><camera camera_id=\"0\"><photo path=\"" + photo +
                       "\"/></camera></cameras><point_cloud path=\"" + links[3] + "\"/></frame>");
        zip(points, "<point_cloud/>");
    };
    DatasetParserConfig cfg;
    cfg.require_resolved_metashape_photo = true;
    const auto read = [&] { parse_metashape_dataset(data.string(), cfg); };
    for (int i = 0; i < 4; ++i) {
        const std::string original = links[i];
        build();
        loads(std::string("metashape ") + names[i] + " relative", read);
        const fs::path from = i == 0 ? data : targets[i - 1].parent_path();
        // The sibling link leaves its folder by name and comes back to the same archive.
        links[i] = "../" + from.filename().string() + "/" +
                   targets[i].lexically_relative(from).generic_string();
        build();
        loads(std::string("metashape ") + names[i] + " sibling", read);
        links[i] = full(targets[i]);
        build();
        loads(std::string("metashape ") + names[i] + " absolute", read);
        for (const std::string& value : {kUnc + targets[i].filename().string(),
                                         device(targets[i])}) {
            links[i] = value;
            build();
            refused(std::string("metashape ") + names[i] + " " + value.substr(0, 4), value, read);
        }
        links[i] = original;
    }
    photo = kUnc + "a.png";
    build();
    loads("metashape network photo path matched to a local image", read);
    photo = kUnc + "elsewhere.png";
    build();
    cfg.require_image_files = false;
    loads("metashape pose-only read of an unmatched network photo", [&] {
        for (const std::string& name : parse_metashape_dataset(data.string(), cfg).image_filenames)
            if (name.find("spirula-test") != std::string::npos)
                throw std::runtime_error("network path kept: " + name);
    });
}

void sog(const fs::path& base) {
    const fs::path data = base / "data";
    fs::create_directories(data);
    spirula::SplatCloud c;
    c.num = 4;
    for (int i = 0; i < 4; ++i) {
        c.means.insert(c.means.end(), {float(i), float(i % 2), 0});
        c.quats.insert(c.quats.end(), {1, 0, 0, 0});
        c.scales.insert(c.scales.end(), {-3, -3, -3});
        c.opacities.push_back(1);
        c.features_dc.insert(c.features_dc.end(), {0.1f * i, 0, 0});
    }
    spirula::SplatWriteOptions options;
    options.format = spirula::SplatFormat::Sog;
    spirula::write_splat(c, (data / "meta.json").string(), options);
    std::ifstream in(data / "meta.json", std::ios::binary);
    const std::string meta((std::istreambuf_iterator<char>(in)), {});
    in.close();
    const auto list = [&](const std::string& name) {
        std::string out = meta;
        const size_t at = out.find("\"scales.webp\"");
        out.replace(at, 13, json_str(name));
        write(data / "meta.json", out);
    };
    const auto read = [&] { spirula::read_splat((data / "meta.json").string()); };
    list("scales.webp");
    loads("sog relative", read);
    for (const std::string& name : {kUnc + "scales.webp", device(data / "scales.webp")}) {
        list(name);
        refused("sog " + name.substr(0, 4), name, read);
    }
    for (const std::string& name : {std::string("../data/scales.webp"),
                                    full(data / "scales.webp")}) {
        list(name);
        try {
            read();
            check(false, "sog " + name + " refused: it loaded");
        } catch (const std::exception& e) {
            check(std::string(e.what()).find("leaves its folder") != std::string::npos,
                  "sog outside its folder refused: " + std::string(e.what()));
        }
    }
}

// A network reference reads as nothing: no texture, or no buffer.
void mesh(const fs::path& base) {
    const fs::path data = base / "data";
    const fs::path sibling = base / "sibling";
    // 1x1 RGB PNG.
    const unsigned char png_bytes[] = {
        0x89, 'P', 'N', 'G', 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R', 0, 0, 0, 1, 0, 0,
        0, 1, 8, 2, 0, 0, 0, 0x90, 0x77, 0x53, 0xde, 0, 0, 0, 12, 'I', 'D', 'A', 'T', 8, 0xd7,
        0x63, 0xf8, 0xcf, 0xc0, 0, 0, 3, 1, 1, 0, 0x18, 0xdd, 0x8d, 0xb0, 0, 0, 0, 0, 'I', 'E',
        'N', 'D', 0xae, 0x42, 0x60, 0x82};
    const std::string png(reinterpret_cast<const char*>(png_bytes), sizeof png_bytes);
    const float tri[] = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    const std::string bin(reinterpret_cast<const char*>(tri), sizeof tri);
    for (const fs::path& dir : {data, sibling}) {
        write(dir / "tex.png", png);
        write(dir / "tri.bin", bin);
        write(dir / "m.mtl", "newmtl a\nmap_Kd tex.png\n");
    }
    const auto obj = [&](const std::string& mtl) {
        write(data / "m.obj", "mtllib " + mtl +
                                  "\nv 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\n"
                                  "f 1/1 2/2 3/3\n");
    };
    const auto gltf = [&](const std::string& buffer, const std::string& image) {
        write(data / "m.gltf",
              R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":36,"uri":)" +
                  json_str(buffer) +
                  R"(}],"bufferViews":[{"buffer":0,"byteLength":36}],"accessors":[{"bufferView":0,)"
                  R"("componentType":5126,"count":3,"type":"VEC3"}],"images":[{"uri":)" +
                  json_str(image) +
                  R"(}],"textures":[{"source":0}],"materials":[{"pbrMetallicRoughness":)"
                  R"({"baseColorTexture":{"index":0}}}],"meshes":[{"primitives":[{"attributes":)"
                  R"({"POSITION":0},"material":0}]}],"nodes":[{"mesh":0}],)"
                  R"("scenes":[{"nodes":[0]}]})");
    };
    // 1 = textured, 0 = loaded without a texture, -1 = refused.
    const auto state = [&](const char* name) {
        meshing::MeshData m;
        std::string error;
        if (!meshing::read_mesh((data / name).string(), m, error)) return -1;
        return m.texture.empty() ? 0 : 1;
    };
    const auto none_networked = [&](const char* name) {
        for (const std::string& f : meshing::mesh_referenced_files((data / name).string()))
            if (f.find("spirula-test") != std::string::npos || f.find("?") != std::string::npos)
                return false;
        return true;
    };
    for (const std::string& mtl : {std::string("m.mtl"), std::string("../sibling/m.mtl"),
                                   full(data / "m.mtl")}) {
        obj(mtl);
        check(state("m.obj") == 1, "obj mtllib " + mtl + " textured");
    }
    for (const std::string& mtl : {kUnc + "m.mtl", device(data / "m.mtl")}) {
        obj(mtl);
        check(state("m.obj") == 0 && none_networked("m.obj"),
              "obj mtllib " + mtl.substr(0, 4) + " ignored");
    }
    obj("m.mtl");
    for (const std::string& map : {kUnc + "tex.png", device(data / "tex.png")}) {
        write(data / "m.mtl", "newmtl a\nmap_Kd " + map + "\n");
        check(state("m.obj") == 0 && none_networked("m.obj"),
              "mtl map_Kd " + map.substr(0, 4) + " ignored");
    }
    for (const std::string& dir : {std::string(), std::string("../sibling/"),
                                   full(data) + "/"}) {
        gltf(dir + "tri.bin", dir + "tex.png");
        check(state("m.gltf") == 1, "gltf " + dir + "uris textured");
    }
    for (const std::string& value : {kUnc + "tri.bin", device(data / "tri.bin")}) {
        gltf(value, "tex.png");
        check(state("m.gltf") == -1 && none_networked("m.gltf"),
              "gltf buffer " + value.substr(0, 4) + " refused");
    }
    for (const std::string& value : {kUnc + "tex.png", device(data / "tex.png")}) {
        gltf("tri.bin", value);
        check(state("m.gltf") == 0 && none_networked("m.gltf"),
              "gltf image " + value.substr(0, 4) + " ignored");
    }
    gltf("tri.bin", "/%3F%3F/" + full(data / "tex.png"));
    check(state("m.gltf") == 0, "gltf percent-encoded device image ignored");
}

void region(const fs::path& base) {
    const fs::path data = base / "data";
    fs::create_directories(data);
    const float xyz[] = {0, 0, 0, 1, 1, 1};
    const int32_t labels[] = {0, 1};
    spirula::LabelField::build(xyz, labels, nullptr, 2).write_file((data / "f.sslf").string());
    std::string file;
    reader_case("region label file", base, data / "f.sslf",
                [&](const std::string& value) { file = value; },
                [&] {
                    std::string error;
                    if (!spirula::region_from_json(
                            json_parse(R"({"type":"label","label":0,"file":)" + json_str(file) + "}"),
                            data.string(), error))
                        throw std::runtime_error(error);
                });
}

std::map<std::string, std::string> tree(const fs::path& root) {
    std::map<std::string, std::string> out;
    for (const auto& entry : fs::recursive_directory_iterator(root)) {
        std::string bytes;
        if (entry.is_regular_file()) {
            std::ifstream in(entry.path(), std::ios::binary);
            bytes.assign(std::istreambuf_iterator<char>(in), {});
        }
        out[entry.path().lexically_relative(root).generic_string()] = bytes;
    }
    return out;
}

void save(const fs::path& base) {
    const fs::path data = base / "data";
    write(data / "images" / "a.png", "x");
    const auto setup = [&](const std::string& ply) {
        write(data / "transforms.json", transforms({{"file_path", "images/a.png"}}, ply));
    };
    spirula::SparseKeep keep;
    keep.points = {1, 0};
    const fs::path outside = base / "out.ply";
    write(outside, cloud());
    for (const std::string& ply : {std::string("../out.ply"), full(outside)}) {
        setup(ply);
        loads("save case " + ply, [&] { parse_nerfstudio_dataset(data.string(), {}); });
        const auto before = tree(base);
        const std::string want = spirula::i18n::format(
            spirula::i18n::msg::data::save_outside_dataset, {ply});
        try {
            spirula::sparse_write_filtered(data.string(), keep);
            check(false, "save to " + ply + " refused: it saved");
        } catch (const std::exception& e) {
            check(e.what() == want, "save to " + ply + " refused: " + e.what());
        }
        check(tree(base) == before, "save to " + ply + " left every file as it was");
    }
    write(data / "cloud.ply", cloud());
    setup("cloud.ply");
    loads("save inside the dataset", [&] { spirula::sparse_write_filtered(data.string(), keep); });
    check(read_ply_points((data / "cloud.ply").string()).num() == 1, "inside save wrote one point");
}

}  // namespace

int main() {
    const fs::path scratch = fs::temp_directory_path() /
        ("spirula-listed-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const std::pair<const char*, void (*)(const fs::path&)> cases[] = {
        {"spellings", spellings}, {"nerfstudio", nerfstudio}, {"colmap", colmap}, {"metashape", metashape},
        {"sog", sog},               {"mesh", mesh},     {"region", region},
        {"save", save}};
    for (const auto& [name, run] : cases) {
        try {
            run(scratch / name);
        } catch (const std::exception& e) {
            check(false, std::string(name) + " setup: " + e.what());
        }
    }
    std::error_code ec;
    fs::remove_all(scratch, ec);
    std::printf("%d failure(s)\n", failures);
    return failures != 0;
}
