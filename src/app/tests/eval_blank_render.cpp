#include "app/gui/Subprocess.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

namespace {

void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

void write_file(const fs::path& path, std::string_view contents) {
    std::ofstream out(path, std::ios::binary);
    out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    out.close();
    require(bool(out), "Cannot write fixture file: " + path.string());
}

void set_env(const char* name, const std::string& value) {
#ifdef _WIN32
    const int status = _putenv_s(name, value.c_str());
#else
    const int status = setenv(name, value.c_str(), 1);
#endif
    require(status == 0, std::string("Cannot set ") + name);
}

void make_fixture(const fs::path& root) {
    const fs::path images = root / "dataset" / "images";
    const fs::path sparse = root / "dataset" / "sparse" / "0";
    fs::create_directories(images);
    fs::create_directories(sparse);
    write_file(sparse / "cameras.txt", "1 PINHOLE 32 32 26 26 16 16\n");
    write_file(sparse / "images.txt", "1 1 0 0 0 0 0 0 1 train.ppm\n\n"
                                      "2 1 0 0 0 0.2 0 0 1 eval-1.ppm\n\n"
                                      "3 1 0 0 0 -0.2 0 0 1 eval-2.ppm\n\n");
    write_file(sparse / "points3D.txt", "1 0 0 3 175 100 80 0\n");
    std::string image = "P6\n32 32\n255\n";
    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 32; ++x) {
            image.push_back(static_cast<char>(40 + 5 * x));
            image.push_back(static_cast<char>(40 + 5 * y));
            image.push_back(80);
        }
    }
    for (const char* name : {"train.ppm", "eval-1.ppm", "eval-2.ppm"})
        write_file(images / name, image);

    const std::string ply =
        "ply\nformat ascii 1.0\nelement vertex 1\n"
        "property float x\nproperty float y\nproperty float z\n"
        "property float f_dc_0\nproperty float f_dc_1\nproperty float f_dc_2\n"
        "property float opacity\nproperty float scale_0\nproperty float scale_1\nproperty float scale_2\n"
        "property float rot_0\nproperty float rot_1\nproperty float rot_2\nproperty float rot_3\n"
        "end_header\n0 0 3 1 0.3 0 ";
    write_file(root / "blank.ply", ply + "-100 -1 -1 -1 1 0 0 0\n");
    write_file(root / "visible.ply", ply + "4 -1 -1 -1 1 0 0 0\n");
}

struct Sample {
    int exit_code;
    std::string log;
};

Sample run(const fs::path& cli, const fs::path& root, const std::string& name,
           bool blank, bool force_host, bool save_images) {
    set_env("SS_EVAL_ON_HOST", force_host ? "1" : "0");
    const std::vector<std::string> argv{
        cli.string(), "train", "3dgs", "--lang", "en", "--cpu-threads", "1",
        "--data", (root / "dataset").string(), "--data-format", "colmap",
        "--init-ply", (root / (blank ? "blank.ply" : "visible.ply")).string(),
        "--num-iterations", "0", "--steps-per-save", "0",
        "--eval-mode", "filename", "--eval-lpips", "0", "--eval-align", "0",
        "--save-eval-images", save_images ? "1" : "0",
        "--disable-viewer", "1", "--keep-viewer-alive", "0",
        "--scene-center", "none", "--center-method", "none", "--orientation-method", "none",
        "--auto-scale-poses", "0", "--relative-scale", "1", "--background-mode", "black",
        "--sh-degree", "0", "--cap-max", "128", "--sampling-seed", "1",
        "--use-ppisp", "0", "--use-bilateral-grid", "0", "--calib-correction", "off",
        "--load-masks", "0", "--load-depths", "0", "--load-normals", "0",
        "--progressive-resolution", "0", "--cache-images", "cpu", "--cache-downscaled-images", "0",
        "--output-dir-prefix", root.string(), "--output-dir-name", name,
    };
    Sample sample{};
    std::atomic<bool> cancel{false};
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    sample.exit_code = gui::run_process(argv, root.string(), [&](const std::string& line) {
        sample.log += line;
        sample.log += '\n';
    }, cancel, [&] { cancel = std::chrono::steady_clock::now() >= deadline; });
    write_file(root / (name + ".console.log"), sample.log);
    return sample;
}

