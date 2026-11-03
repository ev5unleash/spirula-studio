// WorkerRequest -- one scheduled phase, JSON codec.
// Validation stops malformed requests before the worker changes state.

#include "app/WorkerRequest.h"

#include "app/CubeLut.h"
#include "data/Json.h"
#include "data/ProjectManifest.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace fs = std::filesystem;

namespace app::worker {
namespace {

constexpr size_t kMaxArgs = 65536;
constexpr size_t kMaxPayload = 32u * 1024u * 1024u;

std::string read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot read " + path);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

bool has_nul(const std::string& s) { return s.find('\0') != std::string::npos; }

void reject_nul(const std::string& value, const char* key) {
    if (has_nul(value))
        throw std::runtime_error(std::string("request: \"") + key +
                                 " contains an embedded NUL");
}

std::string json_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", (unsigned)c);
                    out += buf;
                } else {
                    out += (char)c;
                }
        }
    }
    return out;
}

std::string quote(const std::string& s) { return "\"" + json_escape(s) + "\""; }

const JsonValue* required(const JsonValue& v, const char* key) {
    const JsonValue* p = v.find(key);
    if (!p) throw std::runtime_error(std::string("payload: missing \"") + key + "\"");
    return p;
}

const JsonValue* optional(const JsonValue& v, const char* key) { return v.find(key); }

std::string string_value(const JsonValue& v, const char* key) {
    const JsonValue* p = required(v, key);
    if (p->type != JsonValue::Type::String)
        throw std::runtime_error(std::string("payload: \"") + key + "\" must be a string");
    if (has_nul(p->str))
        throw std::runtime_error(std::string("payload: \"") + key + "\" contains an embedded NUL");
    return p->str;
}

std::string optional_string(const JsonValue& v, const char* key, std::string def = {}) {
    const JsonValue* p = optional(v, key);
    if (!p) return def;
    if (p->type != JsonValue::Type::String)
        throw std::runtime_error(std::string("payload: \"") + key + "\" must be a string");
    if (has_nul(p->str))
        throw std::runtime_error(std::string("payload: \"") + key + "\" contains an embedded NUL");
    return p->str;
}

bool bool_value(const JsonValue& v, const char* key) {
    const JsonValue* p = required(v, key);
    if (p->type != JsonValue::Type::Bool)
        throw std::runtime_error(std::string("payload: \"") + key + "\" must be a bool");
    return p->b;
}

bool optional_bool(const JsonValue& v, const char* key, bool def = false) {
    const JsonValue* p = optional(v, key);
    if (!p) return def;
    if (p->type != JsonValue::Type::Bool)
        throw std::runtime_error(std::string("payload: \"") + key + "\" must be a bool");
    return p->b;
}

double number_value(const JsonValue& v, const char* key) {
    const JsonValue* p = required(v, key);
    if (p->type != JsonValue::Type::Number || !std::isfinite(p->num))
        throw std::runtime_error(std::string("payload: \"") + key + "\" must be finite");
    return p->num;
}

double optional_number(const JsonValue& v, const char* key, double def = 0.0) {
    const JsonValue* p = optional(v, key);
    if (!p) return def;
    if (p->type != JsonValue::Type::Number || !std::isfinite(p->num))
        throw std::runtime_error(std::string("payload: \"") + key + "\" must be finite");
    return p->num;
}

int int_value(const JsonValue& v, const char* key, int min = std::numeric_limits<int>::min(),
              int max = std::numeric_limits<int>::max()) {
    const double n = number_value(v, key);
    if (std::trunc(n) != n || n < (double)min || n > (double)max)
        throw std::runtime_error(std::string("payload: \"") + key + "\" is out of range");
    return (int)n;
}

int optional_int(const JsonValue& v, const char* key, int def,
                 int min = std::numeric_limits<int>::min(),
                 int max = std::numeric_limits<int>::max()) {
    const JsonValue* p = optional(v, key);
    if (!p) return def;
    if (p->type != JsonValue::Type::Number || !std::isfinite(p->num) ||
        std::trunc(p->num) != p->num || p->num < (double)min || p->num > (double)max)
        throw std::runtime_error(std::string("payload: \"") + key + "\" is out of range");
    return (int)p->num;
}

float float_value(const JsonValue& v, const char* key, float min, float max) {
    const double n = number_value(v, key);
    if (n < min || n > max)
        throw std::runtime_error(std::string("payload: \"") + key + "\" is out of range");
    return (float)n;
}

float optional_float(const JsonValue& v, const char* key, float def, float min, float max) {
    const JsonValue* p = optional(v, key);
    if (!p) return def;
    if (p->type != JsonValue::Type::Number || !std::isfinite(p->num) ||
        p->num < min || p->num > max)
        throw std::runtime_error(std::string("payload: \"") + key + "\" is out of range");
    return (float)p->num;
}

const JsonValue& object_value(const JsonValue& v, const char* key) {
    const JsonValue* p = required(v, key);
    if (p->type != JsonValue::Type::Object)
        throw std::runtime_error(std::string("payload: \"") + key + "\" must be an object");
    return *p;
}

const JsonValue& array_value(const JsonValue& v, const char* key) {
    const JsonValue* p = required(v, key);
    if (p->type != JsonValue::Type::Array)
        throw std::runtime_error(std::string("payload: \"") + key + "\" must be an array");
    return *p;
}

std::vector<std::string> strings_value(const JsonValue& v, const char* key) {
    const JsonValue& a = array_value(v, key);
    std::vector<std::string> out;
    out.reserve(a.arr.size());
    for (const JsonValue& item : a.arr) {
        if (item.type != JsonValue::Type::String || has_nul(item.str))
            throw std::runtime_error(std::string("payload: \"") + key + " must contain strings");
        out.push_back(item.str);
    }
    return out;
}
std::vector<std::string> optional_strings(const JsonValue& v, const char* key) {
    const JsonValue* p = optional(v, key);
    if (!p) return {};
    if (p->type != JsonValue::Type::Array)
        throw std::runtime_error(std::string("request: \"") + key + "\" must be an array");
    std::vector<std::string> out;
    out.reserve(p->arr.size());
    for (const JsonValue& item : p->arr) {
        if (item.type != JsonValue::Type::String || has_nul(item.str))
            throw std::runtime_error(std::string("request: invalid \"") + key + "\" item");
        out.push_back(item.str);
    }
    return out;
}

