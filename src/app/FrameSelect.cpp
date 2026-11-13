// FrameSelect.cpp -- see FrameSelect.h.

#include "app/FrameSelect.h"

#include "app/FrameSharpness.h"
#include "app/PickSheet.h"
#include "core/BufferedFile.h"
#include "core/HardwareThreads.h"
#include "core/ImageFile.h"
#include "i18n/catalog/Log.h"

#include "external/stb_image.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <utility>
#include <thread>
#include <limits>
#include <vector>

namespace fs = std::filesystem;

namespace app {

namespace {

// Candidates loaded ahead of the motion tracker, which has to walk them in
// order. 64 grey frames is a few tens of megabytes whatever the source is.
constexpr size_t kChunk = 64;

struct Candidate {
    fs::path path;
    uint64_t export_ordinal = 0;
    FramePosition position;
};

struct Analysis {
    double score = std::numeric_limits<double>::quiet_NaN();
    std::vector<uint8_t> grey;   // empty unless the motion pass wants it
    FramePick pick;              // hash and edge width, only where judged
    std::vector<uint8_t> thumb;  // a JPEG, only where judged
};

// What analyze() reads beside the score.
enum class Judge { No, Similar, Blur };

// `mw`/`mh` <= 0 asks for the sharpness only. `top_rows` limits what the grey
// covers, for an EAC canvas whose bottom row is a different half of the sphere.
void analyze(const std::string& path, int mw, int mh, bool top_rows, Judge judge,
             EdgeMeter* meter, Analysis& out) {
    int W = 0, H = 0, C = 0;
    std::vector<uint8_t> own_rgb;
    unsigned char* img = nullptr;
    if (imagefile::handles(path)) {
        imagefile::Info info;
        if (!imagefile::decode_srgb8(path, imagefile::Options(), info, own_rgb).empty())
            return;
        W = info.width;
        H = info.height;
        img = own_rgb.data();
    } else {
        img = stbi_load(path.c_str(), &W, &H, &C, 3);
        if (!img) return;
    }

    if (judge == Judge::No) {
        out.score = sharpness_score(img, W, H);
    } else {
        measure_pick(out.pick, img, W, H, judge == Judge::Blur ? meter : nullptr);
        out.thumb = pick_thumb_jpeg(img, W, H);
    }

    if (mw > 0 && mh > 0) {
        std::vector<float> f((size_t)mw * mh);
        box_grey(img, W, top_rows ? H / 2 : H, mw, mh, f.data());
        out.grey.resize(f.size());
        for (size_t i = 0; i < f.size(); i++)
            out.grey[i] = (uint8_t)std::min(255.0f, std::max(0.0f, f[i] + 0.5f));
    }
    if (own_rgb.empty()) stbi_image_free(img);
}

// What the rule reads off each of `paths`, on `threads` workers. `done` hears
// (finished, all) on the calling thread. Empty when cancelled.
std::vector<Analysis> measure_all(const std::vector<std::string>& paths, Judge judge,
                                  unsigned threads,
                                  const std::function<void(int64_t, int64_t)>& done,
                                  const std::atomic<bool>& cancel) {
    std::vector<Analysis> got(paths.size());
    std::unique_ptr<EdgeMeter> meter;
    if (judge == Judge::Blur) meter = std::make_unique<EdgeMeter>();
    std::atomic<size_t> next{0}, finished{0};
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::max(1u, threads); t++)
        pool.emplace_back([&] {
            for (;;) {
                const size_t i = next.fetch_add(1);
                if (i >= paths.size() || cancel.load()) return;
                // A decode that throws would be std::terminate off a worker
                // thread. A frame that cannot be read is kept, unmeasured.
                try {
                    analyze(paths[i], 0, 0, false, judge, meter.get(), got[i]);
                } catch (...) {}
                finished.fetch_add(1);
            }
        });
    while (finished.load() < paths.size() && !cancel.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        if (done) done((int64_t)finished.load(), (int64_t)paths.size());
    }
    for (auto& th : pool) th.join();
    if (cancel.load()) return {};
    return got;
}

void log_left_out(int blurry, int similar, const std::function<void(const std::string&)>& log) {
    namespace lmsg = spirula::i18n::msg::log;
    if (blurry > 0 && log) log(spirula::i18n::format(lmsg::blurry_skipped, {(long long)blurry}));
    if (similar > 0 && log)
        log(spirula::i18n::format(lmsg::similar_skipped, {(long long)similar}));
}

// `from` to `to`, by copy where a rename cannot cross devices.
void move_file(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    fs::rename(from, to, ec);
    if (ec) {
        ec.clear();
        fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
        if (!ec) fs::remove(from, ec);
    }
}

bool is_picture(const fs::path& p) {
    std::string ext = p.extension().string();
    for (char& c : ext) c = (char)std::tolower((unsigned char)c);
    return ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bmp" || ext == ".tga" ||
           imagefile::handles(p.string());
}

bool same_bytes(const fs::path& a, const fs::path& b) {
    std::ifstream fa(a, std::ios::binary), fb(b, std::ios::binary);
    if (!fa || !fb) return false;
    thread_local std::vector<char> left(spirula::kFileBufferBytes), right(spirula::kFileBufferBytes);
    for (;;) {
        fa.read(left.data(), (std::streamsize)left.size());
        fb.read(right.data(), (std::streamsize)right.size());
        const auto n = fa.gcount();
        if (n != fb.gcount() || !std::equal(left.begin(), left.begin() + n, right.begin())) return false;
        if (fa.bad() || fb.bad()) return false;
        if (fa.eof() || fb.eof()) return fa.eof() && fb.eof();
        if (!fa || !fb) return false;
    }
}

// ffmpeg's fps filter repeats a source frame to reach a rate above the
// source's, and the repeats encode to the same bytes. Each candidate's first
// copy, so a frame is kept once however many groups choose it.
std::vector<size_t> first_copies(const std::vector<Candidate>& files) {
    std::vector<size_t> first(files.size());
    uintmax_t prev = (uintmax_t)-1;
    for (size_t i = 0; i < files.size(); i++) {
        std::error_code ec;
        const uintmax_t size = fs::file_size(files[i].path, ec);
        first[i] = i;
        if (i > 0 && size != (uintmax_t)-1 && size == prev &&
            same_bytes(files[i - 1].path, files[i].path))
            first[i] = first[i - 1];
        prev = size;
    }
    return first;
}

// Numbered by the candidate locator, never by an original source-frame
// identity; the fallback cannot prove one from ffmpeg's output.
std::string output_name(const Candidate& candidate, const std::string& prefix) {
    const std::string ext = candidate.path.extension().string();
    char name[64];
    std::snprintf(name, sizeof name, "%s%05llu%s", prefix.c_str(),
                  (unsigned long long)candidate.export_ordinal,
                  ext.empty() ? ".jpg" : ext.c_str());
    return name;
}

}  // namespace