int render_count(const fs::path& out) {
    int count = 0;
    for (const auto& entry : fs::directory_iterator(out)) {
        const fs::path file = entry.path().filename();
        if (file.string().rfind("eval-render-", 0) == 0 && file.extension() == ".png") ++count;
    }
    return count;
}

bool check_blank(const fs::path& cli, const fs::path& root, const char* name,
                 bool force_host, bool save_images) {
    const Sample sample = run(cli, root, name, true, force_host, save_images);
    bool ok = true;
    auto check = [&](bool passed, const char* problem) {
        if (!passed) {
            std::fprintf(stderr, "%s: %s\n", name, problem);
            ok = false;
        }
    };
    const std::string_view log(sample.log);
    const size_t scoring = log.find("Eval scoring: ");
    const std::string_view branch = force_host ? "Eval scoring: host (SS_EVAL_ON_HOST)."
        : "Eval scoring: device (scratch fits in GPU memory).";
    if (sample.exit_code != 1) std::fprintf(stderr, "%s: exit %d\n", name, sample.exit_code);
    check(sample.exit_code == 1, "blank eval must exit 1");
    check(scoring != log.npos && log.substr(scoring, branch.size()) == branch &&
          log.find("Eval scoring: ", scoring + branch.size()) == log.npos,
          "expected one scoring branch line");
    check(log.find("Eval view 1: the render is a single color, but the reference is not.") != log.npos,
          "missing first-view blank diagnostic");
    check(log.find("Eval view 1: re-render is still invalid.") != log.npos,
          "missing persistent invalid re-render diagnostic");
    constexpr std::string_view view = "Eval view ";
    for (size_t at = log.find(view); at != log.npos; at = log.find(view, at + view.size()))
        check(log.substr(at + view.size(), 2) == "1:", "reported a view other than view 1");
    const fs::path out = root / name;
    check(fs::is_directory(out), "missing run directory");
    check(!fs::exists(out / "metrics.json"), "blank eval published metrics.json");
    if (fs::is_directory(out)) check(render_count(out) == 0, "blank eval wrote a render PNG");
    if (!ok) std::fprintf(stderr, "%s", sample.log.c_str());
    else std::printf("%s: exit 1, view 1 only, no metrics or render PNG\n", name);
    return ok;
}

bool check_visible(const fs::path& cli, const fs::path& root) {
    const Sample sample = run(cli, root, "visible", false, false, true);
    const fs::path out = root / "visible";
    const fs::path metrics = out / "metrics.json";
    if (sample.exit_code == 0 && fs::is_regular_file(metrics) && fs::file_size(metrics) > 0 &&
        render_count(out) == 2) {
        std::puts("visible: exit 0, metrics and both render PNGs published");
        return true;
    }
    std::fprintf(stderr, "visible: expected exit 0, metrics and both render PNGs; exit %d\n%s",
                 sample.exit_code, sample.log.c_str());
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    const bool valid_only = argc == 4 && std::string_view(argv[2]) == "--valid";
    if (argc != 2 && !valid_only) {
        std::fprintf(stderr, "Usage: eval_blank_render <spirula> [--valid <new-scratch-directory>]\n");
        return 2;
    }
    fs::path root;
    bool created = false;
    bool ok = true;
    try {
        const fs::path cli = fs::absolute(argv[1]);
        root = valid_only ? fs::absolute(argv[3]) : fs::temp_directory_path() /
            ("ss-eval-blank-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        created = fs::create_directory(root);
        require(created, "Scratch directory must not exist: " + root.string());
        set_env("APPDATA", (root / "config").string());
        set_env("LOCALAPPDATA", (root / "cache").string());
        set_env("XDG_CONFIG_HOME", (root / "config").string());
        set_env("XDG_CACHE_HOME", (root / "cache").string());
        make_fixture(root);
        if (!valid_only) {
            ok &= check_blank(cli, root, "host-images", true, true);
            ok &= check_blank(cli, root, "device-metrics", false, false);
            ok &= check_blank(cli, root, "device-images", false, true);
        }
        ok &= check_visible(cli, root);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        ok = false;
    }
    if (created && valid_only) std::printf("Capture: %s\n", root.string().c_str());
    if (created && !valid_only) {
        std::error_code error;
        fs::remove_all(root, error);
        if (error) {
            std::fprintf(stderr, "Cannot remove %s: %s\n", root.string().c_str(), error.message().c_str());
            ok = false;
        }
    }
    return ok ? 0 : 1;
}