bool generated_id(const std::string& value, const char* prefix) {
    constexpr size_t digits = 16;
    const size_t n = std::char_traits<char>::length(prefix);
    if (value.size() != n + digits || value.compare(0, n, prefix) != 0) return false;
    for (size_t i = n; i < value.size(); ++i) {
        const char c = value[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}

bool is_auto_device(const std::string& device) {
    std::string s = device;
    size_t first = s.find_first_not_of(" \t\r\n");
    size_t last = s.find_last_not_of(" \t\r\n");
    s = first == std::string::npos ? std::string() : s.substr(first, last - first + 1);
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s.empty() || s == "auto" || s == "-1";
}

fs::path canonical_parent(const fs::path& path, const char* key) {
    std::error_code ec;
    const fs::path canonical = fs::weakly_canonical(path, ec);
    if (ec)
        throw std::runtime_error(std::string("request: cannot canonicalize ") + key + ": " + ec.message());
    return canonical.parent_path();
}
bool same_path(const fs::path& a, const fs::path& b) {
    std::string left = a.lexically_normal().generic_u8string();
    std::string right = b.lexically_normal().generic_u8string();
#ifdef _WIN32
    for (char& c : left)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    for (char& c : right)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
#endif
    return left == right;
}

bool path_within(const fs::path& root, const fs::path& child) {
    auto parent = root.begin();
    auto value = child.begin();
    for (; parent != root.end() && value != child.end(); ++parent, ++value) {
        if (!same_path(*parent, *value)) return false;
    }
    return parent == root.end();
}

std::string project_relative_path(const std::string& value, const char* key) {
    if (value.empty() || has_nul(value))
        throw std::runtime_error(std::string("request: ") + key + " is empty");
    const fs::path path = fs::u8path(value);
    if (path.is_absolute() || path.has_root_name() || path.has_root_directory())
        throw std::runtime_error(std::string("request: ") + key + " must be project-relative");
    for (const fs::path& part : path) {
        if (part == fs::path(".."))
            throw std::runtime_error(std::string("request: ") + key + " escapes project root");
    }
    const fs::path normalized = path.lexically_normal();
    if (normalized.empty() || normalized == fs::path(".") ||
        normalized == fs::path(".."))
        throw std::runtime_error(std::string("request: ") + key + " is invalid");
    return normalized.generic_u8string();
}

void validate_existing_project_path(const fs::path& root,
                                    const fs::path& canonical_root,
                                    const std::string& relative,
                                    const char* key) {
    const fs::path path = root / fs::u8path(relative);
    std::error_code ec;
    const fs::path canonical = fs::canonical(path, ec);
    if (ec)
        throw std::runtime_error(std::string("request: cannot read ") + key + ": " +
                                 ec.message());
    if (!path_within(canonical_root, canonical))
        throw std::runtime_error(std::string("request: ") + key +
                                 " escapes project root");
}

void validate_project_reference_impl(const ProjectReference& reference) {
    const bool any = !reference.project_root.empty() ||
                     !reference.project_revision.empty() ||
                     !reference.project_revision_digest.empty() ||
                     !reference.metadata_paths.empty() ||
                     !reference.artifact_paths.empty();
    if (!any) return;
    if (reference.project_root.empty() || reference.project_revision.empty() ||
        reference.project_revision_digest.empty() ||
        reference.metadata_paths.empty())
        throw std::runtime_error("request: incomplete project reference");
    reject_nul(reference.project_root, "project_root");
    reject_nul(reference.project_revision, "project_revision");
    reject_nul(reference.project_revision_digest, "project_revision_digest");
    const fs::path root = fs::u8path(reference.project_root);
    if (!root.is_absolute())
        throw std::runtime_error("request: project_root must be absolute");
    std::error_code ec;
    if (!fs::is_directory(root, ec) || ec)
        throw std::runtime_error("request: project_root is not a directory");
    const fs::path canonical_root = fs::canonical(root, ec);
    if (ec)
        throw std::runtime_error("request: cannot canonicalize project_root: " +
                                 ec.message());
    if (!same_path(root, canonical_root))
        throw std::runtime_error("request: project_root must be canonical");

    const spirula::project::ProjectRevision revision =
        spirula::project::read_revision(canonical_root, reference.project_revision);
    if (reference.project_revision_digest !=
        spirula::project::revision_digest(canonical_root, revision.name))
        throw std::runtime_error("request: project revision digest does not match");
    for (const spirula::project::SourceRecord& source : revision.sources) {
        spirula::project::SourceRecord located = source;
        for (fs::path& locator : located.locators) {
            if (locator.is_relative()) locator = canonical_root / locator;
        }
        spirula::project::verify_source_record(located);
    }
    const std::string expected_metadata =
        (fs::path("revisions") /
         fs::u8path(reference.project_revision + ".json")).generic_u8string();
    if (reference.metadata_paths.size() != 1 ||
        project_relative_path(reference.metadata_paths.front(), "metadata path") !=
            expected_metadata)
        throw std::runtime_error("request: project metadata paths are incomplete");
    validate_existing_project_path(canonical_root, canonical_root, expected_metadata,
                                   "project metadata");

    std::vector<std::string> expected_artifacts;
    expected_artifacts.reserve(revision.artifacts.size());
    for (const spirula::project::ArtifactReference& artifact : revision.artifacts)
        expected_artifacts.push_back(
            project_relative_path(artifact.artifact, "declared artifact"));
    std::vector<std::string> actual_artifacts;
    actual_artifacts.reserve(reference.artifact_paths.size());
    for (const std::string& artifact : reference.artifact_paths)
        actual_artifacts.push_back(project_relative_path(artifact, "artifact path"));
#ifdef _WIN32
    for (std::string& value : expected_artifacts)
        for (char& c : value)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    for (std::string& value : actual_artifacts)
        for (char& c : value)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
#endif
    std::sort(expected_artifacts.begin(), expected_artifacts.end());
    std::sort(actual_artifacts.begin(), actual_artifacts.end());
    if (expected_artifacts != actual_artifacts)
        throw std::runtime_error("request: project artifact paths are incomplete");
    for (const std::string& artifact : actual_artifacts)
        validate_existing_project_path(canonical_root, canonical_root, artifact,
                                       "project artifact");
}

void add_string(std::string& out, const char* key, const std::string& value, bool& first) {
    if (has_nul(value))
        throw std::runtime_error(std::string("payload: \"") + key + "\" contains an embedded NUL");
    if (!first) out += ',';
    first = false;
    out += quote(key) + ':' + quote(value);
}
void add_bool(std::string& out, const char* key, bool value, bool& first) {
    if (!first) out += ',';
    first = false;
    out += quote(key) + (value ? ":true" : ":false");
}
void add_int(std::string& out, const char* key, long long value, bool& first) {
    if (!first) out += ',';
    first = false;
    out += quote(key) + ':' + std::to_string(value);
}
void add_num(std::string& out, const char* key, double value, bool& first) {
    if (!std::isfinite(value)) throw std::runtime_error("payload: non-finite number");
    if (!first) out += ',';
    first = false;
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", value);
    out += quote(key) + ':' + buf;
}
void add_json(std::string& out, const char* key, const std::string& value, bool& first) {
    if (!first) out += ',';
    first = false;
    out += quote(key) + ':' + value;
}
void add_strings(std::string& out, const char* key, const std::vector<std::string>& values,
                bool& first) {
    if (!first) out += ',';
    first = false;
    out += quote(key) + ":[";
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out += ',';
        out += quote(values[i]);
    }
    out += ']';
}

void add_floats(std::string& out, const char* key, const std::vector<float>& values, bool& first) {
    if (!first) out += ',';
    first = false;
    out += quote(key) + ":[";
    for (size_t i = 0; i < values.size(); ++i) {
        if (!std::isfinite(values[i])) throw std::runtime_error("payload: non-finite number");
        if (i) out += ',';
        char buf[64];
        std::snprintf(buf, sizeof buf, "%.9g", (double)values[i]);
        out += buf;
    }
    out += ']';
}

std::string mask_shape_json(const app::MaskShape& s) {
    std::string out = "{";
    bool first = true;
    add_int(out, "kind", (int)s.kind, first);
    add_bool(out, "remove", s.remove, first);
    add_num(out, "cx", s.cx, first); add_num(out, "cy", s.cy, first);
    add_num(out, "rx", s.rx, first); add_num(out, "ry", s.ry, first);
    add_floats(out, "pts", s.pts, first);
    out += '}';
    return out;
}

std::string frame_mask_json(const app::FrameMask& m) {
    std::string out = "{\"shapes\":[";
    for (size_t i = 0; i < m.shapes.size(); ++i) {
        if (i) out += ',';
        out += mask_shape_json(m.shapes[i]);
    }
    out += ']';
    bool first = false;
    add_string(out, "image", m.image, first);
    out += '}';
    return out;
}

std::string camera_stencil_fields(const app::CameraStencil& s) {
    std::string out;
    bool first = true;
    add_json(out, "mask", frame_mask_json(s.mask), first);
    add_bool(out, "detect_border", s.detect_border, first);
    add_num(out, "shrink", s.shrink, first);
    return out;
}

std::string stencil_json(const app::FrameStencil& s) {
    std::string out = "{" + camera_stencil_fields(s) + ",\"cameras\":[";
    bool first_camera = true;
    for (const auto& [name, camera] : s.cameras) {
        if (!first_camera) out += ',';
        first_camera = false;
        out += '{';
        bool first = true;
        add_string(out, "camera", name, first);
        add_json(out, "stencil", "{" + camera_stencil_fields(camera) + "}", first);
        out += '}';
    }
    out += "]}";
    return out;
}

std::string subcamera_json(const app::SubCamera& s) {
    std::string out = "{";
    bool first = true;
    add_string(out, "rel", s.rel, first);
    add_string(out, "camera_model", s.camera_model, first);
    add_num(out, "focal_factor", s.focal_factor, first);
    add_int(out, "rig", s.rig, first);
    add_bool(out, "rig_dual_fisheye", s.rig_dual_fisheye, first);
    out += '}';
    return out;
}

std::string click_json(const app::MaskClick& c) {
    std::string out = "{";
    bool first = true;
    add_num(out, "x", c.x, first); add_num(out, "y", c.y, first);
    add_bool(out, "positive", c.positive, first); add_int(out, "object", c.object, first);
    add_int(out, "frame", c.frame, first); add_num(out, "position", c.position, first);
    add_string(out, "source", c.source, first); add_string(out, "camera", c.camera, first);
    out += '}';
    return out;
}

std::string capture_json(const app::PrepCapture& c) {
    std::string out = "{";
    bool first = true;
    add_string(out, "subdir", c.subdir, first); add_string(out, "path", c.path, first);
    add_num(out, "fps", c.fps, first); add_bool(out, "lockstep", c.lockstep, first);
    add_num(out, "time_offset", c.time_offset, first);
    out += '}';
    return out;
}

std::string input_json(const app::PrepInput& in) {
    std::string out = "{";
    bool first = true;
    add_string(out, "path", in.path, first); add_bool(out, "is_video", in.is_video, first);
    add_string(out, "subdir", in.subdir, first); add_string(out, "mask_dir", in.mask_dir, first);
    add_string(out, "camera_model", in.camera_model, first);
    add_num(out, "focal_factor", in.focal_factor, first); add_int(out, "rig", in.rig, first);
    add_bool(out, "rig_dual_fisheye", in.rig_dual_fisheye, first);
    add_num(out, "fps", in.fps, first);
    add_num(out, "clip_start", in.clip_start, first); add_num(out, "clip_end", in.clip_end, first);
    add_string(out, "lut", in.lut, first); add_string(out, "lut_detected", in.lut_detected, first);
    add_bool(out, "sequential", in.sequential, first);
    add_bool(out, "use_imu", in.use_imu, first); add_bool(out, "use_gps", in.use_gps, first);
    add_int(out, "video_tracks", in.video_tracks, first);
    out += ",\"subcameras\":[";
    for (size_t i = 0; i < in.subcameras.size(); ++i) {
        if (i) out += ',';
        out += subcamera_json(in.subcameras[i]);
    }
    out += ']';
    std::string pano = "{";
    bool pf = true;
    add_int(pano, "packing", (int)in.pano360.packing, pf);
    add_int(pano, "track_w", in.pano360.track_w, pf);
    add_int(pano, "track_h", in.pano360.track_h, pf);
    add_int(pano, "face", in.pano360.face, pf);
    add_int(pano, "strip", in.pano360.strip, pf);
    add_int(pano, "margin", in.pano360.margin, pf);
    pano += '}';
    add_json(out, "pano360", pano, first);
    add_bool(out, "pano360_unsupported", in.pano360_unsupported, first);
    add_int(out, "packed_lenses", in.packed_lenses, first);
    add_bool(out, "heif", in.heif, first);
    add_json(out, "stencil", stencil_json(in.stencil), first);
    out += '}';
    return out;
}

std::string prep_json(const app::PrepJob& job) {
    std::string out = "{\"inputs\":[";
    bool first = false;
    for (size_t i = 0; i < job.inputs.size(); ++i) {
        if (i) out += ',';
        out += input_json(job.inputs[i]);
    }
    out += ']';
    add_string(out, "workspace", job.workspace, first);
    add_bool(out, "resume", job.resume, first);
    add_bool(out, "redo_frames", job.redo_frames, first);
    add_bool(out, "redo_masks", job.redo_masks, first);
    add_bool(out, "keep_masks", job.keep_masks, first);
    add_bool(out, "flip_found_masks", job.flip_found_masks, first);
    add_int(out, "photo_import", (int)job.photo_import, first);
    add_string(out, "device", job.device, first);
    std::string pano = "{";
    bool pf = true;
    add_int(pano, "mode", (int)job.pano.mode, pf); add_int(pano, "size", job.pano.size, pf);
    add_num(pano, "yaw", job.pano.yaw, pf); add_num(pano, "pitch", job.pano.pitch, pf);
    add_num(pano, "roll", job.pano.roll, pf); pano += '}';
    add_json(out, "pano", pano, first);
    add_num(out, "video_fps", job.selection.video_fps, first);
    add_bool(out, "adaptive_fps", job.selection.adaptive, first);
    add_num(out, "adaptive_range", job.selection.adaptive_range, first);
    add_int(out, "sharp_window", job.selection.sharp_window, first);
    add_num(out, "minimum_sharpness", job.selection.minimum_sharpness, first);
    add_int(out, "rescue_frames", job.selection.rescue_frames, first);
    add_bool(out, "skip_blurry", job.skip_blurry, first);
    add_num(out, "blur_px", job.blur_px, first);
    add_bool(out, "blur_neighbour", job.blur_neighbour, first);
    add_int(out, "similar_bits", job.similar_bits, first);
    add_bool(out, "blur_review", job.blur_review, first);
    add_bool(out, "keep_skipped", job.keep_skipped, first);
    add_bool(out, "review_frames", job.review_frames, first);
    add_bool(out, "make_frames", job.make_frames, first);
    add_bool(out, "sort_frames", job.sort_frames, first);
    add_bool(out, "sync_tracks", job.selection.sync_tracks, first);
    add_int(out, "max_frames", job.selection.max_frames, first);
    add_bool(out, "auto_rotate", job.auto_rotate, first);
    add_bool(out, "force_external_decode", job.force_external_decode, first);
    add_string(out, "ffmpeg_exe", job.ffmpeg_exe, first);
    out += ",\"recorded_captures\":[";
    for (size_t i = 0; i < job.recorded_captures.size(); ++i) {
        if (i) out += ',';
        out += capture_json(job.recorded_captures[i]);
    }
    out += ']';
    add_string(out, "image_gamut", job.image_gamut, first);
    out += ",\"image_is_linear\":";
    if (job.image_is_linear.has_value()) out += (*job.image_is_linear ? "true" : "false"); else out += "null";
    add_string(out, "image_exposure", job.image_exposure, first);
    add_bool(out, "mask_enable", job.mask_enable, first);
    add_string(out, "mask_prompt", job.mask_prompt, first);
    add_string(out, "mask_negative_prompt", job.mask_negative_prompt, first);
    add_string(out, "mask_feature_prompt", job.mask_feature_prompt, first);
    add_bool(out, "mask_keep_subject", job.mask_keep_subject, first);
    add_num(out, "mask_dilate_ratio", job.mask_dilate_ratio, first);
    add_int(out, "mask_max_image_size", job.mask_max_image_size, first);
    add_num(out, "mask_threshold", job.mask_threshold, first);
    add_num(out, "mask_nms", job.mask_nms, first);
    add_bool(out, "mask_memory", job.mask_memory, first);
    add_int(out, "mask_detect_every", job.mask_detect_every, first);
    add_int(out, "mask_memory_frames", job.mask_memory_frames, first);
    out += ",\"mask_clicks\":[";
    for (size_t i = 0; i < job.mask_clicks.size(); ++i) {
        if (i) out += ',';
        out += click_json(job.mask_clicks[i]);
    }
    out += ']';
    add_string(out, "mask_model_path", job.mask_model_path, first);
    add_string(out, "mask_detector_path", job.mask_detector_path, first);
    add_num(out, "mask_detector_threshold", job.mask_detector_threshold, first);
    out += '}';
    return out;
}

double double_value(const JsonValue& v, const char* key, double min, double max) {
    const double n = number_value(v, key);
    if (n < min || n > max)
        throw std::runtime_error(std::string("payload: \"") + key + "\" is out of range");
    return n;
}

app::MaskShape decode_shape(const JsonValue& v) {
    if (v.type != JsonValue::Type::Object) throw std::runtime_error("payload: invalid mask shape");
    app::MaskShape s;
    s.kind = (app::MaskShape::Kind)int_value(v, "kind", (int)app::MaskShape::Kind::Ellipse,
                                             (int)app::MaskShape::Kind::Bezier);
    s.remove = bool_value(v, "remove");
    s.cx = float_value(v, "cx", -1e6f, 1e6f); s.cy = float_value(v, "cy", -1e6f, 1e6f);
    s.rx = float_value(v, "rx", -1e6f, 1e6f); s.ry = float_value(v, "ry", -1e6f, 1e6f);
    const JsonValue& pts = array_value(v, "pts");
    s.pts.reserve(pts.arr.size());
    for (const JsonValue& p : pts.arr) {
        if (p.type != JsonValue::Type::Number || !std::isfinite(p.num) || p.num < -1e6 || p.num > 1e6)
            throw std::runtime_error("payload: invalid mask shape point");
        s.pts.push_back((float)p.num);
    }
    return s;
}

app::FrameMask decode_mask(const JsonValue& v) {
    if (v.type != JsonValue::Type::Object) throw std::runtime_error("payload: invalid frame mask");
    app::FrameMask m;
    const JsonValue& a = array_value(v, "shapes");
    m.shapes.reserve(a.arr.size());
    for (const JsonValue& shape : a.arr) m.shapes.push_back(decode_shape(shape));
    m.image = string_value(v, "image");
    return m;
}

void decode_camera_stencil(const JsonValue& v, app::CameraStencil& s) {
    if (v.type != JsonValue::Type::Object) throw std::runtime_error("payload: invalid stencil");
    s.mask = decode_mask(object_value(v, "mask"));
    s.detect_border = bool_value(v, "detect_border");
    s.shrink = float_value(v, "shrink", 0.0f, 1.0f);
}

app::FrameStencil decode_stencil(const JsonValue& v) {
    app::FrameStencil s;
    decode_camera_stencil(v, s);
    for (const JsonValue& entry : array_value(v, "cameras").arr) {
        if (entry.type != JsonValue::Type::Object) throw std::runtime_error("payload: invalid camera stencil");
        app::CameraStencil camera;
        decode_camera_stencil(object_value(entry, "stencil"), camera);
        if (!s.cameras.emplace(string_value(entry, "camera"), std::move(camera)).second)
            throw std::runtime_error("payload: duplicate camera stencil");
    }
    return s;
}

app::SubCamera decode_subcamera(const JsonValue& v) {
    if (v.type != JsonValue::Type::Object) throw std::runtime_error("payload: invalid subcamera");
    app::SubCamera s;
    s.rel = string_value(v, "rel"); s.camera_model = string_value(v, "camera_model");
    s.focal_factor = float_value(v, "focal_factor", 0.0f, 100.0f);
    s.rig = int_value(v, "rig", -100, 100);
    s.rig_dual_fisheye = bool_value(v, "rig_dual_fisheye");
    return s;
}

app::MaskClick decode_click(const JsonValue& v) {
    if (v.type != JsonValue::Type::Object) throw std::runtime_error("payload: invalid mask click");
    app::MaskClick c;
    c.x = float_value(v, "x", -1e7f, 1e7f); c.y = float_value(v, "y", -1e7f, 1e7f);
    c.positive = bool_value(v, "positive"); c.object = int_value(v, "object", 0, 1 << 30);
    const double frame = number_value(v, "frame");
    if (std::trunc(frame) != frame || frame < std::numeric_limits<long long>::min() ||
        frame > std::numeric_limits<long long>::max())
        throw std::runtime_error("payload: mask click frame is out of range");
    c.frame = (long long)frame;
    c.position = float_value(v, "position", 0.0f, 1.0f);
    c.source = string_value(v, "source"); c.camera = string_value(v, "camera");
    return c;
}

app::PrepCapture decode_capture(const JsonValue& v) {
    if (v.type != JsonValue::Type::Object) throw std::runtime_error("payload: invalid recorded capture");
    app::PrepCapture c;
    c.subdir = string_value(v, "subdir"); c.path = string_value(v, "path");
    c.fps = double_value(v, "fps", 0.0, 1e6);
    c.lockstep = bool_value(v, "lockstep");
    c.time_offset = double_value(v, "time_offset", -1e9, 1e9);
    return c;
}

app::PrepInput decode_input(const JsonValue& v) {
    if (v.type != JsonValue::Type::Object) throw std::runtime_error("payload: invalid prep input");
    app::PrepInput in;
    in.path = string_value(v, "path"); in.is_video = bool_value(v, "is_video");
    in.subdir = string_value(v, "subdir"); in.mask_dir = string_value(v, "mask_dir");
    in.camera_model = string_value(v, "camera_model");
    in.focal_factor = float_value(v, "focal_factor", 0.0f, 100.0f);
    in.rig = int_value(v, "rig", -100, 100);
    in.rig_dual_fisheye = bool_value(v, "rig_dual_fisheye");
    in.fps = optional_float(v, "fps", 0.0f, app::kFpsEveryFrame, 100000.0f);
    in.clip_start = double_value(v, "clip_start", 0.0, 1e9);
    in.clip_end = double_value(v, "clip_end", 0.0, 1e9);
    in.lut = string_value(v, "lut"); in.lut_detected = string_value(v, "lut_detected");
    in.sequential = bool_value(v, "sequential");
    in.use_imu = bool_value(v, "use_imu"); in.use_gps = bool_value(v, "use_gps");
    in.video_tracks = int_value(v, "video_tracks", 0, 1024);
    const JsonValue& subs = array_value(v, "subcameras");
    in.subcameras.reserve(subs.arr.size());
    for (const JsonValue& sub : subs.arr) in.subcameras.push_back(decode_subcamera(sub));
    const JsonValue* pano = optional(v, "pano360");
    if (!pano) pano = required(v, "eac360");
    if (pano->type != JsonValue::Type::Object)
        throw std::runtime_error("payload: panorama layout must be an object");
    in.pano360.packing = (app::Pano360Packing)
        optional_int(*pano, "packing", 0, 0, 1);
    in.pano360.track_w = int_value(*pano, "track_w", 0, 1 << 20);
    in.pano360.track_h = int_value(*pano, "track_h", 0, 1 << 20);
    in.pano360.face = int_value(*pano, "face", 0, 1 << 20);
    in.pano360.strip = int_value(*pano, "strip", 0, 1 << 20);
    in.pano360.margin = optional_int(*pano, "margin", 0, 0, 1 << 20);
    in.pano360_unsupported = optional_bool(v, "pano360_unsupported");
    in.packed_lenses = int_value(v, "packed_lenses", 0, 64);
    in.heif = bool_value(v, "heif");
    in.stencil = decode_stencil(object_value(v, "stencil"));
    return in;
}

app::PrepJob decode_prep(const JsonValue& root) {
    if (root.type != JsonValue::Type::Object) throw std::runtime_error("payload: prep root must be an object");
    app::PrepJob job;
    const JsonValue& inputs = array_value(root, "inputs");
    if (inputs.arr.empty() || inputs.arr.size() > 65536) throw std::runtime_error("payload: invalid inputs");
    job.inputs.reserve(inputs.arr.size());
    for (const JsonValue& input : inputs.arr) job.inputs.push_back(decode_input(input));
    job.workspace = string_value(root, "workspace");
    job.resume = bool_value(root, "resume"); job.redo_frames = bool_value(root, "redo_frames");
    job.redo_masks = bool_value(root, "redo_masks"); job.keep_masks = bool_value(root, "keep_masks");
    job.flip_found_masks = bool_value(root, "flip_found_masks");
    job.photo_import = (app::PhotoImport)int_value(root, "photo_import", 0, app::kNumPhotoImports - 1);
    job.device = string_value(root, "device");
    const JsonValue& pano = object_value(root, "pano");
    job.pano.mode = (app::Pano360Mode)int_value(pano, "mode", 0, 2);
    job.pano.size = int_value(pano, "size", 0, 1 << 24);
    job.pano.yaw = float_value(pano, "yaw", -360.0f, 360.0f);
    job.pano.pitch = float_value(pano, "pitch", -360.0f, 360.0f);
    job.pano.roll = float_value(pano, "roll", -360.0f, 360.0f);
    job.selection.video_fps = float_value(root, "video_fps", 0.0f, 100000.0f);
    job.selection.adaptive = bool_value(root, "adaptive_fps");
    job.selection.adaptive_range = float_value(root, "adaptive_range", 1.0f, 16.0f);
    job.selection.sharp_window = int_value(root, "sharp_window", 1, 100000);
    job.selection.minimum_sharpness =
        optional_float(root, "minimum_sharpness", 0.0f, 0.0f, 1e9f);
    job.selection.rescue_frames = optional_int(
        root, "rescue_frames", 0, 0, app::FrameSelectionSettings::kMaxRescueFrames);
    job.skip_blurry = bool_value(root, "skip_blurry");
    job.blur_px = float_value(root, "blur_px", 0.0f, 1e6f);
    job.blur_neighbour = bool_value(root, "blur_neighbour");
    job.similar_bits = int_value(root, "similar_bits", 0, 4096);
    job.blur_review = bool_value(root, "blur_review");
    job.keep_skipped = bool_value(root, "keep_skipped");
    job.review_frames = bool_value(root, "review_frames");
    job.make_frames = bool_value(root, "make_frames");
    job.sort_frames = bool_value(root, "sort_frames");
    job.selection.sync_tracks = bool_value(root, "sync_tracks");
    job.selection.max_frames = int_value(root, "max_frames", 1, 1000000000);
    job.auto_rotate = bool_value(root, "auto_rotate"); job.force_external_decode = bool_value(root, "force_external_decode");
    job.ffmpeg_exe = string_value(root, "ffmpeg_exe");
    const JsonValue& captures = array_value(root, "recorded_captures");
    job.recorded_captures.reserve(captures.arr.size());
    for (const JsonValue& capture : captures.arr) job.recorded_captures.push_back(decode_capture(capture));
    job.image_gamut = string_value(root, "image_gamut");
    if (const JsonValue* linear = optional(root, "image_is_linear")) {
        if (linear->type == JsonValue::Type::Null) job.image_is_linear.reset();
        else if (linear->type == JsonValue::Type::Bool) job.image_is_linear = linear->b;
        else throw std::runtime_error("payload: image_is_linear must be bool or null");
    }
    job.image_exposure = string_value(root, "image_exposure");
    job.mask_enable = bool_value(root, "mask_enable");
    job.mask_prompt = string_value(root, "mask_prompt"); job.mask_negative_prompt = string_value(root, "mask_negative_prompt");
    job.mask_feature_prompt = string_value(root, "mask_feature_prompt");
    job.mask_keep_subject = bool_value(root, "mask_keep_subject");
    job.mask_dilate_ratio = float_value(root, "mask_dilate_ratio", -100.0f, 100.0f);
    job.mask_max_image_size = int_value(root, "mask_max_image_size", 1, 1 << 24);
    job.mask_threshold = float_value(root, "mask_threshold", 0.0f, 1.0f);
    job.mask_nms = float_value(root, "mask_nms", 0.0f, 1.0f);
    job.mask_memory = bool_value(root, "mask_memory"); job.mask_detect_every = int_value(root, "mask_detect_every", 1, 1000000);
    job.mask_memory_frames = int_value(root, "mask_memory_frames", 0, 1000000000);
    const JsonValue& clicks = array_value(root, "mask_clicks");
    job.mask_clicks.reserve(clicks.arr.size());
    for (const JsonValue& click : clicks.arr) job.mask_clicks.push_back(decode_click(click));
    job.mask_model_path = string_value(root, "mask_model_path");
    job.mask_detector_path = string_value(root, "mask_detector_path");
    job.mask_detector_threshold = float_value(root, "mask_detector_threshold", 0.0f, 1.0f);
    return job;
}

void require_absolute(const std::string& value, const char* key) {
    if (value.empty() || !fs::u8path(value).is_absolute())
        throw std::runtime_error(std::string("payload: ") + key + " must be absolute");
}

}  // namespace
void validate_project_reference(const ProjectReference& reference) {
    validate_project_reference_impl(reference);
}