FrameSelectChoice choose_frame_candidate(const double* scores, size_t score_count,
                                         size_t primary_begin, size_t primary_end,
                                         int rescue_frames,
                                         const uint8_t* excluded,
                                         float minimum_sharpness) {
    FrameSelectChoice choice;
    if (!scores || !score_count) return choice;
    primary_begin = std::min(primary_begin, score_count);
    primary_end = std::min(primary_end, score_count);
    if (primary_end < primary_begin) primary_end = primary_begin;

    auto scan = [&](size_t begin, size_t end,
                    FrameSelectionKind kind) {
        for (size_t i = begin; i < end; i++) {
            if (excluded && excluded[i]) continue;
            const double score = scores[i];
            if (!std::isfinite(score) || score < 0.0 ||
                (minimum_sharpness > 0.0f &&
                 score < (double)minimum_sharpness))
                continue;
            if (choice.index < 0 || score > choice.score) {
                choice.index = (int64_t)i;
                choice.score = score;
                choice.kind = kind;
            }
        }
    };
    scan(primary_begin, primary_end, FrameSelectionKind::Accepted);
    if (choice.index >= 0) return choice;
    if (rescue_frames > 0) {
        const size_t rescue = std::min(primary_begin, (size_t)rescue_frames);
        scan(primary_begin - rescue, primary_begin,
             FrameSelectionKind::Rescued);
    }
    return choice;
}

bool checked_candidate_cap(uint64_t max_frames, uint64_t candidate_group,
                           uint64_t& cap) {
    cap = 0;
    if (candidate_group == 0) return false;
    if (max_frames == 0) return true;
    if (max_frames > std::numeric_limits<uint64_t>::max() / candidate_group)
        return false;
    cap = max_frames * candidate_group;
    return cap != 0;
}

