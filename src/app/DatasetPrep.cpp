// DatasetPrep.cpp -- see DatasetPrep.h.

#include "app/DatasetPrep.h"

#include "app/CubeLut.h"
#include "app/DatasetRecord.h"
#include "app/LidarDataset.h"
#include "app/MaskLayer.h"
#include "dense/Artifact.h"
#include "sfm/core/Resume.h"

#include "data/Json.h"
#include "data/JsonWrite.h"
#include "data/ProjectManifest.h"
#include "i18n/catalog/Data.h"
#include "i18n/catalog/Log.h"
#include "i18n/catalog/MaskEdit.h"

#include "app/FrameSelect.h"
#include "app/HeifPhoto.h"
#include "app/PickSheet.h"
#include "app/Subprocess.h"

#include "core/HardwareThreads.h"
#include "core/ImageFile.h"
#include "core/ImageOrient.h"
#include "core/Sha256.h"
#include <utility>
#include "sfm/core/Exif.h"
#ifdef SS_TOOL_SFM
#include "sfm/core/Telemetry.h"
#endif
#include "external/stb_image.h"      // stbi_info (image size probe), stbi_load
#include "external/stb_image_write.h"  // stbi_write_jpg (the photo re-encode)

#if defined(SS_BUILD_SAM) || defined(SS_HAVE_VIDEO)
#include "app/FrameExtract.h"
#endif
#ifdef SS_BUILD_SAM
#include "app/WriterPool.h"
#include "app/AppPaths.h"
#include "app/InferenceWorker.h"
#include "app/InferenceWorkerDevices.h"
#include "app/MaskWorker.h"
#include "data/JsonWrite.h"
#include "nn/Device.h"
#include "nn/io/Image.h"
#include "sam/Masking.h"
#endif
#ifdef SS_HAVE_VIDEO
#include "video/Video.h"
#endif

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <ftw.h>
#include <unistd.h>
#endif
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <future>
#include <map>
#include <mutex>
#include <set>
#include <system_error>
#include <limits>
#include <thread>

namespace fs = std::filesystem;
namespace lmsg = spirula::i18n::msg::log;
namespace mmsg = spirula::i18n::msg::maskedit;

// Shorthand: most log lines here carry a path or a count, so they are
// format() calls. See i18n/Message.h on why they are whole sentences with
// {0} placeholders rather than concatenated pieces.
inline std::string fmt(const spirula::i18n::Msg& m,
                       std::initializer_list<spirula::i18n::Arg> a) {
    return spirula::i18n::format(m, a);
}

namespace app {
namespace {

bool exited_cleanly(const proc::ProcessResult& r) {
    return r.outcome == proc::ProcessOutcome::Success && r.exit_code == 0;
}

}  // namespace

const char* const kVideoExtensions[kNumVideoExtensions] = {
    ".mp4", ".mov", ".mkv", ".webm", ".m4v", ".insv", ".osv", ".avi",
    ".mts", ".m2ts", ".360", ".ts", ".wmv", ".lrv", ".prx",
};

bool is_image_file(const fs::path& p) {
    std::string e = p.extension().string();
    for (auto& c : e) c = (char)std::tolower((unsigned char)c);
    return e == ".jpg" || e == ".jpeg" || e == ".png" || e == ".webp" ||
           e == ".tif" || e == ".tiff" || e == ".bmp" || e == ".exr" ||
           e == ".insp" || is_heif_path(p.string());
}

bool MaskOutputOwners::Less::operator()(const fs::path& a, const fs::path& b) const {
#ifdef _WIN32
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_LESS_THAN;
#else
    return a < b;
#endif
}

void MaskOutputOwners::claim(const fs::path& path) {
    if (!paths.insert(fs::weakly_canonical(fs::absolute(path))).second)
        throw std::runtime_error("Multiple mask images own the same output path");
}

namespace {

// NOT std::filesystem::remove_all -- on the torch build libtorch.so interposes
// an ABI-incompatible copy (see AGENTS.md gotchas).
void remove_tree(const fs::path& p) {
#ifndef _WIN32
    nftw(p.string().c_str(),
         [](const char* f, const struct stat*, int, struct FTW*) {
             return ::remove(f);
         }, 16, FTW_DEPTH | FTW_PHYS);
#else
    std::error_code ec;
    std::filesystem::remove_all(p, ec);
#endif
}

// Candidates ffmpeg resamples per frame kept. Adaptive selection picks from
// them, so there have to be enough for the fastest rate it may ask for.
int candidate_group(const PrepJob& job, const PrepInput& in) {
    if (every_frame(job, in)) return 1;
    const int window = std::max(job.selection.sharp_window, 1);
    return job.selection.adaptive
               ? std::max(window, (int)std::ceil(job.selection.adaptive_range))
               : window;
}

// How ffmpeg is told to write every decoded frame exactly once: the image2
// muxer is constant-rate by default, and pads or drops a variable-rate file to
// fit. -vsync rather than -fps_mode, which ffmpeg before 5.1 rejects.
#ifndef SS_BUILD_SAM
void append_every_frame_args(std::vector<std::string>& argv, int max_frames) {
    argv.insert(argv.end(), {"-vsync", "passthrough"});
    if (max_frames > 0) argv.insert(argv.end(), {"-frames:v", std::to_string(max_frames)});
}
#endif

// Throw away what a previous run generated, for a step being re-done. Only
// under the workspace: photos read where they are belong to the user, and a
// re-run must not be able to delete the capture.
void clear_generated(const fs::path& dir, const fs::path& workspace) {
    std::error_code ec;
    const fs::path d = fs::weakly_canonical(dir, ec);
    const fs::path w = fs::weakly_canonical(workspace, ec);
    if (d == w || w.empty()) return;
    for (fs::path up = d.parent_path(); !up.empty() && up != up.root_path();
         up = up.parent_path())
        if (up == w) { remove_tree(d); return; }
}

// Follow directory symlinks: prepared captures commonly link images/ and masks/
// into raw storage, and the default iterator would otherwise miss them.
constexpr fs::directory_options kWalk =
    fs::directory_options::skip_permission_denied |
    fs::directory_options::follow_directory_symlink;

// Images under `dir`, sorted, never descending into `skip` (see count_images).
std::vector<fs::path> walk_images(const fs::path& dir, const std::vector<fs::path>& skip) {
    std::vector<fs::path> out;
    std::error_code ec;
    std::vector<fs::path> guard;
    for (const fs::path& s : skip)
        if (!s.empty() && fs::is_directory(s, ec)) guard.push_back(s);
    for (fs::recursive_directory_iterator it(dir, kWalk, ec), end; !ec && it != end;
         it.increment(ec)) {
        if (!guard.empty() && it->is_directory(ec) &&
            std::any_of(guard.begin(), guard.end(), [&](const fs::path& s) {
                std::error_code eq;
                return fs::equivalent(it->path(), s, eq);
            })) {
            it.disable_recursion_pending();
            continue;
        }
        if (it->is_regular_file(ec) && is_image_file(it->path()))
            out.push_back(it->path());
    }
    std::sort(out.begin(), out.end());
    return out;
}
std::vector<fs::path> walk_images(const fs::path& dir, const fs::path& skip = {}) {
    return walk_images(dir, std::vector<fs::path>{skip});
}

// The other inputs' folders inside this one's `images`: a lone video keeps
// images/ to itself, and the photographs of a scan join it in folders of their own.
std::vector<fs::path> nested_inputs(const PrepJob& job, const PrepInput& in,
                                    const fs::path& images) {
    std::vector<fs::path> out;
    const std::string mine =
        in.subdir.empty() ? "" : fs::path(in.subdir).lexically_normal().generic_string() + "/";
    for (const PrepInput& o : job.inputs) {
        if (o.subdir.empty()) continue;
        const std::string theirs = fs::path(o.subdir).lexically_normal().generic_string();
        if (theirs.size() > mine.size() && theirs.compare(0, mine.size(), mine) == 0)
            out.push_back(images / theirs.substr(mine.size()));
    }
    return out;
}

// An input's own images: neither its masks nor another input's folder in it.
std::vector<fs::path> own_images(const PrepJob& job, const PrepInput& in,
                                 const std::string& images, const std::string& masks) {
    std::vector<fs::path> skip = nested_inputs(job, in, images);
    skip.push_back(masks);
    return walk_images(images, skip);
}

// Lexical relative path avoids symlink resolution sending generated masks
// outside the workspace tree.
fs::path under_root(const fs::path& file, const fs::path& root) {
    fs::path rel = file.lexically_relative(root);
    if (rel.empty() || *rel.begin() == "..") rel = file.filename();
    return rel;
}

// Lexical for the same reason: does this folder sit inside that one?
bool inside(const fs::path& p, const fs::path& root) {
    const fs::path rel = p.lexically_relative(root);
    return !rel.empty() && *rel.begin() != "..";
}

bool separate_frame_dirs(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    const auto left = fs::weakly_canonical(a, ec);
    if (ec) return false;
    const auto right = fs::weakly_canonical(b, ec);
    if (ec) return false;
    auto l = left.begin(), r = right.begin();
    for (; l != left.end() && r != right.end(); ++l, ++r)
#ifdef _WIN32
        if (CompareStringOrdinal(l->c_str(), -1, r->c_str(), -1, TRUE) != CSTR_EQUAL)
            return true;
#else
        if (*l != *r) return true;
#endif
    return false;
}

// Derive masker frame ids from extractor filename suffixes. Reset numbering
// across camera folders so prompt seeds remain aligned.
bool frame_ids_from_stems(const std::vector<fs::path>& files,
                          std::vector<int64_t>& ids) {
    ids.clear();
    if (files.empty()) return false;
    const fs::path dir = files.front().parent_path();
    for (const fs::path& f : files) {
        if (f.parent_path() != dir) return false;
        const std::string stem = f.stem().string();
        size_t b = stem.size();
        while (b > 0 && std::isdigit((unsigned char)stem[b - 1])) b--;
        if (b == stem.size()) return false;
        ids.push_back(std::strtoll(stem.c_str() + b, nullptr, 10));
    }
    return true;
}

#ifdef SS_BUILD_SAM
// Preview clicks -> the masker's seeds, against the list it will walk
// (`cameras` per file, `ids` its frame number). A click resolves within its
// OWN camera: the same fraction through a 360 plan lands in another view.
std::vector<sam::SeedPrompt> seeds_from_clicks(const std::vector<MaskClick>& clicks,
                                               const std::vector<std::string>& cameras,
                                               const std::vector<int64_t>& ids,
                                               bool exact) {
    std::vector<sam::SeedPrompt> seeds;
    for (const MaskClick& c : clicks) {
        std::vector<size_t> mine;
        for (size_t i = 0; i < ids.size(); i++)
            if (i >= cameras.size() || cameras[i] == c.camera) mine.push_back(i);
        // A capture the run split differently from what the panel offered:
        // the whole list beats dropping the prompt on the floor.
        if (mine.empty())
            for (size_t i = 0; i < ids.size(); i++) mine.push_back(i);

        int64_t frame = c.frame;
        if (!exact && !mine.empty()) {
            const double at = std::min(1.0, std::max(0.0, (double)c.position)) *
                              (double)(mine.size() - 1);
            frame = ids[mine[(size_t)std::llround(at)]];
        }
        sam::SeedPrompt* seed = nullptr;
        for (sam::SeedPrompt& s : seeds)
            if (s.object == c.object && s.frame == frame) seed = &s;
        if (!seed) {
            seeds.push_back({});
            seed = &seeds.back();
            seed->object = c.object;
            seed->frame = frame;
        }
        if (c.positive) seed->prompt.pos_points.push_back({c.x, c.y});
        else            seed->prompt.neg_points.push_back({c.x, c.y});
    }
    return seeds;
}

// Reading a frame is ~10-20 ms of CPU that the model it feeds does not need
// the CPU for. One thread ahead of the masking loop hides all of it, which is
// what pays for masking the written frames instead of the decoded ones.
class ImagePrefetch {
public:
    ImagePrefetch(std::vector<fs::path> files, const std::atomic<bool>& cancel,
                  std::string gamut, std::optional<bool> is_linear,
                  colorspace::Exposure exposure)
        : _files(std::move(files)), _cancel(cancel), _gamut(std::move(gamut)),
          _is_linear(is_linear), _exposure(exposure), _worker([this] { run(); }) {}
    ~ImagePrefetch() {
        {
            std::lock_guard<std::mutex> lk(_mu);
            _stop = true;
        }
        _space.notify_all();
        _worker.join();
    }
    ImagePrefetch(const ImagePrefetch&) = delete;
    ImagePrefetch& operator=(const ImagePrefetch&) = delete;

    // The next file, the way up the model wants it, `turn` saying what to
    // undo on the mask. Empty when it could not be read or the reader stopped.
    // What the reader threw is rethrown here, the thread that can report it.
    nn::Image take(sfm::ExifTransform& turn) {
        std::unique_lock<std::mutex> lk(_mu);
        _ready.wait(lk, [this] { return !_queue.empty() || _done; });
        if (_queue.empty()) {
            if (_err) std::rethrow_exception(_err);
            return nn::Image();
        }
        Item item = std::move(_queue.front());
        _queue.pop_front();
        _space.notify_one();
        turn = item.turn;
        return std::move(item.img);
    }

private:
    // Two in hand plus the one being masked: a 4K frame is ~25 MB, and the
    // depth buys nothing beyond covering one decode.
    static constexpr size_t kDepth = 2;

    struct Item {
        nn::Image img;
        sfm::ExifTransform turn;
    };

    void run() {
        try {
            for (const fs::path& f : _files) {
                if (_cancel.load()) break;
                Item item;
                item.img = app::load_upright(f.string(), _gamut, _is_linear,
                                             _exposure, item.turn);
                std::unique_lock<std::mutex> lk(_mu);
                _space.wait(lk, [this] { return _queue.size() < kDepth || _stop; });
                if (_stop) break;
                _queue.push_back(std::move(item));
                _ready.notify_one();
            }
        } catch (...) {
            std::lock_guard<std::mutex> lk(_mu);
            _err = std::current_exception();
        }
        {
            std::lock_guard<std::mutex> lk(_mu);
            _done = true;
        }
        _ready.notify_all();
    }

    std::vector<fs::path> _files;
    const std::atomic<bool>& _cancel;
    std::string _gamut;
    std::optional<bool> _is_linear;
    colorspace::Exposure _exposure;
    std::deque<Item> _queue;
    std::mutex _mu;
    std::condition_variable _ready, _space;
    bool _stop = false;
    // The reader is gone. Without it a take() the reader cancelled out from
    // under waits on a queue nothing will ever fill again.
    bool _done = false;
    std::exception_ptr _err;
    std::thread _worker;
};

// One input's stencil, resolved per camera folder and rasterized once per
// frame size, so a generated mask can be intersected with it in memory.
class StencilRaster {
public:
    using ReportFn = std::function<void(const std::string& camera,
                                        const app::BorderDetect&)>;

    void build(const app::FrameStencil& st, const fs::path& root,
               const std::vector<fs::path>& files, const ReportFn& report) {
        std::map<std::string, std::vector<std::string>> groups;
        std::error_code ec;
        for (const fs::path& f : files) {
            groups[under_root(f, root).parent_path().generic_string()]
                .push_back(f.string());
        }
        for (auto& [camera, group] : groups) {
            const app::CameraStencil& cs = st.for_camera(camera);
            app::FrameMask fm = cs.mask;
            app::BorderDetect border;
            if (cs.detect_border) {
                app::BorderDetectOptions o;
                o.shrink = cs.shrink;
                border = app::detect_fisheye_border(group, o);
                // First, so the shapes drawn on top are applied to it in order.
                if (border.found) fm.shapes.insert(fm.shapes.begin(), border.shape);
            }
            if (report) report(camera, border);
            if (!fm.empty()) _fm[camera] = std::move(fm);
        }
    }

    bool apply(const fs::path& file, const fs::path& root, sam::Mask& mask,
               std::string& error) {
        if (_fm.empty() || mask.data.empty()) return true;
        std::error_code ec;
        const auto it =
            _fm.find(under_root(file, root).parent_path().generic_string());
        if (it == _fm.end()) return true;

        Key key{it->first, mask.width, mask.height};
        auto cached = _cache.find(key);
        if (cached == _cache.end()) {
            std::vector<uint8_t> px;
            if (!app::rasterize_frame_mask(it->second, mask.width, mask.height,
                                           px, error))
                return false;
            cached = _cache.emplace(key, std::move(px)).first;
        }
        const std::vector<uint8_t>& px = cached->second;
        for (size_t i = 0; i < mask.data.size() && i < px.size(); i++)
            if (!px[i]) mask.data[i] = 0;
        return true;
    }

private:
    struct Key {
        std::string camera;
        int w, h;
        bool operator<(const Key& o) const {
            if (camera != o.camera) return camera < o.camera;
            if (w != o.w) return w < o.w;
            return h < o.h;
        }
    };
    std::map<std::string, app::FrameMask> _fm;
    std::map<Key, std::vector<uint8_t>> _cache;
};
#endif

std::string lower_ext(const std::string& path) {
    std::string e = fs::path(path).extension().string();
    for (auto& c : e) c = (char)std::tolower((unsigned char)c);
    return e;
}

// base / sub, where an empty `sub` means base itself (and not "base/").
fs::path under(const std::string& base, const std::string& sub) {
    return sub.empty() ? fs::path(base) : fs::path(base) / sub;
}

// The clicks that prompt this input; an unnamed source is the single-input case.
std::vector<MaskClick> clicks_for(const PrepJob& job, const PrepInput& in) {
    std::vector<MaskClick> out;
    for (const MaskClick& c : job.mask_clicks)
        if (c.source.empty() || c.source == in.path) out.push_back(c);
    return out;
}

std::string round_to(double v, int decimals) {
    char b[64];
    std::snprintf(b, sizeof b, "%.*f", decimals, v);
    return b;
}

std::string human_duration(double seconds) {
    if (seconds < 1.0) return lmsg::dur_moment.get();
    if (seconds < 90.0) return fmt(lmsg::dur_seconds, {round_to(seconds, 0)});
    if (seconds < 5400.0)
        return fmt(lmsg::dur_minutes, {round_to(seconds / 60.0, 0)});
    return fmt(lmsg::dur_hours, {round_to(seconds / 3600.0, 1)});
}

// The adaptive pass writes nothing, so it reports its own share of the source.
class ScanProgress {
public:
    using Clock = std::chrono::steady_clock;

    ScanProgress(const DatasetPrepSinks& sinks, int64_t frames)
        : _sinks(&sinks), _total(frames), _last(Clock::now()) {}

    void begin(std::string name) {
        _name = std::move(name);
        // One bar over every input: a new label would start it over.
        if (_base == 0) {
            if (_sinks->enter) _sinks->enter(Stage::Frames, line(_base));
        } else if (_sinks->detail) {
            _sinks->detail(Stage::Frames, line(_base));
        }
        if (_sinks->fraction) _sinks->fraction(Stage::Frames, share(_base));
        if (_total > 0 && _sinks->log)
            _sinks->log(Stage::Frames, line(_base), false);
    }

    void update(int64_t done, int64_t total) {
        const int64_t at = _total > 0 ? _base + done : done;
        if (_total <= 0) _total = total;
        if (_sinks->fraction) _sinks->fraction(Stage::Frames, share(at));
        const auto now = Clock::now();
        if (now - _last < std::chrono::milliseconds(150)) return;
        _last = now;
        if (_sinks->detail) _sinks->detail(Stage::Frames, line(at));
    }

    void finish(int64_t frames) { _base += frames; }

private:
    float share(int64_t at) const {
        return _total > 0 ? (float)std::min(1.0, (double)at / (double)_total)
                          : -1.0f;
    }
    std::string line(int64_t at) const {
        return fmt(lmsg::scanning_motion,
                   {(long long)at, (long long)_total, _name});
    }

    const DatasetPrepSinks* _sinks;
    int64_t _total = 0, _base = 0;
    std::string _name;
    Clock::time_point _last;
};

// Wall-clock rate limiting keeps progress useful for both fast decode and slow
// segmentation while counts still update every frame.
class RateLimitedProgress {
public:
    using Clock = std::chrono::steady_clock;

    RateLimitedProgress(const DatasetPrepSinks& sinks, Stage stage,
                        const spirula::i18n::Msg& noun, StageTally& tally)
        : _sinks(&sinks), _stage(stage), _noun(&noun), _tally(&tally),
          _base(tally.done), _start(Clock::now()), _last(_start) {}

    void update(int64_t in_segment, bool force = false) {
        const auto now = Clock::now();
        // Never backwards: an input that reports nothing still leaves the bar
        // where the last one left it.
        _tally->done = std::max(_tally->done, _base + in_segment);
        const int64_t done = _tally->done;
        _total = _tally->total;
        // The counter itself is cheap and drives the bar, so it is not
        // rate-limited; only the sentence built from it is.
        if (_sinks->count) _sinks->count(_stage, done, _total);
        const double since =
            std::chrono::duration<double>(now - _last).count();
        if (!force && (done == _reported || since < 2.0)) return;
        _reported = done;
        _last = now;
        // The rate is measured from the first item, not from the start: the
        // several seconds a checkpoint takes to reach the GPU would otherwise
        // be spread over every frame and put the first estimate out by 3x.
        if (_anchor_done < 0) {
            _anchor_done = done;
            _start = now;
        }
        const double elapsed = std::chrono::duration<double>(now - _start).count();
        const int64_t measured = done - _anchor_done;
        // Keep rate and estimate in one localized sentence; their order differs by
        // language.
        const std::string noun = _noun->get();
        if (measured <= 0 || elapsed <= 0.5) {
            say(_total > 0 ? fmt(lmsg::prog_count_total, {noun, done, _total})
                           : fmt(lmsg::prog_count, {noun, done}));
            return;
        }
        const double per = elapsed / (double)measured;
        const std::string rate =
            per >= 0.5 ? fmt(lmsg::rate_each, {round_to(per, 1)})
                       : fmt(lmsg::rate_per_second, {round_to(1.0 / per, 0)});
        if (_total <= 0)
            say(fmt(lmsg::prog_count_rate, {noun, done, rate}));
        else if (_total > done)
            say(fmt(lmsg::prog_count_total_rate_eta,
                    {noun, done, _total, rate,
                     human_duration(per * (double)(_total - done))}));
        else
            say(fmt(lmsg::prog_count_total_rate, {noun, done, _total, rate}));
    }

private:
    // The same sentence in both places: under the step's bar, where it is the
    // answer to "how long", and in the log, which keeps the history.
    void say(const std::string& s) {
        if (_sinks->detail) _sinks->detail(_stage, s);
        if (_sinks->log) _sinks->log(_stage, s, /*detail=*/true);
    }

    const DatasetPrepSinks* _sinks;
    Stage _stage;
    const spirula::i18n::Msg* _noun;
    StageTally* _tally;
    int64_t     _base = 0;           // the tally when this input started
    int64_t     _total = 0;
    int64_t     _reported = -1;
    int64_t     _anchor_done = -1;   // count at the first report; see update()
    Clock::time_point _start, _last;
};

// One frame is written every this many source frames, from the kept frame rate
// this input asked for and what the container says it holds.
int frame_skip(float fps, double src_fps) {
    if (!(fps > 0.0f)) return 1;
    return std::max(1, (int)std::lround(src_fps / std::max(fps, 0.01f)));
}

// How many of a video's frames its clip holds.
int64_t clip_length(const PrepInput& in, double src_fps, int64_t src_frames) {
    if (!in.clipped()) return src_frames;
    return app::clip_frames(in.clip_start, in.clip_end, src_fps).length(src_frames);
}

// What a video is expected to yield, for the step's bar. The extraction loop
// stops on the real end of stream either way.
int64_t expected_frames(const PrepJob& job, float fps, double src_fps,
                        int64_t src_frames, int tracks) {
    int64_t expect = src_frames > 0
                         ? (src_frames / frame_skip(fps, src_fps)) * (int64_t)tracks
                         : 0;
    if (job.selection.max_frames > 0 &&
        (expect == 0 || expect > (int64_t)job.selection.max_frames * tracks))
        expect = (int64_t)job.selection.max_frames * tracks;
    return expect;
}

}  // namespace

bool is_video_path(const std::string& path) {
    const std::string e = lower_ext(path);
    for (const char* v : kVideoExtensions)
        if (e == v) return true;
    return false;
}

bool is_dual_fisheye_path(const std::string& path) {
    return lower_ext(path) == ".insv" || lower_ext(path) == ".osv";
}

bool is_pano360_path(const std::string& path) {
    return lower_ext(path) == ".360";
}

bool is_packed_lens_path(const std::string& path) {
    const std::string e = lower_ext(path);
    return e == ".insp" || e == ".lrv" || e == ".prx";
}

int probe_packed_lenses(const std::string& dir) {
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, kWalk, ec), end;
         !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || lower_ext(it->path().string()) != ".insp")
            continue;
        int w = 0, h = 0, ch = 0;
        if (!stbi_info(it->path().string().c_str(), &w, &h, &ch)) continue;
        bool exact = false;
        return app::packed_lens_count(w, h, exact);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// The ffmpeg fallback, on its own
// ---------------------------------------------------------------------------


bool ffmpeg_extract_frame(const std::string& ffmpeg_exe, const std::string& video,
                          double seconds, const std::string& out_path,
                          const std::atomic<bool>& cancel,
                          const FfmpegStillOpts& opts) {
    return ffmpeg_extract_frames(ffmpeg_exe, video, seconds, {opts.track}, {out_path},
                                 cancel, opts);
}