ProjectReference make_project_reference(const std::string& project_root,
                                        const std::string& project_revision) {
    if (project_root.empty() || project_revision.empty())
        throw std::runtime_error("request: project reference is incomplete");
    std::error_code ec;
    const fs::path canonical_root = fs::canonical(fs::u8path(project_root), ec);
    if (ec)
        throw std::runtime_error("request: cannot canonicalize project_root: " +
                                 ec.message());
    ProjectReference reference;
    reference.project_root = canonical_root.u8string();
    reference.project_revision = project_revision;
    const spirula::project::ProjectRevision revision =
        spirula::project::read_revision(canonical_root, project_revision);
    reference.project_revision_digest =
        spirula::project::revision_digest(canonical_root, revision.name);
    reference.metadata_paths = {
        (fs::path("revisions") /
         fs::u8path(project_revision + ".json")).generic_u8string()};
    reference.artifact_paths.reserve(revision.artifacts.size());
    for (const spirula::project::ArtifactReference& artifact : revision.artifacts)
        reference.artifact_paths.push_back(artifact.artifact);
    validate_project_reference(reference);
    return reference;
}

Request parse_request(const std::string& path) {
    if (has_nul(path)) throw std::runtime_error("request: request path contains an embedded NUL");
    const std::string text = read_file(path);
    if (text.size() > kMaxPayload) throw std::runtime_error("request: file is too large");
    const JsonValue root = json_parse(text);
    if (root.type != JsonValue::Type::Object) throw std::runtime_error("request: root must be an object");
    Request r;
    r.request_path = path;
    r.schema_version = int_value(root, "schema_version", 0, 3);
    r.project_root = optional_string(root, "project_root");
    r.project_revision = optional_string(root, "project_revision");
    r.project_revision_digest = optional_string(root, "project_revision_digest");
    r.metadata_paths = optional_strings(root, "metadata_paths");
    r.artifact_paths = optional_strings(root, "artifact_paths");
    r.job_id = string_value(root, "job_id"); r.attempt_id = string_value(root, "attempt_id");
    r.phase = string_value(root, "phase"); r.device = string_value(root, "device");
    r.device_name = optional_string(root, "device_name"); r.work_dir = string_value(root, "work_dir");
    r.workspace = optional_string(root, "workspace"); r.result_path = string_value(root, "result_path");
    r.args = strings_value(root, "args");
    if (const JsonValue* payload = optional(root, "payload")) {
        if (payload->type != JsonValue::Type::String) throw std::runtime_error("request: payload must be a JSON string");
        r.payload = payload->str;
    }
    if (optional(root, "expected_outputs")) r.expected_outputs = strings_value(root, "expected_outputs");
    r.dataset_record = optional_string(root, "dataset_record");
    return r;
}

