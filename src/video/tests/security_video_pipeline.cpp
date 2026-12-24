// The GPU pipeline matches ffmpeg on a plain clip and stops when the format changes.
// Needs a Vulkan video-decode device and ffmpeg on PATH; skips without either.

#include "video/VideoPipeline.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

void ffmpeg(const std::string& args) {
    const std::string cmd = "ffmpeg -v error -y " + args;
    if (std::system(cmd.c_str()) != 0) throw std::runtime_error("failed: " + cmd);
}

std::string quoted(const fs::path& p) { return '"' + p.generic_string() + '"'; }

void clip(const fs::path& out, const char* size, int refs) {
    ffmpeg(std::string("-f lavfi -i testsrc2=size=") + size +
           ":rate=30 -frames:v 30 -c:v libx264 -pix_fmt yuv420p -g 15 -refs " +
           std::to_string(refs) + " -colorspace smpte170m " + quoted(out));
}

void matches_ffmpeg(const fs::path& video_path, const fs::path& raw) {
    constexpr size_t frame_bytes = 320 * 180 * 3;
    ffmpeg("-i " + quoted(video_path) + " -f rawvideo -pix_fmt rgb24 " + quoted(raw));
    std::ifstream reference(raw, std::ios::binary);
    std::vector<uint8_t> expected(frame_bytes);

    std::string error;
    video::VideoPipeline decoder;
    if (!decoder.open(video_path.string(), 0, 0, error)) throw std::runtime_error(error);
    video::FrameHandle frame;
    int decoded = 0;
    double worst = 1e9;
    while (decoder.next(frame, error)) {
        nn::Image image;
        if (!decoder.toImage(frame, {}, image, error)) throw std::runtime_error(error);
        decoder.release(frame);
        if (!reference.read(reinterpret_cast<char*>(expected.data()), frame_bytes) ||
            image.data.size() != frame_bytes)
            throw std::runtime_error("frame count or size differs from ffmpeg");
        double sum = 0;
        for (size_t i = 0; i < frame_bytes; ++i) {
            const double delta = double(image.data[i]) - double(expected[i]);
            sum += delta * delta;
        }
        worst = std::fmin(worst, 10.0 * std::log10(255.0 * 255.0 * frame_bytes / sum));
        ++decoded;
    }
    std::printf("plain clip: %d frames, worst PSNR %.2f dB\n", decoded, worst);
    if (!error.empty()) throw std::runtime_error(error);
    if (decoded != 30 || worst < 28.0) throw std::runtime_error("plain clip decoded wrongly");
}

void stops_at_change(const fs::path& joined) {
    std::string error;
    video::VideoPipeline decoder;
    if (!decoder.open(joined.string(), 0, 0, error)) throw std::runtime_error(error);
    video::FrameHandle frame;
    int decoded = 0;
    while (decoder.next(frame, error)) {
        decoder.release(frame);
        ++decoded;
    }
    std::printf("joined clip: %d frames, error: %s\n", decoded, error.c_str());
    if (error.find("format changed") == std::string::npos)
        throw std::runtime_error("a change of format mid-stream was not reported");
}

}  // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string why = video::VideoPipeline::availability();
#ifdef _WIN32
    const bool has_ffmpeg = std::system("ffmpeg -version >nul 2>&1") == 0;
#else
    const bool has_ffmpeg = std::system("ffmpeg -version >/dev/null 2>&1") == 0;
#endif
    if (!why.empty() || !has_ffmpeg) {
        std::printf("skipped: %s\n", why.empty() ? "no ffmpeg on PATH" : why.c_str());
        return 77;
    }
    try {
        const fs::path dir = fs::temp_directory_path() / "spirula_security_video_pipeline";
        fs::create_directories(dir);
        clip(dir / "a.mp4", "320x180", 1);
        clip(dir / "b.mp4", "640x360", 4);
        std::ofstream(dir / "list.txt") << "file 'a.mp4'\nfile 'b.mp4'\n";
        ffmpeg("-f concat -safe 0 -i " + quoted(dir / "list.txt") + " -c copy " +
               quoted(dir / "joined.mp4"));
        matches_ffmpeg(dir / "a.mp4", dir / "a.rgb");
        stops_at_change(dir / "joined.mp4");
        fs::remove_all(dir);
        return 0;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
