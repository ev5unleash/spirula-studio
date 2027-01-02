// drop_shaky_fraction over a written COLMAP model: which photos training loses.
#include "data/DatasetParser.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

static int failures = 0;
static void check(bool ok, const char* name) {
    std::printf("%s %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) ++failures;
}

static std::set<int> photos(const ParsedDataset& ds) {
    std::set<int> out;
    for (const std::string& f : ds.image_filenames) out.insert(std::atoi(fs::path(f).stem().string().c_str()));
    return out;
}

// Padded: the parser splits photos in name order.
static std::string photo(int i) { return (i < 10 ? "cam a/0" : "cam a/") + std::to_string(i) + ".png"; }

int main() {
    DatasetParserConfig cfg;
    cfg.require_image_files = false;
    const fs::path root = fs::temp_directory_path() /
        ("ss_shaky_photos_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const fs::path model = root / "sparse" / "0";
    fs::create_directories(model);
    std::ofstream(model / "cameras.txt") << "1 PINHOLE 640 480 500 500 320 240\n";
    std::ofstream(model / "points3D.txt") << "1 1 2 3 255 0 0 0\n";
    {
        std::ofstream images(model / "images.txt");
        for (int i = 0; i < 20; ++i)
            images << i + 1 << " 1 0 0 0 " << i << " 0 5 1 " << photo(i) << "\n\n";
    }
    // Half a second apart; 0 and 19 shake most, then 8, 9, 10, 11, then 4.
    const auto write_shake = [&](double step) {
        std::ofstream shake(model / "shake.txt");
        shake << "# seconds degrees name\n";
        for (int i = 0; i < 20; ++i) {
            const double deg = i == 0 || i == 19 ? 9 : i >= 8 && i <= 11 ? 5 - 0.1 * i : i == 4 ? 2 : 0.01 * i;
            shake << i * step << ' ' << deg << ' ' << photo(i) << "\n";
        }
    };
    try {
        const ParsedDataset off = parse_colmap_dataset(root.string(), cfg);
        check(off.num_cameras == 20 && off.shaky_asked == 0, "off by default, with no scores needed");
        cfg.drop_shaky_fraction = 0.25f;
        try {
            parse_colmap_dataset(root.string(), cfg);
            check(false, "asking without scores fails");
        } catch (const std::runtime_error& e) {
            check(std::string(e.what()).find("shake.txt") != std::string::npos, "asking without scores names the file");
        }

        write_shake(0.5);
        const ParsedDataset on = parse_colmap_dataset(root.string(), cfg);
        std::set<int> want;
        for (int i = 0; i < 20; ++i) want.insert(i);
        // 8 to 10 go; 11 would leave 7 and 12 2.5 s apart, so 4 and 18 follow.
        for (int i : {8, 9, 10, 4, 18}) want.erase(i);
        check(photos(on) == want, "the shakiest go, the ends stay and no gap passes 2 s");
        check(on.shaky_dropped == 5 && on.shaky_scored == 20 && on.shaky_asked == 5, "the counts match");
        check(on.center == off.center && on.train_frame_scale == off.train_frame_scale &&
              on.train_to_normalized == off.train_to_normalized, "the frame still comes from every photo");

        cfg.eval_mode = "interval";
        cfg.eval_interval = 4;
        const std::set<int> held{0, 4, 8, 12, 16};
        std::set<int> train = photos(parse_colmap_dataset(root.string(), cfg));
        bool mixed = false;
        for (int i : held) mixed = mixed || train.count(i);
        check(!mixed && train == std::set<int>{1, 2, 3, 5, 6, 7, 11, 13, 14, 15, 19},
              "the share is of the training photos");
        cfg.split = "eval";
        const ParsedDataset eval = parse_colmap_dataset(root.string(), cfg);
        check(photos(eval) == held && eval.shaky_dropped == 0, "held-out photos are never left out");

        cfg.split = "train";
        cfg.eval_mode = "all";
        write_shake(2.0);
        const ParsedDataset sparse = parse_colmap_dataset(root.string(), cfg);
        check(sparse.num_cameras == 20 && sparse.shaky_dropped == 0 && sparse.shaky_asked == 5,
              "photos 2 s apart are all kept");
    } catch (const std::exception& e) {
        std::printf("FAIL %s\n", e.what());
        ++failures;
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    return failures ? 1 : 0;
}