void validate_request(const Request& r) {
    reject_nul(r.request_path, "request_path"); reject_nul(r.job_id, "job_id");
    reject_nul(r.attempt_id, "attempt_id"); reject_nul(r.phase, "phase");
    reject_nul(r.device, "device"); reject_nul(r.device_name, "device_name");
    reject_nul(r.work_dir, "work_dir"); reject_nul(r.workspace, "workspace");
    reject_nul(r.result_path, "result_path"); reject_nul(r.payload, "payload");
    validate_project_reference(static_cast<const ProjectReference&>(r));
    if (r.args.size() > kMaxArgs) throw std::runtime_error("request: too many args");
    for (const std::string& arg : r.args) reject_nul(arg, "args");
    if (r.schema_version != 1 && r.schema_version != 2 && r.schema_version != 3)
        throw std::runtime_error("request: unsupported schema_version " + std::to_string(r.schema_version));
    const bool has_project_reference =
        !r.project_root.empty() || !r.project_revision.empty() ||
        !r.project_revision_digest.empty() || !r.metadata_paths.empty() ||
        !r.artifact_paths.empty();
    if ((r.schema_version == 3 && !has_project_reference) ||
        (r.schema_version != 3 && has_project_reference))
        throw std::runtime_error("request: project reference requires schema_version 3");
    if (!generated_id(r.job_id, "job-")) throw std::runtime_error("request: invalid job_id");
    if (!generated_id(r.attempt_id, "att-")) throw std::runtime_error("request: invalid attempt_id");
    if (r.phase != "prep" && r.phase != "train" && r.phase != "sfm" &&
        r.phase != "sfm-extract" && r.phase != "geometry" && r.phase != "dense" &&
        r.phase != "mesh" && r.phase != "merge")
        throw std::runtime_error("request: unsupported phase " + r.phase);
    if (r.schema_version == 1 && r.phase != "train" && r.phase != "sfm" &&
        r.phase != "sfm-extract" && r.phase != "geometry")
        throw std::runtime_error("request: " + r.phase + " requires schema_version 2");
    if (r.phase == "merge") {
        if (!r.device.empty()) throw std::runtime_error("request: merge runs on the CPU and takes no device");
    } else if (r.device.empty() || is_auto_device(r.device)) {
        throw std::runtime_error("request: device must be resolved");
    }
    if (r.result_path.empty() || r.request_path.empty()) throw std::runtime_error("request: path is empty");
    if (r.payload.size() > kMaxPayload) throw std::runtime_error("request: payload is too large");
    if ((r.phase == "mesh" || r.phase == "merge" || r.phase == "dense") &&
        (r.args.empty() || r.args.front().empty() || r.args.front()[0] == '-'))
        throw std::runtime_error("request: " + r.phase + " needs its input as the first argument");
    if ((r.phase == "mesh" || r.phase == "merge") && r.expected_outputs.empty())
        throw std::runtime_error("request: " + r.phase + " must name its expected outputs");
    std::vector<std::string> seen;
    for (const std::string& output : r.expected_outputs) {
        reject_nul(output, "expected_outputs");
        const fs::path path = fs::u8path(output);
        if (!path.is_absolute()) throw std::runtime_error("request: expected output must be absolute");
        std::string normal = path.lexically_normal().u8string();
        if (std::find(seen.begin(), seen.end(), normal) != seen.end())
            throw std::runtime_error("request: duplicate expected output " + output);
        seen.push_back(std::move(normal));
    }
    reject_nul(r.dataset_record, "dataset_record");
    if (r.dataset_record.size() > kMaxPayload) throw std::runtime_error("request: dataset record is too large");
    if (!r.dataset_record.empty()) {
        if (r.phase != "prep" && r.phase != "sfm" && r.phase != "dense" && r.phase != "geometry")
            throw std::runtime_error("request: " + r.phase + " records no dataset steps");
        if (r.workspace.empty() || !fs::u8path(r.workspace).is_absolute())
            throw std::runtime_error("request: a dataset record needs the frozen absolute workspace");
    }
    if (r.phase == "prep") {
        const JsonValue payload = json_parse(r.payload);
        if (payload.type != JsonValue::Type::Object) throw std::runtime_error("request: prep payload must be an object");
        const app::PrepJob job = decode_prep(payload);
        require_absolute(job.workspace, "workspace");
        for (const auto& in : job.inputs) require_absolute(in.path, "input.path");
    }
    const fs::path request_path = fs::u8path(r.request_path);
    const fs::path result_path = fs::u8path(r.result_path);
    const std::string expected_name = "result-" + r.attempt_id + ".json";
    if (result_path.filename().u8string() != expected_name)
        throw std::runtime_error("request: result filename does not match attempt_id");
    if (!result_path.is_absolute()) throw std::runtime_error("request: result_path must be absolute");
    if (canonical_parent(request_path, "request_path") != canonical_parent(result_path, "result_path"))
        throw std::runtime_error("request: result directory differs from request directory");
}

