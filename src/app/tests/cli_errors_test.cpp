// The real `spirula` binary on command lines that cannot be done as written:
// each exits non-zero and leaves no file behind. argv[1] is the binary.

#include "app/gui/Subprocess.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

int g_failures = 0;
fs::path g_root;
std::string g_exe;

struct Run {
    int code = -1;
    std::string out;
};

// A run still alive after the deadline is killed, so an opened window fails.
Run run(std::vector<std::string> args) {
    args.insert(args.begin(), {g_exe, "--lang", "en"});
    Run r;
    std::atomic<bool> cancel{false};
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    r.code = gui::run_process(
        args, g_root.string(), [&](const std::string& line) { r.out += line + "\n"; }, cancel,
        [&] {
            if (std::chrono::steady_clock::now() > deadline) cancel = true;
        });
    return r;
}

void check(bool ok, const std::string& what, const Run& r) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) {
        std::printf("     exit %d\n%s\n", r.code, r.out.substr(0, 1500).c_str());
        g_failures++;
    }
}

void expect_bad_value(const std::vector<std::string>& args) {
    std::string line;
    for (const std::string& a : args) line += a + " ";
    const Run r = run(args);
    check(r.code == 2 && r.out.find("not a valid value") != std::string::npos,
          line + "exits 2", r);
}

// A 5x5 original ArUco tag on white, drawn into `img` with `cell`-pixel cells.
void draw_tag(std::vector<uint8_t>& img, int w, int id, int left, int top, int cell) {
    static const int words[4] = {0x10, 0x17, 0x09, 0x0e};
    for (int y = 0; y < 7; y++)
        for (int x = 0; x < 7; x++) {
            int value = 0;   // the black border
            if (x >= 1 && x <= 5 && y >= 1 && y <= 5)
                value = (words[(id >> (2 * (5 - y))) & 3] >> (5 - x)) & 1 ? 255 : 0;
            for (int j = 0; j < cell; j++)
                for (int i = 0; i < cell; i++)
                    img[(size_t)(top + y * cell + j) * w + left + x * cell + i] = (uint8_t)value;
        }
}

// Two pinhole photos a metre apart of three tags five metres away.
void make_tag_dataset(const fs::path& dir) {
    const int w = 400;
    fs::create_directories(dir / "images");
    fs::create_directories(dir / "sparse" / "0");
    for (int cam = 0; cam < 2; cam++) {
        const int shift = cam * 40;   // focal 200 / depth 5
        std::vector<uint8_t> img((size_t)w * w, 255);
        draw_tag(img, w, 1, 100 - shift, 80, 10);
        draw_tag(img, w, 2, 260 - shift, 80, 10);
        draw_tag(img, w, 3, 100 - shift, 240, 10);
        std::ofstream f(dir / "images" / (std::to_string(cam) + ".pgm"), std::ios::binary);
        f << "P5\n" << w << " " << w << "\n255\n";
        f.write((const char*)img.data(), (std::streamsize)img.size());
    }
    const fs::path model = dir / "sparse" / "0";
    std::ofstream(model / "cameras.txt") << "1 PINHOLE 400 400 200 200 200 200\n";
    std::ofstream(model / "images.txt") << "1 1 0 0 0 0 0 0 1 0.pgm\n\n"
                                           "2 1 0 0 0 -1 0 0 1 1.pgm\n\n";
    std::ofstream(model / "points3D.txt") << "1 0 0 5 128 128 128 0.1\n";
}

// One Gaussian, degree 0.
void make_splat(const fs::path& p) {
    std::ofstream f(p, std::ios::binary);
    f << "ply\nformat binary_little_endian 1.0\nelement vertex 1\n";
    const char* names[] = {"x", "y", "z", "f_dc_0", "f_dc_1", "f_dc_2", "opacity",
                           "scale_0", "scale_1", "scale_2", "rot_0", "rot_1", "rot_2", "rot_3"};
    for (const char* n : names) f << "property float " << n << "\n";
    f << "end_header\n";
    const float v[14] = {0, 0, 5, 0, 0, 0, 0, -3, -3, -3, 1, 0, 0, 0};
    f.write((const char*)v, sizeof v);
}

std::vector<std::string> align_args(const fs::path& dataset, const fs::path& in,
                                    const fs::path& out) {
    return {"marker", "align", dataset.string(), "--origin", "1", "--x-axis", "2",
            "--xy-plane", "3", "--dist-x", "4", "--splat", in.string(), "--out", out.string()};
}