bool checked_candidate_group(const FrameSelectionSettings& settings, int& group) {
    const int window = std::max(settings.sharp_window, 1);
    if (!settings.adaptive) {
        group = window;
        return true;
    }
    if (!std::isfinite((double)settings.adaptive_range)) return false;
    const double range = std::ceil((double)settings.adaptive_range);
    if (range < (double)std::numeric_limits<int>::min() ||
        range > (double)std::numeric_limits<int>::max())
        return false;
    group = std::max(window, (int)range);
    return true;
}

bool checked_candidate_rate(double base_rate, double duration, uint64_t cap,
                            double& rate) {
    if (!std::isfinite(base_rate) || base_rate <= 0.0 ||
        !std::isfinite(duration) || duration < 0.0)
        return false;
    rate = base_rate;
    if (cap != 0 && duration > 0.0) {
        const double limited = (double)cap / duration;
        if (!std::isfinite(limited) || limited <= 0.0) return false;
        rate = std::min(rate, limited);
    }
    return std::isfinite(rate) && rate > 0.0;
}

FrameSelectChoice choose_synchronized_candidate(
    const std::vector<const std::vector<double>*>& scores,
    size_t primary_begin, size_t primary_end, int rescue_frames,
    const uint8_t* excluded, float minimum_sharpness) {
    FrameSelectChoice choice;
    if (scores.empty() || !scores.front()) return choice;
    const size_t score_count = scores.front()->size();
    for (const std::vector<double>* track : scores)
        if (!track || track->size() != score_count) return choice;
    primary_begin = std::min(primary_begin, score_count);
    primary_end = std::min(primary_end, score_count);
    if (primary_end < primary_begin) primary_end = primary_begin;

    auto scan = [&](size_t begin, size_t end,
                    FrameSelectionKind kind) {
        for (size_t i = begin; i < end; i++) {
            if (excluded && excluded[i]) continue;
            double weakest = std::numeric_limits<double>::infinity();
            bool eligible = true;
            for (const std::vector<double>* track : scores) {
                const double score = (*track)[i];
                if (!std::isfinite(score) || score < 0.0 ||
                    (minimum_sharpness > 0.0f &&
                     score < (double)minimum_sharpness)) {
                    eligible = false;
                    break;
                }
                weakest = std::min(weakest, score);
            }
            if (eligible && (choice.index < 0 || weakest > choice.score)) {
                choice.index = (int64_t)i;
                choice.score = weakest;
                choice.kind = kind;
            }
        }
    };
    scan(primary_begin, primary_end, FrameSelectionKind::Accepted);
    if (choice.index >= 0) return choice;
    if (rescue_frames > 0) {
        const size_t rescue = std::min(primary_begin, (size_t)rescue_frames);
        scan(primary_begin - rescue, primary_begin,
             FrameSelectionKind::Rescued);
    }
    return choice;
}

namespace {

struct SelectionTrack {
    FrameSelectTrack spec;
    std::vector<Candidate> files;
    std::vector<double> scores;
};

bool enumerate_candidates(const std::string& dir, std::vector<Candidate>& files) {
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end;
         it.increment(ec))
        if (it->is_regular_file(ec)) files.push_back({it->path(), 0, {}});
    if (ec) return false;
    std::sort(files.begin(), files.end(),
              [](const Candidate& a, const Candidate& b) {
                  return a.path < b.path;
              });
    for (size_t i = 0; i < files.size(); i++) {
        files[i].export_ordinal = (uint64_t)i;
        // ffmpeg's numbered export is not enough to prove a source
        // discontinuity, so the fallback deliberately exposes one segment.
        files[i].position = FramePosition{0, (int64_t)i};
    }
    return !files.empty();
}

bool move_candidate(const Candidate& candidate, const std::string& out_dir,
                    const std::string& prefix, FrameSelectOutput& output,
                    std::error_code& ec) {
    fs::create_directories(out_dir, ec);
    if (ec) return false;
    const std::string name = output_name(candidate, prefix);
    output.path = (fs::path(out_dir) / name).string();
    output.export_ordinal = candidate.export_ordinal;
    fs::rename(candidate.path, output.path, ec);
    if (!ec) return true;
    ec.clear();
    fs::copy_file(candidate.path, output.path,
                  fs::copy_options::overwrite_existing, ec);
    if (ec) return false;
    fs::remove(candidate.path, ec);
    return !ec;
}