bool ffmpeg_extract_frames(const std::string& ffmpeg_exe, const std::string& video,
                           double seconds, const std::vector<int>& tracks,
                           const std::vector<std::string>& out_paths,
                           const std::atomic<bool>& cancel, const FfmpegStillOpts& opts) {
    if (!proc::command_exists(ffmpeg_exe) || out_paths.empty() || tracks.size() != out_paths.size())
        return false;
    std::error_code ec;
    for (const std::string& p : out_paths) fs::remove(p, ec);
    char ts[32];
    std::snprintf(ts, sizeof ts, "%.3f", seconds > 0.0 ? seconds : 0.0);
    // -ss before -i: seek first, decode one frame, stop. The other order
    // decodes the whole file up to that point, which on a ten-minute capture
    // is the difference between a preview and a coffee break.
    std::vector<std::string> argv{ffmpeg_exe, "-nostdin", "-y"};
    // A 360 capture's geometry is the EAC layout, not the display matrix.
    if (!opts.auto_rotate || opts.eac.valid()) argv.push_back("-noautorotate");
    if (opts.keyframe)
        argv.insert(argv.end(), {"-skip_frame", "nokey", "-noaccurate_seek"});
    argv.insert(argv.end(), {"-ss", ts, "-i", video});
    if (opts.eac.valid()) {
        argv.insert(argv.end(), {"-filter_complex",
                                 app::pano360_graph(opts.eac, ""), "-map",
                                 std::string("[") + app::pano360_canvas_pad() + "]",
                                 "-frames:v", "1", "-q:v", "2", out_paths[0]});
    } else {
        // One output per track from the one run: a rig's streams share the
        // seek and decode side by side.
        for (size_t i = 0; i < tracks.size(); i++) {
            // One track 0 is ffmpeg's own pick, as it always was here.
            if (tracks.size() > 1 || tracks[i] > 0)
                argv.insert(argv.end(), {"-map", "0:v:" + std::to_string(tracks[i])});
            if (opts.max_side > 0) {
                const std::string side = std::to_string(opts.max_side);
                argv.insert(argv.end(), {"-vf", "scale=w='min(iw," + side + ")':h='min(ih," +
                                                    side + ")':force_original_aspect_ratio=decrease"});
            }
            argv.insert(argv.end(), {"-frames:v", "1", "-q:v", "2", out_paths[i]});
        }
    }
    proc::ProcessOptions run;
    run.argv = std::move(argv);
    run.cancel = &cancel;
    const size_t outputs = opts.eac.valid() ? 1 : out_paths.size();
    bool ok = exited_cleanly(proc::run_process(run));
    for (size_t i = 0; i < outputs && ok; i++)
        ok = fs::exists(out_paths[i], ec) && fs::file_size(out_paths[i], ec) > 0;
    if (!ok)
        for (const std::string& p : out_paths) fs::remove(p, ec);
    return ok;
}

int probe_video_tracks(const std::string& ffmpeg_exe, const std::string& path,
                       const std::atomic<bool>& cancel) {
#ifdef SS_HAVE_VIDEO
    {
        std::string err;
        const std::vector<std::pair<int, int>> tracks = app::video_track_sizes(path, err);
        if (!tracks.empty()) return (int)tracks.size();
    }
#endif
    VideoFacts facts;
    if (ffmpeg_probe_video(ffmpeg_exe, path, facts, cancel)) return (int)facts.tracks.size();
    return 0;
}

std::vector<std::string> lens_dirs(const PrepJob& job, const PrepInput& in) {
    std::vector<std::string> out;
    // One lens of the file keeps its own folder, so what is keyed by it -- the
    // file's lens calibration (sfm/core/LensCalibration.h), a drawn area, a
    // clicked prompt -- still finds it.
    if (in.active_lens >= 0 && !in.pano360.valid())
        return {"cam" + std::to_string(in.active_lens)};
    for (int k = 0; in.packed_lenses >= 2 && k < in.packed_lenses; k++)
        out.push_back("cam" + std::to_string(k));
    if (!out.empty() || !in.is_video) return out;
    if (in.pano360.valid()) {
        for (const app::Pano360View& v : app::pano360_views(in.pano360, job.pano))
            if (!v.dir.empty()) out.push_back(v.dir);
        if (out.size() < 2) out.clear();
        return out;
    }
    for (int t = 0; in.video_tracks >= 2 && t < in.video_tracks; t++)
        out.push_back("cam" + std::to_string(t));
    return out;
}

std::vector<std::string> stencil_cameras(const PrepJob& job, const PrepInput& in) {
    std::vector<std::string> out;
    for (const SubCamera& sc : in.subcameras) out.push_back(sc.rel);
    if (out.empty() && !in.pano360.valid() && !is_pano360_path(in.path))
        out = lens_dirs(job, in);
    // The other lens of a file cut to one writes nothing, whatever it has drawn.
    if (in.active_lens >= 0) return out;
    for (const auto& [camera, cs] : in.stencil.cameras)
        if (std::find(out.begin(), out.end(), camera) == out.end()) out.push_back(camera);
    if (out.empty()) out.push_back("");
    return out;
}

std::vector<std::vector<std::string>> input_sequences(const PrepJob& job,
                                                      const PrepInput& in) {
    auto join = [](const std::string& a, const std::string& b) {
        return a.empty() ? b : b.empty() ? a : a + "/" + b;
    };
    std::vector<std::vector<std::string>> out;
    if (!in.sequential) return out;
    if (in.subcameras.empty()) {
        out.emplace_back();
        for (const std::string& lens : lens_dirs(job, in))
            out.back().push_back(join(in.subdir, lens));
        if (out.back().empty()) out.back().push_back(in.subdir);
        return out;
    }
    bool nested = false;
    for (const SubCamera& sc : in.subcameras)
        nested = nested || sc.rel.find('/') != std::string::npos;
    std::vector<std::string> tops;
    for (const SubCamera& sc : in.subcameras) {
        const std::string top = nested ? sc.rel.substr(0, sc.rel.find('/')) : std::string();
        const size_t at = (size_t)(std::find(tops.begin(), tops.end(), top) - tops.begin());
        if (at == tops.size()) {
            tops.push_back(top);
            out.emplace_back();
        }
        out[at].push_back(join(in.subdir, sc.rel));
    }
    return out;
}

Pano360Probe probe_pano360(const std::string& ffmpeg_exe,
                           const std::string& path,
                           const std::atomic<bool>& cancel) {
    Pano360Probe out;
    std::vector<std::pair<int, int>> tracks;
#ifdef SS_HAVE_VIDEO
    {
        std::string err;
        tracks = app::video_track_sizes(path, err);
    }
#endif
    if (tracks.empty()) {
        VideoFacts facts;
        if (ffmpeg_probe_video(ffmpeg_exe, path, facts, cancel))
            tracks = facts.tracks;
    }
    if (tracks.size() != 2 || tracks[0] != tracks[1]) return out;
    app::Pano360Meta meta;
#ifdef SS_TOOL_SFM
    // What the camera says it wrote beats what the frame size suggests: two
    // GoPro generations pack 5952x1920 differently and only the tag tells them
    // apart.
    const sfm::VideoProjection pr = sfm::video_projection(path);
    meta = app::Pano360Meta{pr.name, pr.mode};
#endif
    const int w = tracks[0].first, h = tracks[0].second;
    if (!app::pano360_detect(2, w, h, meta, out.layout))
        out.unsupported = app::pano360_unsupported(2, w, h, meta);

    return out;
}

namespace {

// The last component, without a trailing separator ("a/b/" -> "b").
std::string leaf_name(const fs::path& p) {
    return p.filename().empty() ? p.parent_path().filename().string()
                                : p.filename().string();
}

bool named(const fs::path& p, const char* what) {
    std::string n = leaf_name(p);
    for (auto& c : n) c = (char)std::tolower((unsigned char)c);
    return n == what;
}

// A folder that exists and has at least one image in it, at any depth. Stops at
// the first one: this runs on the UI thread, and the tree can hold thousands.
bool any_image(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_directory(p, ec)) return false;
    for (fs::recursive_directory_iterator it(p, kWalk, ec), end; !ec && it != end;
         it.increment(ec))
        if (it->is_regular_file(ec) && is_image_file(it->path())) return true;
    return false;
}

}  // namespace

bool folder_has_images(const std::string& dir) { return any_image(dir); }

bool folder_has_heif(const std::string& dir) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return false;
    for (fs::recursive_directory_iterator it(dir, kWalk, ec), end; !ec && it != end;
         it.increment(ec))
        if (it->is_regular_file(ec) && is_heif_path(it->path().string())) return true;
    return false;
}

namespace {

// Recursion for camera_subfolders. Collects the folder itself when it holds an
// image directly, then descends -- one readdir per folder, which is what
// answering both questions at once costs.
void collect_image_folders(const fs::path& dir, const std::string& rel, int depth,
                           std::vector<std::string>& out) {
    if (out.size() >= kMaxCameraFolders) return;
    std::vector<fs::path> sub;
    bool here = false;
    std::error_code ec;
    for (fs::directory_iterator it(dir, kWalk, ec), end; !ec && it != end;
         it.increment(ec)) {
        if (it->is_directory(ec)) {
            if (!is_mask_folder(it->path().string()) &&
                !is_mask_edits_folder(it->path().string()) &&
                !is_feature_mask_folder(it->path().string()))
                sub.push_back(it->path());
        } else if (!here && it->is_regular_file(ec) && is_image_file(it->path())) {
            here = true;
        }
    }
    if (here) out.push_back(rel);
    if (depth >= kMaxCameraFolderDepth) return;
    std::sort(sub.begin(), sub.end());
    for (const fs::path& s : sub)
        collect_image_folders(s, rel.empty() ? s.filename().string()
                                             : rel + "/" + s.filename().string(),
                              depth + 1, out);
}

}  // namespace

std::vector<std::string> camera_subfolders(const std::string& dir) {
    std::vector<std::string> out;
    collect_image_folders(dir, "", 0, out);
    return out;
}

std::vector<CameraGroup> camera_groups(const std::vector<PrepInput>& inputs) {
    std::vector<CameraGroup> out;
    for (size_t i = 0; i < inputs.size(); i++) {
        const PrepInput& in = inputs[i];
        if (in.subcameras.empty()) {
            out.push_back({i, -1, in.subdir});
            continue;
        }
        for (size_t k = 0; k < in.subcameras.size(); k++) {
            const std::string& rel = in.subcameras[k].rel;
            std::string full = in.subdir;
            if (!rel.empty()) full = full.empty() ? rel : full + "/" + rel;
            out.push_back({i, (int)k, full});
        }
    }
    return out;
}

std::vector<std::string> camera_group_models(const std::vector<PrepInput>& inputs,
                                             const std::vector<CameraGroup>& groups,
                                             const std::string& fallback) {
    std::vector<std::string> out;
    out.reserve(groups.size());
    std::string above = fallback;
    for (const CameraGroup& g : groups) {
        const std::string& m = group_model(inputs, g);
        if (!m.empty()) above = m;
        out.push_back(above);
    }
    return out;
}

// A camera .xml next to a point-cloud .ply, or a .psx project, which is what
// MetashapeParser probes for.
static bool metashape_export_here(const fs::path& p) {
    std::error_code ec;
    bool has_xml = false, has_ply = false;
    for (fs::directory_iterator it(p, ec), end; !ec && it != end;
         it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::string e = it->path().extension().string();
        for (auto& c : e) c = (char)std::tolower((unsigned char)c);
        if (e == ".psx") return true;
        has_xml = has_xml || e == ".xml";
        has_ply = has_ply || e == ".ply";
    }
    return has_xml && has_ply;
}

// A COLMAP model written straight into the folder rather than under sparse/,
// the last place ColmapParser looks. points3D is optional, as it is there.
static bool colmap_model_here(const fs::path& p) {
    std::error_code ec;
    for (const char* base : {"cameras", "images"})
        if (!fs::exists(p / (std::string(base) + ".bin"), ec) &&
            !fs::exists(p / (std::string(base) + ".txt"), ec))
            return false;
    return true;
}