void set_writable(const fs::path& dir, bool writable) {
    std::error_code ec;
    const auto bits = fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write;
    const auto how = writable ? fs::perm_options::add : fs::perm_options::remove;
    for (const auto& e : fs::directory_iterator(dir, ec)) fs::permissions(e.path(), bits, how, ec);
    fs::permissions(dir, bits, how, ec);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    g_exe = argv[1];
    g_root = fs::temp_directory_path() / "spirula_cli_errors_test";
    std::error_code ec;
    set_writable(g_root / "locked" / "sparse" / "0", true);
    fs::remove_all(g_root, ec);
    fs::create_directories(g_root);
#ifdef _WIN32
    _putenv_s("APPDATA", (g_root / "config").string().c_str());
    _putenv_s("LOCALAPPDATA", (g_root / "cache").string().c_str());
    _putenv_s("SS_GUI_OFFSCREEN", "1");
#else
    setenv("XDG_CONFIG_HOME", (g_root / "config").string().c_str(), 1);
    setenv("XDG_CACHE_HOME", (g_root / "cache").string().c_str(), 1);
    setenv("SS_GUI_OFFSCREEN", "1", 1);
#endif

    Run r = run({"trian"});
    check(r.code == 2 && r.out.find("unknown command 'trian'") != std::string::npos,
          "a mistyped tool name exits 2", r);

    const fs::path typo = g_root / "typo";
    r = run({"train", "--data", typo.string()});
    check(r.code > 0 && !fs::exists(typo), "train on a missing dataset creates nothing", r);
    for (const char* flag : {"--scale-decay", "--depth-unit-scale-factor",
                             "--use-long-axis-split"}) {
        r = run({"train", flag, "1"});
        check(r.code > 0 && r.out.find("unknown flag") != std::string::npos,
              std::string(flag) + " is not a flag", r);
    }

    const fs::path data = g_root / "tags";
    make_tag_dataset(data);
    for (const char* bad : {"1,5", " 1", "1x", "nan", "1e999", ""})
        expect_bad_value({"marker", "detect", data.string(), "--dist-x", bad});
    expect_bad_value({"marker", "detect", data.string(), "--threads", "99999999999"});
    expect_bad_value({"partition", "split", data.string(), "--ring", "3x"});
    expect_bad_value({"partition", "split", data.string(), "--max-images", "1e3"});
    Run range = run({"partition", "split", data.string(), "--max-images", "0"});
    check(range.code == 2 && range.out.find("0: not a valid value") != std::string::npos,
          "a value out of range is named", range);
    expect_bad_value({"partition", "merge", "p.json", "--part", "1x", "run"});
    expect_bad_value({"render", "none.json", "--fps", "1,5"});
    expect_bad_value({"render", "none.json", "--size", "640x480x"});
    expect_bad_value({"render", "none.json", "--time", "2s"});
    expect_bad_value({"geometry", "none", "--max-size", "2k"});
    expect_bad_value({"sam", "mask", "none", "--max-size", "1x"});
    expect_bad_value({"sam", "mask", "none", "--point", "1,2,3"});
    expect_bad_value({"sam", "extract", "none.mp4", "--skip", "1x"});
    expect_bad_value({"sam", "extract", "none.mp4", "--360-orient", "1,2,3x"});
    expect_bad_value({"sam", "extract", "none.mp4", "--start", "1:inf"});
    expect_bad_value({"sfm", "match", "--focal", "1,5"});
    expect_bad_value({"sfm", "ba", "--max-iters", "3x"});

    const fs::path splat = g_root / "in.ply";
    const fs::path moved = g_root / "moved.ply";
    make_splat(splat);
    make_tag_dataset(g_root / "locked");
    set_writable(g_root / "locked" / "sparse" / "0", false);
    // Root ignores the read-only bits, and then there is no failed write to test.
    if (!std::ofstream(g_root / "locked" / "sparse" / "0" / "images.txt", std::ios::app)) {
        r = run(align_args(g_root / "locked", splat, moved));
        check(r.code == 1 && r.out.find("aligned camera model") != std::string::npos &&
                  !fs::exists(moved),
              "a model that cannot be written exits 1 and moves no splat", r);
    }
    set_writable(g_root / "locked" / "sparse" / "0", true);

    const fs::path images = data / "sparse" / "0" / "images.txt";
    const auto text = [](const fs::path& p) {
        std::ostringstream s;
        s << std::ifstream(p).rdbuf();
        return s.str();
    };
    const std::string before = text(images);
    r = run(align_args(data, g_root / "absent.ply", moved));
    check(r.code == 1 && !fs::exists(moved) && text(images) == before,
          "a splat that cannot be read exits 1 and moves no camera", r);

    fs::remove_all(g_root, ec);
    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED", g_failures,
                g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
