// `spirula --licenses` through the real binary: it prints the program notice,
// bundled libraries' licences and downloadable models' licences, and no command
// asks for or records an acceptance. Scratch config directory, stdin from /dev/null.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace fs = std::filesystem;

namespace {

int g_failures = 0;

void check(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) g_failures++;
}

bool has(const std::string& hay, const std::string& needle) {
    return hay.find(needle) != std::string::npos;
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

struct Run {
    int code = -1;
    std::string out;   // stdout and stderr together
};

fs::path g_root;
std::string g_exe;

fs::path gui_conf() { return g_root / "config" / "spirula-studio" / "gui.conf"; }

void fresh() {
    std::error_code ec;
    fs::remove_all(g_root, ec);
    fs::create_directories(g_root / "config", ec);
    fs::create_directories(g_root / "cache", ec);
}

Run run(const std::string& args) {
    const fs::path log = g_root / "out.txt";
    fs::create_directories(g_root / "cwd");
#ifdef _WIN32
    _putenv_s("APPDATA", (g_root / "config").string().c_str());
    _putenv_s("LOCALAPPDATA", (g_root / "cache").string().c_str());
    const std::string cmd = "cd /d \"" + (g_root / "cwd").string() + "\" && \"" +
                            g_exe + "\" " + args + " < NUL > \"" + log.string() + "\" 2>&1";
#else
    const std::string cmd = "cd '" + (g_root / "cwd").string() + "' && XDG_CONFIG_HOME='" +
                            (g_root / "config").string() + "' XDG_CACHE_HOME='" +
                            (g_root / "cache").string() + "' '" + g_exe + "' " + args +
                            " < /dev/null > '" + log.string() + "' 2>&1";
#endif
    Run r;
    const int rc = std::system(cmd.c_str());
#ifndef _WIN32
    r.code = WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
#else
    r.code = rc;
#endif
    r.out = slurp(log);
    return r;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    g_exe = argv[1];
    g_root = fs::temp_directory_path() / "spirula_licenses_cli_test";

    fresh();
    Run r = run("--lang en --licenses");
    check(r.code == 0, "--licenses exits 0");
    const auto gpl = r.out.find("GNU GENERAL PUBLIC LICENSE");
    check(gpl != std::string::npos &&
              r.out.find("\nSpirula Studio\n\n"
                         "Copyright (C) 2024-2026 harry7557558 and contributors; "
                         "changes in this fork are copyright (C) 2026 ev5unleash.\n\n") < gpl,
          "the Spirula Studio copyright notice precedes the GPLv3");
    check(gpl != std::string::npos &&
              has(r.out, "Version 3, 29 June 2007") && has(r.out, "END OF TERMS AND CONDITIONS"),
          "the GPLv3 in full");
    check(has(r.out, "https://github.com/ev5unleash/spirula-studio"), "the fork's source address");
    for (const char* name : {"PoseLib", "geogram", "OpenEXR", "sam3.cpp", "splat-transform",
                             "miniz", "gsplat", "PPISP", "MoltenVK (macOS)", "libomp (macOS)"})
        check(has(r.out, std::string("\n") + name + "\n\n"), std::string("notice for ") + name);
    check(has(r.out, "AprilTag") && has(r.out, "ArUco (OpenCV)"), "the bundled libraries' notices");
    check(has(r.out, "\nZstandard\n") && has(r.out, "Copyright (c) Meta Platforms, Inc."),
          "Zstandard, with its copyright notice");
    check(has(r.out, "\nGP-Log2 LUT generator (GoPro Labs)\n"), "the GoPro Labs curve's licence");
    check(has(r.out, "\nRoMa v2\n") && has(r.out, "Copyright (c) 2025 Johan Edstedt"),
          "the RoMa v2 port's licence");
    check(has(r.out, "\nFlexGlue\n") &&
              has(r.out, "Copyright (c) 2026 Computer Vision and Geometry Lab"),
          "the FlexGlue port's licence");
    check(has(r.out, "\nlibnpy (npy.hpp)\n") && has(r.out, "Copyright 2017-2023 Leon Merten Lohse"),
          "npy.hpp's licence");
    check(has(r.out, "\nDear ImGui\n") && has(r.out, "Omar Cornut"), "Dear ImGui's licence");
    check(has(r.out, "Source Sans 3 (interface font)") &&
              has(r.out, "Source Code Pro (log font)") &&
              has(r.out, "Copyright 2014-2021 Adobe") &&
              has(r.out, "SIL OPEN FONT LICENSE Version 1.1") &&
              has(r.out, "(c) 2023 Adobe"),
          "the three fonts' OFL texts, with Noto's copyright line");
    for (const char* name : {"SAM 2.1 (Meta)", "Grounding DINO (IDEA Research)", "BiRefNet"})
        check(has(r.out, std::string("\n") + name + "\nhttps://github.com/"),
              std::string("a downloadable model's licence, with its link: ") + name);
    check(has(r.out, "Version 2.0, January 2004") && has(r.out, "Copyright (c) 2024 ZhengPeng") &&
              has(r.out, "Permission is hereby granted"),
          "the licences in full: Apache-2.0 and MIT");
    check(has(r.out, "Model weights Spirula can download") && !has(r.out, "accept-license"),
          "the models' heading, and no word of accepting them");
    check(std::all_of(r.out.begin(), r.out.end(), [](unsigned char c) { return c < 128; }),
          "English output is ASCII, the licences in their terminal spelling");
    check(!fs::exists(gui_conf()), "and nothing is recorded");

    // A SAM 2.1 checkpoint named on the command line is opened as it is: no question.
    fresh();
    r = run("sam segment --image x.png --text cat --model sam2.1_hiera_tiny_f16.ggml");
    check(!has(r.out, "accept") && !fs::exists(gui_conf()),
          "sam segment with a SAM 2.1 path: any failure is the file's, never a licence's");

    std::error_code ec;
    fs::remove_all(g_root, ec);
    std::printf("%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED", g_failures,
                g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