int select_frames(const std::vector<FrameSelectTrack>& specs,
                  bool synchronized, const FrameSelectOptions& options,
                  const std::function<void(const std::string&)>& log,
                  const std::atomic<bool>& cancel) {
    if (specs.empty()) return -1;
    std::vector<SelectionTrack> tracks(specs.size());
    for (size_t t = 0; t < specs.size(); t++) {
        tracks[t].spec = specs[t];
        if (!enumerate_candidates(tracks[t].spec.cand_dir, tracks[t].files))
            return -1;
    }
    const size_t count = tracks.front().files.size();
    if (options.spans) {
        std::vector<FrameSegmentSpan> spans;
        spans.push_back({0, 0, (int64_t)count - 1});
        options.spans(spans);
    }
    if (synchronized) {
        for (size_t t = 1; t < tracks.size(); t++) {
            if (tracks[t].files.size() != count ||
                tracks[t].spec.prefix != tracks.front().spec.prefix)
                return -1;
            for (size_t i = 0; i < count; i++)
                if (tracks[t].files[i].path.filename() !=
                    tracks.front().files[i].path.filename())
                    return -1;
        }
    }

    const int group = std::max(options.group, 1);
    int fixed_group = group;
    if (options.max_frames > 0) {
        const size_t max_frames = (size_t)options.max_frames;
        const size_t by_cap = count / max_frames +
                              (count % max_frames != 0 ? 1 : 0);
        if (by_cap > (size_t)std::numeric_limits<int>::max()) return -1;
        fixed_group = std::max<int>(fixed_group, (int)by_cap);
    }

    // The motion tracker's frames. ffmpeg has already cut the canvas, so what
    // is left of an EAC packing is its top row and of a panorama the whole of it.
    app::MotionOptions mo;
    std::unique_ptr<app::MotionTracker> tracker;
    if (options.adaptive) {
        mo.view = options.view;
        mo.out_fov = options.out_fov;
        int src_w = 0, src_h = 0;
        if (options.eac.valid()) {
            mo.eac = options.eac;
            mo.eac.margin = 0;
            if (options.eac.sphere()) {
                mo.eac.track_w = options.eac.canvasW();
            } else {
                mo.eac.strip = 0;
                mo.eac.track_w = 3 * options.eac.face;
                mo.eac.track_h = options.eac.face;
            }
            src_w = mo.eac.track_w;
            src_h = mo.eac.track_h;
        } else {
            int w = 0, h = 0, c = 0;
            if (stbi_info(tracks.front().files[0].path.string().c_str(),
                          &w, &h, &c)) {
                src_w = w;
                src_h = h;
            }
        }
        app::motion_frame_size(mo.view, src_w, src_h, mo.width, mo.height);
        if (mo.width > 0) tracker = std::make_unique<app::MotionTracker>(mo);
    }

    for (SelectionTrack& track : tracks)
        track.scores.assign(count, std::numeric_limits<double>::quiet_NaN());
    size_t reported = 0;
    const unsigned n_threads = std::max(1u, std::thread::hardware_concurrency());
    auto last_log = std::chrono::steady_clock::now();
    for (size_t base = 0; base < count; base += kChunk) {
        if (cancel.load()) return -1;
        const size_t end = std::min(base + kChunk, count);
        const size_t chunk = end - base;
        std::vector<Analysis> got(tracks.size() * chunk);
        std::atomic<size_t> next{0};
        const size_t work = got.size();
        std::vector<std::thread> pool;
        pool.reserve(n_threads);
        for (unsigned t = 0; t < n_threads; t++)
            pool.emplace_back([&] {
                for (;;) {
                    const size_t at = next.fetch_add(1);
                    if (at >= work || cancel.load()) return;
                    const size_t track = at / chunk;
                    const size_t i = base + at % chunk;
                    try {
                        analyze(
                            tracks[track].files[i].path.string(),
                            tracker && track == 0 ? mo.width : 0,
                            tracker && track == 0 ? mo.height : 0,
                            options.eac.valid() && !options.eac.sphere(),
                            Judge::No, nullptr, got[at]);
                    } catch (...) {}
                }
            });
        for (std::thread& th : pool) th.join();
        if (cancel.load()) return -1;
        for (size_t track = 0; track < tracks.size(); track++) {
            for (size_t i = base; i < end; i++)
                tracks[track].scores[i] = got[track * chunk + i - base].score;
            if (track == 0 && tracker) {
                for (size_t i = base; i < end; i++) {
                    Analysis& result = got[i - base];
                    if (result.grey.empty()) continue;
                    tracker->track(result.grey.data(),
                                   app::FramePosition{0, (int64_t)i});
                    if (options.measured) {
                        const auto& steps = tracker->steps();
                        for (; reported < steps.size(); reported++)
                            options.measured(
                                steps[reported].end,
                                (int64_t)count, steps[reported].cost);
                    }
                }
            }
        }
        if (options.scanning)
            options.scanning((int64_t)end, (int64_t)count);
        const auto now = std::chrono::steady_clock::now();
        if (log && (end == count ||
                    now - last_log > std::chrono::seconds(1))) {
            last_log = now;
            log("scored " + std::to_string(end) + "/" +
                std::to_string(count) + " candidate frames");
        }
    }

    std::vector<size_t> keep;
    std::vector<const std::vector<double>*> synchronized_scores;
    if (synchronized) {
        synchronized_scores.reserve(tracks.size());
        for (const SelectionTrack& track : tracks)
            synchronized_scores.push_back(&track.scores);
    }
    const std::vector<size_t> first = first_copies(tracks.front().files);
    std::vector<uint8_t> excluded(count, 0);
    auto plan_one = [&](size_t primary_begin, size_t primary_end,
                        size_t planned) {
        const FrameSelectChoice choice =
            synchronized
                ? choose_synchronized_candidate(
                      synchronized_scores, primary_begin, primary_end,
                      options.rescue_frames, excluded.data(),
                      options.minimum_sharpness)
                : choose_frame_candidate(
                      tracks.front().scores.data(), count, primary_begin,
                      primary_end, options.rescue_frames, excluded.data(),
                      options.minimum_sharpness);
        FrameSelectionDecision d;
        d.planned = tracks.front().files[planned].position;
        d.has_selected = choice.index >= 0;
        if (d.has_selected)
            d.selected = tracks.front().files[(size_t)choice.index].position;
        d.score = choice.score;
        d.kind = choice.kind;
        if (options.decision) options.decision(d);
        if (choice.index >= 0) {
            const size_t selected = (size_t)choice.index;
            // A repeat of a frame already chosen is not a candidate again.
            for (size_t i = selected; i-- > 0 && first[i] == first[selected];)
                excluded[i] = 1;
            for (size_t i = selected; i < count && first[i] == first[selected]; i++)
                excluded[i] = 1;
            keep.push_back(selected);
        }
    };

    bool adaptive_plan = false;
    std::vector<std::pair<size_t, size_t>> intervals;
    if (tracker) {
        tracker->finish();
        const int window = std::max(options.window, 1);
        std::vector<float> motion_cost;
        std::vector<int64_t> motion_ends;
        const auto& steps = tracker->steps();
        motion_cost.reserve(steps.size());
        motion_ends.reserve(steps.size());
        for (const auto& step : steps) {
            if (step.end.segment != 0) continue;
            motion_cost.push_back(step.cost);
            motion_ends.push_back(step.end.ordinal);
        }
        const std::vector<int64_t> plan = app::plan_by_motion(
            motion_cost, motion_ends, (int64_t)count, group, window,
            options.range, options.max_frames);
        for (int64_t at : plan) {
            if (at < 0 || (size_t)at >= count) continue;
            const size_t g1 = (size_t)at + 1;
            const size_t g0 = g1 > (size_t)window ? g1 - (size_t)window : 0;
            intervals.push_back({g0, g1});
        }
        adaptive_plan = !intervals.empty();
    }
    if (!adaptive_plan)
        for (size_t g0 = 0; g0 < count; g0 += (size_t)fixed_group) {
            const size_t g1 = std::min(g0 + (size_t)fixed_group, count);
            intervals.push_back({g0, g1});
        }

    FramePlan plan;
    plan.frames.reserve(intervals.size());
    for (const auto& interval : intervals)
        plan.frames.push_back(tracks.front().files[interval.second - 1].position);
    if (options.planned && !plan.empty())
        options.planned(plan, (int64_t)count);
    for (const auto& interval : intervals)
        plan_one(interval.first, interval.second, interval.second - 1);

    // The picks alone are measured for the rule, all of them before the first
    // is ruled on: the capture's own sharpness is what blur is read against
    // (whole_capture).
    std::vector<size_t> skipped;
    int blurry = 0, similar = 0;
    PickRule rule{options.blur_reject, options.blur_neighbour, options.similar_bits};
    const Judge judge = synchronized || (!rule.on() && !options.judged) ? Judge::No
                        : rule.max_blur > 0.0f                          ? Judge::Blur
                                                                        : Judge::Similar;
    if (judge != Judge::No) {
        const std::vector<Candidate>& files = tracks.front().files;
        const std::string& out_dir = tracks.front().spec.out_dir;
        const std::string& prefix = tracks.front().spec.prefix;
        std::vector<std::string> paths;
        for (size_t i : keep) paths.push_back(files[i].path.string());
        std::vector<Analysis> got = measure_all(paths, judge, n_threads, {}, cancel);
        if (cancel.load()) return -1;
        std::vector<FramePick> measured;
        for (const Analysis& a : got) measured.push_back(a.pick);
        PickRule whole = whole_capture(rule, measured);
        std::vector<size_t> ruled_in;
        for (size_t k = 0; k < keep.size(); k++) {
            FramePick p = measured[k];
            p.index = (int64_t)keep[k];
            const bool ok = whole.judge(p) == PickVerdict::Kept;
            if (options.judged) {
                const std::string& dir = ok ? out_dir : options.skipped_dir;
                options.judged(p, std::move(got[k].thumb),
                               dir.empty() ? std::string()
                                           : (fs::path(dir) / output_name(files[keep[k]], prefix)).string());
            }
            if (ok) {
                ruled_in.push_back(keep[k]);
            } else {
                ++(p.verdict == PickVerdict::Blurry ? blurry : similar);
                skipped.push_back(keep[k]);
            }
        }
        keep = std::move(ruled_in);
    }

    std::error_code ec;
    for (const SelectionTrack& track : tracks) {
        fs::create_directories(track.spec.out_dir, ec);
        if (ec) return -1;
    }
    std::vector<std::vector<bool>> kept_flag(
        tracks.size(), std::vector<bool>(count, false));
    int kept = 0;
    for (size_t best : keep) {
        std::vector<FrameSelectOutput> outputs(tracks.size());
        std::vector<fs::path> moved;
        for (size_t track = 0; track < tracks.size(); track++) {
            if (!move_candidate(tracks[track].files[best],
                                tracks[track].spec.out_dir,
                                tracks[track].spec.prefix, outputs[track],
                                ec)) {
                for (const fs::path& path : moved) fs::remove(path, ec);
                return -1;
            }
            moved.push_back(outputs[track].path);
        }
        for (size_t track = 0; track < tracks.size(); track++) {
            if (options.selected_track)
                options.selected_track(track, outputs[track]);
            else if (options.selected)
                options.selected(outputs[track]);
            kept_flag[track][best] = true;
        }
        kept++;
        if (cancel.load()) return -1;
    }
    for (size_t i : skipped)
        if (!options.skipped_dir.empty()) {
            const Candidate& c = tracks.front().files[i];
            move_file(c.path, fs::path(options.skipped_dir) /
                                  output_name(c, tracks.front().spec.prefix));
            kept_flag[0][i] = true;
        }
    for (size_t track = 0; track < tracks.size(); track++)
        for (size_t i = 0; i < count; i++)
            if (!kept_flag[track][i]) fs::remove(tracks[track].files[i].path, ec);
    log_left_out(blurry, similar, log);
    return kept;
}

}  // namespace

