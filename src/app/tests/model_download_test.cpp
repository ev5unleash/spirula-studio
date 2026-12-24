#include "app/gui/ModelCache.h"
#ifdef SS_TEST_FETCH_SOURCE
#include "app/gui/FetchSource.h"
#endif
#include "core/Sha256.h"

#include <chrono>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }

struct Fixture {
    fs::path root = fs::temp_directory_path() /
        ("spirula-download-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Fixture() { fs::create_directories(root); }
    ~Fixture() { std::error_code error; fs::remove_all(root,error); }
};

void wait(gui::FileDownload& download) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (download.state() == gui::FileDownload::State::Running) {
        require(std::chrono::steady_clock::now() < deadline,"download fixture timed out");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

std::string file_url(const fs::path& path) {
    const auto source = fs::absolute(path).generic_string();
    std::string encoded;
    for (const unsigned char c : source) {
        if (std::isalnum(c) || c == '/' || c == ':' || c == '-' || c == '_' || c == '.') encoded += (char)c;
        else { char escape[4]; std::snprintf(escape,sizeof escape,"%%%02X",c); encoded += escape; }
    }
    return "file://" + std::string(source.front() == '/' ? "" : "/") + encoded;
}

gui::PendingDownload verified(std::string url, std::string dest, uint64_t bytes, std::string sha256) {
    gui::PendingDownload download{std::move(url),std::move(dest),bytes};
    download.sha256 = std::move(sha256);
    return download;
}

bool is_digest(const char* sha) {
    const std::string s = sha ? sha : "";
    return s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos;
}

// Everything the app may fetch by itself names the bytes it expects.
void require_pinned_downloads() {
    int missing = 0;
    const auto need = [&](const char* file, const char* sha) {
        if (!is_digest(sha)) { std::fprintf(stderr, "no SHA-256 for %s\n", file); missing++; }
    };
    for (const gui::ModelEntry& e : gui::model_catalog())
        if (!e.own_weights) need(e.file, e.sha256);
    for (const gui::TextDetector& d : gui::text_detectors()) {
        need(d.weights->file, d.weights->sha256);
        need(d.vocab->file, d.vocab->sha256);
    }
#ifdef SS_TEST_FETCH_SOURCE
    nn::FetchFile f;
    f.file = "x.bin";
    f.url = "https://example.invalid/x.bin";
    f.sha256 = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    if (gui::pending_download(f).sha256 != f.sha256) {
        std::fprintf(stderr, "pending_download drops the SHA-256\n");
        missing++;
    }
#endif
    require(missing == 0, "a download is not pinned");
}
}

int main() {
    try {
        require_pinned_downloads();
        Fixture fixture;
        const auto source = fixture.root / "source.bin", destination = fixture.root / "verified.bin";
        { std::ofstream output(source,std::ios::binary); output << "verified fixture bytes"; }
        const auto digest = spirula::sha256_file(source.string());
        gui::FileDownload download;
        download.start(verified(file_url(source),destination.string(),fs::file_size(source),digest));
        wait(download);
        require(download.state() == gui::FileDownload::State::Done && download.path() == destination.string() &&
                spirula::sha256_file(destination.string()) == digest,"valid download was not verified and published");
        download.start(verified(file_url(source),destination.string(),fs::file_size(source),std::string(64,'0')));
        wait(download);
        require(download.state() == gui::FileDownload::State::Failed &&
                spirula::sha256_file(destination.string()) == digest && !fs::exists(destination.string() + ".part"),
                "checksum failure replaced a verified file or retained corrupt partial bytes");
        const auto fresh = fixture.root / "fresh.bin";
        download.start(verified(file_url(source),fresh.string(),fs::file_size(source),std::string(64,'0')));
        wait(download);
        require(download.state() == gui::FileDownload::State::Failed && !fs::exists(fresh) &&
                !fs::exists(fresh.string() + ".part"),"a file with the wrong checksum was published");
        download.start(verified(file_url(source),destination.string(),fs::file_size(source),digest));
        download.cancel(); wait(download);
        require(download.state() == gui::FileDownload::State::Cancelled &&
                spirula::sha256_file(destination.string()) == digest,"cancelled download replaced the previous verified file");
        // SAM 3 is the user's file: no catalog entry of it ever starts a download.
        for (const char* id : {"sam3-q4_0", "sam3-f16"}) {
            const gui::ModelEntry* e = gui::find_model(id);
            gui::FileDownload never;
            require(e && e->own_weights && !never.start(*e) &&
                        never.state() == gui::FileDownload::State::Idle,
                    "a SAM 3 entry is offered for download");
        }
        std::printf("PASS checksum success/failure, cancellation, previous-file preservation, "
                    "no SAM 3 download\n");
        return 0;
    } catch (const std::exception& error) { std::fprintf(stderr,"FAIL: %s\n",error.what()); return 1; }
}
