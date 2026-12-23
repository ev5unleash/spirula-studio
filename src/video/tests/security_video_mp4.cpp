// The MP4 demuxer ends in a result or an error whatever sizes and counts the file states.

#include "video/Demuxer.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <new>
#include <string>
#include <vector>

// No file here is over 4 KiB, so a request this large came from a stated size.
void* operator new(std::size_t n) {
    void* p = n <= (64u << 20) ? std::malloc(n ? n : 1) : nullptr;
    if (!p) throw std::bad_alloc();
    return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

namespace {

using Bytes = std::vector<uint8_t>;
int failures = 0;

Bytes operator+(Bytes a, const Bytes& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
Bytes u32(uint32_t v) { return {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; }
Bytes u64(uint64_t v) { return u32(uint32_t(v >> 32)) + u32(uint32_t(v)); }
Bytes box(const char* type, const Bytes& body) {
    return u32(uint32_t(body.size() + 8)) + Bytes(type, type + 4) + body;
}
// A box header with a 64-bit size that need not be true.
Bytes large(const char* type, uint64_t size) { return u32(1) + Bytes(type, type + 4) + u64(size); }

const Bytes kFtyp = box("ftyp", Bytes(8, 0));
const Bytes kSample = {0, 0, 0, 1, 0x65};

// One H.264 track whose single chunk starts right after the leading `ftyp`.
Bytes trak(uint32_t uniform, uint32_t count, const Bytes& table) {
    const Bytes avc1 = box("avc1", Bytes(78, 0) + box("avcC", {1, 66, 0, 30, 0xFF}));
    const Bytes stbl =
        box("stsd", u32(0) + u32(1) + avc1) +
        box("stsz", u32(0) + u32(uniform) + u32(count) + table) +
        box("stco", u32(0) + u32(1) + u32(uint32_t(kFtyp.size() + 8))) +
        box("stsc", u32(0) + u32(1) + u32(1) + u32(count) + u32(1)) +
        box("stts", u32(0) + u32(1) + u32(count) + u32(1));
    return box("trak", box("mdia", box("minf", box("stbl", stbl))));
}

Bytes movie(const Bytes& traks) { return kFtyp + box("mdat", kSample) + box("moov", traks); }

std::string write(const Bytes& bytes) {
    const auto path = std::filesystem::temp_directory_path() / "spirula_security_video.mp4";
    std::ofstream(path, std::ios::binary)
        .write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    return path.string();
}

void check(const char* name, bool ok, const std::string& what) {
    std::printf("%s %s: %s\n", ok ? "ok  " : "FAIL", name, what.c_str());
    std::fflush(stdout);
    failures += !ok;
}

template <class F>
void run(const char* name, const Bytes& bytes, F&& body) {
    std::printf("     %s\n", name);
    std::fflush(stdout);
    try {
        std::string error;
        auto demux = video::open_demuxer(write(bytes), error);
        body(demux.get(), error);
    } catch (const std::exception& e) {
        check(name, false, e.what());
    }
}

void rejected(const char* name, const Bytes& bytes, const char* want) {
    run(name, bytes, [&](video::Demuxer* d, const std::string& error) {
        check(name, !d && error.find(want) != std::string::npos, d ? "opened" : error);
    });
}

}  // namespace

int main() {
    const Bytes good = movie(trak(0, 1, u32(uint32_t(kSample.size()))));
    run("valid file", good, [](video::Demuxer* d, std::string error) {
        video::Packet p;
        const bool got = d && d->next(p, error);
        check("valid file", got && p.data == kSample && !d->next(p, error) && error.empty(), error);
    });

    rejected("box size that wraps the offset", kFtyp + large("free", 0 - uint64_t(kFtyp.size())),
             "no moov box");
    rejected("moov of 1 TiB", kFtyp + large("moov", uint64_t(1) << 40), "truncated moov box");

    run("constant size, huge count", movie(trak(5, 0xFFFFFFFFu, {})),
        [](video::Demuxer* d, const std::string& error) {
            check("constant size, huge count",
                  d && d->tracks()[0].frame_count <= 4096 / 5, error);
        });
    const Bytes two = movie(trak(1, 0xFFFFFFFFu, {}) + trak(1, 0xFFFFFFFFu, {}));
    run("constant size, two tracks", two, [&](video::Demuxer* d, const std::string& error) {
        int64_t frames = 0;
        if (d)
            for (const auto& t : d->tracks()) frames += t.frame_count;
        check("constant size, two tracks", d && frames <= int64_t(two.size()), error);
    });
    run("explicit table, huge count", movie(trak(0, 0xFFFFFFFFu, u32(uint32_t(kSample.size())))),
        [](video::Demuxer* d, const std::string& error) {
            check("explicit table, huge count", d && d->tracks()[0].frame_count == 1, error);
        });
    run("sample of 4 GiB", movie(trak(0, 1, u32(0xFFFFFFFFu))),
        [](video::Demuxer* d, std::string error) {
            video::Packet p;
            const bool refused = d && !d->next(p, error);
            check("sample of 4 GiB",
                  refused && error.find("truncated sample data") != std::string::npos, error);
        });
    return failures ? 1 : 0;
}