int select_sharpest_frames(const std::string& cand_dir,
                           const std::string& out_dir,
                           const std::string& prefix,
                           const FrameSelectOptions& options,
                           const std::function<void(const std::string&)>& log,
                           const std::atomic<bool>& cancel) {
    return select_frames({FrameSelectTrack{cand_dir, out_dir, prefix}}, false,
                         options, log, cancel);
}

int select_synchronized_frames(
    const std::vector<FrameSelectTrack>& tracks,
    const FrameSelectOptions& options,
    const std::function<void(const std::string&)>& log,
    const std::atomic<bool>& cancel) {
    return select_frames(tracks, true, options, log, cancel);
}

int judge_image_folder(const std::string& dir, const FrameSelectOptions& options,
                       const std::function<void(const std::string&)>& log,
                       const std::atomic<bool>& cancel) {
    std::error_code ec;
    const fs::path root(dir);
    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && is_picture(it->path())) files.push_back(it->path());
    std::sort(files.begin(), files.end());
    PickRule rule{options.blur_reject, options.blur_neighbour, options.similar_bits};
    if (files.empty() || (!rule.on() && !options.judged)) return (int)files.size();
    const Judge judge = rule.max_blur > 0.0f ? Judge::Blur : Judge::Similar;

    // On half the cores: 30 workers on 33 MP photographs froze the window for
    // 9 s to finish 287 in 12.1 s; 16 took 13.9 s and froze nothing.
    std::vector<std::string> paths;
    for (const fs::path& f : files) paths.push_back(f.string());
    std::vector<Analysis> got =
        measure_all(paths, judge, spirula::hardware_threads() / 2, options.scanning, cancel);
    if (cancel.load()) return -1;
    std::vector<FramePick> measured;
    for (const Analysis& a : got) measured.push_back(a.pick);
    rule = whole_capture(rule, measured);

    int kept = 0, blurry = 0, similar = 0;
    for (size_t i = 0; i < files.size(); i++) {
        FramePick p = measured[i];
        p.index = (int64_t)i;
        const bool keep = rule.judge(p) == PickVerdict::Kept;
        fs::path at = files[i];
        if (!keep && options.skipped_dir.empty()) {
            fs::remove(files[i], ec);
        } else if (!keep) {
            at = fs::path(options.skipped_dir) / fs::relative(files[i], root, ec);
            move_file(files[i], at);
        }
        if (options.judged) options.judged(p, std::move(got[i].thumb), at.string());
        if (keep) kept++;
        else ++(p.verdict == PickVerdict::Blurry ? blurry : similar);
    }
    log_left_out(blurry, similar, log);
    return kept;
}

