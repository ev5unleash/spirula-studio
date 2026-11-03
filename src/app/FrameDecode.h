#pragma once

// The two decoders behind app/FrameExtract.h: Vulkan Video in-process
// (FrameDecodeVulkan.cpp, SS_HAVE_VIDEO builds only) and an ffmpeg child
// (FrameDecodeFfmpeg.cpp). Both walk one SelectClock and hand the chosen
// instant to one sink, so which frames are kept, and their names, do not
// depend on which decoder ran.

#include "app/FfmpegVideo.h"
#include "app/FrameExtract.h"
#include "app/FrameMotion.h"
#include "nn/io/Image.h"
#include "video/Demuxer.h"
#include "video/VideoPipeline.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace app {

// Which decoded frames are candidates and when a window is written. One copy,
// because the paired path has to choose the same frames as the single-track
// one and as the ffmpeg fallback.
struct SelectClock {
    // Fixed rate: ordinal arithmetic within the segment (segment 0 counts from
    // the file's first frame, so a clip keeps the whole video's phase).
    // Adaptive plans name the exact segment and ordinal.
    int keep = 0, skip = 1, rescue = 0;
    FramePlan plan;
    size_t next = 0;
    FrameSpan span;
    bool have_segment = false;
    uint32_t segment = 0;
    int64_t segment_first = 0;

    int primary_window() const { return std::max(keep, 1); }
    int buffer_limit() const {
        return primary_window() + std::max(rescue, 0);
    }

    void observe(const FramePosition& position) {
        if (!have_segment || segment != position.segment) {
            have_segment = true;
            segment = position.segment;
            segment_first = position.segment == 0 ? 0 : position.ordinal;
        }
    }

    bool candidate(const FramePosition& position) {
        observe(position);
        if (position.ordinal < span.first || span.past(position.ordinal)) return false;
        if (!plan.empty()) {
            while (next < plan.size() && plan[next] < position) ++next;
            if (next >= plan.size() || plan[next].segment != position.segment)
                return false;
            const int64_t window = (int64_t)buffer_limit();
            return position.ordinal > plan[next].ordinal - window &&
                   position.ordinal <= plan[next].ordinal &&
                   position.ordinal >= segment_first;
        }
        const int64_t phase = position.ordinal - segment_first;
        if (keep == 0) {
            if (rescue <= 0) return phase % skip == 0;
            const int64_t rem = phase % skip;
            const int64_t target = phase + (rem == 0 ? 0 : skip - rem);
            const int64_t first = target - (int64_t)buffer_limit() + 1;
            return phase >= first && phase <= target;
        }
        const int width = buffer_limit();
        return ((phase + width) % skip) < width;
    }

    bool step(const FramePosition& position) {
        observe(position);
        if (!plan.empty())
            return next < plan.size() && plan[next] == position;
        const int64_t phase = position.ordinal - segment_first;
        return keep == 0 ? (rescue > 0 ? phase % skip == 0 : true)
                         : ((phase + 1) % skip) == 0;
    }
};

// The chosen instant's pictures, one per track in the order they were asked
// for, and the timing of the source frame each came from.
using InstantSink = std::function<bool(std::vector<nn::Image>& imgs,
                                       const std::vector<video::FrameTiming>& timing,
                                       std::string& err)>;

void log_line(const FrameExtractSinks& sinks, const std::string& s);

// Only native open failures set startup_failed. `convert` false hands pictures
// over decoded, unscaled and unturned (a 360 layout is measured in source
// pixels); `score_regions`, when set, scores only those rectangles per track.
bool decode_lockstep_vulkan(const FrameExtractJob& o, const FrameExtractSinks& sinks,
                            const std::vector<int>& tracks, bool convert,
                            const FramePlan& plan,
                            const video::VideoPipeline::SharpnessRegions* score_regions,
                            FrameExtractStats& t, std::string& error,
                            const InstantSink& on_frame, bool& startup_failed);
bool measure_motion_vulkan(const FrameExtractJob& o, const FrameExtractSinks& sinks,
                           int track, int tracks, MotionPlanInput& out,
                           FrameExtractStats& t, std::string& error,
                           bool& startup_failed);

// The same two over ffmpeg. `facts` is the probe the track numbers index.
bool decode_lockstep_ffmpeg(const FrameExtractJob& o, const FrameExtractSinks& sinks,
                            const VideoFacts& facts, const std::vector<int>& tracks,
                            bool convert, const FramePlan& plan,
                            FrameExtractStats& t, std::string& error,
                            const InstantSink& on_frame);
bool measure_motion_ffmpeg(const FrameExtractJob& o, const FrameExtractSinks& sinks,
                           const VideoFacts& facts, int track, int tracks,
                           MotionPlanInput& out, FrameExtractStats& t,
                           std::string& error);

}  // namespace app
