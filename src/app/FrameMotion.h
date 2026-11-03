#pragma once

// FrameMotion -- how fast a video's view is changing, and the frame spacing
// that follows from it.
//
// A grid of points tracked between small grey frames, one global model fitted
// to them -- a 2D affine, or a rotation of the sphere where the capture sees
// all of it -- and two numbers out: how much of the view left it, and how much
// of the flow that model could not explain. A capture that only turns on the
// spot scores nothing on the second, which is what tells a pan apart from a
// walk past something close. docs/datasets.md weighs them.

#include "app/Pano360.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace app {

struct FrameSelectionSettings {
    static constexpr int kSchemaVersion = 1;
    static constexpr int kMaxRescueFrames = 1000;

    float video_fps = 2.0f;
    bool adaptive = false;
    float adaptive_range = 4.0f;
    int sharp_window = 3;
    float minimum_sharpness = 0.0f;
    int rescue_frames = 0;
    bool sync_tracks = true;
    int max_frames = 100000;

    int candidate_group() const {
        const int window = std::max(sharp_window, 1);
        return adaptive ? std::max(window, static_cast<int>(std::ceil(adaptive_range)))
                        : window;
    }
};

// What the grey frames are pictures of, which is what decides whether turning
// the camera costs anything: a full-sphere capture keeps every direction it
// had, a rectilinear one does not.
enum class MotionView { Planar, Packed360, Fisheye };

struct MotionOptions {
    MotionView view = MotionView::Planar;
    int width = 0, height = 0;      // of the grey frames handed to track()
    // Packed360: the packing, in SOURCE pixels, of the ONE track the grey
    // frames come from -- half the sphere is enough to fit a rotation to.
    Pano360Layout eac;
    // Fisheye: the image circle in grey-frame pixels (0 = the inscribed one).
    // Every 360 lens is a little over 180 and none of them agree; a few degrees
    // of error leaves less residual than the tracking floor already does.
    float circle_x = 0, circle_y = 0, circle_r = 0;
    float circle_fov = 3.4034f;      // full angle across the circle, radians
    // Radians across the diagonal of what the dataset will hold, which is what
    // an angular residual is a fraction of.
    float out_fov = 1.5708f;
};

// A source frame's stable identity. Ordinals are presentation order within the
// source stream; a discontinuity starts a new independent timeline.
struct FramePosition {
    uint32_t segment = 0;
    int64_t ordinal = 0;

    friend bool operator==(const FramePosition& a, const FramePosition& b) {
        return a.segment == b.segment && a.ordinal == b.ordinal;
    }
    friend bool operator!=(const FramePosition& a, const FramePosition& b) {
        return !(a == b);
    }
    friend bool operator<(const FramePosition& a, const FramePosition& b) {
        return a.segment < b.segment ||
               (a.segment == b.segment && a.ordinal < b.ordinal);
    }
};

// A selected set of source frames. Keeping identity and ordinal together is
// what prevents a plan from crossing a decoder discontinuity.
struct FramePlan {
    std::vector<FramePosition> frames;

    bool empty() const { return frames.empty(); }
    size_t size() const { return frames.size(); }
    void clear() { frames.clear(); }
    std::vector<FramePosition>::const_iterator begin() const { return frames.begin(); }
    std::vector<FramePosition>::const_iterator end() const { return frames.end(); }
    const FramePosition& operator[](size_t i) const { return frames[i]; }
};
// The outcome of one selection interval. Both positions remain source
// identities; a fallback capture uses segment zero when its exporter cannot
// prove discontinuities.
enum class FrameSelectionKind { Accepted, Rescued, Rejected };

struct FrameSelectionDecision {
    FramePosition planned;
    FramePosition selected;
    bool has_selected = false;
    double score = -1.0;
    FrameSelectionKind kind = FrameSelectionKind::Rejected;
};


// The observed ordinal range of one decoded discontinuity segment.
struct FrameSegmentSpan {
    uint32_t segment = 0;
    int64_t first_ordinal = 0;
    int64_t last_ordinal = -1;
};

// One measured motion step, ending at the source frame named by `end`.
struct MotionStep {
    FramePosition end;
    float cost = 0.0f;
    // 2D affine in UNIT-SQUARE coordinates (identity on a sphere). A plan composes
    // `turn` between kept frames, so a wobble that returns costs nothing, and
    // adds `drift` (parallax), which no model composes.
    float turn[6] = {1, 0, 0, 0, 1, 0};
    float drift = 0;
};

// Tracks one stream of grey frames. Costs are readable only after the last
// track(): a fisheye's field of view is fitted from the first few steps and
// their costs are revised once it is.
class MotionTracker {
public:
    explicit MotionTracker(const MotionOptions& options);
    ~MotionTracker();
    MotionTracker(const MotionTracker&) = delete;
    MotionTracker& operator=(const MotionTracker&) = delete;

    // `gray` is width*height bytes; the position is the source frame it came
    // from. The first call in each segment only primes the reference.
    void track(const uint8_t* gray, FramePosition position);

    // Fills in the steps nothing could be tracked across. Call it once, after
    // the last track().
    void finish();

    // One entry per tracked step, in order. Both fields are final only after
    // finish().
    const std::vector<MotionStep>& steps() const;
    // Steps whose flow was too weak to fit a model to, for the log.
    int weak_steps() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// The angle across the diagonal of the views a 360 plan writes, which is what
// an angular residual is a fraction of. 90 degrees without a plan.
float motion_out_fov(const std::vector<Pano360View>& views);

// The grey frames to hand the tracker, for a source of this size. A full
// sphere spans three times the angle a rectilinear frame does, so it is given
// the pixels to match or its own tracking noise drowns the parallax.
void motion_frame_size(MotionView view, int src_w, int src_h, int& w, int& h);

// One video's measured view change: what MotionTracker produced, and what the
// fixed schedule would have done with it. `spans` are the exact ranges seen
// while decoding; `steps` never cross one.
struct MotionPlanInput {
    std::vector<FrameSegmentSpan> spans;
    std::vector<MotionStep> steps;
    int64_t frames = 0;
    int64_t span = 0;    // frames of the clip measured; 0 = all `frames`
    int skip = 1;        // the fixed schedule's spacing
    int window = 1;      // the sharpness window, the closest two frames may be
    int max_frames = 0;  // 0 = no cap
    double fps = 0;      // the source's own rate; only for reporting
    // What measured the steps' costs. A sphere's cost is a residual and
    // nothing else, a flat one is mostly the frame turning over, so the two are
    // not the same number and only inputs that agree on both share a budget.
    MotionView view = MotionView::Planar;
    float out_fov = 1.5708f;
};

// Where each run's sharpness windows end, so kept frames differ by view rather
// than time, within `range` of the rate `skip` asks for. Inputs on one scale
// share ONE budget, spent where they move more; unlike ones keep their own.
std::vector<FramePlan> plan_by_motion(
    const std::vector<MotionPlanInput>& in, float range);

// Flat segment-0 convenience for derived timelines and existing callers.
std::vector<int64_t> plan_by_motion(const std::vector<float>& cost,
                                    const std::vector<int64_t>& ends,
                                    int64_t frames, int skip, int window,
                                    float range, int max_frames);

}  // namespace app