int judge_image_sets(const std::string& dir, const std::vector<std::string>& folders,
                     const FrameSelectOptions& options,
                     const std::function<void(const std::string&)>& log,
                     const std::atomic<bool>& cancel) {
    std::error_code ec;
    const fs::path root(dir);
    if (folders.empty()) return 0;
    std::vector<std::string> names;
    for (fs::directory_iterator it(root / folders[0], ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && is_picture(it->path()))
            names.push_back(it->path().filename().string());
    std::sort(names.begin(), names.end());
    PickRule rule{options.blur_reject, options.blur_neighbour, options.similar_bits};
    if (names.empty() || (!rule.on() && !options.judged)) return (int)names.size();
    const Judge judge = rule.max_blur > 0.0f ? Judge::Blur : Judge::Similar;

    // As judge_image_folder: half the cores. A frame is as blurred as its
    // worst lens and is hashed and shown by its first.
    const size_t lenses = folders.size();
    std::vector<std::string> paths;
    for (const std::string& n : names)
        for (const std::string& f : folders) paths.push_back((root / f / n).string());
    const std::function<void(int64_t, int64_t)> scanning = options.scanning;
    std::vector<Analysis> got = measure_all(
        paths, judge, spirula::hardware_threads() / 2,
        [&](int64_t done, int64_t) {
            if (scanning) scanning(done / (int64_t)lenses, (int64_t)names.size());
        },
        cancel);
    if (cancel.load()) return -1;
    std::vector<FramePick> measured(names.size());
    for (size_t n = 0; n < names.size(); n++) {
        measured[n] = got[n * lenses].pick;
        for (size_t k = 1; k < lenses; k++)
            measured[n].width = std::max(measured[n].width, got[n * lenses + k].pick.width);
    }
    rule = whole_capture(rule, measured);

    int kept = 0, blurry = 0, similar = 0;
    for (size_t n = 0; n < names.size(); n++) {
        FramePick p = measured[n];
        p.index = (int64_t)n;
        const bool keep = rule.judge(p) == PickVerdict::Kept;
        fs::path first = root / folders[0] / names[n];
        for (size_t k = 0; k < lenses && !keep; k++) {
            const fs::path from = root / folders[k] / names[n];
            if (options.skipped_dir.empty()) {
                fs::remove(from, ec);
                continue;
            }
            const fs::path to = fs::path(options.skipped_dir) / folders[k] / names[n];
            move_file(from, to);
            if (k == 0) first = to;
        }
        if (options.judged) options.judged(p, std::move(got[n * lenses].thumb), first.string());
        if (keep) kept++;
        else ++(p.verdict == PickVerdict::Blurry ? blurry : similar);
    }
    log_left_out(blurry, similar, log);
    return kept;
}

}  // namespace app