Result parse_result(const std::string& path) {
    const JsonValue root = json_parse(read_file(path));
    if (root.type != JsonValue::Type::Object) throw std::runtime_error("result: root must be an object");
    Result out;
    out.schema_version = int_value(root, "schema_version", 0, 2);
    out.job_id = string_value(root, "job_id");
    out.attempt_id = string_value(root, "attempt_id");
    out.phase = string_value(root, "phase");
    out.outcome = string_value(root, "outcome");
    out.exit_code = int_value(root, "exit_code", std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
    out.message = string_value(root, "message");
    if (const JsonValue* p = optional(root, "outputs")) {
        if (p->type != JsonValue::Type::Array) throw std::runtime_error("result: outputs must be an array");
        for (const JsonValue& v : p->arr) {
            if (v.type != JsonValue::Type::String || has_nul(v.str)) throw std::runtime_error("result: invalid output");
            out.outputs.push_back(v.str);
        }
    }
    auto result_count = [&](const char* key) {
        const double n = optional_number(root, key, 0);
        if (std::trunc(n) != n ||
            n < (double)std::numeric_limits<int64_t>::min() ||
            n > (double)std::numeric_limits<int64_t>::max())
            throw std::runtime_error(std::string("result: invalid ") + key);
        return (int64_t)n;
    };
    out.registered = result_count("registered");
    out.images = result_count("images");
    out.points = result_count("points");
    out.models = result_count("models");
    out.mean_reprojection = optional_number(root, "mean_reprojection", 0);
    out.median_reprojection = optional_number(root, "median_reprojection", 0);
    out.sparse_path = optional_string(root, "sparse_path");
    if (out.schema_version != 1 && out.schema_version != 2)
        throw std::runtime_error("result: unsupported schema_version");
    if (out.outcome != "success" && out.outcome != "partial" && out.outcome != "nonmetric" &&
        out.outcome != "failed" && out.outcome != "stopped" && out.outcome != "spawn_failed")
        throw std::runtime_error("result: invalid outcome");
    return out;
}

bool publish_result(const Request& r, const Result& res) {
    const fs::path target = fs::u8path(r.result_path);
    // The target already carries the attempt ID; repeating it can push an
    // otherwise valid result path past Windows' path-length limit.
    const fs::path tmp = target.parent_path() / (target.filename().u8string() + ".tmp");
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f << "{\n"
          << "  \"schema_version\": 2,\n"
          << "  \"job_id\": " << quote(r.job_id) << ",\n"
          << "  \"attempt_id\": " << quote(r.attempt_id) << ",\n"
          << "  \"phase\": " << quote(r.phase) << ",\n"
          << "  \"outcome\": " << quote(res.outcome) << ",\n"
          << "  \"exit_code\": " << res.exit_code << ",\n"
          << "  \"message\": " << quote(res.message) << ",\n"
          << "  \"partial\": " << (res.partial ? "true" : "false") << ",\n"
          << "  \"metric\": " << (res.metric ? "true" : "false") << ",\n"
          << "  \"registered\": " << res.registered << ",\n"
          << "  \"images\": " << res.images << ",\n"
          << "  \"points\": " << res.points << ",\n"
          << "  \"models\": " << res.models << ",\n"
          << "  \"mean_reprojection\": " << res.mean_reprojection << ",\n"
          << "  \"median_reprojection\": " << res.median_reprojection << ",\n"
          << "  \"sparse_path\": " << quote(res.sparse_path) << ",\n"
          << "  \"outputs\": [";
        for (size_t i = 0; i < res.outputs.size(); ++i) {
            if (i) f << ", ";
            f << quote(res.outputs[i]);
        }
        f << "]\n}\n";
        f.flush();
        if (!f) { std::error_code ec; fs::remove(tmp, ec); return false; }
    }
    std::error_code ec;
    fs::rename(tmp, target, ec);
    if (ec) { std::error_code ec2; fs::remove(tmp, ec2); return false; }
    return true;
}

