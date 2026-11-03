// PrepProgress.cpp -- see PrepProgress.h.

#include "app/gui/PrepProgress.h"

#include <algorithm>

namespace gui {

void RunProgress::reset() {
    std::lock_guard<std::mutex> lk(_mu);
    for (StageProgress& s : _st) s = StageProgress{};
    _cur = Stage::Frames;
    _pending.clear();
    _scan.clear();
}

std::vector<float> scan_plan_bars(const app::FramePlan& plan,
                                  int64_t frames) {
    if (plan.size() < 2 || frames <= 0) return {};
    std::vector<float> bars((size_t)kScanSlices, 0.0f);
    size_t k = 0;
    for (int b = 0; b < kScanSlices; b++) {
        const int64_t at =
            (int64_t)(((double)b + 0.5) * frames / kScanSlices);
        while (k + 2 < plan.size() &&
               plan[k].segment == plan[k + 1].segment &&
               plan[k + 1].ordinal < at)
            k++;
        if (plan[k].segment == plan[k + 1].segment)
            bars[(size_t)b] =
                1.0f / (float)std::max<int64_t>(
                            1, plan[k + 1].ordinal - plan[k].ordinal);
    }
    const float top = *std::max_element(bars.begin(), bars.end());
    if (top > 0.0f)
        for (float& v : bars) v /= top;
    return bars;
}

void RunProgress::scan_reset(std::vector<ScanRow> rows) {
    std::lock_guard<std::mutex> lk(_mu);
    for (ScanRow& r : rows) {
        r.speed.assign(kScanSlices, 0.0f);
        r.hits.assign(kScanSlices, 0);
        r.kept.clear();
        r.kept_n = 0;
        r.plan_received = false;
        r.planned_n = 0;
        r.accepted_n = 0;
        r.rescued_n = 0;
        r.rejected_n = 0;
        r.span_n = 0;
        r.spans.clear();
        r.decisions.clear();
    }
    _scan = std::move(rows);
}

void RunProgress::scan_open(size_t row) {
    std::lock_guard<std::mutex> lk(_mu);
    if (row < _scan.size()) _scan[row].started = true;
}

void RunProgress::scan_step(size_t row, const app::FramePosition& at,
                            int64_t of, float cost) {
    std::lock_guard<std::mutex> lk(_mu);
    if (row >= _scan.size()) return;
    ScanRow& r = _scan[row];
    if (r.frames <= 0) r.frames = of;
    if (r.frames <= 0 || r.speed.empty()) return;
    r.started = true;
    const int64_t ordinal = std::max<int64_t>(0, at.ordinal);
    const int64_t slice = (int64_t)((double)ordinal * kScanSlices /
                                    (double)r.frames);
    const size_t i = (size_t)std::min<int64_t>(kScanSlices - 1, slice);
    // A running mean rather than a sum: the slices a stride lands in unevenly
    // would otherwise read as motion the capture does not have.
    r.speed[i] += (std::max(0.0f, cost) - r.speed[i]) /
                  (float)(++r.hits[i]);
    r.done = std::max(
        r.done, (float)std::min(1.0, (double)ordinal / (double)r.frames));
}

void RunProgress::scan_spans(
    size_t row, const std::vector<app::FrameSegmentSpan>& spans) {
    std::lock_guard<std::mutex> lk(_mu);
    if (row >= _scan.size()) return;
    ScanRow& r = _scan[row];
    r.started = true;
    r.span_n = (int64_t)spans.size();
    r.spans.assign(spans.begin(),
                   spans.begin() + std::min(spans.size(), kScanSpanCap));
}

void RunProgress::scan_plan(size_t row, const app::FramePlan& plan,
                            int64_t frames) {
    std::lock_guard<std::mutex> lk(_mu);
    if (row >= _scan.size()) return;
    ScanRow& r = _scan[row];
    r.kept = scan_plan_bars(plan, frames);
    r.kept_n = (int64_t)plan.size();
    r.planned_n = (int64_t)plan.size();
    r.plan_received = true;
    r.started = true;
    r.done = 1.0f;
}

void RunProgress::scan_decision(
    size_t row, const app::FrameSelectionDecision& decision) {
    std::lock_guard<std::mutex> lk(_mu);
    if (row >= _scan.size()) return;
    ScanRow& r = _scan[row];
    r.started = true;
    if (!r.plan_received) ++r.planned_n;
    switch (decision.kind) {
        case app::FrameSelectionKind::Accepted: ++r.accepted_n; break;
        case app::FrameSelectionKind::Rescued: ++r.rescued_n; break;
        case app::FrameSelectionKind::Rejected: ++r.rejected_n; break;
    }
    if (r.decisions.size() < kScanMarkerCap)
        r.decisions.push_back(decision);
}

std::vector<ScanRow> RunProgress::scan() const {
    std::lock_guard<std::mutex> lk(_mu);
    return _scan;
}

bool RunProgress::scanning() const {
    std::lock_guard<std::mutex> lk(_mu);
    for (const ScanRow& r : _scan)
        if (r.started && r.done < 1.0f) return true;
    return false;
}

void RunProgress::enter(Stage s, const std::string& detail) {
    std::lock_guard<std::mutex> lk(_mu);
    const double now = progress_now();
    for (int i = 0; i < (int)s; i++)
        if (_st[i].status == StageStatus::Pending) {
            _st[i].status = StageStatus::Skipped;
        } else if (_st[i].status == StageStatus::Running) {
            _st[i].status = StageStatus::Done;
            _st[i].clock.finish(now);
        }
    StageProgress& p = _st[(int)s];
    if (p.status != StageStatus::Running || p.detail != detail) {
        p.clock.start(now);
        p.fraction = -1.0f;
        p.done = p.total = 0;
    }
    p.status = StageStatus::Running;
    p.detail = detail;
    _cur = s;
}

void RunProgress::restart(Stage s) {
    std::lock_guard<std::mutex> lk(_mu);
    StageProgress& p = _st[(int)s];
    p.clock.start(progress_now());
    p.fraction = -1.0f;
    p.done = p.total = 0;
}

void RunProgress::count(Stage s, int64_t done, int64_t total) {
    std::lock_guard<std::mutex> lk(_mu);
    StageProgress& p = _st[(int)s];
    p.done = done;
    p.total = total;
    p.fraction = total > 0 ? (float)((double)done / (double)total) : -1.0f;
    if (p.fraction >= 0.0f) p.clock.work(progress_now(), p.fraction);
}

void RunProgress::fraction(Stage s, float f) {
    std::lock_guard<std::mutex> lk(_mu);
    StageProgress& p = _st[(int)s];
    p.fraction = f;
    if (f >= 0.0f) p.clock.work(progress_now(), f);
}

void RunProgress::detail(Stage s, const std::string& text) {
    std::lock_guard<std::mutex> lk(_mu);
    _st[(int)s].detail = text;
}

void RunProgress::mark(Stage s, StageStatus st) {
    std::lock_guard<std::mutex> lk(_mu);
    _st[(int)s].status = st;
    if (st == StageStatus::Done) {
        _st[(int)s].fraction = 1.0f;
        _st[(int)s].clock.finish(progress_now());
    }
}

void RunProgress::finish(StageStatus st) {
    std::lock_guard<std::mutex> lk(_mu);
    const double now = progress_now();
    for (StageProgress& p : _st)
        if (p.status == StageStatus::Running) {
            p.status = st;
            if (st == StageStatus::Done) p.clock.finish(now);
        }
}

void RunProgress::note(const std::string& text, bool detail) {
    std::lock_guard<std::mutex> lk(_mu);
    _pending.push_back({_cur, detail, text});
}

void RunProgress::note(Stage s, const std::string& text, bool detail) {
    std::lock_guard<std::mutex> lk(_mu);
    _pending.push_back({s, detail, text});
}

std::vector<RunLine> RunProgress::drain() {
    std::lock_guard<std::mutex> lk(_mu);
    std::vector<RunLine> out;
    out.swap(_pending);
    return out;
}

StageProgress RunProgress::stage(Stage s) const {
    std::lock_guard<std::mutex> lk(_mu);
    return _st[(int)s];
}

Stage RunProgress::current() const {
    std::lock_guard<std::mutex> lk(_mu);
    return _cur;
}

bool RunProgress::ran(Stage s) const {
    std::lock_guard<std::mutex> lk(_mu);
    const StageStatus st = _st[(int)s].status;
    return st != StageStatus::Pending;
}

}  // namespace gui