// No photograph and no folder to hold one: `sparse/0`, or a model exported on
// its own. A reconstruction to look at, not a dataset to train on.
static bool nothing_beside_model(const fs::path& p) {
    std::error_code ec;
    for (fs::directory_iterator it(p, kWalk, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_directory(ec) || is_image_file(it->path())) return false;
    return true;
}

bool folder_looks_like_dataset(const std::string& dir) {
    std::error_code ec;
    const fs::path p(dir);
    if (fs::exists(p / "transforms.json", ec) ||
        fs::is_directory(p / "sparse", ec) || fs::is_directory(p / "colmap", ec))
        return true;
    return (colmap_model_here(p) && !nothing_beside_model(p)) || metashape_export_here(p);
}

// A folder is the run's leftover only if the run would write it. When images/
// or masks/ under the output IS an input, it is the capture.
static bool is_input_folder(const fs::path& dir,
                            const std::vector<PrepInput>& inputs, bool masks) {
    std::error_code ec;
    for (const PrepInput& in : inputs) {
        const std::string& p = masks ? in.mask_dir : in.path;
        if (!p.empty() && fs::equivalent(dir, p, ec)) return true;
    }
    return false;
}

WorkspaceState probe_workspace(const std::string& workspace,
                               const std::vector<PrepInput>& inputs) {
    WorkspaceState st;
    std::error_code ec;
    const fs::path ws(workspace);
    if (workspace.empty() || !fs::is_directory(ws, ec)) return st;
    {
        std::ifstream list(ws / kSkippedListFile);
        std::string head;
        if (std::getline(list, head) && head.rfind("# ", 0) == 0) st.sorted_rule = head.substr(2);
        while (!st.sorted_rule.empty() && st.sorted_rule.back() == '\r') st.sorted_rule.pop_back();
    }

    auto is_input = [&](const fs::path& dir, bool masks) {
        return is_input_folder(dir, inputs, masks);
    };
    auto has_content = [&](const fs::path& p) {
        return fs::is_directory(p, ec) && !fs::is_empty(p, ec);
    };

    st.frames = has_content(ws / "images") && !is_input(ws / "images", false);
    st.masks = (has_content(ws / "masks") && !is_input(ws / "masks", true)) ||
               has_content(ws / kFeatureMaskDirName);
    for (const PrepInput& in : inputs)
        st.input_masks = st.input_masks || (!in.mask_dir.empty() && has_content(in.mask_dir));
    st.features = has_content(ws / "features") || fs::exists(ws / "matches.bin", ec) ||
                  fs::exists(ws / "database.db", ec);
    // Stricter than folder_looks_like_dataset, which answers "where should a
    // dropped folder go" and takes an empty sparse/ for a model. An empty one
    // is a directory somebody made, and reconstructing into it is right.
    st.model = has_content(ws / "sparse") || has_content(ws / "colmap") ||
               fs::exists(ws / "transforms.json", ec) ||
               colmap_model_here(ws) || metashape_export_here(ws);
    st.geometry = has_content(ws / "normals") || has_content(ws / "depths");
    st.dense = spirula::dense::artifact_complete(ws.string(), true);
    st.record = fs::exists(ws / kDatasetRecordFile, ec);
    const fs::path resume = ws / sfm::resume::kDir;
    st.extracted = has_content(ws / "features") &&
                   fs::exists(resume / sfm::resume::kExtractSig, ec);
    if (st.extracted) {
        const std::string key = sfm::resume::kSignedImages;
        std::ifstream sig(resume / sfm::resume::kExtractSig);
        for (std::string line; std::getline(sig, line);)
            if (line.rfind(key, 0) == 0) st.extracted_images = line.substr(key.size());
    }
    st.matched = fs::exists(ws / "matches.bin", ec) &&
                 fs::exists(resume / sfm::resume::kMatchSig, ec);
    st.matching_part = fs::exists(resume / sfm::resume::kMatchJournal, ec);
    app::lidar::AlignedWith aligned;
    st.aligned = app::lidar::read_aligned_with(workspace, aligned);
    st.aligned_clouds = aligned.clouds;
    st.aligned_kept_frame = aligned.mode == app::lidar::AlignMode::Keep;
    return st;
}

std::vector<std::string> workspace_artifacts(const std::string& workspace,
                                             const std::vector<PrepInput>& inputs) {
    std::vector<std::string> out;
    std::error_code ec;
    const fs::path ws(workspace);
    if (workspace.empty() || !fs::is_directory(ws, ec)) return out;

    auto add = [&](const char* name) {
        const fs::path p = ws / name;
        if (fs::is_directory(p, ec) ? !fs::is_empty(p, ec) : fs::exists(p, ec))
            out.push_back(p.string());
    };
    if (!is_input_folder(ws / "images", inputs, false)) add("images");
    if (!is_input_folder(ws / "masks", inputs, true)) add("masks");
    for (const char* name : {kFeatureMaskDirName, "features", "sparse", "colmap",
                             "normals", "depths",
                             ".progress", sfm::resume::kDir, "matches.bin",
                             "matches.bin.bak", "database.db", kDatasetRecordFile,
                             ".spirula-recon", ".spirula-frames"})
        add(name);
    return out;
}

bool is_mask_folder(const std::string& path) {
    return named(fs::path(path), "masks");
}

bool is_mask_edits_folder(const std::string& path) {
    return named(fs::path(path), mask::kLayerDirName);
}

bool is_feature_mask_folder(const std::string& path) {
    return named(fs::path(path), kFeatureMaskDirName);
}

void discard_rebuilt_frame_intermediates(const std::string& workspace) {
    const fs::path ws(workspace);
    remove_tree(ws / "features");
    remove_tree(ws / sfm::resume::kDir);
    std::error_code ec;
    fs::remove(ws / "matches.bin", ec);
}

void resolve_photo_folder(const std::string& picked, std::string& images,
                          std::string& masks) {
    std::error_code ec;
    const fs::path p = fs::absolute(picked, ec);
    images = p.string();
    masks.clear();
    // For a dataset folder, index images/ rather than the folder containing masks
    // and reconstruction artifacts.
    if (any_image(p / "images")) images = (p / "images").string();
    // The masks belong beside the images: under the folder that holds them, or
    // -- when the folder IS the images/ of a dataset -- next to it.
    std::vector<fs::path> candidates{fs::path(images) / "masks"};
    if (named(images, "images"))
        candidates.push_back(fs::path(images).parent_path() / "masks");
    for (const fs::path& cand : candidates) {
        if (fs::is_directory(cand, ec) && any_image(cand)) {
            masks = cand.string();
            break;
        }
    }
}

std::string planned_image_dir(const std::vector<PrepInput>& inputs,
                              const std::string& workspace, PhotoImport mode) {
    std::error_code ec;
    if (reads_photos_in_place(inputs, mode))
        return fs::absolute(inputs[0].path, ec).string();
    return workspace.empty() ? std::string()
                             : (fs::path(workspace) / "images").string();
}
namespace {

bool sidecar_fields(const JsonValue& v,
                    std::initializer_list<const char*> allowed,
                    const char* what, std::string& error) {
    if (!v.is_object()) {
        error = std::string(what) + " is not an object";
        return false;
    }
    std::set<std::string> seen;
    for (const auto& kv : v.obj) {
        if (!seen.emplace(kv.first).second) {
            error = std::string(what) + " has duplicate field " + kv.first;
            return false;
        }
        bool known = false;
        for (const char* key : allowed)
            if (kv.first == key) { known = true; break; }
        if (!known) {
            error = std::string(what) + " has unknown field " + kv.first;
            return false;
        }
    }
    return true;
}

const JsonValue& sidecar_required(const JsonValue& v, const char* key,
                                  const char* what) {
    const JsonValue* out = v.find(key);
    if (!out) throw std::runtime_error(std::string(what) + " is missing " + key);
    return *out;
}

std::string sidecar_string(const JsonValue& v, const char* key,
                           const char* what, bool allow_empty = false) {
    const JsonValue& value = sidecar_required(v, key, what);
    if (value.type != JsonValue::Type::String ||
        (!allow_empty && value.str.empty()))
        throw std::runtime_error(std::string(what) + " has invalid " + key);
    return value.str;
}

bool sidecar_bool(const JsonValue& v, const char* key, const char* what) {
    const JsonValue& value = sidecar_required(v, key, what);
    if (value.type != JsonValue::Type::Bool)
        throw std::runtime_error(std::string(what) + " has invalid " + key);
    return value.b;
}

std::string sidecar_u64(uint64_t value) { return std::to_string(value); }

uint64_t sidecar_parse_u64(const JsonValue& value, const char* what) {
    if (value.type != JsonValue::Type::String || value.str.empty() ||
        value.str[0] == '-')
        throw std::runtime_error(std::string(what) + " is not a decimal string");
    size_t at = 0;
    unsigned long long n = 0;
    try {
        n = std::stoull(value.str, &at, 10);
    } catch (...) {
        throw std::runtime_error(std::string(what) + " is not a decimal string");
    }
    if (at != value.str.size() ||
        n > (unsigned long long)std::numeric_limits<uint64_t>::max())
        throw std::runtime_error(std::string(what) + " is out of range");
    return (uint64_t)n;
}

int32_t sidecar_parse_i32(const JsonValue& value, const char* what) {
    if (value.type != JsonValue::Type::String || value.str.empty())
        throw std::runtime_error(std::string(what) + " is not a decimal string");
    size_t at = 0;
    long long n = 0;
    try {
        n = std::stoll(value.str, &at, 10);
    } catch (...) {
        throw std::runtime_error(std::string(what) + " is not a decimal string");
    }
    if (at != value.str.size() ||
        n < std::numeric_limits<int32_t>::min() ||
        n > std::numeric_limits<int32_t>::max())
        throw std::runtime_error(std::string(what) + " is out of range");
    return (int32_t)n;
}

void sidecar_check_source_id(const std::string& id, const char* what) {
    bool valid = id.size() == 71 && id.compare(0, 7, "sha256:") == 0;
    for (size_t i = 7; valid && i < id.size(); ++i)
        valid = (id[i] >= '0' && id[i] <= '9') ||
                (id[i] >= 'a' && id[i] <= 'f');
    if (!valid) throw std::runtime_error(std::string("invalid ") + what);
}

bool sidecar_safe_name(const std::string& name) {
    if (name.empty() || name.find('\0') != std::string::npos) return false;
    const fs::path path = fs::u8path(name);
    if (path.empty() || path.is_absolute() || path.has_root_name() ||
        path.has_root_directory() || path.lexically_normal() != path)
        return false;
    for (const fs::path& part : path)
        if (part == fs::path(".") || part == fs::path("..")) return false;
    return path.generic_string() == name;
}
fs::path sidecar_output_path(const fs::path& image_root,
                             const std::string& name) {
    const fs::path output = image_root / fs::u8path(name);
    std::error_code ec;
    const fs::path root_real = fs::weakly_canonical(image_root, ec);
    const fs::path output_real = fs::weakly_canonical(output, ec);
    if (ec || !inside(output_real, root_real) ||
        !fs::is_regular_file(output, ec))
        throw std::runtime_error("fallback output path is unsafe");
    return output;
}


void sidecar_nullable_u64(JsonWriter& w, const char* key, uint64_t value) {
    if (value == video::kUnknownOrdinal) w.field_raw(key, "null");
    else w.field(key, sidecar_u64(value));
}

void sidecar_nullable_i64(JsonWriter& w, const char* key, bool present,
                          int64_t value) {
    if (!present) w.field_raw(key, "null");
    else w.field(key, std::to_string(value));
}

const JsonValue* sidecar_nullable(const JsonValue& v, const char* key,
                                  const char* what) {
    const JsonValue& value = sidecar_required(v, key, what);
    if (value.is_null()) return nullptr;
    return &value;
}

uint64_t sidecar_nullable_u64(const JsonValue& v, const char* key,
                              const char* what) {
    const JsonValue* value = sidecar_nullable(v, key, what);
    return value ? sidecar_parse_u64(*value, what) : video::kUnknownOrdinal;
}

int64_t sidecar_nullable_i64(const JsonValue& v, const char* key,
                             const char* what) {
    const JsonValue* value = sidecar_nullable(v, key, what);
    if (!value) return 0;
    if (value->type != JsonValue::Type::String || value->str.empty())
        throw std::runtime_error(std::string(what) + " is not a decimal string");
    size_t at = 0;
    long long n = 0;
    try {
        n = std::stoll(value->str, &at, 10);
    } catch (...) {
        throw std::runtime_error(std::string(what) + " is not a decimal string");
    }
    if (at != value->str.size())
        throw std::runtime_error(std::string(what) + " is not a decimal string");
    return (int64_t)n;
}

const char* sidecar_timing_kind(video::TimingKind kind) {
    switch (kind) {
        case video::TimingKind::SourceExact: return "source_exact";
        case video::TimingKind::SourceDerived: return "source_derived";
        case video::TimingKind::ExportDerived: return "export_derived";
        default: return "missing";
    }
}

video::TimingKind parse_sidecar_timing_kind(const std::string& kind) {
    if (kind == "source_exact") return video::TimingKind::SourceExact;
    if (kind == "source_derived") return video::TimingKind::SourceDerived;
    if (kind == "export_derived") return video::TimingKind::ExportDerived;
    throw std::runtime_error("invalid timing kind");
}

void validate_sidecar_timing(const video::FrameTiming& timing) {
    if (timing.kind == video::TimingKind::ExportDerived) {
        if (timing.presentation_ordinal != video::kUnknownOrdinal ||
            timing.decode_ordinal != video::kUnknownOrdinal || timing.has_pts ||
            timing.has_dts || timing.has_duration)
            throw std::runtime_error("fallback timing invents source identity");
        return;
    }
    if ((timing.kind != video::TimingKind::SourceExact &&
         timing.kind != video::TimingKind::SourceDerived) ||
        timing.presentation_ordinal == video::kUnknownOrdinal ||
        !timing.has_pts || timing.time_base_num <= 0 || timing.time_base_den <= 0)
        throw std::runtime_error("source timing is incomplete");
}

void write_sidecar_timing(JsonWriter& w, const video::FrameTiming& timing) {
    validate_sidecar_timing(timing);
    w.key("timing").object();
    w.field("kind", sidecar_timing_kind(timing.kind));
    sidecar_nullable_u64(w, "presentation_ordinal",
                         timing.presentation_ordinal);
    sidecar_nullable_u64(w, "decode_ordinal", timing.decode_ordinal);
    w.field("stream_index", sidecar_u64(timing.stream_index));
    w.field("discontinuity_segment", sidecar_u64(timing.discontinuity_segment));
    sidecar_nullable_i64(w, "pts", timing.has_pts, timing.pts);
    sidecar_nullable_i64(w, "dts", timing.has_dts, timing.dts);
    sidecar_nullable_i64(w, "duration", timing.has_duration, timing.duration);
    w.field("time_base_num", std::to_string(timing.time_base_num));
    w.field("time_base_den", std::to_string(timing.time_base_den));
    w.field("has_pts", timing.has_pts);
    w.field("has_dts", timing.has_dts);
    w.field("has_duration", timing.has_duration);
    w.end();
}

void parse_sidecar_timing(const JsonValue& value, video::FrameTiming& timing) {
    std::string error;
    if (!sidecar_fields(value,
                        {"kind", "presentation_ordinal", "decode_ordinal",
                         "stream_index", "discontinuity_segment", "pts", "dts",
                         "duration", "time_base_num", "time_base_den", "has_pts",
                         "has_dts", "has_duration"},
                        "timing", error))
        throw std::runtime_error(error);
    timing = video::FrameTiming{};
    timing.kind = parse_sidecar_timing_kind(
        sidecar_string(value, "kind", "timing"));
    timing.presentation_ordinal =
        sidecar_nullable_u64(value, "presentation_ordinal",
                             "timing presentation ordinal");
    timing.decode_ordinal =
        sidecar_nullable_u64(value, "decode_ordinal", "timing decode ordinal");
    const uint64_t stream = sidecar_parse_u64(
        sidecar_required(value, "stream_index", "timing"), "timing stream index");
    const uint64_t segment = sidecar_parse_u64(
        sidecar_required(value, "discontinuity_segment", "timing"),
        "timing discontinuity segment");
    if (stream > std::numeric_limits<uint32_t>::max() ||
        segment > std::numeric_limits<uint32_t>::max())
        throw std::runtime_error("timing stream index is out of range");
    timing.stream_index = (uint32_t)stream;
    timing.discontinuity_segment = (uint32_t)segment;
    timing.has_pts = sidecar_bool(value, "has_pts", "timing");
    timing.has_dts = sidecar_bool(value, "has_dts", "timing");
    timing.has_duration = sidecar_bool(value, "has_duration", "timing");
    timing.pts = sidecar_nullable_i64(value, "pts", "timing pts");
    timing.dts = sidecar_nullable_i64(value, "dts", "timing dts");
    timing.duration = sidecar_nullable_i64(value, "duration", "timing duration");
    timing.time_base_num = sidecar_parse_i32(
        sidecar_required(value, "time_base_num", "timing"),
        "timing time base numerator");
    timing.time_base_den = sidecar_parse_i32(
        sidecar_required(value, "time_base_den", "timing"),
        "timing time base denominator");
    validate_sidecar_timing(timing);
}

bool sync_sidecar_file(const fs::path& path, std::string& error) {
#ifdef _WIN32
    const int fd = _open(path.string().c_str(), _O_RDWR | _O_BINARY);
    if (fd < 0 || _commit(fd) != 0) {
        if (fd >= 0) _close(fd);
        error = "cannot flush " + path.string();
        return false;
    }
    _close(fd);
#else
    const int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0 || ::fsync(fd) != 0) {
        if (fd >= 0) ::close(fd);
        error = "cannot flush " + path.string();
        return false;
    }
    ::close(fd);
#endif
    return true;
}

bool append_fallback_row(PrepCapture& capture, const fs::path& image_root,
                         const FrameSelectOutput& selected,
                         const std::string& original_source_id,
                         uint32_t stream_index,
                         std::string& error) {
    try {
        const std::string name = under_root(fs::path(selected.path), image_root)
                                     .generic_string();
        if (!sidecar_safe_name(name))
            throw std::runtime_error("fallback output path is unsafe");
        const fs::path output = sidecar_output_path(image_root, name);
        spirula::project::SourceRecord exported =
            spirula::project::make_source_record(output);
        exported.relation = spirula::project::SourceRelation::Export;
        exported.original_source_id = original_source_id;
        spirula::project::validate_source_record(exported);
        PrepFrameSource row;
        row.output_name = name;
        row.output_source_id = exported.source_id;
        row.export_ordinal = selected.export_ordinal;
        row.timing.kind = video::TimingKind::ExportDerived;
        row.timing.presentation_ordinal = video::kUnknownOrdinal;
        row.timing.decode_ordinal = video::kUnknownOrdinal;
        row.timing.stream_index = stream_index;
        row.timing.discontinuity_segment = 0;
        row.timing.time_base_num = 0;
        row.timing.time_base_den = 0;
        capture.frames.push_back(std::move(row));
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

}  // namespace

std::string prep_provenance_path(const std::string& workspace) {
    return (fs::path(workspace) / kPrepProvenanceFile).string();
}

bool write_prep_provenance(const std::string& workspace,
                           const std::vector<PrepCapture>& captures,
                           std::string& error) {
    try {
        const fs::path root(workspace);
        const fs::path image_root = root / "images";
        JsonWriter w;
        w.object().field("schema", kPrepProvenanceSchema).key("captures").array();
        std::vector<size_t> order(captures.size());
        for (size_t i = 0; i < captures.size(); i++) order[i] = i;
        std::set<std::string> names;
        for (size_t index : order) {
            const PrepCapture& capture = captures[index];
            sidecar_check_source_id(capture.source_id, "capture source_id");
            w.object().field("subdir", capture.subdir)
                .field("path", capture.path)
                .field("source_id", capture.source_id)
                .key("rows").array();
            std::vector<size_t> rows(capture.frames.size());
            for (size_t i = 0; i < capture.frames.size(); i++) rows[i] = i;
            std::sort(rows.begin(), rows.end(), [&](size_t a, size_t b) {
                return capture.frames[a].output_name <
                       capture.frames[b].output_name;
            });
            for (size_t row_index : rows) {
                const PrepFrameSource& row = capture.frames[row_index];
                if (!sidecar_safe_name(row.output_name) ||
                    !names.emplace(row.output_name).second)
                    throw std::runtime_error("duplicate or unsafe provenance output");
                if (row.output_source_id.empty() ||
                    row.export_ordinal == video::kUnknownOrdinal)
                    throw std::runtime_error("invalid provenance row");
                validate_sidecar_timing(row.timing);
                const fs::path output =
                    sidecar_output_path(image_root, row.output_name);
                spirula::project::SourceRecord exported =
                    spirula::project::make_source_record(output);
                if (exported.source_id != row.output_source_id)
                    throw std::runtime_error("output changed before provenance publish");
                exported.relation = spirula::project::SourceRelation::Export;
                exported.original_source_id = capture.source_id;
                spirula::project::validate_source_record(exported);
                const char* mapping_status =
                    row.timing.kind == video::TimingKind::SourceExact
                        ? "exact"
                        : row.timing.kind == video::TimingKind::SourceDerived
                              ? "derived"
                              : "unsupported";
                w.object().field("output_name", row.output_name)
                    .field("output_source_id", row.output_source_id)
                    .field("original_source_id", capture.source_id)
                    .field("relation", "export")
                    .field("mapping_status", mapping_status)
                    .field("export_ordinal", sidecar_u64(row.export_ordinal));
                write_sidecar_timing(w, row.timing);
                w.end();
            }
            w.end().end();
        }
        const std::string encoded = w.end().end().str();
        const fs::path dir = root / ".spirula";
        const fs::path target = dir / "prep-provenance.json";
        const fs::path temp = dir / "prep-provenance.json.tmp";
        std::error_code ec;
        fs::create_directories(dir, ec);
        if (ec) throw std::runtime_error("cannot create " + dir.string());
        {
            std::ofstream f(temp, std::ios::binary | std::ios::trunc);
            if (!f) throw std::runtime_error("cannot write " + temp.string());
            f.write(encoded.data(), (std::streamsize)encoded.size());
            f.flush();
            if (!f) throw std::runtime_error("cannot write " + temp.string());
        }
        if (!sync_sidecar_file(temp, error)) return false;
        fs::rename(temp, target, ec);
#ifdef _WIN32
        if (ec) {
            if (MoveFileExW(temp.wstring().c_str(), target.wstring().c_str(),
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                ec.clear();
            else
                ec = std::make_error_code(std::errc::io_error);
        }
#endif
        if (ec) {
            fs::remove(temp, ec);
            error = "cannot publish " + target.string();
            return false;
        }
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

bool read_prep_provenance(const std::string& sidecar,
                          std::vector<PrepCapture>& captures,
                          std::string& error) {
    try {
        const JsonValue root = json_parse_file(sidecar);
        static constexpr const char* kFields[] = {"schema", "captures"};
        std::string fields_error;
        if (!sidecar_fields(root,
                            {kFields[0], kFields[1]}, "provenance", fields_error))
            throw std::runtime_error(fields_error);
        if (sidecar_string(root, "schema", "provenance") !=
            kPrepProvenanceSchema)
            throw std::runtime_error("unknown provenance schema");
        const JsonValue& list = sidecar_required(root, "captures", "provenance");
        if (!list.is_array()) throw std::runtime_error("provenance captures is not an array");
        const fs::path workspace = fs::path(sidecar).parent_path().parent_path();
        const fs::path image_root = workspace / "images";
        std::set<std::string> names;
        captures.clear();
        for (const JsonValue& value : list.arr) {
            std::string capture_error;
            if (!sidecar_fields(value, {"subdir", "path", "source_id", "rows"},
                                "capture", capture_error))
                throw std::runtime_error(capture_error);
            PrepCapture capture;
            capture.subdir = sidecar_string(value, "subdir", "capture", true);
            capture.path = sidecar_string(value, "path", "capture");
            capture.source_id = sidecar_string(value, "source_id", "capture");
            sidecar_check_source_id(capture.source_id, "capture source_id");
            const JsonValue& rows = sidecar_required(value, "rows", "capture");
            if (!rows.is_array()) throw std::runtime_error("capture rows is not an array");
            for (const JsonValue& row_value : rows.arr) {
                if (!sidecar_fields(row_value,
                                    {"output_name", "output_source_id",
                                     "original_source_id", "relation",
                                     "mapping_status", "export_ordinal", "timing"},
                                    "row", capture_error))
                    throw std::runtime_error(capture_error);
                PrepFrameSource row;
                row.output_name = sidecar_string(row_value, "output_name", "row");
                if (!sidecar_safe_name(row.output_name) ||
                    !names.emplace(row.output_name).second)
                    throw std::runtime_error("unsafe or duplicate provenance output");
                row.output_source_id =
                    sidecar_string(row_value, "output_source_id", "row");
                const std::string original =
                    sidecar_string(row_value, "original_source_id", "row");
                if (original != capture.source_id)
                    throw std::runtime_error("row original source mismatch");
                const std::string mapping_status =
                    sidecar_string(row_value, "mapping_status", "row");
                if (sidecar_string(row_value, "relation", "row") != "export" ||
                    (mapping_status != "exact" && mapping_status != "derived" &&
                     mapping_status != "unsupported"))
                    throw std::runtime_error("invalid provenance mapping status");
                row.export_ordinal = sidecar_parse_u64(
                    sidecar_required(row_value, "export_ordinal", "row"),
                    "row export ordinal");
                parse_sidecar_timing(sidecar_required(row_value, "timing", "row"),
                                     row.timing);
                const char* expected_status =
                    row.timing.kind == video::TimingKind::SourceExact
                        ? "exact"
                        : row.timing.kind == video::TimingKind::SourceDerived
                              ? "derived"
                              : "unsupported";
                if (mapping_status != expected_status)
                    throw std::runtime_error("mapping status disagrees with timing");
                const fs::path output =
                    sidecar_output_path(image_root, row.output_name);
                spirula::project::SourceRecord exported =
                    spirula::project::make_source_record(output);
                if (exported.source_id != row.output_source_id)
                    throw std::runtime_error("output does not match provenance");
                exported.relation = spirula::project::SourceRelation::Export;
                exported.original_source_id = capture.source_id;
                spirula::project::validate_source_record(exported);
                capture.frames.push_back(std::move(row));
            }
            captures.push_back(std::move(capture));
        }
        return true;
    } catch (const std::exception& e) {
        captures.clear();
        error = e.what();
        return false;
    }
}


PrepResult planned_prep(const PrepJob& job) {
    PrepResult out;
    // HEIC is asked of the disk, as run() does: it cannot be read in place.
    const bool in_place = reads_photos_in_place(job.inputs, job.photo_import) &&
                          !folder_has_heif(job.inputs[0].path);
    std::error_code path_ec;
    out.image_dir = in_place ? fs::absolute(job.inputs[0].path, path_ec).string()
                    : job.workspace.empty() ? std::string()
                                            : (fs::path(job.workspace) / "images").string();
    out.image_dir_cfg = in_place ? out.image_dir : "images";

    bool needs_masks = job.mask_enable;
    for (const PrepInput& in : job.inputs)
        needs_masks = needs_masks || !in.mask_dir.empty() || !in.stencil.empty();
    if (!needs_masks) return out;

    const fs::path workspace(job.workspace);
    if (!in_place) {
        out.mask_dir = (workspace / "masks").string();
        out.mask_dir_cfg = "masks";
        return out;
    }

    const PrepInput& in = job.inputs[0];
    if (in.mask_dir.empty()) {
        out.mask_dir = (workspace / "masks").string();
        out.mask_dir_cfg = "masks";
        return out;
    }

    std::error_code ec;
    const std::string bundled = fs::absolute(in.mask_dir, ec).string();
    if (in.stencil.empty()) {
        out.mask_dir = bundled;
        out.mask_dir_cfg = bundled;
        out.mask_dir_flipped = job.flip_found_masks;
        return out;
    }

    const bool under_images = inside(fs::path(bundled), fs::path(out.image_dir));
    out.mask_dir = under_images ? bundled : (workspace / "masks").string();
    out.mask_dir_cfg = under_images ? bundled : "masks";
    return out;
}


const Backends& backends() {
    static const Backends probed = [] {
        Backends b;
#ifdef SS_HAVE_VIDEO
        b.builtin_video = true;
#else
        b.video_reason = "built without the video decoder "
                         "(-DSS_ENABLE_PATENTED=OFF)";
        b.video_note = "frames are extracted with ffmpeg";
#endif
#ifdef SS_BUILD_SAM
        b.builtin_masking = true;
#else
        b.masking_reason = "built without the segmentation module "
                           "(-DSS_BUILD_SAM=OFF)";
#endif
        return b;
    }();
    return probed;
}

// The decoder's own capability answer for THIS device; empty means yes. It
// creates the inference context, so it is only asked after a job's device
// request is frozen, at that job's first extraction.
static const std::string& native_decode_reason() {
#ifdef SS_HAVE_VIDEO
    static const std::string reason = app::video_decode_availability();
    return reason;
#else
    return backends().video_reason;
#endif
}

int DatasetPrep::count_images(const std::string& dir, const std::string& skip) {
    return (int)walk_images(dir, skip).size();
}

static std::string frame_source_identity_impl(
    const PrepJob& job, const PrepInput& in, bool content,
    const std::vector<std::pair<fs::path, fs::path>>* transferred = nullptr) {
    std::error_code ec;
    const fs::path root = fs::absolute(in.path, ec).lexically_normal();
    if (ec) return {};
    if (!in.is_video &&
        (reads_photos_in_place(job.inputs, job.photo_import) ||
         fs::equivalent(root, fs::path(job.workspace) / "images", ec)))
        return "in-dataset";
    ec.clear();
    std::vector<fs::path> files;
    if (transferred) {
        for (const auto& file : *transferred) files.push_back(file.first);
    } else if (in.is_video) files.push_back(root);
    else {
        const fs::path workspace = fs::absolute(job.workspace, ec).lexically_normal();
        if (ec) return {};
        for (fs::recursive_directory_iterator it(root, fs::directory_options::follow_directory_symlink, ec),
             end; !ec && it != end; it.increment(ec)) {
            if (it->is_directory(ec) && it->path().lexically_normal() == workspace) {
                it.disable_recursion_pending();
                continue;
            }
            if (it->is_regular_file(ec) && is_image_file(it->path())) files.push_back(it->path());
        }
        if (ec || files.empty()) return {};
        std::sort(files.begin(), files.end());
    }
    const std::string lut = input_lut(job, in);
    if (in.is_video && !lut.empty() && !app::is_builtin_lut(lut)) files.emplace_back(lut);
    spirula::Sha256 identity;
    const auto append = [&](const std::string& value) {
        identity.update(reinterpret_cast<const uint8_t*>(value.data()), value.size());
        const uint8_t zero = 0;
        identity.update(&zero, 1);
    };
    for (size_t i = 0; i < files.size(); ++i) {
        const fs::path& name = files[i];
        const fs::path& file = transferred ? (*transferred)[i].second : name;
        const auto size = fs::file_size(file, ec);
        if (ec) return {};
        const auto stamp = fs::last_write_time(file, ec);
        if (ec) return {};
        append(name.lexically_relative(root).generic_string());
        append(std::to_string(size));
        if (content) {
            std::ifstream stream(file, std::ios::binary);
            if (!stream) return {};
            spirula::Sha256 hash;
            char buffer[65536];
            while (stream) {
                stream.read(buffer, sizeof buffer);
                hash.update(reinterpret_cast<const uint8_t*>(buffer), (size_t)stream.gcount());
            }
            if (!stream.eof()) return {};
            append(hash.hex());
            if (fs::file_size(file, ec) != size || ec) return {};
            if (fs::last_write_time(file, ec) != stamp || ec) return {};
        } else append(std::to_string((long long)stamp.time_since_epoch().count()));
    }
    return identity.hex();
}

std::string frame_source_identity(const PrepJob& job, const PrepInput& in, bool content) {
    return frame_source_identity_impl(job, in, content);
}

bool snapshot_frame_sources(PrepJob& job, std::string& error) {
    std::vector<std::string> identities;
    for (const PrepInput& in : job.inputs) {
        std::string identity = frame_source_identity(job, in, true);
        if (identity.empty()) {
            error = "Cannot identify frame source: " + in.path;
            return false;
        }
        identities.push_back(std::move(identity));
    }
    job.source_content = std::move(identities);
    return true;
}

// Pixel size from the header alone, no decode. STORED, not displayed: an
// import that does not re-encode leaves the EXIF turn on the file, and the
// focal prior this feeds describes the pixels every reader then sees.
static bool probe_dims(const fs::path& f, int& W, int& H) {
    if (is_heif_path(f.string())) return heif_size(f.string(), W, H);
    if (imagefile::handles(f.string())) {
        imagefile::Info info;
        if (!imagefile::probe(f.string(), info).empty()) return false;
        W = info.width;
        H = info.height;
        return true;
    }
    int c = 0;
    return stbi_info(f.string().c_str(), &W, &H, &c) != 0;
}

bool DatasetPrep::first_image_dims(const std::string& dir, int& W, int& H) {
    for (const fs::path& f : walk_images(dir))
        if (probe_dims(f, W, H)) return true;
    return false;
}

std::vector<DatasetPrep::ImageSize> DatasetPrep::image_sizes(
        const std::string& dir, const std::string& skip) {
    std::vector<ImageSize> out;
    for (const fs::path& f : walk_images(dir, skip)) {
        ImageSize s;
        s.name = under_root(f, dir).generic_string();
        if (!probe_dims(f, s.w, s.h)) s.w = s.h = 0;
        out.push_back(std::move(s));
    }
    return out;
}

void DatasetPrep::log(const std::string& s, bool detail) {
    if (_sinks.log) _sinks.log(_stage, s, detail);
}

void DatasetPrep::enter(Stage s, const std::string& text) {
    _stage = s;
    if (_sinks.enter) _sinks.enter(s, text);
}
bool DatasetPrep::load_resume_provenance(const PrepJob& job, std::string& error) {
    if (_resume_provenance_loaded) return true;
    _resume_provenance_loaded = true;
    _resume_provenance_present = false;
    _resume_captures.clear();
    const fs::path sidecar = prep_provenance_path(job.workspace);
    std::error_code ec;
    if (!fs::exists(sidecar, ec)) return true;
    if (!read_prep_provenance(sidecar.string(), _resume_captures, error))
        return false;
    _resume_provenance_present = true;
    return true;
}

proc::ProcessResult DatasetPrep::exec(
        const std::vector<std::string>& argv,
        const std::function<void(const std::string&)>& on_line) {
    std::string cmd;
    for (const auto& a : argv) cmd += (cmd.empty() ? "$ " : " ") + a;
    log(cmd);
    proc::ProcessOptions run;
    run.argv = argv;
    run.on_line = [this, &on_line](const std::string& line) {
        log(line);
        if (on_line) on_line(line);
    };
    run.cancel = &_cancel;
    return proc::run_process(run);
}

#ifdef SS_BUILD_SAM
struct FrameSourceInfo {
    double fps = 0.0;
    int64_t frames = 0;
    int tracks = 0;
};

static bool probe_frame_source(const PrepJob& job, const PrepInput& in,
                                FrameSourceInfo& out,
                                const std::atomic<bool>& cancel,
                                std::string& error) {
    std::string probe_error;
#ifdef SS_HAVE_VIDEO
    if (!job.force_external_decode) {
        video::VideoProbe probe;
        if (video::probe_video(in.path, probe, probe_error) && probe.tracks > 0) {
            out = {probe.fps, probe.frame_count, probe.tracks};
            return true;
        }
    }
#endif
    VideoFacts facts;
    if (ffmpeg_probe_video(job.ffmpeg_exe, in.path, facts, cancel) &&
        !facts.tracks.empty()) {
        out = {facts.fps, facts.frames, (int)facts.tracks.size()};
        return true;
    }
    error = cancel.load() ? lmsg::err_cancelled.get()
            : !proc::command_exists(job.ffmpeg_exe) ? fmt(lmsg::err_ffmpeg_missing, {job.ffmpeg_exe})
            : !facts.error.empty() ? fmt(lmsg::err_ffmpeg_unrunnable, {facts.error})
            : probe_error.empty() ? "no video track" : probe_error;
    return false;
}
#endif

int64_t DatasetPrep::estimate_frames(const PrepJob& job, const PrepInput& in,
                                     const std::string& images) {
    // What a resumed run keeps is exactly what is there already.
    if (job.resume && !job.redo_frames) {
        const int64_t have = (int64_t)own_images(job, in, images, "").size();
        if (have > 0) return have;
    }
    if (!in.is_video) {
        int64_t n = (int64_t)walk_images(in.path).size();
        // The masks an input brings move in the same pass (gather_photos).
        if (!in.mask_dir.empty()) n += (int64_t)walk_images(in.mask_dir).size();
        return n;
    }
    // A 360 capture writes one image per view; its two tracks are one frame.
    const int per_frame = in.pano360.valid()
                              ? (int)app::pano360_views(in.pano360, job.pano).size()
                          : in.active_lens >= 0 ? 1
                                                : std::max(in.packed_lenses, 0);
#ifdef SS_BUILD_SAM
    FrameSourceInfo source;
    std::string error;
    if (probe_frame_source(job, in, source, _cancel, error)) {
        const double src_fps = source.fps > 1.0 ? source.fps : 30.0;
        return expected_frames(job, input_fps(job, in), src_fps,
                               clip_length(in, src_fps, source.frames),
                               per_frame > 0 ? per_frame : source.tracks);
    }
    return 0;
#else
    VideoFacts facts;
    if (ffmpeg_probe_video(job.ffmpeg_exe, in.path, facts, _cancel) &&
        facts.fps > 1.0)
        return expected_frames(job, input_fps(job, in), facts.fps,
                               clip_length(in, facts.fps, facts.frames),
                               per_frame > 0 ? per_frame
                                             : (is_dual_fisheye_path(in.path) ? 2 : 1));
    return 0;
#endif
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

bool DatasetPrep::run(const PrepJob& job_in, PrepResult& out, std::string& error,
                      const RefreshFn& refresh_masks, const DoneFn& done,
                      const RefreshFn& review_frames) {
    PrepJob job = job_in;
    _resume_provenance_loaded = false;
    _resume_provenance_present = false;
    _resume_captures.clear();
    out = PrepResult{};

#ifdef SS_BUILD_SAM
    // Release the process-wide inference pool on every exit; later reconstruction
    // needs the VRAM returned by masking.
    struct ReleaseDevice {
        ~ReleaseDevice() { nn::shutdown(); }
    } release_device;
#endif
    const fs::path ws = job.workspace;
    std::error_code ec;
    fs::create_directories(ws, ec);
    if (job.inputs.empty()) {
        error = lmsg::err_nothing_to_prepare.get();
        return false;
    }
    // Asked of the disk rather than trusted: a folder that gained a HEIC since
    // it was added would otherwise be read in place.
    for (PrepInput& in : job.inputs)
        if (!in.is_video) in.heif = folder_has_heif(in.path);
    // Planned once the inputs say whether they hold HEIC, which cannot be read
    // in place.
    const PrepResult plan = planned_prep(job);
    out.image_dir = plan.image_dir;
    out.image_dir_cfg = plan.image_dir_cfg;
    if (job.source_content.empty() && !snapshot_frame_sources(job, error)) return false;
    if (job.resume && !job.redo_frames) {
        const DatasetRecord record = read_dataset_record(job.workspace);
        const StepRecord& frames = record.step(Step::Frames);
        for (size_t i = 0; i < job.inputs.size(); ++i) {
            const PrepInput& in = job.inputs[i];
            if (!in.is_video ||
                own_images(job, in, under((ws / "images").string(), in.subdir).string(), "")
                    .empty())
                continue;
            const std::string scope = in.subdir.empty() ? "." : in.subdir;
            const bool identified = std::any_of(frames.fields.begin(), frames.fields.end(),
                [&](const StepField& field) {
                    return field.key == "source_content" && field.scope == scope &&
                           i < job.source_content.size() && field.value == job.source_content[i];
                });
            if (!frames.complete || !identified) {
                error = "Existing frames have no matching completed source identity; extract frames again.";
                return false;
            }
        }
    }

    // Before the built-in decoder can pick one. Only a job that will reach the
    // decoder pays: asking whether THIS device decodes is what the freeze makes
    // safe, and a photo-only job that masks freezes inside Masker::init.
#ifdef SS_BUILD_SAM
    bool wants_frame_device = false;
    for (const PrepInput& in : job.inputs)
        if (in.is_video || (in.heif && !job.force_external_decode)) {
            wants_frame_device = true;
            break;
        }
    if (wants_frame_device && !sam::freeze_device(job.device, error))
        return false;
#endif

    out.frames_rebuilt = job.redo_frames;
    if (job.redo_frames) {
        std::error_code provenance_ec;
        fs::remove(prep_provenance_path(job.workspace), provenance_ec);
    }

    // Where each input's images and masks ended up, so the masking pass below
    // can run per input (see generate_masks) instead of over one flat tree.
    struct Prepared {
        std::string images, masks;      // absolute
        std::string feature_masks;      // absolute; "" without a feature prompt
        // This input's masks already exist: brought along by the input, taken
        // from its alpha channel, or kept by a resumed run.
        bool have_masks = false;
        // Segmentation already intersected this input's stencil into them.
        bool stencil_folded = false;
        // The tree the stencil pass folds in, when it is not `masks` itself:
        // the masks the photos arrived with, which stay as they are.
        std::string merge_from;
    };
    std::vector<Prepared> per(job.inputs.size());
    // A masks/ nested under the images is not a folder of views (see
    // count_images); only the in-place case can have one, since everything else
    // writes into the dataset's own images/.
    std::string skip_dir;
    // Is the dataset's own masks/ this run's, rather than an earlier one's? A
    // stale masks/ from a previous run with masking on must not be picked up by
    // a run that turned it off -- that is what --no-masks exists to say.
    bool want_masks = job.mask_enable;

    if (reads_photos_in_place(job.inputs, job.photo_import)) {
        // Photos are referenced where they are, not copied: a 40 GB folder of
        // raw captures does not want a second copy, and the parsers accept an
        // absolute image_dir.
        const PrepInput& in = job.inputs[0];
        // A capture handed over already split into cam/, cam0/, cam1/ is
        // several cameras, exactly as a multi-track video is -- and the folders
        // are what says so, since this path copies nothing.
        if (camera_subfolders(out.image_dir).size() > 1)
            out.per_folder_cameras = true;
        per[0].images = out.image_dir;
        if (in.mask_dir.empty()) {
            // Nothing came with them, so anything generated goes in the
            // dataset, next to the reconstruction rather than next to the
            // photos -- a folder we were only asked to read.
            per[0].masks = plan.mask_dir.empty() ? (ws / "masks").string()
                                                : plan.mask_dir;
            skip_dir = per[0].masks;
        } else {
            const std::string bundled = fs::absolute(in.mask_dir, ec).string();
            per[0].have_masks = true;
            log(fmt(lmsg::using_bundled_masks, {bundled}), /*detail=*/false);
            if (in.stencil.empty()) {
                // Nothing to fold in, so they are read where they lie and keep
                // whichever convention they arrived in.
                per[0].masks = bundled;
                out.mask_dir_flipped = plan.mask_dir_flipped;
            } else {
                // The stencil has to go somewhere, and a masks/ under the
                // images is the one folder every reader already skips -- so
                // when theirs is there, the combination replaces it.
                per[0].merge_from = bundled;
                per[0].masks = plan.mask_dir;
            }
            out.mask_dir = plan.mask_dir;
            out.mask_dir_cfg = plan.mask_dir_cfg;
            skip_dir = per[0].masks;
        }
    } else {
        // Every input is measured before any of them is extracted, so the bar
        // covers the whole step from the first frame rather than restarting on
        // each input (StageTally).
        std::vector<int64_t> planned(job.inputs.size(), 0);
        for (size_t i = 0; i < job.inputs.size(); i++) {
            const PrepInput& in = job.inputs[i];
            Prepared& p = per[i];
            p.images = under(out.image_dir, in.subdir).string();
            p.masks = under((plan.mask_dir.empty() ? (ws / "masks").string()
                                                   : plan.mask_dir),
                            in.subdir).string();
            // Folded in from where they lie, not from the copies gathered next
            // to the images: a second run would otherwise fold the fold.
            if (!in.mask_dir.empty() &&
                (!in.stencil.empty() || job.flip_found_masks))
                p.merge_from = fs::absolute(in.mask_dir, ec).string();
            // Several inputs share one image tree only by living in their own
            // folders, and a folder is what makes them separate cameras.
            if (!in.subdir.empty()) out.per_folder_cameras = true;
            planned[i] = estimate_frames(job, in, p.images);
            _frames_tally.plan(planned[i]);
        }
        _plans.assign(job.inputs.size(), app::FramePlan());
        _planned.assign(job.inputs.size(), false);
        // The panel that watches the measuring pass wants the whole list, so
        // a folder of photographs among the clips is a row that says so rather
        // than a gap. A video's length arrives with its first measured step.
        if (job.selection.adaptive) {
            std::vector<PrepScanRow> rows(job.inputs.size());
            for (size_t i = 0; i < job.inputs.size(); i++) {
                rows[i].name = leaf_name(job.inputs[i].path);
                rows[i].video = job.inputs[i].is_video &&
                                !every_frame(job, job.inputs[i]);
                if (!rows[i].video) rows[i].frames = planned[i];
            }
            if (_sinks.scan_reset) _sinks.scan_reset(std::move(rows));
        }
        if (_sinks.picks && (job.make_frames || job.sort_frames)) {
            std::vector<std::string> names;
            for (const PrepInput& in : job.inputs) names.push_back(leaf_name(in.path));
            _sinks.picks->reset(std::move(names));
        }
        _left_out.clear();
        _unbuilt.clear();
        _sorted = false;
        _streamed.assign(job.inputs.size(), false);
        _split_later = job.make_frames && _sinks.picks &&
                       ((job.review_frames && review_frames) || job.skip_blurry);
#ifdef SS_BUILD_SAM
        for (size_t i = 0; i < job.inputs.size(); ++i)
            if (job.inputs[i].is_video &&
                !(job.resume && !job.redo_frames &&
                  !own_images(job, job.inputs[i], per[i].images, per[i].masks).empty()) &&
                !plan_group(job, i, error))
                return false;
        std::vector<bool> extracted(job.inputs.size(), false);
#endif
        for (size_t i = 0; i < job.inputs.size(); i++) {
            const PrepInput& in = job.inputs[i];
            Prepared& p = per[i];
#ifdef SS_BUILD_SAM
            if (in.is_video && !extracted[i] && i + 1 < job.inputs.size() &&
                job.inputs[i + 1].is_video && spirula::hardware_threads() >= 2 &&
                separate_frame_dirs(per[i].images, per[i + 1].images)) {
                std::mutex progress_mu;
                int64_t written[2] = {};
                StageTally wave_tally = _frames_tally;
                RateLimitedProgress progress(_sinks, Stage::Frames, lmsg::noun_frames_written,
                                             wave_tally);
                struct VideoResult {
                    PrepResult output;
                    std::string error;
                    bool ok = false, streamed = false;
                };
                std::future<VideoResult> pending[2];
                for (size_t k = 0; k < 2; ++k) {
                    const size_t row = i + k;
                    pending[k] = std::async(std::launch::async,
                        [&, row, k, plan = std::move(_plans[row])]() mutable {
                            DatasetPrep child(_cancel, _sinks);
                            child._plans.resize(job.inputs.size());
                            child._plans[row] = std::move(plan);
                            child._streamed.assign(job.inputs.size(), false);
                            child._split_later = _split_later;
                            child._frame_threads = (int)spirula::hardware_threads() / 2;
                            child._frames_tally.plan(planned[row]);
                            child._frame_progress = [&, k](int64_t count) {
                                std::lock_guard<std::mutex> lock(progress_mu);
                                written[k] = count;
                                progress.update(written[0] + written[1]);
                            };
                            VideoResult result;
                            result.ok = child.extract_video(job, job.inputs[row],
                                per[row].images, result.output, result.error);
                            result.streamed = child._streamed[row];
                            return result;
                        });
                }
                VideoResult results[2] = {pending[0].get(), pending[1].get()};
                for (size_t k = 0; k < 2; ++k) {
                    if (!results[k].ok) {
                        error = results[k].error;
                        return false;
                    }
                    extracted[i + k] = true;
                    _streamed[i + k] = results[k].streamed;
                    out.per_folder_cameras |= results[k].output.per_folder_cameras;
                    if (!results[k].output.provenance_sidecar.empty())
                        out.provenance_sidecar = results[k].output.provenance_sidecar;
                    for (auto& capture : results[k].output.captures)
                        out.captures.push_back(std::move(capture));
                }
            }
#endif
            if (in.is_video) {
                const bool keeping =
                    job.resume && !job.redo_frames &&
                    !own_images(job, in, p.images, p.masks).empty();
                if (!keeping && !plan_group(job, i, error))
                    return false;
#ifdef SS_BUILD_SAM
                if (!extracted[i] && !extract_video(job, in, p.images, out, error))
#else
                if (!extract_video(job, in, p.images, out, error))
#endif
                    return false;
            } else if (!gather_photos(job, in, p.images, p.masks, p.have_masks,
                                      error) ||
                       !judge_photos(job, in, p.images, error)) {
                return false;
            }
            if (job.sort_frames && !every_frame(job, in) && !sort_frames(job, in, p.images, error))
                return false;
            int64_t produced = (int64_t)own_images(job, in, p.images, p.masks).size();
            if (!in.is_video && !in.mask_dir.empty())
                produced += count_images(p.masks);
            _frames_tally.settle(produced, planned[i]);
            // Masks an input brought with it -- or carried in its alpha --
            // are in the dataset now, so they count even when nothing asked
            // for masking.
            if (p.have_masks) want_masks = true;
        }
        // A capture that arrived split into cam/, cam0/, cam1/ keeps those
        // folders on the way in, and they are what make it several cameras --
        // not only a job whose inputs each got one.
        if (camera_subfolders(out.image_dir).size() > 1)
            out.per_folder_cameras = true;
    }

    // The frames are out and nothing is made from them yet: another threshold
    // costs a rename now. Only where every frame has a file to move, or the
    // record would name a rule the disk does not hold.
    const bool picked = (job.make_frames || job.sort_frames) && _sinks.picks && _sinks.picks->any();
    bool movable = picked;
    for (size_t i = 0; movable && i < job.inputs.size(); i++)
        movable = _sinks.picks->picks(i).empty() || _sinks.picks->movable(i);
    const bool pause = picked && job.review_frames && review_frames && movable;
    if (picked && job.review_frames && review_frames && !movable)
        log(lmsg::review_not_movable.get(), /*detail=*/false);
    // Streaming selection can settle the rule against the whole capture.
    if (picked && !pause && job.skip_blurry) {
        const app::PickRule rule = pick_rule(job);
        int moved = 0;
        for (size_t i = 0; i < job.inputs.size(); i++)
            if (i < _streamed.size() && _streamed[i] && _sinks.picks->movable(i))
                moved += _sinks.picks->resort(i, rule);
        if (moved > 0) log(fmt(lmsg::frames_settled, {(long long)moved}), /*detail=*/false);
    }
    if (pause) {
        review_frames(job);
        if (_cancel.load()) {
            error = lmsg::err_cancelled.get();
            return false;
        }
        const app::PickRule rule = pick_rule(job);
        int moved = 0;
        std::vector<std::string>& listed = job.sort_frames ? _left_out : _unbuilt;
        listed.clear();
        for (size_t i = 0; i < job.inputs.size(); i++) {
            moved += _sinks.picks->resort(i, rule);
            if (job.inputs[i].is_video && !job.sort_frames) continue;
            for (const std::string& rel : _sinks.picks->left_out(i))
                listed.push_back((fs::path(job.inputs[i].subdir) / rel).generic_string());
        }
        if (moved > 0) log(fmt(lmsg::frames_resorted, {(long long)moved}), /*detail=*/false);
    }
    // Held only so that a frame could come back. Photographs moved in have no
    // other copy, and frames sorted where they lie stay so the rule can be eased.
    if (picked && !job.keep_skipped && !job.sort_frames &&
        job.photo_import != PhotoImport::Move) {
        int gone = 0;
        for (size_t i = 0; i < job.inputs.size(); i++) gone += _sinks.picks->discard_skipped(i);
        std::error_code left;
        fs::remove(fs::path(job.workspace) / "images_skipped", left);
        if (gone > 0) log(fmt(lmsg::skipped_discarded, {(long long)gone}), /*detail=*/false);
    }

    if (_split_later) {
        _split_later = false;
        for (size_t i = 0; i < job.inputs.size(); i++)
            if (job.inputs[i].is_video &&
                !split_packed_frames(job.inputs[i], per[i].images, out, error))
                return false;
    }

    // What the rule left out of the photographs, for the run that keeps them.
    if (job.make_frames || job.sort_frames) {
        const fs::path list = ws / kSkippedListFile;
        std::error_code lec;
        const std::string sorted_by = blur_rule_text(job);
        // Photographs left out as the frames were made stay listed: they have
        // no camera to come back to, and gathering would copy them in again.
        if (_sorted) {
            std::ifstream old(list);
            for (std::string line; std::getline(old, line);) {
                while (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.rfind("- ", 0) == 0) _unbuilt.push_back(line.substr(2));
            }
        }
        fs::remove(list, lec);
        if (!_left_out.empty() || !_unbuilt.empty() || (_sorted && !sorted_by.empty())) {
            std::ofstream to(list, std::ios::binary);
            to << "# " << sorted_by << "\n";
            for (const std::string& rel : _unbuilt) to << "- " << rel << "\n";
            for (const std::string& rel : _left_out) to << rel << "\n";
        }
    }

    // Reused frames and lenses split after decoding also need reel entries.
    if (_sinks.relist) {
        std::vector<PrepFrame> listed;
        for (size_t i = 0; i < per.size(); i++)
            for (const fs::path& f :
                 own_images(job, job.inputs[i], per[i].images, per[i].masks)) {
                const Prepared& p = per[i];
                PrepFrame ff;
                ff.name = under_root(f, p.images).generic_string();
                ff.image_path = f.string();
                listed.push_back(std::move(ff));
            }
        _sinks.relist(std::move(listed));
    }

    for (size_t i = 0; i < job.inputs.size(); ++i) {
        // Move imports were checked at the ownership transfer, before sorting
        // can relocate their only remaining copies into images_skipped/.
        if (!job.inputs[i].is_video && job.photo_import == PhotoImport::Move) continue;
        if (i >= job.source_content.size() ||
            frame_source_identity(job, job.inputs[i], true) != job.source_content[i]) {
            error = "Frame source changed during preparation; run frame extraction again.";
            return false;
        }
    }

    out.n_images = count_images(out.image_dir, skip_dir);
    log(fmt(lmsg::found_images, {(long long)out.n_images, out.image_dir}),
        /*detail=*/false);
    if (out.n_images < 3) {
        error = fmt(lmsg::err_too_few_images, {(long long)out.n_images});
        return false;
    }
    bool have_provenance = false;
    for (const PrepCapture& capture : out.captures)
        have_provenance = have_provenance || !capture.frames.empty();
    if (have_provenance &&
        !write_prep_provenance(job.workspace, out.captures, error))
        return false;
    if (have_provenance)
        out.provenance_sidecar = prep_provenance_path(job.workspace);
    if (done) done(Stage::Frames, job);

    // The frames exist now, so what masking is asked to do can still be the
    // answer the user gave while watching them go by.
    if (refresh_masks) refresh_masks(job);

    // A subject model (BiRefNet) finds what to mask by itself, and reads no
    // words to find the sky with.
    bool subject = false;
#ifdef SS_BUILD_SAM
    subject = job.mask_enable && sam::is_subject_model(job.mask_model_path);
#endif
    const bool want_features =
        job.mask_enable && !subject && !job.mask_feature_prompt.empty();
    if (want_features)
        for (size_t i = 0; i < job.inputs.size(); i++)
            per[i].feature_masks =
                under((ws / kFeatureMaskDirName).string(), job.inputs[i].subdir).string();

    // Masks kept whole skip both passes below and only name their folders.
    const bool segment = job.mask_enable && !job.keep_masks;
    if (job.keep_masks)
        log(fmt(lmsg::resume_keep_masks, {(ws / "masks").string()}), /*detail=*/false);
    std::vector<int64_t> mask_planned(job.inputs.size(), 0);
    if (segment) {
        if (!subject && job.mask_prompt.empty() && job.mask_clicks.empty() &&
            !want_features) {
            error = lmsg::err_mask_no_target.get();
            return false;
        }
        // Half-masking reads as a masking run that worked, so refuse instead:
        // without a text prompt, every input needs clicks of its own.
        if (!subject && job.mask_prompt.empty() && !job.mask_clicks.empty()) {
            std::string unprompted;
            for (size_t i = 0; i < job.inputs.size(); i++) {
                if (per[i].have_masks || !clicks_for(job, job.inputs[i]).empty())
                    continue;
                if (!unprompted.empty()) unprompted += ", ";
                unprompted += job.inputs[i].path;
            }
            if (!unprompted.empty()) {
                error = fmt(lmsg::err_inputs_without_prompt, {unprompted});
                return false;
            }
        }
        for (size_t i = 0; i < job.inputs.size(); i++)
            if (!per[i].have_masks || want_features) {
                mask_planned[i] = (int64_t)own_images(job, job.inputs[i], per[i].images,
                                                      per[i].masks).size();
                _masks_tally.plan(mask_planned[i]);
            }
    }
    // The step's bar covers the stencil pass as well as segmentation, so both
    // are planned before either runs. A stencil the built-in masker folds in
    // is not a pass: planned and dropped afterwards, it doubled the total.
    const bool folds = segment && backends().builtin_masking;
    std::vector<int64_t> stencil_planned(job.inputs.size(), 0);
    for (size_t i = 0; i < job.inputs.size() && !job.keep_masks; i++) {
        if (folds && !per[i].have_masks && !job.inputs[i].stencil.empty())
            continue;
        if (!job.inputs[i].stencil.empty() || !per[i].merge_from.empty()) {
            stencil_planned[i] = (int64_t)own_images(job, job.inputs[i], per[i].images,
                                                         per[i].masks).size();
            _masks_tally.plan(stencil_planned[i]);
        }
    }

    if (segment) {
        for (size_t i = 0; i < job.inputs.size(); i++) {
            // Redo only generated masks; supplied masks may live outside the workspace and
            // must remain untouched.
            if (job.redo_masks && job.inputs[i].mask_dir.empty())
                clear_generated(per[i].masks, ws);
            if (job.redo_masks && want_features) clear_generated(per[i].feature_masks, ws);
            // Masks the input arrived with, or its alpha, are an answer the user
            // already has and are not segmented over; the feature prompt asks
            // another question, so it still runs.
            if (per[i].have_masks && !want_features) continue;
            if (!generate_masks(job, job.inputs[i], per[i].images, per[i].masks,
                                per[i].feature_masks, !per[i].have_masks,
                                per[i].stencil_folded, error))
                return false;
            _masks_tally.settle(mask_planned[i], mask_planned[i]);
        }
    }

    for (size_t i = 0; i < job.inputs.size(); i++) {
        if (job.inputs[i].stencil.empty() && per[i].merge_from.empty()) continue;
        want_masks = true;
        if (job.keep_masks) continue;
        // Segmentation intersected it as it went, so the pass planned for it
        // is not going to run.
        if (per[i].stencil_folded) {
            _masks_tally.drop(stencil_planned[i]);
            continue;
        }
        if (!apply_stencil(job, job.inputs[i], per[i].images, per[i].masks,
                           per[i].merge_from, error))
            return false;
        _masks_tally.settle(stencil_planned[i], stencil_planned[i]);
    }
    // Masks are whatever ended up in the dataset's own masks/ -- generated
    // here, written by the decoder, or linked in beside gathered photos. The
    // in-place case has already named the folder it reads them from.
    std::error_code mec;
    const fs::path planned_masks =
        plan.mask_dir.empty() ? (ws / "masks") : fs::path(plan.mask_dir);
    if (out.mask_dir.empty() && want_masks &&
        fs::is_directory(planned_masks, mec) &&
        !fs::is_empty(planned_masks, mec)) {
        out.mask_dir = planned_masks.string();
        out.mask_dir_cfg = plan.mask_dir_cfg.empty() ? "masks"
                                                      : plan.mask_dir_cfg;
    }
    const fs::path feature_root = ws / kFeatureMaskDirName;
    if (want_features && fs::is_directory(feature_root, mec) &&
        !fs::is_empty(feature_root, mec))
        out.feature_mask_dir = feature_root.string();
    // Hand corrections outlive a re-run: whatever wrote masks/ this time, the
    // editor's layers are re-applied over every mask whose bytes changed.
    const fs::path layer_root = ws / mask::kLayerDirName;
    if (fs::exists(layer_root / mask::kIndexFileName, mec)) {
        std::string rerr;
        const int n = mask::recomposite_all(layer_root.string(), rerr);
        // Success and failure are independent: a partial batch, or every frame
        // failing (n == 0 with rerr non-empty), must still say so.
        if (n > 0) log(fmt(mmsg::log_recomposited, {(long long)n}), /*detail=*/false);
        if (!rerr.empty()) log(fmt(mmsg::log_recomposite_failed, {rerr}), /*detail=*/false);
        if (!job.inference_devices.empty() && !rerr.empty()) {
            error = rerr;
            return false;
        }
    }
    if (_sinks.relist_masks && (!out.mask_dir.empty() || !out.feature_mask_dir.empty())) {
        std::vector<PrepFrame> listed;
        for (const fs::path& f : walk_images(out.image_dir, out.mask_dir)) {
            if (!out.feature_mask_dir.empty() && inside(f, out.feature_mask_dir)) continue;
            const fs::path rel = under_root(f, out.image_dir);
            const fs::path mask_rel = rel.parent_path() / (rel.stem().string() + ".png");
            PrepFrame ff;
            ff.name = rel.generic_string();
            ff.image_path = f.string();
            if (!out.mask_dir.empty() && fs::is_regular_file(fs::path(out.mask_dir) / mask_rel, mec))
                ff.mask_path = (fs::path(out.mask_dir) / mask_rel).string();
            if (!out.feature_mask_dir.empty() && fs::is_regular_file(fs::path(out.feature_mask_dir) / mask_rel, mec))
                ff.feature_mask_path = (fs::path(out.feature_mask_dir) / mask_rel).string();
            if (ff.mask_path.empty() && ff.feature_mask_path.empty()) continue;
            listed.push_back(std::move(ff));
        }
        _sinks.relist_masks(std::move(listed));
    }
    if (!job.inference_devices.empty() && _cancel.load()) {
        error = lmsg::err_cancelled.get();
        return false;
    }
    if (done) done(Stage::Masks, job);
    return true;
}

// ---------------------------------------------------------------------------
// Video -> frames
// ---------------------------------------------------------------------------

static bool lockstep_extraction(const PrepJob& job, const PrepInput& in, bool streaming) {
    if (in.pano360.valid()) return job.pano.mode != app::Pano360Mode::Off;
    if (in.packed_lenses >= 2) return true;
    return streaming && job.selection.sync_tracks;
}

PrepCapture video_capture(const PrepJob& job, const PrepInput& in, bool source_indices) {
    const double fps = source_indices ? 0.0 : (double)input_fps(job, in) * candidate_group(job, in);
    PrepCapture c{in.subdir, in.path, fps, lockstep_extraction(job, in, source_indices)};
    if (!source_indices && in.clipped()) c.time_offset = in.clip_start;
    return c;
}

static bool same_path(const std::string& a, const std::string& b) {
    std::error_code ec;
    return fs::absolute(a, ec).lexically_normal() == fs::absolute(b, ec).lexically_normal();
}

bool DatasetPrep::extract_video(const PrepJob& job, const PrepInput& in,
                                const std::string& images, PrepResult& out,
                                std::string& error) {
    std::string source_id;
    try {
        source_id = spirula::project::make_source_record(in.path).source_id;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }

    // The run preflight checked the completed record and this source's bytes.
    if (job.redo_frames) clear_generated(images, job.workspace);
    const bool sync_resume =
        job.selection.sync_tracks && is_dual_fisheye_path(in.path) &&
        !in.pano360.valid();
    auto valid_sync_resume = [&](const PrepCapture& resumed) {
        if (!sync_resume) return true;
        const std::vector<std::string> folders = camera_subfolders(images);
        if (folders.size() < 2 || resumed.frames.size() !=
                                      (size_t)count_images(images))
            return false;
        for (size_t i = 0; i < folders.size(); i++)
            if (folders[i] != "cam" + std::to_string(i)) return false;
        std::vector<std::set<uint64_t>> ordinals(folders.size());
        for (const PrepFrameSource& row : resumed.frames) {
            if (row.timing.stream_index >= ordinals.size() ||
                row.export_ordinal == video::kUnknownOrdinal)
                return false;
            const fs::path output =
                fs::path(job.workspace) / "images" / row.output_name;
            std::error_code ec;
            if (!fs::is_regular_file(output, ec)) return false;
            const fs::path rel = output.lexically_relative(images);
            if (rel.empty() || rel.begin() == rel.end() ||
                *rel.begin() !=
                    fs::path("cam" +
                             std::to_string(row.timing.stream_index)))
                return false;
            ordinals[row.timing.stream_index].insert(row.export_ordinal);
        }
        if (ordinals.front().empty()) return false;
        for (size_t i = 1; i < ordinals.size(); i++)
            if (ordinals[i] != ordinals.front()) return false;
        return true;
    };
    if (job.resume && !job.redo_frames) {
        const int have = (int)own_images(job, in, images, "").size();
        if (have > 0) {
            PrepCapture capture;
            capture.subdir = in.subdir;
            capture.path = in.path;
            capture.source_id = source_id;
            if (!load_resume_provenance(job, error)) return false;
            bool found = false;
            if (_resume_provenance_present) {
                for (const PrepCapture& candidate : _resume_captures) {
                    if (candidate.subdir == in.subdir &&
                        candidate.path == in.path &&
                        candidate.source_id == source_id) {
                        capture = candidate;
                        found = true;
                        break;
                    }
                }
            } else {
                // No sidecar: the dataset record's capture, if it has one.
                for (const PrepCapture& c : job.recorded_captures)
                    if (c.subdir == in.subdir && same_path(c.path, in.path)) {
                        capture = c;
                        capture.source_id = source_id;
                        found = true;
                    }
                if (!found) {
                    error = "Frame timing is not recorded; extract this video's frames again.";
                    return false;
                }
            }
            if (found && valid_sync_resume(capture)) {
                log(fmt(lmsg::resume_keep_frames, {(long long)have, images}),
                    /*detail=*/false);
                std::error_code ec;
                if (in.active_lens < 0 && fs::is_directory(fs::path(images) / "cam1", ec))
                    out.per_folder_cameras = true;
                if (_resume_provenance_present)
                    out.provenance_sidecar = prep_provenance_path(job.workspace);
                capture.path = in.path;
                out.captures.push_back(std::move(capture));
                return split_packed_frames(in, images, out, error);
            }
            clear_generated(images, job.workspace);
            if (!sync_resume) {
                error = "provenance sidecar has no resumed capture";
                return false;
            }
        }
    }

#ifdef SS_BUILD_SAM
    if (!extract_video_streaming(job, in, source_id, images, out, error)) return false;
    return split_packed_frames(in, images, out, error);
#else
    PrepCapture capture;
    capture.subdir = in.subdir;
    capture.path = in.path;
    capture.source_id = source_id;
    const bool is_360 = in.pano360.valid() && job.pano.mode != app::Pano360Mode::Off;
    const bool ok = is_360
                        ? extract_360_ffmpeg(job, in, source_id, images, capture,
                                             error)
                        : extract_video_ffmpeg(job, in, source_id, images, capture,
                                              error);
    if (ok) out.captures.push_back(std::move(capture));
    return ok && split_packed_frames(in, images, out, error);
#endif
}

#ifdef SS_BUILD_SAM
// The job's frame-selection half, which the scan and the extraction have to
// read the same way or a plan would be spaced against the wrong schedule.
static bool streaming_job(const PrepJob& job, const PrepInput& in,
                          app::FrameExtractJob& fx, FrameSourceInfo& source,
                          const std::atomic<bool>& cancel, std::string& error) {
    if (!probe_frame_source(job, in, source, cancel, error)) return false;
    const double src_fps = source.fps > 1.0 ? source.fps : 30.0;
    fx.clip_start = in.clip_start;
    fx.clip_end = in.clip_end;
    fx.track = kept_track(in);
    const bool every = every_frame(job, in);
    const int window = every ? 1 : std::max(job.selection.sharp_window, 1);
    fx.input = in.path;
    fx.device = job.device;
    fx.decoder = job.force_external_decode ? app::FrameDecoder::Ffmpeg
                                          : app::FrameDecoder::Auto;
    fx.ffmpeg_exe = job.ffmpeg_exe;
    fx.skip = frame_skip(input_fps(job, in), src_fps);
    fx.keep = window > 1 ? window : 0;
    fx.max_frames = job.selection.max_frames;
    fx.minimum_sharpness = every ? 0.0f : job.selection.minimum_sharpness;
    fx.rescue_frames = every ? 0 : job.selection.rescue_frames;
    fx.sync_tracks = job.selection.sync_tracks;
    fx.adaptive = job.selection.adaptive && !every;
    fx.adaptive_range = job.selection.adaptive_range;
    const app::PickRule rule = pick_rule(job);
    fx.blur_reject = every ? 0.0f : rule.max_blur;
    fx.blur_neighbour = rule.neighbour;
    fx.similar_bits = every ? 0 : rule.similar_bits;
    fx.auto_rotate = job.auto_rotate;
    fx.lut = input_lut(job, in);
    fx.quality = 95;
    if (in.pano360.valid()) {
        const std::vector<app::Pano360View> views =
            app::pano360_views(in.pano360, job.pano);
        if (!views.empty()) {
            fx.eac = in.pano360;
            fx.views = views;
        }
    }
    return true;
}
#endif


// Every video extracted at one rate, planned together: a brisk clip takes
// frames off one shot from a bench, as far as the two were measured the same
// way. Scanned here so the group is measured before any of it is written.
bool DatasetPrep::plan_group(const PrepJob& job, size_t at, std::string& error) {
#ifndef SS_BUILD_SAM
    (void)job; (void)at; (void)error;
    return true;
#else
    if (!job.selection.adaptive || _plans.size() != job.inputs.size()) return true;
    if (_planned[at] || every_frame(job, job.inputs[at])) return true;
    const size_t g = fps_group(job.inputs, at);
    std::vector<size_t> rows;
    for (size_t i = 0; i < job.inputs.size(); i++)
        if (job.inputs[i].is_video && fps_group(job.inputs, i) == g)
            rows.push_back(i);

    // Probed first, so the bar covers the group from its first frame instead of
    // restarting at each video of it.
    std::vector<app::FrameExtractJob> jobs(rows.size());
    std::vector<int64_t> lengths(rows.size(), 0);
    int64_t group_frames = 0;
    for (size_t k = 0; k < rows.size(); k++) {
        FrameSourceInfo source;
        if (!streaming_job(job, job.inputs[rows[k]], jobs[k], source, _cancel, error))
            return false;
        lengths[k] = clip_length(job.inputs[rows[k]],
                                 source.fps > 1.0 ? source.fps : 30.0, source.frames);
        group_frames += std::max<int64_t>(0, lengths[k]);
    }

    app::FrameExtractSinks sinks;
    sinks.log = [this](const std::string& l) { log(l); };
    sinks.cancel = &_cancel;
    ScanProgress scan(_sinks, group_frames);
    std::mutex scan_mu;
    std::vector<int64_t> scanned(rows.size(), 0);
    int64_t scanned_total = 0;
    std::vector<app::MotionPlanInput> measured(rows.size());
    std::vector<double> fps(rows.size(), 0.0);
    for (size_t k = 0; k < rows.size(); k++) {
        scan.begin(leaf_name(job.inputs[rows[k]].path));
        if (_sinks.scan_open) _sinks.scan_open(rows[k]);
    }
    std::atomic<size_t> next{0};
    std::vector<std::string> errors(rows.size());
    const size_t concurrency = std::min(rows.size(),
        (size_t)std::min(2u, std::max(1u, spirula::hardware_threads())));
    std::vector<std::future<void>> scans;
    for (size_t t = 0; t < concurrency; ++t)
        scans.push_back(std::async(std::launch::async, [&] {
            for (;;) {
                const size_t k = next.fetch_add(1);
                if (k >= rows.size()) return;
                auto local = sinks;
                local.scanning = [&, k](int64_t done, int64_t) {
                    std::lock_guard<std::mutex> lock(scan_mu);
                    scanned_total += done - scanned[k];
                    scanned[k] = done;
                    scan.update(scanned_total, group_frames);
                };
                local.measured = [this, row = rows[k]](
                                     const FramePosition& at, int64_t of, float c) {
                    if (_sinks.scan_step) _sinks.scan_step(row, at, of, c);
                };
                local.spans = [this, row = rows[k]](
                                  const std::vector<FrameSegmentSpan>& spans) {
                    if (_sinks.scan_spans) _sinks.scan_spans(row, spans);
                };
                app::FrameExtractStats stats;
                if (!app::scan_motion(jobs[k], local, measured[k], stats, errors[k]))
                    return;
                fps[k] = measured[k].fps;
            }
        }));
    for (auto& pending : scans) pending.get();
    for (const auto& why : errors)
        if (!why.empty()) { error = why; return false; }
    const std::vector<app::FramePlan> plans =
        app::plan_by_motion(measured, job.selection.adaptive_range);
    for (size_t k = 0; k < rows.size() && k < plans.size(); k++) {
        if (plans[k].empty()) {
            error = lmsg::err_capture_too_short.get();
            return false;
        }
        _plans[rows[k]] = plans[k];
        _planned[rows[k]] = true;
        if (_sinks.scan_plan)
            _sinks.scan_plan(rows[k], plans[k], measured[k].frames);
        app::report_plan(sinks, plans[k], measured[k].frames, fps[k]);
    }
    return true;
#endif
}

#ifdef SS_BUILD_SAM
// Extraction writes frames and nothing else: masking is a separate pass
// (generate_masks_builtin), so frames are visible before the user chooses
// masks and re-masking costs no re-extraction.
bool DatasetPrep::extract_video_streaming(const PrepJob& job, const PrepInput& in,
                                          const std::string& source_id,
                                          const std::string& images,
                                          PrepResult& out, std::string& error) {
    enter(Stage::Frames, job.force_external_decode ? lmsg::stage_extract_ffmpeg.get()
                                                   : lmsg::stage_extract_gpu.get());
    log(fmt(lmsg::video_input, {in.path}), /*detail=*/false);

    app::FrameExtractJob fx;
    FrameSourceInfo source;
    if (!streaming_job(job, in, fx, source, _cancel, error)) return false;
    fx.image_dir = kept_track(in) >= 0
                       ? (fs::path(images) / lens_dirs(job, in).front()).string()
                       : images;
    fx.source_id = source_id;
    if (_frame_threads > 0) fx.threads = std::max(1, _frame_threads - 1);
    const std::vector<app::Pano360View>& views = fx.views;
    if (!views.empty()) out.per_folder_cameras = out.per_folder_cameras || views.size() > 1;
    else if (source.tracks > 1 && in.active_lens < 0) out.per_folder_cameras = true;
    PrepCapture capture;
    capture.subdir = in.subdir;
    capture.path = in.path;
    capture.source_id = source_id;
    const size_t row = input_index(job, in);
    if (row < _plans.size()) fx.plan = _plans[row];
    if (!views.empty())
        log(fmt(lmsg::pano360_plan, {(long long)views.size(), views[0].width,
                                     views[0].height}), /*detail=*/false);

    app::FrameExtractSinks sinks;
    sinks.log = [this](const std::string& l) { log(l); };
    sinks.cancel = &_cancel;
    RateLimitedProgress progress(_sinks, Stage::Frames, lmsg::noun_frames_written,
                                 _frames_tally);
    sinks.progress = [&](int64_t written, int64_t decoded) {
        (void)decoded;
        if (_frame_progress) _frame_progress(written);
        else progress.update(written);
    };
    // Only where this run is going to measure for itself: a plan handed in was
    // made by plan_group, which reported its own pass.
    ScanProgress scan(_sinks, clip_length(in, source.fps > 1.0 ? source.fps : 30.0,
                                          source.frames));
    if (fx.adaptive && fx.plan.empty()) {
        scan.begin(leaf_name(in.path));
        sinks.scanning = [&](int64_t done, int64_t total) {
            scan.update(done, total);
        };
    }
    sinks.measured = [this, row](
                           const FramePosition& at, int64_t of, float c) {
        if (_sinks.scan_step) _sinks.scan_step(row, at, of, c);
    };
    sinks.spans = [this, row](
                       const std::vector<FrameSegmentSpan>& spans) {
        if (_sinks.scan_spans) _sinks.scan_spans(row, spans);
    };
    // One track of ordinary video is the case a frame left out has a file of
    // its own to be looked at: a rig or a sphere is several pictures a frame.
    const bool single = views.empty() && source.tracks == 1;
    const fs::path skipped = under((fs::path(job.workspace) / "images_skipped").string(),
                                   in.subdir);
    remove_tree(skipped);
    // Written when asked for, or while a review or the closing pass in run()
    // can still bring one back.
    const bool hold = single && (job.keep_skipped || job.review_frames ||
                                 (fx.blur_reject > 0.0f && _sinks.picks));
    if (hold) fx.skipped_dir = skipped.string();
    if (hold && _sinks.picks) _sinks.picks->set_dirs(row, images, skipped.string());
    if (row < _streamed.size()) _streamed[row] = hold && fx.blur_reject > 0.0f && _sinks.picks;
    if (_sinks.picks && !every_frame(job, in))
        sinks.judged = [this, row, single, hold, skipped,
                        images](const app::FramePick& p, const nn::Image& im) {
            std::string path;
            if (single && (hold || p.verdict == app::PickVerdict::Kept)) {
                char name[32];
                std::snprintf(name, sizeof name, "%05lld.jpg", (long long)p.index);
                path = ((p.verdict == app::PickVerdict::Kept ? fs::path(images) : skipped) /
                        name).string();
            }
            const bool rgb = im.channels == 3;
            _sinks.picks->add(row, p, rgb ? im.data.data() : nullptr, im.width,
                              im.height, std::move(path));
            // One frame fewer to write, or the bar stops short of its end
            // with time still "left" on it.
            if (p.verdict != app::PickVerdict::Kept) _frames_tally.drop(1);
        };
    sinks.planned = [this, row](const FramePlan& plan, int64_t frames) {
        if (_sinks.scan_plan) _sinks.scan_plan(row, plan, frames);
    };
    sinks.decision = [this, row](const FrameSelectionDecision& decision) {
        if (_sinks.scan_decision) _sinks.scan_decision(row, decision);
    };
    const fs::path root(images);
    const fs::path provenance_root = fs::path(job.workspace) / "images";
    if (_sinks.frame) {
        sinks.preview = [this, root](const uint8_t* rgb, int w, int h,
                                     const std::string& path,
                                     const video::FrameTiming& timing) {
            PrepFrame f;
            f.name = under_root(fs::path(path), root).generic_string();
            f.image_path = path;
            f.rgb = rgb;
            f.width = w;
            f.height = h;
            f.timing = timing;
            // The callback runs before the decoder reuses this frame buffer.
            _sinks.frame(f);
        };
    }
    sinks.written = [&capture, provenance_root](
                        const std::string& path,
                        const video::FrameTiming& timing) {
        PrepFrameSource f;
        f.output_name =
            under_root(fs::path(path), provenance_root).generic_string();
        f.timing = timing;
        capture.frames.push_back(std::move(f));
    };

    app::FrameExtractStats stats;
    if (!app::extract_frames(fx, sinks, stats, error)) return false;
    log(app::format_extract_stats(stats, images, /*masked=*/false));
    if (stats.write_failures > 0) {
        error = fmt(spirula::i18n::msg::data::write_failures, {stats.write_failures});
        return false;
    }
    if (stats.written == 0) {
        error = lmsg::err_no_frames_extracted.get();
        return false;
    }
    try {
        for (PrepFrameSource& frame : capture.frames) {
            validate_sidecar_timing(frame.timing);
            frame.output_source_id =
                spirula::project::make_source_record(
                    provenance_root / fs::u8path(frame.output_name))
                    .source_id;
            frame.export_ordinal = frame.timing.presentation_ordinal;
        }
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
    capture.source_id = stats.source_id.empty() ? source_id : stats.source_id;
#ifdef SS_HAVE_VIDEO
    for (const video::TrackInfo& stream : stats.streams)
        capture.streams.push_back({stream.stream_id, "video",
                                   video::codec_name(stream.codec),
                                   stream.time_base_num, stream.time_base_den});
#endif
    out.captures.push_back(std::move(capture));
    return true;
}
#endif

#ifndef SS_BUILD_SAM
// The clip as input options, before `-i`: a seek, then how much to read.
// Stems count from the seek (PrepCapture::time_offset).
static void append_clip_args(std::vector<std::string>& argv, const PrepInput& in) {
    if (!in.clipped()) return;
    char b[32];
    if (in.clip_start > 0.0) {
        std::snprintf(b, sizeof b, "%.6f", in.clip_start);
        argv.insert(argv.end(), {"-ss", b});
    }
    if (in.clip_end > in.clip_start) {
        std::snprintf(b, sizeof b, "%.6f", in.clip_end - in.clip_start);
        argv.insert(argv.end(), {"-t", b});
    }
}

bool DatasetPrep::append_lut_filter(const PrepJob& job, const PrepInput& in,
                                    std::string& chain, std::string& error) {
    const std::string lut = input_lut(job, in);
    if (lut.empty()) return true;
    // ffmpeg's own lut3d reads the file, but its complaint is buried in the
    // child's output; one read here says which file and why.
    std::string file;
    if (!app::cube_lut_cached(lut, error) || !app::cube_lut_file(lut, file, error))
        return false;
    log(fmt(lmsg::video_lut_applied, {app::lut_display_name(lut)}), false);
    chain += (chain.empty() ? "" : ",") + app::ffmpeg_lut3d_filter(file);
    return true;
}

bool DatasetPrep::extract_video_ffmpeg(const PrepJob& job, const PrepInput& in,
                                       const std::string& source_id,
                                       const std::string& images,
                                       PrepCapture& capture,
                                       std::string& error) {
    const fs::path ws = job.workspace;
    remove_tree(ws / "frames_tmp");
    remove_tree(ws / "canvas_tmp");
    if (!proc::command_exists(job.ffmpeg_exe)) {
        error = fmt(lmsg::err_ffmpeg_missing, {job.ffmpeg_exe});
        return false;
    }
    log(fmt(lmsg::video_input, {in.path}), /*detail=*/false);

    // Multi-track videos (an Insta360 .insv, a DJI .osv): one folder per track,
    // one camera per folder. Counted off the stream table rather than ffprobe's
    // stream list, which calls an attached cover picture a video track.
    VideoFacts facts;
    ffmpeg_probe_video(job.ffmpeg_exe, in.path, facts, _cancel);
    if (_cancel.load()) {
        error = lmsg::err_cancelled.get();
        return false;
    }
    const bool lens_tracks = is_dual_fisheye_path(in.path) && facts.tracks.size() > 1;
    const int kept_lens = kept_track(in);
    const size_t first_track = kept_lens >= 0 ? (size_t)kept_lens : 0;
    const bool lens_folder = lens_tracks || kept_lens >= 0;
    size_t streams = 1;
    if (lens_tracks && kept_lens < 0) streams = facts.tracks.size();
    const bool every = every_frame(job, in);
    const int window = every ? 1 : std::max(job.selection.sharp_window, 1);
    int group = 1;
    uint64_t candidate_cap = 0;
    double candidate_rate = 0.0;
    if (every) {
        candidate_cap = job.selection.max_frames > 0 ? (uint64_t)job.selection.max_frames : 0;
    } else {
        group = 0;
        if (job.selection.max_frames < 0 ||
            !checked_candidate_group(job.selection, group)) {
            error = "invalid frame selection candidate group";
            return false;
        }
        if (!checked_candidate_cap((uint64_t)job.selection.max_frames,
                                   (uint64_t)group, candidate_cap)) {
            error = "frame selection candidate cap overflow";
            return false;
        }
        if (!checked_candidate_rate(
                (double)input_fps(job, in) * (double)group, facts.duration,
                candidate_cap, candidate_rate)) {
            error = "invalid frame selection candidate rate";
            return false;
        }
    }
    const bool fisheye = lens_tracks && facts.tracks[0].first == facts.tracks[0].second;

    enter(Stage::Frames, window > 1 ? lmsg::stage_extract_candidates.get()
                                    : lmsg::stage_extract_ffmpeg.get());
    RateLimitedProgress progress(_sinks, Stage::Frames,
                                 lmsg::noun_frames_written, _frames_tally);
    progress.update(0, /*force=*/true);
    const fs::path cand_root = ws / "frames_tmp";
    std::error_code ec;
    auto cleanup = [&] {
        remove_tree(cand_root);
        const size_t stale_tracks = std::max<size_t>(streams, 2);
        for (size_t tr = 0; tr < stale_tracks; tr++) {
            std::error_code cleanup_ec;
            fs::remove(ws / ("track_cam" + std::to_string(tr) + ".mp4"),
                       cleanup_ec);
        }
    };
    std::vector<FrameSelectTrack> tracks;
    tracks.reserve(streams);
    for (size_t tr = 0; tr < streams; tr++) {
        const fs::path cand = streams > 1
                                  ? cand_root / ("cam" + std::to_string(tr))
                                  : cand_root;
        const fs::path out_dir = lens_folder
                                     ? fs::path(images) /
                                           ("cam" + std::to_string(first_track + tr))
                                     : fs::path(images);
        fs::create_directories(cand, ec);
        if (ec) {
            cleanup();
            error = "cannot create frame candidate directory";
            return false;
        }
        tracks.push_back({cand.string(), out_dir.string(), ""});
    }

    // One multi-output command avoids temporary split files. Every map is explicit.
    std::string vf;
    if (!every) {
        char rate[96];
        std::snprintf(rate, sizeof rate, "fps=%.17g", candidate_rate);
        vf = rate;
    }
    if (!append_lut_filter(job, in, vf, error)) {
        cleanup();
        return false;
    }
    // ffmpeg turns the picture by the container's matrix unless told not to,
    // which is what the built-in decoder's auto_rotate matches.
    std::vector<std::string> argv{job.ffmpeg_exe, "-nostdin", "-y"};
    if (!job.auto_rotate) argv.push_back("-noautorotate");
    append_clip_args(argv, in);
    argv.insert(argv.end(), {"-i", in.path});
    for (size_t tr = 0; tr < streams; tr++) {
        if (lens_folder) {
            argv.push_back("-map");
            argv.push_back("0:v:" + std::to_string(first_track + tr));
        }
        if (every) append_every_frame_args(argv, job.selection.max_frames);
        if (!vf.empty()) argv.insert(argv.end(), {"-vf", vf});
        if (!every && candidate_cap != 0)
            argv.insert(argv.end(), {"-frames:v", std::to_string(candidate_cap)});
        argv.insert(argv.end(),
                    {"-qscale:v", "2",
                     (fs::path(tracks[tr].cand_dir) / "c_%06d.jpg").string()});
    }
    const int max_frames = job.selection.max_frames;
    const proc::ProcessResult rc = exec(argv, [&progress, window, max_frames](
                                  const std::string& line) {
        const size_t at = line.find_first_not_of(" \t");
        if (at == std::string::npos || line.compare(at, 6, "frame=") != 0)
            return;
        const char* first = line.c_str() + at + 6;
        char* end = nullptr;
        const long long frame = std::strtoll(first, &end, 10);
        if (end == first || frame < 0) return;
        int64_t projected = (frame + window - 1) / window;
        if (max_frames > 0)
            projected = std::min<int64_t>(projected, max_frames);
        progress.update(projected);
    });
    if (rc.outcome == proc::ProcessOutcome::Cancelled) {
        cleanup();
        error = lmsg::err_cancelled.get();
        return false;
    }
    if (!exited_cleanly(rc)) {
        cleanup();
        error = lmsg::err_ffmpeg_extract_failed.get();
        return false;
    }

    FrameSelectOptions so;
    so.group = group;
    so.max_frames = every ? 0 : job.selection.max_frames;
    so.minimum_sharpness = every ? 0.0f : job.selection.minimum_sharpness;
    so.rescue_frames = every ? 0 : job.selection.rescue_frames;
    so.adaptive = job.selection.adaptive && !every;
    so.range = job.selection.adaptive_range;
    so.window = window;
    const app::PickRule rule = pick_rule(job);
    so.blur_reject = every ? 0.0f : rule.max_blur;
    so.blur_neighbour = rule.neighbour;
    so.similar_bits = every ? 0 : rule.similar_bits;
    if (fisheye) so.view = app::MotionView::Fisheye;
    so.out_fov = fisheye ? 3.4034f : 1.5708f;
    ScanProgress scan(_sinks, 0);
    scan.begin(leaf_name(in.path));
    const size_t row = input_index(job, in);
    if (_sinks.scan_open) _sinks.scan_open(row);
    // A rig's tracks are ruled on as one instant, so only a single track has a
    // file of its own to be looked at.
    fs::path skipped = under((ws / "images_skipped").string(), in.subdir);
    if (kept_lens >= 0) skipped /= "cam" + std::to_string(kept_lens);
    remove_tree(skipped);
    if (job.keep_skipped || job.review_frames) so.skipped_dir = skipped.string();
    if (_sinks.picks && !so.skipped_dir.empty() && streams == 1)
        _sinks.picks->set_dirs(row, tracks[0].out_dir, so.skipped_dir);
    if (_sinks.picks && !every && streams == 1)
        so.judged = [this, row](const app::FramePick& p, std::vector<uint8_t>&& jpeg,
                                const std::string& path) {
            _sinks.picks->add(row, p, std::move(jpeg), path);
        };
    so.scanning = [&](int64_t done, int64_t total) {
        scan.update(done, total);
    };
    so.measured = [this, row](
                        const FramePosition& at, int64_t of, float c) {
        if (_sinks.scan_step) _sinks.scan_step(row, at, of, c);
    };
    so.spans = [this, row](
                     const std::vector<FrameSegmentSpan>& spans) {
        if (_sinks.scan_spans) _sinks.scan_spans(row, spans);
    };
    so.planned = [this, row](const FramePlan& plan, int64_t frames) {
        if (_sinks.scan_plan) _sinks.scan_plan(row, plan, frames);
    };
    so.decision = [this, row](const FrameSelectionDecision& decision) {
        if (_sinks.scan_decision) _sinks.scan_decision(row, decision);
    };

    const bool synchronized = job.selection.sync_tracks && streams > 1;
    std::string provenance_error;
    auto append_selected = [&](size_t tr, const FrameSelectOutput& selected) {
        if (provenance_error.empty() &&
            !append_fallback_row(capture, fs::path(job.workspace) / "images",
                                 selected, source_id, (uint32_t)tr,
                                 provenance_error)) {
            // append_fallback_row supplies the reason; no later callback may
            // publish another row after the first failure.
        }
    };

    int kept_total = 0;
    if (synchronized) {
        so.selected_track = append_selected;
        kept_total = select_synchronized_frames(
            tracks, so, [this](const std::string& l) { log(l); }, _cancel);
    } else {
        for (size_t tr = 0; tr < tracks.size(); tr++) {
            so.selected = [&, tr](const FrameSelectOutput& selected) {
                append_selected(first_track + tr, selected);
            };
            const int kept = select_sharpest_frames(
                tracks[tr].cand_dir, tracks[tr].out_dir, tracks[tr].prefix, so,
                [this](const std::string& l) { log(l); }, _cancel);
            progress.update(std::max<int64_t>(kept, 0), /*force=*/true);
            if (kept < 0) {
                cleanup();
                clear_generated(images, ws);
                error = _cancel.load() ? lmsg::err_cancelled.get()
                                       : "frame selection failed";
                return false;
            }
            if (!provenance_error.empty()) {
                cleanup();
                clear_generated(images, ws);
                error = provenance_error;
                return false;
            }
            kept_total += kept;
            log(fmt(lmsg::kept_frames,
                    {(long long)kept, tracks[tr].out_dir}),
                /*detail=*/false);
        }
    }
    progress.update(std::max<int64_t>(kept_total, 0), /*force=*/true);
    cleanup();
    if (kept_total < 0) {
        clear_generated(images, ws);
        error = _cancel.load() ? lmsg::err_cancelled.get()
                               : "frame selection failed";
        return false;
    }
    if (synchronized && kept_total == 0) {
        clear_generated(images, ws);
        error = "no synchronized frame passed the sharpness floor";
        return false;
    }
    if (!provenance_error.empty()) {
        clear_generated(images, ws);
        error = provenance_error;
        return false;
    }
    if (synchronized)
        log(fmt(lmsg::kept_frames,
                {(long long)kept_total, tracks.front().out_dir}),
            /*detail=*/false);
    return true;
}
namespace {

// The canvas frames selection kept, resampled into the plan's views. One
// thread per view, each with a share of the cores: the resampler threads and
// the JPEG encode does not, so overlapping them is what fills the machine.
bool warp_canvases(const fs::path& from, const fs::path& to,
                   const app::Pano360Layout& layout,
                   const std::vector<app::Pano360View>& views,
                   const std::atomic<bool>& cancel,
                   const std::function<void(int64_t)>& progress,
                   const std::function<bool(const fs::path&, const fs::path&,
                                            std::string&)>& selected,
                   std::string& error) {
    std::error_code ec;
    std::vector<app::Pano360Remap> maps(views.size());
    for (size_t i = 0; i < views.size(); i++) {
        app::pano360_remap(layout, views[i], maps[i]);
        fs::create_directories(to / views[i].dir, ec);
    }
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(from, ec))
        if (e.is_regular_file(ec)) files.push_back(e.path());
    std::sort(files.begin(), files.end());

    const int cores = std::max(1, (int)spirula::hardware_threads());
    const int per_view = std::max(1, cores / (int)views.size());
    int64_t done = 0;
    for (const fs::path& f : files) {
        if (cancel.load()) { error = lmsg::err_cancelled.get(); return false; }
        int w = 0, h = 0, ch = 0;
        stbi_uc* px = stbi_load(f.string().c_str(), &w, &h, &ch, 3);
        if (!px || w != layout.canvasW() || h != layout.canvasH()) {
            if (px) stbi_image_free(px);
            error = fmt(lmsg::err_360_frame_read, {f.string()});
            return false;
        }
        std::atomic<bool> ok{true};
        std::vector<std::thread> pool;
        std::vector<fs::path> outputs(views.size());
        pool.reserve(views.size());
        for (size_t i = 0; i < views.size(); i++) {
            pool.emplace_back([&, i] {
                std::vector<uint8_t> out((size_t)maps[i].width * maps[i].height * 3);
                app::pano360_apply(maps[i], px, w, h, per_view, out.data());
                outputs[i] = to / views[i].dir / (f.stem().string() + ".jpg");
                if (!stbi_write_jpg(outputs[i].string().c_str(), maps[i].width,
                                    maps[i].height, 3, out.data(),
                                    kPhotoJpegQuality))
                    ok = false;
            });
        }
        for (std::thread& t : pool) t.join();
        stbi_image_free(px);
        if (!ok) {
            error = fmt(lmsg::err_360_frame_write, {(to / f.stem()).string()});
            return false;
        }
        if (selected) {
            for (const fs::path& output : outputs)
                if (!selected(f, output, error)) return false;
        }
        if (progress) progress(++done);
    }
    return true;
}

}  // namespace
bool DatasetPrep::extract_360_ffmpeg(const PrepJob& job, const PrepInput& in,
                                     const std::string& source_id,
                                     const std::string& images,
                                     PrepCapture& capture,
                                     std::string& error) {
    const fs::path ws = job.workspace;
    remove_tree(ws / "frames_tmp");
    remove_tree(ws / "canvas_tmp");
    if (!proc::command_exists(job.ffmpeg_exe)) {
        error = fmt(lmsg::err_ffmpeg_missing, {job.ffmpeg_exe});
        return false;
    }
    const std::vector<app::Pano360View> views =
        app::pano360_views(in.pano360, job.pano);
    if (views.empty()) {
        error = lmsg::err_ffmpeg_extract_failed.get();
        return false;
    }
    log(fmt(lmsg::video_input, {in.path}), /*detail=*/false);
    log(fmt(lmsg::pano360_plan, {(long long)views.size(), views[0].width,
                                 views[0].height}), /*detail=*/false);

    const bool every = every_frame(job, in);
    const int window = every ? 1 : std::max(job.selection.sharp_window, 1);
    int group = 1;
    uint64_t candidate_cap = 0;
    double candidate_rate = 0.0;
    if (every) {
        candidate_cap = job.selection.max_frames > 0 ? (uint64_t)job.selection.max_frames : 0;
    } else {
        group = 0;
        if (job.selection.max_frames < 0 ||
            !checked_candidate_group(job.selection, group)) {
            error = "invalid frame selection candidate group";
            return false;
        }
        if (!checked_candidate_cap((uint64_t)job.selection.max_frames,
                                   (uint64_t)group, candidate_cap)) {
            error = "frame selection candidate cap overflow";
            return false;
        }
        VideoFacts facts;
        ffmpeg_probe_video(job.ffmpeg_exe, in.path, facts, _cancel);
        if (_cancel.load()) {
            error = lmsg::err_cancelled.get();
            return false;
        }
        if (!checked_candidate_rate(
                (double)input_fps(job, in) * (double)group, facts.duration,
                candidate_cap, candidate_rate)) {
            error = "invalid frame selection candidate rate";
            return false;
        }
    }
    std::error_code ec;

    // ffmpeg decodes both tracks and cuts the overlap strips out; the warp is
    // ours, in both decode paths, because ffmpeg's own EAC sampler insets every
    // face (app/Pano360.h).
    enter(Stage::Frames, window > 1 ? lmsg::stage_extract_candidates.get()
                                    : lmsg::stage_extract_ffmpeg.get());
    const fs::path cand = ws / "frames_tmp";
    remove_tree(cand);
    auto cleanup_candidates = [&] { remove_tree(cand); };
    fs::create_directories(cand, ec);
    if (ec) {
        cleanup_candidates();
        error = "cannot create frame candidate directory";
        return false;
    }
    std::string pre;
    if (!every) {
        char rate[96];
        std::snprintf(rate, sizeof rate, "fps=%.17g", candidate_rate);
        pre = rate;
    }
    if (!append_lut_filter(job, in, pre, error)) {
        cleanup_candidates();
        return false;
    }
    const std::string graph = app::pano360_graph(in.pano360, pre);
    // A 360 capture's geometry is the EAC layout, not the display matrix: the
    // built-in path leaves it alone and so must this one.
    std::vector<std::string> argv{job.ffmpeg_exe, "-nostdin", "-y", "-noautorotate"};
    append_clip_args(argv, in);
    argv.insert(argv.end(), {"-i", in.path, "-filter_complex", graph, "-map",
                             std::string("[") + app::pano360_canvas_pad() + "]"});
    if (every) append_every_frame_args(argv, job.selection.max_frames);
    else if (candidate_cap != 0)
        argv.insert(argv.end(), {"-frames:v", std::to_string(candidate_cap)});
    argv.insert(argv.end(), {"-qscale:v", "2", (cand / "c_%06d.jpg").string()});
    const proc::ProcessResult rc = exec(argv);
    if (rc.outcome == proc::ProcessOutcome::Cancelled) {
        cleanup_candidates();
        error = lmsg::err_cancelled.get();
        return false;
    }
    if (!exited_cleanly(rc)) {
        cleanup_candidates();
        error = lmsg::err_ffmpeg_extract_failed.get();
        return false;
    }

    // Selection scores the canvas, so a frame is ranked on the whole sphere
    // rather than on whichever view happens to be pointing at texture.
    if (window > 1) enter(Stage::Frames, lmsg::stage_select_sharpest.get());
    const fs::path kept = ws / "canvas_tmp";
    remove_tree(kept);
    FrameSelectOptions so;
    so.group = group;
    so.max_frames = every ? 0 : job.selection.max_frames;
    so.minimum_sharpness = every ? 0.0f : job.selection.minimum_sharpness;
    so.rescue_frames = every ? 0 : job.selection.rescue_frames;
    so.adaptive = job.selection.adaptive && !every;
    so.range = job.selection.adaptive_range;
    so.window = window;
    const app::PickRule rule = pick_rule(job);
    so.blur_reject = every ? 0.0f : rule.max_blur;
    so.blur_neighbour = rule.neighbour;
    so.similar_bits = every ? 0 : rule.similar_bits;
    // No file to look at: what is kept here is a canvas the views are cut from.
    if (_sinks.picks && !every)
        so.judged = [this, row = input_index(job, in)](
                        const app::FramePick& p, std::vector<uint8_t>&& jpeg,
                        const std::string&) {
            _sinks.picks->add(row, p, std::move(jpeg), std::string());
        };
    so.view = app::MotionView::Packed360;
    so.eac = in.pano360;
    so.out_fov = app::motion_out_fov(views);
    ScanProgress scan(_sinks, 0);
    scan.begin(leaf_name(in.path));
    const size_t row = input_index(job, in);
    if (_sinks.scan_open) _sinks.scan_open(row);
    so.scanning = [&](int64_t done, int64_t total) {
        scan.update(done, total);
    };
    so.measured = [this, row](
                        const FramePosition& at, int64_t of, float c) {
        if (_sinks.scan_step) _sinks.scan_step(row, at, of, c);
    };
    so.spans = [this, row](
                     const std::vector<FrameSegmentSpan>& spans) {
        if (_sinks.scan_spans) _sinks.scan_spans(row, spans);
    };
    so.planned = [this, row](const FramePlan& plan, int64_t frames) {
        if (_sinks.scan_plan) _sinks.scan_plan(row, plan, frames);
    };
    so.decision = [this, row](const FrameSelectionDecision& decision) {
        if (_sinks.scan_decision) _sinks.scan_decision(row, decision);
    };
    std::map<fs::path, uint64_t> kept_ordinals;
    so.selected = [&](const FrameSelectOutput& selected) {
        kept_ordinals[fs::path(selected.path)] = selected.export_ordinal;
    };
    const int n = select_sharpest_frames(
        cand.string(), kept.string(), "", so,
        [this](const std::string& l) { log(l); }, _cancel);
    cleanup_candidates();
    if (n < 0) {
        remove_tree(kept);
        clear_generated(images, ws);
        error = _cancel.load() ? lmsg::err_cancelled.get()
                               : lmsg::err_ffmpeg_extract_failed.get();
        return false;
    }

    enter(Stage::Frames, lmsg::stage_warp_360.get());
    RateLimitedProgress progress(_sinks, Stage::Frames, lmsg::noun_frames_written,
                                 _frames_tally);
    const bool ok = warp_canvases(
        kept, fs::path(images), in.pano360, views, _cancel,
        [&](int64_t done) { progress.update(done * (int64_t)views.size()); },
        [&](const fs::path& candidate, const fs::path& output,
            std::string& row_error) {
            const auto it = kept_ordinals.find(candidate);
            if (it == kept_ordinals.end()) {
                row_error = "360 fallback output has no candidate ordinal";
                return false;
            }
            return append_fallback_row(
                capture, fs::path(job.workspace) / "images",
                FrameSelectOutput{output.string(), it->second}, source_id, 0,
                row_error);
        },
        error);
    remove_tree(kept);
    if (!ok) {
        clear_generated(images, ws);
        return false;
    }
    log(fmt(lmsg::kept_frames, {(long long)n * (long long)views.size(), images}),
        /*detail=*/false);
    return true;
}
#endif

// ---------------------------------------------------------------------------
// Photos -> the dataset's own images/
// ---------------------------------------------------------------------------

namespace {

// Extensions worth handing to the re-encoder. EXR is HDR, and the two stb
// cannot decode (TIFF, WebP) would only reach the fallback. A JPEG is already
// JPEG and is re-encoded only to bake in an orientation (photo_exif_turn).
bool jpeg_candidate_ext(const fs::path& f) {
    std::string e = f.extension().string();
    for (auto& c : e) c = (char)std::tolower((unsigned char)c);
    return e == ".png" || e == ".bmp";
}

bool is_jpeg_ext(const fs::path& f) {
    std::string e = f.extension().string();
    for (auto& c : e) c = (char)std::tolower((unsigned char)c);
    return e == ".jpg" || e == ".jpeg";
}

// A photo whose EXIF asks to be turned before it is shown. Baking that in is
// what keeps the dataset readable by everything downstream: the trainer, the
// viewer and COLMAP all take the stored pixels at face value.
int photo_exif_turn(const fs::path& f) {
    return is_jpeg_ext(f) ? sfm::exifOrientation(f.string()) : 1;
}

// JPEG bytes plus the source's own EXIF, with the orientation flattened out of
// it. stb writes no metadata, so the segment is spliced in behind the SOI --
// without it a re-encode would drop the focal-length prior and the GPS.
bool write_jpeg_with_exif(const fs::path& to, int w, int h, int channels,
                          const stbi_uc* px, std::vector<uint8_t> exif,
                          bool drop_focal = false) {
    std::vector<uint8_t> jpeg;
    auto sink = [](void* ctx, void* data, int size) {
        auto* out = (std::vector<uint8_t>*)ctx;
        out->insert(out->end(), (uint8_t*)data, (uint8_t*)data + size);
    };
    if (!stbi_write_jpg_to_func(sink, &jpeg, w, h, channels, px, kPhotoJpegQuality))
        return false;
    if (jpeg.size() < 2) return false;
    // A maker note past a segment's 16-bit length is dropped rather than
    // written back malformed.
    if (exif.size() > 6 && exif.size() + 2 <= 65535) {
        sfm::exifFlattenOrientation(exif.data() + 6, exif.size() - 6, w, h);
        if (drop_focal) sfm::exifClearFocal(exif.data() + 6, exif.size() - 6);
        sfm::jpegInsertApp1(jpeg, exif);
    }
    std::ofstream f(to, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write((const char*)jpeg.data(), (std::streamsize)jpeg.size());
    return (bool)f;
}

// A HEIC photo as the JPEG at `to`, through a temporary name so an interrupted
// run leaves nothing a resumed one would keep. The in-process decoder carries
// the EXIF across; ffmpeg, where it has to stand in, does not (`via_ffmpeg`).
bool heif_to_jpeg(const fs::path& from, const fs::path& to, bool builtin,
                  const std::string& ffmpeg_exe, const std::atomic<bool>& cancel,
                  bool& via_ffmpeg, std::string& note, std::string& error) {
    via_ffmpeg = false;
    fs::path part = to;
    part += ".part";
    std::error_code ec;
    bool done = false;
    if (builtin) {
        int w = 0, h = 0;
        std::vector<uint8_t> rgb, exif;
        std::string why;
        if (decode_heif_builtin(from.string(), w, h, rgb, &exif, why)) {
            if (!write_jpeg_with_exif(part, w, h, 3, rgb.data(), std::move(exif))) {
                fs::remove(part, ec);
                error = fmt(lmsg::err_heif_convert_failed,
                            {from.string(), "cannot write " + part.string()});
                return false;
            }
            done = true;
        } else {
            note = fmt(lmsg::decode_fallback_ffmpeg, {why});
        }
    }
    if (!done) {
        via_ffmpeg = true;
        if (!ffmpeg_heif_to_jpeg(ffmpeg_exe, from.string(), part.string(), cancel, error))
            return false;
    }
    fs::rename(part, to, ec);
    if (ec) {
        error = fmt(lmsg::err_heif_convert_failed, {from.string(), ec.message()});
        fs::remove(part, ec);
        return false;
    }
    return true;
}

// Decode, turn by `orientation`, then JPEG. Alpha is a cut-out, not decoration,
// so it becomes `mask_to` gated at 128 (opaque = keep). The mask is written
// FIRST: a resumed run reads the photo's existence as proof the pair is complete.
bool convert_to_jpeg(const fs::path& from, const fs::path& to,
                     const fs::path& mask_to, int orientation, bool& wrote_mask) {
    wrote_mask = false;
    const std::string src = from.string();
    int w = 0, h = 0, ch = 0;
    if (!stbi_info(src.c_str(), &w, &h, &ch)) return false;
    if (ch < 1 || ch > 4 || stbi_is_16_bit(src.c_str())) return false;
    const bool alpha = ch == 2 || ch == 4;
    // Nowhere to put the cut-out: copying keeps it, re-encoding would lose it.
    if (alpha && mask_to.empty()) return false;
    stbi_uc* px = stbi_load(src.c_str(), &w, &h, &ch, 0);
    if (!px) return false;

    const int color = alpha ? ch - 1 : ch;
    const size_t n = (size_t)w * (size_t)h;
    std::vector<stbi_uc> opaque, mask;
    std::error_code ec;
    bool ok = true;
    if (alpha) {
        opaque.resize(n * (size_t)color);
        mask.resize(n);
        for (size_t i = 0; i < n; i++) {
            for (int c = 0; c < color; c++)
                opaque[i * (size_t)color + (size_t)c] = px[i * (size_t)ch + (size_t)c];
            mask[i] = px[i * (size_t)ch + (size_t)color] >= 128 ? 255 : 0;
        }
    }
    const stbi_uc* rgb = alpha ? opaque.data() : px;

    // The mirror is applied here as freely as the turn: these are pixels, and
    // the reconstruction is fitted to what this writes.
    const sfm::ExifTransform xf = sfm::exifTransform(orientation);
    std::vector<stbi_uc> turned_rgb, turned_mask;
    int dw = w, dh = h;
    if (!xf.identity()) {
        spirula::oriented_size(xf.turns_cw, dw, dh);
        turned_rgb.resize(n * (size_t)color);
        spirula::orient_pixels(rgb, w, h, color, xf.turns_cw, xf.mirror,
                               turned_rgb.data());
        rgb = turned_rgb.data();
        if (alpha) {
            turned_mask.resize(n);
            spirula::orient_pixels(mask.data(), w, h, 1, xf.turns_cw, xf.mirror,
                                   turned_mask.data());
            mask.swap(turned_mask);
        }
    }

    if (alpha) {
        fs::create_directories(mask_to.parent_path(), ec);
        ok = stbi_write_png(mask_to.string().c_str(), dw, dh, 1, mask.data(), dw) != 0;
    }
    if (ok)
        ok = write_jpeg_with_exif(to, dw, dh, color, rgb,
                                  sfm::readExifSegment(src));
    stbi_image_free(px);
    // A half-written pair is worse than none: the next run would keep it.
    if (!ok) {
        fs::remove(to, ec);
        if (alpha) fs::remove(mask_to, ec);
        return false;
    }
    wrote_mask = alpha;
    return true;
}

// `from`'s lenses in frame order, one file each in `to` (empty skips the lens),
// turned by `orientation` after the cut: the layout is in the STORED pixels.
// The last is written last, so its existence means the set is whole.
bool split_packed_image(const fs::path& from, const std::vector<fs::path>& to,
                        int orientation) {
    const std::string src = from.string();
    int w = 0, h = 0, ch = 0;
    stbi_uc* px = stbi_load(src.c_str(), &w, &h, &ch, 3);
    if (!px) return false;
    const std::vector<uint8_t> exif = sfm::readExifSegment(src);
    const sfm::ExifTransform xf = sfm::exifTransform(orientation);
    std::error_code ec;
    bool ok = true;
    for (size_t k = 0; k < to.size() && ok; k++) {
        if (to[k].empty()) continue;
        std::vector<uint8_t> lens;
        int lw = 0, lh = 0;
        app::packed_lens_crop(px, w, h, 3, (int)to.size(), (int)k, lens, lw, lh);
        app::turn_pixels(xf, 3, lens, lw, lh);
        fs::create_directories(to[k].parent_path(), ec);
        ok = is_jpeg_ext(to[k])
                 ? write_jpeg_with_exif(to[k], lw, lh, 3, lens.data(), exif,
                                        /*drop_focal=*/true)
                 : stbi_write_png(to[k].string().c_str(), lw, lh, 3, lens.data(),
                                  lw * 3) != 0;
    }
    stbi_image_free(px);
    if (!ok)
        for (const fs::path& f : to) fs::remove(f, ec);
    return ok;
}

// The warning for a packed frame of neither shape, once per size.
void note_packed_shape(const fs::path& f, int w, int h, int lenses,
                       std::set<std::pair<int, int>>& warned,
                       std::vector<std::string>& notes) {
    if (!warned.insert({w, h}).second) return;
    notes.push_back(fmt(lenses >= 2 ? lmsg::packed_shape_as_dual
                                    : lmsg::packed_shape_as_single,
                        {f.string(), w, h}));
}

// One photo's journey. `fallback` is where it goes when the re-encode cannot
// happen after all -- its own name, which nothing else can have claimed.
// `mask_to` is empty for a photo that gets no mask of its own.
struct PhotoMove {
    fs::path from, to, fallback, mask_to;
    bool convert = false;
    int orientation = 1;   // EXIF, baked into the pixels by the re-encode
    // A packed .insp: one JPEG per lens, `to` being the last of them.
    std::vector<fs::path> split;
    bool heif = false;     // converted to `to` whatever the import mode
};

// A re-encoded photo takes the .jpg its bytes now are; the parsers match a
// mask by stem (find_aux_file), so that is free. A name already spoken for --
// a.jpg beside a.png, or two stems meeting in `mask_root` -- is not taken twice.
std::vector<PhotoMove> plan_photo_moves(const std::vector<fs::path>& files,
                                        const fs::path& from, const fs::path& to,
                                        const fs::path& mask_root, bool convert,
                                        int kept_lens, std::vector<std::string>& notes) {
    std::vector<PhotoMove> plan;
    plan.reserve(files.size());
    std::set<fs::path> taken, mask_taken;
    std::set<std::pair<int, int>> warned;
    for (const fs::path& f : files)
        taken.insert(to / under_root(f, from));
    for (const fs::path& f : files) {
        PhotoMove m;
        m.from = f;
        const fs::path rel = under_root(f, from);
        m.to = m.fallback = to / rel;
        if (is_packed_lens_path(f.string())) {
            // Always cut and re-encoded, whatever the import mode: nothing
            // downstream reads an .insp by that name.
            int w = 0, h = 0, ch = 0;
            bool exact = true;
            const int lenses = stbi_info(f.string().c_str(), &w, &h, &ch)
                                   ? app::packed_lens_count(w, h, exact)
                                   : 1;
            if (!exact) note_packed_shape(f, w, h, lenses, warned, notes);
            std::string stem = rel.stem().string();
            bool first = true;
            for (int k = 0; k < lenses; k++) {
                if (lenses > 1 && kept_lens >= 0 && k != kept_lens) {
                    m.split.emplace_back();
                    continue;
                }
                const fs::path dir = lenses > 1 ? to / ("cam" + std::to_string(k)) : to;
                fs::path cand = dir / rel.parent_path() / (stem + ".jpg");
                if (first && taken.count(cand)) {
                    stem += "_insp";
                    cand = dir / rel.parent_path() / (stem + ".jpg");
                }
                first = false;
                taken.insert(cand);
                m.split.push_back(cand);
                m.to = cand;
            }
            m.orientation = sfm::exifOrientation(f.string());
            plan.push_back(std::move(m));
            continue;
        }
        if (is_heif_path(f.string())) {
            // Converted whatever the import mode, for the same reason.
            fs::path cand = m.to.parent_path() / (rel.stem().string() + ".jpg");
            if (taken.count(cand))
                cand = m.to.parent_path() / (rel.stem().string() + "_heic.jpg");
            taken.insert(cand);
            m.to = cand;
            m.heif = true;
            plan.push_back(std::move(m));
            continue;
        }
        if (convert && jpeg_candidate_ext(f)) {
            const fs::path cand =
                m.to.parent_path() / (m.to.stem().string() + ".jpg");
            if (taken.insert(cand).second) {
                m.to = cand;
                m.convert = true;
            }
        } else if (convert) {
            // A JPEG keeps its name, so nothing has to be claimed: it is
            // re-encoded only when its EXIF asks for the picture to be turned.
            m.orientation = photo_exif_turn(f);
            m.convert = m.orientation != 1;
        }
        // Only a format that can carry alpha needs a name held for its mask.
        if (m.convert && !mask_root.empty() && !is_jpeg_ext(f)) {
            const fs::path cand =
                mask_root / rel.parent_path() / (rel.stem().string() + ".png");
            if (mask_taken.insert(cand).second) m.mask_to = cand;
        }
        plan.push_back(std::move(m));
    }
    return plan;
}

// The photograph in `given` that became images/`rel`: the same path, or the
// same name under another extension when the import re-encoded it. "" if gone.
std::string photo_behind(const std::string& given, const fs::path& rel) {
    std::error_code ec;
    if (rel.empty() || *rel.begin() == "..") return {};
    const fs::path same = fs::path(given) / rel;
    if (fs::is_regular_file(same, ec)) return same.string();
    for (fs::directory_iterator it(same.parent_path(), ec), end; !ec && it != end; it.increment(ec))
        if (it->path().stem() == rel.stem() && it->is_regular_file(ec) && is_image_file(it->path()))
            return it->path().string();
    return {};
}

// What a run did with one tree, for the line it logs afterwards.
struct GatherTally {
    std::atomic<int> converted{0}, linked{0}, copied{0}, moved{0}, kept{0};
    std::atomic<int> masked{0};
    std::atomic<int> heif_by_ffmpeg{0};
    std::atomic<int64_t> done{0};
};

}  // namespace

// Camera folders under `images` that make a rig: two or more, each holding the
// same file names (counting those moved to `skipped`), so a frame is one name
// across them. Empty otherwise: photographs in day1/ and day2/ are one sequence.
static std::vector<std::string> rig_folders(const fs::path& images, const fs::path& skipped) {
    std::error_code ec;
    std::vector<std::string> folders = camera_subfolders(images.string());
    // Loose files in images/ beside the folders make it no rig; in skipped/
    // they are a packed frame left out whole, before it was cut apart.
    if (!folders.empty() && folders[0].empty()) return {};
    for (const std::string& f : camera_subfolders(skipped.string()))
        if (!f.empty() && std::find(folders.begin(), folders.end(), f) == folders.end())
            folders.push_back(f);
    std::sort(folders.begin(), folders.end());
    if (folders.size() < 2) return {};
    std::set<std::string> first;
    for (size_t k = 0; k < folders.size(); k++) {
        std::set<std::string> names;
        for (const fs::path& root : {images, skipped})
            for (fs::directory_iterator it(root / folders[k], ec), end; !ec && it != end;
                 it.increment(ec))
                if (it->is_regular_file(ec) && is_image_file(it->path()))
                    names.insert(it->path().filename().string());
        if (k == 0) first = std::move(names);
        else if (names != first) return {};
    }
    return folders;
}

// The rule over photographs, or a sequence an editor exported: what
// gather_photos put in images/ is the frames. Never over photos read where
// they are, or a dataset's own images: nothing of the user's is moved.
bool DatasetPrep::judge_photos(const PrepJob& job, const PrepInput& in,
                               const std::string& images, std::string& error) {
    if (!job.make_frames) {
        // Kept as an earlier run sorted them: what gather_photos has just
        // brought back goes out again, and nothing is judged a second time.
        std::ifstream list(fs::path(job.workspace) / kSkippedListFile);
        std::error_code rec;
        for (std::string line; std::getline(list, line);) {
            while (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.rfind("- ", 0) == 0) line.erase(0, 2);
            const fs::path rel = fs::path(line).lexically_normal();
            if (line.empty() || line[0] == '#') continue;
            if (rel.empty() || rel.is_absolute() || *rel.begin() == "..") continue;
            // Never the only copy: a photograph moved in has none but the one aside.
            if (job.photo_import == PhotoImport::Move &&
                !fs::exists(fs::path(job.workspace) / "images_skipped" / rel, rec))
                continue;
            fs::remove(fs::path(job.workspace) / "images" / rel, rec);
        }
        return true;
    }
    if (!job.skip_blurry) return true;
    std::error_code ec;
    if (job.photo_import == PhotoImport::InPlace ||
        (fs::exists(images, ec) && fs::equivalent(in.path, images, ec) && !ec)) {
        log(lmsg::photos_in_place_unsorted.get(), /*detail=*/false);
        return true;
    }
    FrameSelectOptions so;
    so.blur_reject = job.blur_px;
    so.blur_neighbour = job.blur_neighbour;
    so.similar_bits = job.similar_bits;
    // Without a folder for them the ones left out are deleted from images/,
    // which a photograph moved in must never be: it has no other copy.
    if (job.keep_skipped || job.review_frames || job.photo_import == PhotoImport::Move)
        so.skipped_dir = under((fs::path(job.workspace) / "images_skipped").string(),
                               in.subdir).string();
    const size_t row = input_index(job, in);
    if (_sinks.picks && !so.skipped_dir.empty())
        _sinks.picks->set_dirs(row, images, so.skipped_dir);
    const std::vector<std::string> rig = rig_folders(
        images, under((fs::path(job.workspace) / "images_skipped").string(), in.subdir));
    // A photograph left out may have no file in the dataset any more, but the
    // one it was copied from is still where it was given. A rig's other lenses
    // go with the first, and are listed with it.
    so.judged = [this, row, rig, images, skipped = so.skipped_dir, given = in.path,
                 sub = in.subdir](const app::FramePick& p, std::vector<uint8_t>&& jpeg,
                                  const std::string& path) {
        std::error_code at;
        std::string origin;
        fs::path side = images, rel = fs::path(path).lexically_relative(images);
        if (rel.empty() || *rel.begin() == "..") {
            side = skipped;
            rel = fs::path(path).lexically_relative(skipped);
        }
        std::vector<std::string> more;
        for (size_t k = 1; k < rig.size(); k++) {
            const fs::path other = side / rig[k] / rel.filename();
            if (fs::exists(other, at)) more.push_back(other.string());
        }
        if (p.verdict != app::PickVerdict::Kept) {
            origin = photo_behind(given, rel);
            _unbuilt.push_back((fs::path(sub) / rel).generic_string());
            for (size_t k = 1; k < rig.size(); k++)
                _unbuilt.push_back((fs::path(sub) / rig[k] / rel.filename()).generic_string());
        }
        if (_sinks.picks)
            _sinks.picks->add(row, p, std::move(jpeg),
                              fs::exists(path, at) ? path : std::string(), origin,
                              std::move(more));
    };
    enter(Stage::Frames, lmsg::stage_judging_photos.get());
    so.scanning = [this](int64_t done, int64_t total) {
        if (total > 0 && _sinks.fraction) _sinks.fraction(Stage::Frames, (float)done / (float)total);
    };
    const auto say = [this](const std::string& l) { log(l, false); };
    if ((rig.empty() ? judge_image_folder(images, so, say, _cancel)
                     : judge_image_sets(images, rig, so, say, _cancel)) < 0) {
        error = lmsg::err_cancelled.get();
        return false;
    }
    return true;
}

// The images a reconstruction has cameras for, as it names them (relative to
// images/); empty when there is none to read.
static std::set<std::string> model_image_names(const fs::path& workspace) {
    std::set<std::string> out;
    std::ifstream f(workspace / "sparse" / "0" / "images.bin", std::ios::binary);
    uint64_t n = 0;
    if (!f.read((char*)&n, 8)) return out;
    for (uint64_t i = 0; i < n && f; i++) {
        f.seekg(4 + 7 * 8 + 4, std::ios::cur);   // id, rotation, translation, camera
        std::string name;
        std::getline(f, name, '\0');
        uint64_t points = 0;
        f.read((char*)&points, 8);
        f.seekg((std::streamoff)points * 24, std::ios::cur);
        if (f) out.insert(fs::path(name).generic_string());
    }
    return out;
}

// The rule over frames that are already a dataset's, where they lie. Each has
// its place in the reconstruction, so the ones left out only move to
// images_skipped/ and come back when the rule is eased: nothing is made again.
bool DatasetPrep::sort_frames(const PrepJob& job, const PrepInput& in,
                              const std::string& images, std::string& error) {
    std::error_code ec;
    if (job.photo_import == PhotoImport::InPlace ||
        (fs::exists(images, ec) && fs::equivalent(in.path, images, ec) && !ec)) {
        log(lmsg::photos_in_place_unsorted.get(), /*detail=*/false);
        return true;
    }
    const fs::path skipped =
        under((fs::path(job.workspace) / "images_skipped").string(), in.subdir);
    // A rig's lens folders hold one file a frame each, by the same name, and a
    // frame goes or stays whole: a video's lenses, or photographs that look so.
    std::vector<std::string> folders;
    if (in.is_video) {
        for (const std::string& f : lens_dirs(job, in))
            if (fs::is_directory(fs::path(images) / f, ec) || fs::is_directory(skipped / f, ec))
                folders.push_back(f);
    } else {
        folders = rig_folders(images, skipped);
    }
    // Back come the frames an earlier sort moved aside, and any with a camera.
    // One the rule left out as the frames were made is in the same folder and
    // has neither: it stays there.
    const std::set<std::string> built = model_image_names(job.workspace);
    std::set<std::string> aside;
    {
        std::ifstream list(fs::path(job.workspace) / kSkippedListFile);
        for (std::string line; std::getline(list, line);) {
            while (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty() && line[0] != '#' && line.rfind("- ", 0) != 0) aside.insert(line);
        }
    }
    const auto bring_back = [&](const fs::path& from, const fs::path& rel) {
        const std::string name = (fs::path(in.subdir) / rel).generic_string();
        if (built.empty() || built.count(name) || aside.count(name))
            fs::rename(from, fs::path(images) / rel, ec);
    };
    if (folders.empty()) {
        std::vector<fs::path> files;
        for (fs::recursive_directory_iterator it(skipped, ec), end; !ec && it != end;
             it.increment(ec))
            if (it->is_regular_file(ec)) files.push_back(it->path());
        for (const fs::path& f : files) {
            const fs::path rel = f.lexically_relative(skipped);
            fs::create_directories((fs::path(images) / rel).parent_path(), ec);
            bring_back(f, rel);
        }
    } else {
        // Loose files beside the lens folders are a packed frame left out
        // before it was cut apart: never built, so never brought back.
        for (const std::string& f : folders)
            for (fs::directory_iterator it(skipped / f, ec), end; !ec && it != end;
                 it.increment(ec))
                if (it->is_regular_file(ec))
                    bring_back(it->path(), fs::path(f) / it->path().filename());
    }
    _sorted = true;
    if (!job.skip_blurry) return true;
    FrameSelectOptions so;
    so.blur_reject = job.blur_px;
    so.blur_neighbour = job.blur_neighbour;
    so.similar_bits = job.similar_bits;
    so.skipped_dir = skipped.string();
    const size_t row = input_index(job, in);
    if (_sinks.picks) _sinks.picks->set_dirs(row, images, so.skipped_dir);
    if (_sinks.picks) _sinks.picks->set_in_place(row, true);
    so.judged = [this, row, folders, skipped, images, sub = in.subdir](const app::FramePick& p,
                                                               std::vector<uint8_t>&& jpeg,
                                                               const std::string& path) {
        const fs::path at(path);
        std::vector<std::string> more;
        if (folders.empty()) {
            if (p.verdict != app::PickVerdict::Kept)
                _left_out.push_back((fs::path(sub) / at.lexically_relative(skipped)).generic_string());
        } else {
            // Every lens's file is listed: the list is what brings them back.
            for (size_t k = 0; k < folders.size() && p.verdict != app::PickVerdict::Kept; k++)
                _left_out.push_back((fs::path(sub) / folders[k] / at.filename()).generic_string());
            // The other lenses' files, on the same side under their own folders.
            const fs::path side =
                at.lexically_relative(skipped).empty() ||
                        *at.lexically_relative(skipped).begin() == ".."
                    ? fs::path(images)
                    : skipped;
            for (size_t k = 1; k < folders.size(); k++)
                more.push_back((side / folders[k] / at.filename()).string());
        }
        if (_sinks.picks)
            _sinks.picks->add(row, p, std::move(jpeg), path, std::string(), std::move(more));
    };
    enter(Stage::Frames, lmsg::stage_judging_photos.get());
    so.scanning = [this](int64_t done, int64_t total) {
        if (total > 0 && _sinks.fraction) _sinks.fraction(Stage::Frames, (float)done / (float)total);
    };
    const auto say = [this](const std::string& l) { log(l, false); };
    const int kept = folders.empty() ? judge_image_folder(images, so, say, _cancel)
                                     : judge_image_sets(images, folders, so, say, _cancel);
    if (kept < 0) {
        error = lmsg::err_cancelled.get();
        return false;
    }
    return true;
}

// Copying hard-links where the filesystem gives one, which costs a directory
// entry rather than a second copy of a folder of raw captures; falling back to
// a real copy is what makes it work across devices and where links do not.
bool DatasetPrep::gather_photos(const PrepJob& job, const PrepInput& in,
                                const std::string& images,
                                const std::string& masks, bool& have_masks,
                                std::string& error) {
    std::error_code ec;
    const fs::path src = fs::absolute(in.path, ec);
    if (!fs::is_directory(src, ec)) {
        error = fmt(lmsg::err_not_a_folder, {in.path});
        return false;
    }
    enter(Stage::Frames, lmsg::stage_collecting_photos.get());

    // The masks come across too, into the folder that mirrors the images -- a
    // mask is found by its image's relative name, so the two trees have to move
    // together or every mask stops matching.
    const bool with_masks = !in.mask_dir.empty();
    // Photos and masks move the same way but are named differently at every
    // step, so each carries its three messages rather than a noun that gets
    // pasted into an English sentence.
    struct Tree {
        fs::path from, to;
        bool photos;
        const spirula::i18n::Msg* moving;   // "<kind>: <from> -> <to>"
        const spirula::i18n::Msg* empty;    // "there are no <kind> in <from>"
        const spirula::i18n::Msg* counted;  // what the progress line counts
    };
    std::vector<Tree> trees{{src, fs::path(images), true, &lmsg::copying_photos,
                             &lmsg::err_no_photos_in,
                             &lmsg::noun_photos_collected}};
    if (with_masks)
        trees.push_back({fs::absolute(in.mask_dir, ec), fs::path(masks), false,
                         &lmsg::copying_masks, &lmsg::err_no_masks_in,
                         &lmsg::noun_masks_collected});

    // Masks this pass made out of the photos' alpha, which is what tells the
    // run there are masks in the dataset even though nothing asked for any.
    bool derived_any_masks = false;
    for (const Tree& t : trees) {
        // The output folder is often the input folder -- the point of the
        // images/ + masks/ layout -- and then there is nothing to do. A
        // re-encode there would be rewriting the capture.
        std::error_code same_ec;
        if (fs::exists(t.to, same_ec) &&
            fs::equivalent(t.from, t.to, same_ec) && !same_ec) {
            if (t.photos && in.heif) {
                error = fmt(lmsg::err_heif_in_dataset_folder, {t.to.string()});
                return false;
            }
            log(fmt(lmsg::photos_already_in_dataset, {t.to.string()}),
                /*detail=*/false);
            continue;
        }
        log(fmt(*t.moving, {t.from.string(), t.to.string()}), /*detail=*/false);
        // A destination nested inside the source would otherwise be walked as
        // input, so a resumed run would gather its own output.
        const std::vector<fs::path> files =
            walk_images(t.from, inside(t.to, t.from) ? t.to : fs::path());
        if (files.empty()) {
            error = fmt(*t.empty, {t.from.string()});
            return false;
        }
        // Masks are never re-encoded: they are binary, and JPEG's ringing
        // around every edge is exactly what a mask cannot survive.
        const bool convert =
            t.photos && job.photo_import == PhotoImport::ConvertJpeg;
        const bool move = job.photo_import == PhotoImport::Move;
        // An alpha channel becomes a mask -- but not over a masks/ the input
        // brought, which is the answer its owner already gave and which this
        // loop fills after the photos.
        const fs::path derived_masks =
            convert && !with_masks ? fs::path(masks) : fs::path();
        std::vector<std::string> shape_notes;
        const std::vector<PhotoMove> plan = plan_photo_moves(
            files, t.from, t.to, derived_masks, convert, in.active_lens, shape_notes);
        for (const std::string& n : shape_notes) log(n, /*detail=*/false);
        bool any_split = false, any_heif = false;
        for (const PhotoMove& m : plan) {
            any_split = any_split || !m.split.empty();
            any_heif = any_heif || m.heif;
        }
        // Asked only now: the answer creates the inference context, which run()
        // froze a device for because this input holds HEIC.
        const bool heif_builtin =
            any_heif && !job.force_external_decode && native_decode_reason().empty();

        GatherTally tally;
        std::mutex notes_mu;
        std::vector<std::string> notes;   // capped in step()
        std::atomic<size_t> next{0};
        std::atomic<bool> stop{false};
        std::string failure;              // guarded by notes_mu

        auto step = [&](const PhotoMove& m) {
            std::error_code probe_ec;
            if (fs::exists(m.to, probe_ec)) { tally.kept++; return true; }
            std::error_code dir_ec;
            fs::create_directories(m.to.parent_path(), dir_ec);
            if (dir_ec && !fs::is_directory(m.to.parent_path(), dir_ec)) {
                std::lock_guard<std::mutex> lk(notes_mu);
                if (failure.empty())
                    failure = fmt(lmsg::err_copy_failed,
                                  {m.from.string(), t.to.string(),
                                   dir_ec.message()});
                return false;
            }
            if (!m.split.empty()) {
                if (split_packed_image(m.from, m.split, m.orientation)) {
                    tally.converted++;
                    return true;
                }
                std::lock_guard<std::mutex> lk(notes_mu);
                if (failure.empty())
                    failure = fmt(lmsg::err_packed_split_failed, {m.from.string()});
                return false;
            }
            if (m.heif) {
                bool by_ffmpeg = false;
                std::string note, why;
                const bool ok = heif_to_jpeg(m.from, m.to, heif_builtin, job.ffmpeg_exe,
                                             _cancel, by_ffmpeg, note, why);
                if (ok) {
                    tally.converted++;
                    if (by_ffmpeg) tally.heif_by_ffmpeg++;
                }
                std::lock_guard<std::mutex> lk(notes_mu);
                if (!note.empty() && notes.size() < 20) notes.push_back(note);
                if (!ok && failure.empty()) failure = why;
                return ok;
            }
            if (m.convert) {
                bool wrote_mask = false;
                if (convert_to_jpeg(m.from, m.to, m.mask_to, m.orientation,
                                    wrote_mask)) {
                    tally.converted++;
                    if (wrote_mask) tally.masked++;
                    return true;
                }
                // 16-bit, or a format stb cannot read. Its own name is free --
                // plan_photo_moves reserved it.
                std::lock_guard<std::mutex> lk(notes_mu);
                if (notes.size() < 20)
                    notes.push_back(fmt(lmsg::photo_kept_unconverted,
                                        {m.from.string()}));
            }
            const fs::path& dst = m.convert ? m.fallback : m.to;
            if (m.convert && fs::exists(dst, probe_ec)) { tally.kept++; return true; }
            std::error_code op_ec;
            if (move) {
                fs::rename(m.from, dst, op_ec);
                if (!op_ec) { tally.moved++; return true; }
                // Another filesystem: copy, then drop the original only once
                // the copy is on disk.
                op_ec.clear();
                fs::copy_file(m.from, dst, op_ec);
                if (!op_ec) {
                    std::error_code rm_ec;
                    fs::remove(m.from, rm_ec);
                    tally.moved++;
                    return true;
                }
            } else {
                fs::create_hard_link(m.from, dst, op_ec);
                if (!op_ec) { tally.linked++; return true; }
                op_ec.clear();
                fs::copy_file(m.from, dst, op_ec);
                if (!op_ec) { tally.copied++; return true; }
            }
            std::lock_guard<std::mutex> lk(notes_mu);
            if (failure.empty())
                failure = fmt(lmsg::err_copy_failed,
                              {m.from.string(), t.to.string(), op_ec.message()});
            return false;
        };

        // Copying and moving are the disk's work, so one thread; the re-encode
        // is the CPU's, ~60 ms a photo (1.4 s for a 24 MP HEIC). Each worker holds a
        // decoded frame that glibc faults in on every call: 24 MB at 4K, ~320 MB .insp.
        const unsigned cores = spirula::hardware_threads();
        const int threads =
            convert || any_split || any_heif
                ? (int)std::clamp<unsigned>(cores ? cores : 1u, 1u, any_split ? 4u : 8u)
                : 1;
        std::atomic<int> live{0};
        auto worker = [&] {
            for (;;) {
                const size_t i = next.fetch_add(1);
                if (i >= plan.size() || stop.load() || _cancel.load()) break;
                if (!step(plan[i])) { stop.store(true); break; }
                tally.done.fetch_add(1);
            }
            live.fetch_sub(1);
        };
        RateLimitedProgress progress(_sinks, Stage::Frames, *t.counted,
                                     _frames_tally);
        std::vector<std::thread> pool;
        pool.reserve((size_t)threads);
        for (int i = 0; i < threads; i++) {
            live.fetch_add(1);
            try {
                pool.emplace_back(worker);
            } catch (const std::system_error&) {
                live.fetch_sub(1);
                break;
            }
        }
        if (pool.empty()) {
            // No thread could be started, so this one does the plan itself.
            for (size_t i = 0; i < plan.size(); i++) {
                if (_cancel.load()) break;
                if (!step(plan[i])) { stop.store(true); break; }
                tally.done.fetch_add(1);
                progress.update(tally.done.load());
            }
        } else {
            while (live.load() > 0) {
                progress.update(tally.done.load());
                std::this_thread::sleep_for(std::chrono::milliseconds(30));
            }
            for (std::thread& th : pool) th.join();
        }
        progress.update(tally.done.load());

        // Before the failure: a HEIC that ffmpeg could not convert either says
        // here why the built-in decoder passed it on.
        for (const std::string& n : notes) log(n);
        if (!failure.empty()) { error = failure; return false; }
        if (_cancel.load()) { error = lmsg::err_cancelled.get(); return false; }
        if (move && t.photos) {
            std::vector<std::pair<fs::path, fs::path>> transferred;
            for (const PhotoMove& m : plan) {
                std::error_code exists_ec;
                transferred.emplace_back(m.from, fs::exists(m.from, exists_ec) ? m.from : m.to);
            }
            const size_t row = input_index(job, in);
            if (row >= job.source_content.size() ||
                frame_source_identity_impl(job, in, true, &transferred) != job.source_content[row]) {
                error = "Frame source changed during photo transfer; run preparation again.";
                return false;
            }
            for (const fs::path& file : walk_images(t.from, inside(t.to, t.from) ? t.to : fs::path())) {
                if (!std::binary_search(files.begin(), files.end(), file)) {
                    error = "Frame source inventory changed during photo transfer.";
                    return false;
                }
            }
        }
        if (move)
            log(fmt(lmsg::moved_kept,
                    {(long long)tally.moved.load(), (long long)tally.kept.load()}));
        else if (convert || any_heif)
            log(fmt(lmsg::converted_copied_kept,
                    {(long long)tally.converted.load(),
                     (long long)(tally.linked.load() + tally.copied.load()),
                     (long long)tally.kept.load()}));
        else
            log(fmt(lmsg::linked_copied_kept,
                    {(long long)tally.linked.load(),
                     (long long)tally.copied.load(),
                     (long long)tally.kept.load()}));
        if (tally.heif_by_ffmpeg.load() > 0)
            log(fmt(lmsg::heif_exif_left_behind,
                    {(long long)tally.heif_by_ffmpeg.load()}),
                /*detail=*/false);
        if (tally.masked.load() > 0) {
            log(fmt(lmsg::masks_from_alpha,
                    {(long long)tally.masked.load(), masks}),
                /*detail=*/false);
            derived_any_masks = true;
        }
    }
    if (with_masks || derived_any_masks) have_masks = true;
    return true;
}

bool DatasetPrep::split_packed_frames(const PrepInput& in,
                                      const std::string& images,
                                      PrepResult& out, std::string& error) {
    if (in.packed_lenses < 2) return true;
    if (in.active_lens < 0) out.per_folder_cameras = true;
    // A review moves whole frames between images/ and images_skipped/, so
    // the lenses are cut apart only once it is over (run() calls again).
    if (_split_later) return true;
    std::error_code ec;
    std::vector<fs::path> frames;
    for (fs::directory_iterator it(images, ec), end; !ec && it != end;
         it.increment(ec))
        if (it->is_regular_file(ec) && is_image_file(it->path()))
            frames.push_back(it->path());
    if (frames.empty()) return true;
    std::sort(frames.begin(), frames.end());

    int w = 0, h = 0, ch = 0;
    bool exact = true;
    if (stbi_info(frames[0].string().c_str(), &w, &h, &ch))
        app::packed_lens_count(w, h, exact);
    if (!exact) {
        std::set<std::pair<int, int>> warned;
        std::vector<std::string> notes;
        note_packed_shape(fs::path(in.path), w, h, in.packed_lenses, warned, notes);
        for (const std::string& n : notes) log(n, /*detail=*/false);
    }

    std::atomic<size_t> next{0};
    std::atomic<bool> failed{false};
    std::mutex mu;
    auto worker = [&] {
        for (;;) {
            const size_t i = next.fetch_add(1);
            if (i >= frames.size() || failed.load() || _cancel.load()) return;
            const fs::path& f = frames[i];
            std::vector<fs::path> to((size_t)in.packed_lenses);
            for (int k = 0; k < in.packed_lenses; k++)
                if (in.active_lens < 0 || in.active_lens == k)
                    to[(size_t)k] = fs::path(images) / ("cam" + std::to_string(k)) /
                                    f.filename();
            const fs::path& last = in.active_lens < 0 ? to.back() : to[(size_t)in.active_lens];
            std::error_code fec;
            if (fs::exists(last, fec) || split_packed_image(f, to, 1)) {
                fs::remove(f, fec);
                continue;
            }
            std::lock_guard<std::mutex> lk(mu);
            if (!failed.exchange(true))
                error = fmt(lmsg::err_packed_split_failed, {f.string()});
        }
    };
    const unsigned cores = spirula::hardware_threads();
    const int threads = (int)std::clamp<unsigned>(
        _frame_threads > 0 ? (unsigned)_frame_threads : cores ? cores : 1u, 1u, 8u);
    std::vector<std::thread> pool;
    for (int t = 1; t < threads; t++) pool.emplace_back(worker);
    worker();
    for (std::thread& t : pool) t.join();
    if (failed.load()) return false;
    if (_cancel.load()) {
        error = lmsg::err_cancelled.get();
        return false;
    }
    log(fmt(lmsg::packed_frames_split, {images}), /*detail=*/false);
    return true;
}

// ---------------------------------------------------------------------------
// Masks
// ---------------------------------------------------------------------------

bool DatasetPrep::generate_masks(const PrepJob& job, const PrepInput& in,
                                 const std::string& images,
                                 const std::string& masks,
                                 const std::string& feature_masks, bool train,
                                 bool& folded, std::string& error) {
    if (!backends().builtin_masking) {
        error = lmsg::err_no_builtin_segmentation.get();
        return false;
    }
    if (job.mask_model_path.empty()) {
        error = lmsg::err_mask_model_not_downloaded.get();
        return false;
    }
    return generate_masks_builtin(job, in, images, masks, feature_masks, train, folded,
                                  error);
}

bool DatasetPrep::generate_masks_builtin(const PrepJob& job, const PrepInput& in,
                                         const std::string& images,
                                         const std::string& masks,
                                         const std::string& feature_masks, bool train,
                                         bool& folded, std::string& error) {
#ifndef SS_BUILD_SAM
    (void)job; (void)in; (void)images; (void)masks; (void)feature_masks; (void)train;
    (void)folded;
    error = backends().masking_reason;
    return false;
#else
    enter(Stage::Masks, lmsg::stage_masks_builtin.get());

    std::error_code ec;
    // Never the masks themselves: a nested masks/ is only possible for photos
    // read where they are, and those already have masks -- but the guard costs
    // nothing and the alternative is masking a folder of masks.
    std::vector<fs::path> files = own_images(job, in, images, masks);
    const bool features = !feature_masks.empty();
    if (features)
        files.erase(std::remove_if(files.begin(), files.end(),
                                   [&](const fs::path& f) {
                                       return inside(f, fs::path(feature_masks));
                                   }),
                    files.end());
    if (files.empty()) {
        error = lmsg::err_no_images_to_mask.get();
        return false;
    }
    const fs::path image_root(images);
    // A resumed extraction keeps the numbering recorded when it was written.
    PrepCapture capture = video_capture(job, in, kStreamingFrameExtraction);
    if (job.resume && !job.redo_frames)
        for (const PrepCapture& c : job.recorded_captures)
            if (c.subdir == in.subdir && same_path(c.path, in.path)) capture = c;
    std::vector<int64_t> ids;
    const bool by_stem = in.is_video && capture.source_indices() &&
                         frame_ids_from_stems(files, ids);
    if (!by_stem) {
        ids.resize(files.size());
        for (size_t i = 0; i < ids.size(); i++) ids[i] = (int64_t)i;
    }
    // Which camera folder each file belongs to, keyed as the preview keyed a
    // click (SegmentPanel::shown_camera).
    std::vector<std::string> cameras;
    for (const fs::path& f : files)
        cameras.push_back(under_root(f, image_root).parent_path().generic_string());

    sam::MaskOptions mo;
    mo.model = job.mask_model_path;
    mo.detector = job.mask_detector_path;
    mo.detector_threshold = job.mask_detector_threshold;
    mo.device = job.device;
    mo.text = train ? job.mask_prompt : "";
    mo.neg_text = train ? job.mask_negative_prompt : "";
    mo.feature_text = features ? job.mask_feature_prompt : "";
    mo.keep_prompted = job.mask_keep_subject;
    mo.max_size = job.mask_max_image_size;
    mo.dilate_ratio = job.mask_dilate_ratio;
    mo.threshold = job.mask_threshold;
    mo.nms = job.mask_nms;
    mo.detect_every = job.mask_detect_every;
    mo.memory_frames = job.mask_memory_frames;
    // Memory only for a video that asked for it or for clicks: photos are
    // unrelated frames, and a click names only its own frame.
    const std::vector<MaskClick> clicks =
        train ? clicks_for(job, in) : std::vector<MaskClick>{};
    mo.video = (in.is_video && job.mask_memory && train) || !clicks.empty();
    // Packed photo previews count files before the lens split.
    mo.seeds = seeds_from_clicks(
        clicks, cameras, ids,
        /*exact=*/(!in.is_video && in.packed_lenses < 2) || by_stem);

    const bool isolated = !job.inference_devices.empty();
    sam::Masker masker;
    if (!isolated && !masker.init(mo, error)) return false;
    // Nothing named for training still writes masks/ when there is a stencil
    // to put in it, and an all-white one when there is not would be noise.
    const bool write_train = train && ((isolated
        ? sam::is_subject_model(mo.model) || !sam::split_phrases(mo.text).empty() || !mo.seeds.empty()
        : masker.hasTarget()) || !in.stencil.empty());
    const bool write_features = features && (isolated
        ? !sam::is_subject_model(mo.model) && !sam::split_phrases(mo.feature_text).empty()
        : masker.hasFeatureMask());
    if (!write_train && !write_features) return true;

    // The stencil goes in here rather than in a pass of its own: it is one AND
    // over a mask that is already in memory, against a decode and a re-encode
    // of every PNG on disk (~131 ms per 2880-square fisheye frame).
    StencilRaster stencil;
    if (write_train && !in.stencil.empty()) {
        stencil.build(in.stencil, image_root, files,
                      [&](const std::string& camera, const app::BorderDetect& d) {
                          const std::string name =
                              camera.empty() ? in.path : camera;
                          if (!in.stencil.for_camera(camera).detect_border) return;
                          if (!d.found) {
                              log(fmt(lmsg::frame_mask_no_border, {name}), false);
                              return;
                          }
                          char pct[16];
                          std::snprintf(pct, sizeof pct, "%.0f",
                                        100.0f * d.kept_fraction);
                          log(fmt(lmsg::frame_mask_border, {name, pct}), false);
                      });
        folded = true;
    }

    const fs::path mask_root(masks), feature_root(feature_masks);

    // What a resumed run still has to do, decided before the prefetcher reads
    // ahead: a frame whose masks are all on disk is a decode that buys nothing.
    struct Dst {
        fs::path path;       // "" = a mask this run does not make
        bool write = false;  // false = already on disk
    };
    std::vector<size_t> todo;
    std::vector<fs::path> todo_files;
    std::vector<Dst> todo_dst, todo_fdst;
    int done = 0;
    auto wanted = [&](bool on, const fs::path& root, const fs::path& rel) {
        Dst d;
        if (!on) return d;
        // Masks mirror the image tree, so cam0/ and cam1/ keep their names.
        d.path = root / rel.parent_path() / (rel.stem().string() + ".png");
        d.write = isolated || !(job.resume && !job.redo_masks && fs::exists(d.path, ec));
        if (d.write) fs::create_directories(d.path.parent_path(), ec);
        return d;
    };
    for (size_t i = 0; i < files.size(); i++) {
        const fs::path rel = under_root(files[i], image_root);
        Dst dst = wanted(write_train, mask_root, rel);
        Dst fdst = wanted(write_features, feature_root, rel);
        if (!dst.write && !fdst.write) {
            ++done;
            continue;
        }
        todo.push_back(i);
        todo_files.push_back(files[i]);
        todo_dst.push_back(std::move(dst));
        todo_fdst.push_back(std::move(fdst));
    }

    if (isolated) {
        fs::path scratch;
        bool scratch_owned = false;
        try {
            const auto devices = app::expand_worker_devices(
                app::parse_worker_devices(job.inference_devices), app::workers_per_gpu());
            const uint64_t budget = app::default_worker_memory_bytes();
            const fs::path base = fs::path(job.workspace) / ".spirula-mask-attempts";
            fs::create_directories(base);
            const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
            for (unsigned attempt = 0;; ++attempt) {
                scratch = base / (std::to_string(nonce) + "-" + std::to_string(attempt));
                if (fs::create_directory(scratch)) { scratch_owned = true; break; }
            }
            const std::string recipe = app::mask_worker_recipe(mo, job.image_gamut,
                job.image_is_linear, job.image_exposure);
            std::vector<app::WorkerTask> tasks;
            std::vector<std::vector<size_t>> groups;
            MaskOutputOwners owners;
            for (size_t k = 0; k < todo.size(); ++k) {
                for (const Dst* dst : {&todo_dst[k], &todo_fdst[k]}) {
                    if (!dst->write) continue;
                    owners.claim(dst->path);
                }
            }
            auto probe_size = [](const fs::path& file, int& width, int& height) {
                if (imagefile::handles(file.string())) {
                    imagefile::Info info;
                    if (!imagefile::probe(file.string(), info).empty()) return false;
                    width = info.width; height = info.height;
                    return width > 0 && height > 0;
                }
                int channels = 0;
                return stbi_info(file.string().c_str(), &width, &height, &channels) != 0 &&
                    width > 0 && height > 0;
            };
            std::vector<std::string> source_hashes;
            source_hashes.reserve(todo_files.size());
            for (const auto& source : todo_files) {
                auto hash = spirula::sha256_file(source.string());
                if (hash.empty()) throw std::runtime_error("Cannot freeze mask source identity");
                source_hashes.push_back(std::move(hash));
            }
            if (mo.video) {
                groups.emplace_back();
                for (size_t k = 0; k < todo.size(); ++k) groups.back().push_back(k);
            } else {
                for (size_t k = 0; k < todo.size(); k += 2) {
                    groups.push_back({k});
                    if (k + 1 < todo.size()) groups.back().push_back(k + 1);
                }
            }
            for (size_t group = 0; group < groups.size(); ++group) {
                const auto manifest = scratch / ("task-" + std::to_string(group) + ".jsonl");
                std::ofstream records(manifest, std::ios::binary | std::ios::trunc);
                if (!records) throw std::runtime_error("Cannot create mask input manifest");
                uint64_t bytes = 0;
                for (size_t k : groups[group]) {
                    if (_cancel.load()) throw std::runtime_error("Mask preparation canceled");
                    int width = 0, height = 0;
                    if (!probe_size(todo_files[k], width, height))
                        throw std::runtime_error("Cannot size required mask input");
                    // Two frames cover decode/inference overlap and pending mask writes.
                    const uint64_t side = (uint64_t)std::max(1024, mo.max_size);
                    const uint64_t pixels = std::max(uint64_t(width) * height, side * side);
                    if (pixels > budget / 256)
                        throw std::runtime_error("Mask image exceeds shared host-memory budget");
                    bytes = std::max(bytes, pixels * 256);
                    JsonWriter item(false);
                    app::write_mask_manifest_record(records, item.object()
                        .field("source", todo_files[k].string())
                        .field("source_sha256", source_hashes[k])
                        .field("stage", (scratch / std::to_string(k)).string())
                        .field("frame", std::to_string(ids[todo[k]]))
                        .field("train", todo_dst[k].write).field("feature", todo_fdst[k].write).end().str());
                }
                records.close();
                if (!records) throw std::runtime_error("Could not close mask input manifest");
                JsonWriter request;
                tasks.push_back({request.object().field("id", std::to_string(group))
                    .field("recipe", recipe).field("manifest", manifest.string())
                    .field("count", std::to_string(groups[group].size()))
                    .field("threads", (int)std::max(1u, spirula::hardware_threads() /
                        (unsigned)std::max<size_t>(1, std::min(devices.size(), groups.size()))))
                    .end().str(), bytes});
            }
            std::vector<std::vector<std::string>> commands;
            for (const auto& device : devices)
                commands.push_back({app::exe_path(), "sam", "--mask-worker", device});
            const uint64_t resident_per_worker = 2 * (fs::file_size(mo.model) +
                (mo.detector.empty() ? 0 : fs::file_size(mo.detector))) + 16 * 1024 * 1024;
            const uint64_t admitted = std::min(commands.size(), tasks.size());
            if (admitted && resident_per_worker > budget / admitted)
                throw std::runtime_error("Mask model residency exceeds shared host-memory budget");
            const uint64_t task_budget = budget - resident_per_worker * admitted;
            RateLimitedProgress progress(_sinks, Stage::Masks, lmsg::noun_images_masked, _masks_tally);
            const bool ok = app::run_inference_workers(commands, tasks, task_budget, _cancel,
                [&](size_t group, const std::string& response, std::string& why) {
                    const auto reply = json_parse(response);
                    const auto* identity = reply.find("id");
                    const auto* count = reply.find("count");
                    if (!identity || identity->as_string() != std::to_string(group) ||
                        !count || count->as_string() != std::to_string(groups[group].size())) {
                        why = "Mask worker returned the wrong output family";
                        return false;
                    }
                    std::ifstream outputs(scratch / ("task-" + std::to_string(group) + ".jsonl.outputs"),
                        std::ios::binary);
                    if (!outputs) { why = "Missing mask output manifest"; return false; }
                    std::string record;
                    for (size_t index = 0; index < groups[group].size(); ++index) {
                        if (_cancel.load()) { why = "Mask publication canceled"; return false; }
                        if (!app::read_mask_manifest_record(outputs, record)) {
                            why = "Incomplete mask output manifest";
                            return false;
                        }
                        const size_t k = groups[group][index];
                        const auto value = json_parse(record);
                        const int width = (int)value.get_double("width", 0);
                        const int height = (int)value.get_double("height", 0);
                        const auto* mirror = value.find("mirror");
                        sfm::ExifTransform turn;
                        turn.turns_cw = (int)value.get_double("turn", -1);
                        turn.mirror = mirror && mirror->as_bool();
                        if (width <= 0 || height <= 0 || turn.turns_cw < 0 || turn.turns_cw > 3 || !mirror) {
                            why = "Invalid mask worker image/orientation metadata";
                            return false;
                        }
                        int expected_width = 0, expected_height = 0;
                        const auto expected_turn = app::photo_turn(todo_files[k].string());
                        if (!probe_size(todo_files[k], expected_width, expected_height)) {
                            why = "Required mask source became unreadable";
                            return false;
                        }
                        if (expected_turn.turns_cw & 1) std::swap(expected_width, expected_height);
                        if (width != expected_width || height != expected_height ||
                            turn.turns_cw != expected_turn.turns_cw || turn.mirror != expected_turn.mirror) {
                            why = "Mask output does not match its source orientation/dimensions";
                            return false;
                        }
                        if (spirula::sha256_file(todo_files[k].string()) != source_hashes[k]) {
                            why = "Mask source changed during inference";
                            return false;
                        }
                        auto load = [&](const char* name, bool required, sam::Mask& mask) {
                            if (!required) return true;
                            int w = 0, h = 0, channels = 0;
                            unsigned char* data = stbi_load((scratch / std::to_string(k) / name).string().c_str(),
                                &w, &h, &channels, 1);
                            if (!data || w != width || h != height) {
                                stbi_image_free(data);
                                why = "Missing or invalid required staged mask";
                                return false;
                            }
                            mask.width = w; mask.height = h;
                            mask.data.assign(data, data + size_t(w) * h);
                            stbi_image_free(data);
                            return true;
                        };
                        sam::Mask mask, feature;
                        if (!load("train.png", todo_dst[k].write, mask) ||
                            !load("feature.png", todo_fdst[k].write, feature)) return false;
                        if (todo_dst[k].write && !stencil.apply(todo_files[k], image_root, mask, why)) return false;
                        const auto back = app::inverse_turn(turn);
                        app::turn_pixels(back, 1, mask.data, mask.width, mask.height);
                        app::turn_pixels(back, 1, feature.data, feature.width, feature.height);
                        const auto family = scratch / std::to_string(k);
                        auto save = [&](const sam::Mask& m, const Dst& dst, const char* name) {
                            return !dst.write || (!m.data.empty() &&
                                stbi_write_png((family / name).string().c_str(),
                                    m.width, m.height, 1, m.data.data(), m.width));
                        };
                        if (!save(mask, todo_dst[k], "train-final.png") ||
                            !save(feature, todo_fdst[k], "feature-final.png")) {
                            why = "Could not close complete postprocessed mask family";
                            return false;
                        }
                        auto publish = [&](const Dst& dst, const char* name) {
                            if (!dst.write) return;
                            if (_cancel.load()) throw std::runtime_error("Mask publication canceled");
                            std::error_code remove_error;
                            fs::remove(dst.path, remove_error);
                            if (remove_error) throw std::runtime_error("Could not replace generated mask: " + remove_error.message());
                            fs::rename(family / name, dst.path);
                        };
                        publish(todo_dst[k], "train-final.png");
                        publish(todo_fdst[k], "feature-final.png");
                        if (_sinks.frame) {
                            PrepFrame frame;
                            frame.name = under_root(todo_files[k], image_root).generic_string();
                            frame.image_path = todo_files[k].string();
                            frame.mask_path = todo_dst[k].path.string();
                            frame.feature_mask_path = todo_fdst[k].path.string();
                            _sinks.frame(frame);
                        }
                        if (_cancel.load()) { why = "Mask publication canceled"; return false; }
                        ++done;
                        progress.update(done, done == (int)files.size());
                    }
                    if (_cancel.load()) { why = "Mask publication canceled"; return false; }
                    if (app::read_mask_manifest_record(outputs, record)) {
                        why = "Unexpected extra mask output record";
                        return false;
                    }
                    return true;
                }, [&](const std::string& line) { log(line); }, error);
            remove_tree(scratch);
            return ok && !_cancel.load();
        } catch (const std::exception& e) {
            if (scratch_owned) remove_tree(scratch);
            error = e.what();
            return false;
        }
    }

    // Encoding a 1080p mask costs about a third of what the model costs to
    // produce it, and none of it needs the GPU.
    app::WriterPool writers;
    colorspace::Exposure exposure;
    colorspace::parse_exposure(job.image_exposure, exposure);
    ImagePrefetch reader(todo_files, _cancel, job.image_gamut, job.image_is_linear,
                         exposure);
    RateLimitedProgress progress(_sinks, Stage::Masks, lmsg::noun_images_masked,
                                 _masks_tally);
    for (size_t k = 0; k < todo.size(); k++) {
        if (_cancel.load()) { error = lmsg::err_cancelled.get(); return false; }
        sfm::ExifTransform turn;
        nn::Image img = reader.take(turn);
        if (img.empty()) {
            log(fmt(lmsg::warn_unreadable_skipped, {todo_files[k].string()}), false);
            continue;
        }
        sam::Mask mask, fmask;
        if (!masker.run(img, mask, nullptr, ids[todo[k]],
                        write_features ? &fmask : nullptr)) {
            error = fmt(lmsg::err_masking_failed_on,
                        {todo_files[k].filename().string(), masker.lastError()});
            return false;
        }
        // Still the way up the model saw it, which is the frame the stencil's
        // shapes were drawn in.
        if (write_train && !stencil.apply(todo_files[k], image_root, mask, error))
            return false;
        // And back into the frame the file stores, which is the one the
        // trainer reads it against (docs/datasets.md, "EXIF orientation") and
        // the one the reel re-reads a frame nobody watched go by in.
        const sfm::ExifTransform back = app::inverse_turn(turn);
        app::turn_pixels(back, 1, mask.data, mask.width, mask.height);
        app::turn_pixels(back, 1, fmask.data, fmask.width, fmask.height);
        app::turn_pixels(back, img.channels, img.data, img.width, img.height);
        if (_sinks.frame) {
            PrepFrame f;
            f.name = under_root(todo_files[k], image_root).generic_string();
            f.image_path = todo_files[k].string();
            f.mask_path = todo_dst[k].path.string();
            f.feature_mask_path = todo_fdst[k].path.string();
            f.rgb = img.data.data();
            f.width = img.width;
            f.height = img.height;
            f.mask = write_train ? mask.data.data() : nullptr;
            f.feature_mask = fmask.data.empty() ? nullptr : fmask.data.data();
            // The callback runs before the image and mask buffers move on.
            _sinks.frame(f);
        }
        auto write = [&](sam::Mask& m, const Dst& dst) {
            if (!dst.write || m.data.empty()) return;
            app::WriteJob wj;
            wj.mask = std::move(m);
            wj.path = dst.path.string();
            writers.submit(std::move(wj));
        };
        write(mask, todo_dst[k]);
        write(fmask, todo_fdst[k]);
        // Separate increment: `update(++done, done == n)` is unsequenced.
        ++done;
        progress.update(done, done == (int)files.size());
    }
    // The last few masks are still in the queue; the caller goes straight on to
    // structure from motion, which will look for them.
    writers.finish();
    if (writers.failures() > 0) {
        error = std::to_string(writers.failures()) + " mask(s) could not be "
                "written to " + mask_root.string();
        return false;
    }
    return true;
#endif
}

// Written into the destination when the fold flipped what it read, so a second
// run over the same folder does not flip an already-flipped mask.
static const char* kFlippedMarker = ".spirula-mask-convention";

bool DatasetPrep::apply_stencil(const PrepJob& job, const PrepInput& in,
                                const std::string& images,
                                const std::string& masks,
                                const std::string& merge_from,
                                std::string& error) {
    std::error_code ec;
    enter(Stage::Masks, lmsg::stage_frame_mask.get());

    app::FrameStencilRun run;
    run.image_dir = images;
    run.mask_dir = masks;
    run.skip_dirs = {masks};
    for (const fs::path& other : nested_inputs(job, in, images))
        run.skip_dirs.push_back(other.string());
    run.stencil = in.stencil;
    run.merge_dir = merge_from;
    run.flip_merge = job.flip_found_masks && !merge_from.empty();
    // Reading and writing one folder cannot be repeated under a flip: the
    // marker records that it has been done, and travels with the files.
    const bool in_place =
        !merge_from.empty() &&
        fs::weakly_canonical(masks, ec) == fs::weakly_canonical(merge_from, ec);
    const fs::path marker = fs::path(masks) / kFlippedMarker;
    if (in_place) {
        if (run.flip_merge && fs::exists(marker, ec)) run.flip_merge = false;
        log(fmt(lmsg::masks_combined_in_place, {masks}), /*detail=*/false);
    }

    RateLimitedProgress progress(_sinks, Stage::Masks, lmsg::noun_images_masked,
                                 _masks_tally);
    app::FrameStencilSinks sinks;
    sinks.cancel = &_cancel;
    sinks.progress = [&](int64_t done, int64_t total) {
        progress.update(done, done == total);
    };
    sinks.resolved = [&](const std::string& camera, const app::FrameMask&,
                         const app::BorderDetect& d) {
        if (!in.stencil.for_camera(camera).detect_border) return;
        const std::string name = camera.empty() ? in.path : camera;
        if (!d.found) {
            log(fmt(lmsg::frame_mask_no_border, {name}), /*detail=*/false);
            return;
        }
        char pct[16];
        std::snprintf(pct, sizeof pct, "%.0f", 100.0f * d.kept_fraction);
        log(fmt(lmsg::frame_mask_border, {name, pct}), /*detail=*/false);
    };

    if (app::apply_frame_stencil(run, sinks, error) < 0) return false;
    if (_cancel.load()) {
        error = lmsg::err_cancelled.get();
        return false;
    }
    if (in_place && job.flip_found_masks) std::ofstream(marker.string());
    return true;
}

}  // namespace app
