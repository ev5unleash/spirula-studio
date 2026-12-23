// security_tool_lookup -- on Windows, `spirula` run inside a folder that holds
// its own curl.exe and ffmpeg.exe neither runs them nor counts them as
// installed. The same program on PATH is found and run. argv[1] is spirula.

#include <cstdio>

#ifndef _WIN32
int main() {
    std::printf("skipped: only Windows searches the current folder\n");
    return 77;
}
#else

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace fs = std::filesystem;

namespace {

int g_failed = 0;

void check(bool ok, const std::string& what) {
    std::printf("%-4s %s\n", ok ? "ok" : "FAIL", what.c_str());
    if (!ok) g_failed++;
}

// A copy of this test named after a tool only leaves "<itself>.ran" behind.
int act_as_tool(const fs::path& self, int argc, char** argv) {
    std::ofstream(self.string() + ".ran") << "ran\n";
    return argc > 1 && std::strcmp(argv[1], "--version") == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    char self_path[MAX_PATH];
    GetModuleFileNameA(nullptr, self_path, MAX_PATH);
    const fs::path self = self_path;
    const std::string stem = self.stem().string();
    if (stem == "curl" || stem == "ffmpeg") return act_as_tool(self, argc, argv);
    if (argc < 2) return 2;
    const std::string spirula = fs::absolute(argv[1]).string();

    const fs::path root = fs::temp_directory_path() /
                          ("ss_tool_lookup_" + std::to_string(GetCurrentProcessId()));
    const fs::path planted = root / "planted", on_path = root / "on_path", empty = root / "empty";
    for (const fs::path& d : {planted, on_path, empty}) fs::create_directories(d);
    for (const char* tool : {"curl.exe", "ffmpeg.exe"}) {
        fs::copy_file(self, planted / tool, fs::copy_options::overwrite_existing);
        fs::copy_file(self, on_path / tool, fs::copy_options::overwrite_existing);
    }
    std::ofstream(planted / "clip.mp4") << "not a video";
    std::ofstream(planted / "image.ppm", std::ios::binary) << "P6\n2 2\n255\n" << std::string(12, 'a');

    // A shell that already sets this would hide the fault.
    _putenv_s("NoDefaultCurrentDirectoryInExePath", "");
    _putenv_s("LOCALAPPDATA", (root / "cache").string().c_str());
    _putenv_s("APPDATA", (root / "config").string().c_str());
    _putenv_s("SS_NO_AUTO_FETCH", "");
    _putenv_s("HTTPS_PROXY", "http://127.0.0.1:9");  // no download may leave the machine
    fs::current_path(planted);

    const fs::path log = root / "out.txt";
    auto run = [&](const fs::path& path_dir, const std::string& args) {
        for (const char* tool : {"curl.exe.ran", "ffmpeg.exe.ran"}) {
            fs::remove(planted / tool);
            fs::remove(on_path / tool);
        }
        // Neither an empty nor a relative entry may stand for the current folder.
        _putenv_s("PATH", (".;;..\\planted;" + path_dir.string()).c_str());
        std::system(("\"\"" + spirula + "\" " + args + " --lang en > \"" + log.string() +
                     "\" 2>&1\"").c_str());
        std::stringstream text;
        text << std::ifstream(log).rdbuf();
        std::printf("$ spirula %s\n%s", args.c_str(), text.str().c_str());
        return text.str();
    };
    const std::string extract =
        "sam extract clip.mp4 --decoder ffmpeg --blur-reject 0 -o frames";
    const std::string fetch = "sam segment --model birefnet-lite --image image.ppm";

    std::string out = run(empty, extract);
    check(!fs::exists(planted / "ffmpeg.exe.ran"), "ffmpeg in the current folder does not run");
    check(out.find("ffmpeg was not found") != std::string::npos, "...nor count as installed");
    out = run(on_path, extract);
    check(!fs::exists(planted / "ffmpeg.exe.ran"), "with one on PATH, still not the folder's");
    check(fs::exists(on_path / "ffmpeg.exe.ran"), "the ffmpeg on PATH is found and runs");

    out = run(empty, fetch);
    check(!fs::exists(planted / "curl.exe.ran"), "curl in the current folder does not run");
    check(out.find("curl was not found") != std::string::npos, "...nor count as installed");
    out = run(on_path, fetch);
    check(!fs::exists(planted / "curl.exe.ran"), "with one on PATH, still not the folder's");
    check(fs::exists(on_path / "curl.exe.ran"), "the curl on PATH is found and runs");

    fs::current_path(fs::temp_directory_path());
    std::error_code ec;
    fs::remove_all(root, ec);
    std::printf("%s\n", g_failed ? "FAILED" : "all passed");
    return g_failed ? 1 : 0;
}

#endif