bool validate_artifact(const std::string& path, std::string& error) {
    std::error_code ec;
    const fs::path p = fs::u8path(path);
    const fs::file_status st = fs::symlink_status(p, ec);
    if (ec || !fs::exists(st)) {
        error = "expected output does not exist: " + path;
        return false;
    }
    if (fs::is_regular_file(st)) {
        const auto size = fs::file_size(p, ec);
        if (!ec && size > 0) return true;
        error = "expected output is empty: " + path;
        return false;
    }
    if (fs::is_directory(st)) {
        const bool empty = fs::is_empty(p, ec);
        if (!ec && !empty) return true;
        error = "expected output directory is empty: " + path;
        return false;
    }
    error = "expected output is not a regular file or directory: " + path;
    return false;
}

std::string serialize_prep_job(const app::PrepJob& job) {
    if (job.inputs.empty()) throw std::runtime_error("prep: at least one input is required");
    return prep_json(job);
}

app::PrepJob deserialize_prep_job(const std::string& payload) {
    if (payload.size() > kMaxPayload || has_nul(payload)) throw std::runtime_error("prep: invalid payload");
    return decode_prep(json_parse(payload));
}

bool freeze_prep_job(app::PrepJob& job, const std::string& base_dir, std::string& error) {
    try {
        if (has_nul(base_dir) || base_dir.empty()) throw std::runtime_error("base directory is empty or contains NUL");
        const fs::path base = fs::absolute(fs::u8path(base_dir)).lexically_normal();
        auto freeze = [&](std::string& value, const char* key, bool required_path) {
            if (has_nul(value)) throw std::runtime_error(std::string(key) + " contains an embedded NUL");
            if (value.empty()) {
                if (required_path) throw std::runtime_error(std::string(key) + " is empty");
                return;
            }
            value = fs::absolute(base / fs::u8path(value)).lexically_normal().u8string();
        };
        freeze(job.workspace, "workspace", true);
        for (auto& in : job.inputs) {
            freeze(in.path, "input path", true);
            freeze(in.mask_dir, "mask directory", false);
            freeze(in.stencil.mask.image, "stencil image", false);
            for (auto& [camera, stencil] : in.stencil.cameras)
                freeze(stencil.mask.image, "camera stencil image", false);
            if (in.lut != app::kLutNone && in.lut.rfind(app::kBuiltinLutPrefix, 0) != 0)
                freeze(in.lut, "LUT file", false);
        }
        for (auto& capture : job.recorded_captures) freeze(capture.path, "recorded capture", true);
        freeze(job.mask_model_path, "mask model", false);
        freeze(job.mask_detector_path, "mask detector", false);
        (void)prep_json(job);
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

}  // namespace app::worker
