// JobScheduler -- one local queue, FIFO per device, one process tree per GPU.

#include "app/JobScheduler.h"

#include "app/Subprocess.h"
#include "checkpoint/Resume.h"
#include "data/Json.h"
#include "data/ProjectManifest.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace app::sched {
namespace {

std::string read_file(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return {};
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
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
                    char buf[8]; std::snprintf(buf, sizeof buf, "\\u%04x", (unsigned)c);
                    out += buf;
                } else out += (char)c;
        }
    }
    return out;
}

std::string quote(const std::string& s) { return "\"" + json_escape(s) + "\""; }
std::string string_array_json(const std::vector<std::string>& values) {
    std::string out = "[";
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out += ',';
        out += quote(values[i]);
    }
    out += ']';
    return out;
}

uint64_t nonce() {
    static std::mt19937_64 rng{std::random_device{}()};
    return rng();
}

std::string format_hex(uint64_t v) {
    char buf[17];
    std::snprintf(buf, sizeof buf, "%016llx", (unsigned long long)v);
    return buf;
}

JobState state_from_string(const std::string& s) {
    if (s == "Queued") return JobState::Queued;
    if (s == "Starting") return JobState::Starting;
    if (s == "Running") return JobState::Running;
    if (s == "Stopping") return JobState::Stopping;
    if (s == "Succeeded") return JobState::Succeeded;
    if (s == "Stopped") return JobState::Stopped;
    if (s == "Failed") return JobState::Failed;
    if (s == "Interrupted") return JobState::Interrupted;
    if (s == "Blocked") return JobState::Blocked;
    throw std::runtime_error("invalid job state");
}

bool finite_integer(double n) {
    return std::isfinite(n) && std::trunc(n) == n;
}

const JsonValue* field(const JsonValue& v, const char* key) {
    const JsonValue* p = v.find(key);
    if (!p) throw std::runtime_error(std::string("scheduler state: missing \"") + key + "\"");
    return p;
}

std::string raw_string_field(const JsonValue& v, const char* key,
                             bool required = true) {
    const JsonValue* p = v.find(key);
    if (!p) {
        if (!required) return {};
        throw std::runtime_error(std::string("scheduler state: missing \"") + key + "\"");
    }
    if (p->type != JsonValue::Type::String)
        throw std::runtime_error(std::string("scheduler state: \"") + key + "\" must be a string");
    return p->str;
}

std::string string_field(const JsonValue& v, const char* key, bool required = true) {
    std::string value = raw_string_field(v, key, required);
    if (!required && value.empty()) return value;
    if (value.find('\0') != std::string::npos)
        throw std::runtime_error(std::string("scheduler state: \"") + key + "\" contains NUL");
    return value;
}

bool bool_field(const JsonValue& v, const char* key, bool def = false) {
    const JsonValue* p = v.find(key);
    if (!p) return def;
    if (p->type != JsonValue::Type::Bool)
        throw std::runtime_error(std::string("scheduler state: \"") + key + "\" must be bool");
    return p->b;
}

double number_field(const JsonValue& v, const char* key, bool required = true, double def = 0) {
    const JsonValue* p = v.find(key);
    if (!p) {
        if (!required) return def;
        throw std::runtime_error(std::string("scheduler state: missing \"") + key + "\"");
    }
    if (p->type != JsonValue::Type::Number || !std::isfinite(p->num))
        throw std::runtime_error(std::string("scheduler state: \"") + key + "\" must be finite number");
    return p->num;
}

int int_field(const JsonValue& v, const char* key, int def = 0, bool required = true) {
    const double n = number_field(v, key, required, def);
    if (!finite_integer(n) || n < std::numeric_limits<int>::min() || n > std::numeric_limits<int>::max())
        throw std::runtime_error(std::string("scheduler state: \"") + key + " out of range");
    return (int)n;
}

std::vector<std::string> string_array(const JsonValue& v, const char* key, bool required = true) {
    const JsonValue* p = v.find(key);
    if (!p) {
        if (!required) return {};
        throw std::runtime_error(std::string("scheduler state: missing \"") + key + "\"");
    }
    if (p->type != JsonValue::Type::Array)
        throw std::runtime_error(std::string("scheduler state: \"") + key + "\" must be array");
    std::vector<std::string> out;
    out.reserve(p->arr.size());
    for (const JsonValue& item : p->arr) {
        if (item.type != JsonValue::Type::String || item.str.find('\0') != std::string::npos)
            throw std::runtime_error(std::string("scheduler state: invalid \"") + key + " item");
        out.push_back(item.str);
    }
    return out;
}

std::vector<std::string> path_array(const JsonValue& v, const char* key,
                                    bool required = true) {
    const JsonValue* p = v.find(key);
    if (!p) {
        if (!required) return {};
        throw std::runtime_error(std::string("scheduler state: missing \"") +
                                 key + "\"");
    }
    if (p->type != JsonValue::Type::Array)
        throw std::runtime_error(std::string("scheduler state: \"") + key +
                                 "\" must be array");
    std::vector<std::string> out;
    out.reserve(p->arr.size());
    for (const JsonValue& item : p->arr) {
        if (item.type != JsonValue::Type::String)
            throw std::runtime_error(std::string("scheduler state: invalid \"") +
                                     key + " item");
        out.push_back(item.str);
    }
    return out;
}

std::string arg_value(const std::vector<std::string>& args, const char* key) {
    for (size_t i = args.size(); i-- > 1;)
        if (args[i - 1] == key) return args[i];
    return {};
}

fs::path training_output_dir(const Job& j) {
    const std::string prefix = arg_value(j.args, "--output-dir-prefix");
    const std::string name = arg_value(j.args, "--output-dir-name");
    if (prefix.empty() || name.empty()) return {};
    return fs::u8path(prefix) / fs::u8path(name);
}

bool training_output_published(const std::string& output_dir, std::string& error) {
    if (output_dir.empty()) {
        error = "training worker produced no output directory";
        return false;
    }
    const fs::path config = fs::u8path(output_dir) / "config.json";
    std::error_code ec;
    if (!fs::is_regular_file(config, ec) || fs::file_size(config, ec) == 0 || ec) {
        error = "training worker produced no published config.json";
        return false;
    }
    try {
        if (json_parse(read_file(config)).type != JsonValue::Type::Object)
            throw std::runtime_error("not an object");
    } catch (...) {
        error = "training worker produced an invalid config.json";
        return false;
    }
    return true;
}

// Stages in workflow order. Train and mesh share one rank: the variants of a
// row interleave, each mesh after the run it reads. Merge stands alone.
constexpr int kVariantRank = 5;
int phase_rank(const std::string& phase) {
    if (phase == "prep") return 0;
    if (phase == "sfm-extract") return 1;
    if (phase == "sfm") return 2;
    if (phase == "dense") return 3;
    if (phase == "geometry") return 4;
    if (phase == "train" || phase == "mesh" || phase == "merge") return kVariantRank;
    if (phase == "publish") return 6;
    return -1;
}

// Phases that run on a leased GPU. Publish is local; merge is CPU-only.
bool uses_device(const std::string& phase) {
    return phase != "publish" && phase != "merge";
}

bool path_within(const std::string& parent, const std::string& child) {
    const fs::path a = fs::u8path(canonical_claim_path(parent));
    const fs::path b = fs::u8path(canonical_claim_path(child));
    if (a.empty() || b.empty()) return false;
    auto i = a.begin(), j = b.begin();
    for (; i != a.end() && j != b.end(); ++i, ++j)
        if (*i != *j) return false;
    return i == a.end();
}

void set_arg_value(std::vector<std::string>& args, const char* key, const std::string& value) {
    for (size_t i = args.size(); i-- > 1;)
        if (args[i - 1] == key) { args[i] = value; return; }
    args.push_back(key); args.push_back(value);
}

// The prep phase's outputs are images, then masks and feature masks when it
// made them; the native SfM flags for those replace whatever the GUI planned.
void bind_prep_masks(std::vector<std::string>& args,
                     const std::vector<std::string>& prep_outputs) {
    std::string mask_dir, feature_dir;
    for (size_t i = 1; i < prep_outputs.size(); ++i) {
        const bool feature = fs::u8path(prep_outputs[i]).lexically_normal().filename().u8string() ==
                             app::kFeatureMaskDirName;
        std::string& slot = feature ? feature_dir : mask_dir;
        if (!slot.empty()) throw std::runtime_error("prep outputs name two mask folders");
        slot = prep_outputs[i];
    }
    const bool have_masks = !mask_dir.empty();
    bool explicit_no_masks = false;
    bool flip_mask = false;
    std::vector<std::string> bound;
    bound.reserve(args.size() + 5);
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg == "--masks" || arg == "--mask-dir" || arg == "--feature-masks") {
            if (i + 1 >= args.size() || args[i + 1].empty() ||
                args[i + 1][0] == '-') {
                throw std::runtime_error(arg + ": missing value");
            }
            ++i;
            continue;
        }
        if (arg == "--no-masks") {
            explicit_no_masks = true;
            continue;
        }
        if (arg == "--flip-mask") {
            flip_mask = have_masks;
            continue;
        }
        bound.push_back(arg);
    }
    if (explicit_no_masks) {
        bound.push_back("--no-masks");
    } else if (have_masks) {
        bound.push_back("--masks");
        bound.push_back(mask_dir);
        if (flip_mask) bound.push_back("--flip-mask");
    } else {
        bound.push_back("--no-masks");
    }
    if (!feature_dir.empty()) {
        bound.push_back("--feature-masks");
        bound.push_back(feature_dir);
    }
    args = std::move(bound);
}

bool output_exists(const std::string& path) {
    if (path.empty()) return false;
    std::error_code ec;
    return fs::exists(fs::u8path(path), ec) && !ec;
}

bool output_is_claimed(const Job& job, const std::string& value) {
    const fs::path output = fs::u8path(canonical_claim_path(value));
    if (output.empty()) return false;
    for (const PathClaim& claim : job.path_claims) {
        if (!claim.write) continue;
        const fs::path root = fs::u8path(canonical_claim_path(claim.path));
        if (root.empty()) continue;
        auto parent = root.begin();
        auto child = output.begin();
        while (parent != root.end() && child != output.end() &&
               *parent == *child) {
            ++parent;
            ++child;
        }
        if (parent == root.end()) return true;
    }
    return false;
}

bool validate_output(const Job& job, const std::string& output,
                     std::string& error) {
    if (!output_exists(output)) {
        error = "worker output does not exist: " + output;
        return false;
    }
    if (!output_is_claimed(job, output)) {
        error = "worker output is outside claimed paths: " + output;
        return false;
    }
    return true;
}

bool validate_phase_result(const Job& job, const Phase& phase,
                           const app::worker::Result& result,
                           const FeatureResultValidator& feature_validator,
                           std::string& error) {
    const bool usable = result.outcome == "success" ||
                        result.outcome == "partial" ||
                        result.outcome == "nonmetric";
    if (!usable) {
        error = result.message.empty() ? "worker reported " + result.outcome
                                       : result.message;
        return false;
    }
    if (phase.phase == "train") {
        if (!training_output_published(job.output_dir, error) ||
            !validate_output(job, job.output_dir, error))
            return false;
    }
    if (phase.phase == "prep") {
        if (result.outputs.empty() && phase.output.empty()) {
            error = "prep worker produced no validated output";
            return false;
        }
        if (result.outputs.empty() &&
            !validate_output(job, phase.output, error))
            return false;
    }
    if (phase.phase == "sfm") {
        const std::string sparse =
            result.sparse_path.empty() ? phase.output : result.sparse_path;
        if (sparse.empty()) {
            error = "SfM worker produced no validated sparse model";
            return false;
        }
        if (!validate_output(job, sparse, error)) return false;
    }
    if (phase.phase == "sfm-extract") {
        if (result.outputs.size() != 1) {
            error = "SfM extraction worker produced no unique result directory";
            return false;
        }
        if (!validate_output(job, result.outputs.front(), error))
            return false;
        if (!feature_validator) {
            error = "SfM extraction result validator is unavailable";
            return false;
        }
        if (!feature_validator(job, phase, result.outputs.front(), error))
            return false;
    }
    if ((phase.phase == "geometry" || phase.phase == "dense") && result.outputs.empty()) {
        error = phase.phase + " worker produced no validated output";
        return false;
    }
    if ((phase.phase == "mesh" || phase.phase == "merge") && phase.expected_outputs.empty()) {
        error = phase.phase + " phase names no expected output";
        return false;
    }
    for (const std::string& output : result.outputs)
        if (!validate_output(job, output, error)) return false;
    for (const std::string& output : phase.expected_outputs)
        if (!app::worker::validate_artifact(output, error)) return false;
    return true;
}

void append_rebind_output(std::vector<fs::path>& outputs,
                          const std::string& value,
                          const fs::path& work_dir) {
    if (value.empty()) return;
    fs::path path = fs::u8path(value);
    if (path.is_relative()) path = work_dir / path;
    std::error_code ec;
    path = fs::canonical(path, ec);
    if (ec)
        throw std::runtime_error("cannot resolve worker output: " +
                                 path.u8string() + ": " + ec.message());
    const std::string key = canonical_claim_path(path.u8string());
    for (const fs::path& existing : outputs)
        if (canonical_claim_path(existing.u8string()) == key) return;
    outputs.push_back(std::move(path));
}

bool path_inside(const fs::path& root, const fs::path& path) {
    const fs::path normalized_root =
        fs::u8path(canonical_claim_path(root.u8string()));
    const fs::path normalized_path =
        fs::u8path(canonical_claim_path(path.u8string()));
    if (normalized_root.empty() || normalized_path.empty()) return false;
    auto parent = normalized_root.begin();
    auto child = normalized_path.begin();
    for (; parent != normalized_root.end() && child != normalized_path.end();
         ++parent, ++child) {
        if (*parent != *child) return false;
    }
    return parent == normalized_root.end() && child != normalized_path.end();
}

bool rebind_project_reference(
    const Job& job, const Phase& phase, const app::worker::Result& result,
    bool outputs_consumed, bool publish_outputs,
    app::worker::ProjectReference& rebound, std::string& error) {
    if (job.project_root.empty()) {
        rebound = static_cast<const app::worker::ProjectReference&>(job);
        return true;
    }
    try {
        const fs::path root = fs::canonical(fs::u8path(job.project_root));
        std::vector<fs::path> outputs;
        for (const std::string& output : result.outputs)
            append_rebind_output(outputs, output, fs::u8path(job.work_dir));
        if (phase.phase == "sfm")
            append_rebind_output(
                outputs,
                result.sparse_path.empty() ? phase.output : result.sparse_path,
                fs::u8path(job.work_dir));
        else if (phase.phase == "prep" && result.outputs.empty())
            append_rebind_output(outputs, phase.output, fs::u8path(job.work_dir));
        else if (phase.phase == "train")
            append_rebind_output(outputs, job.output_dir, fs::u8path(job.work_dir));

        std::vector<fs::path> artifacts;
        for (const fs::path& output : outputs)
            if (path_inside(root, output))
                artifacts.push_back(output);
        const spirula::project::ProjectRevision revision =
            spirula::project::migrate_legacy_workspace(
                root, outputs_consumed ? outputs : std::vector<fs::path>{},
                publish_outputs ? artifacts : std::vector<fs::path>{});
        rebound = app::worker::make_project_reference(root.u8string(),
                                                       revision.name);
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

void append_unique(std::vector<std::string>& out, const std::string& path) {
    if (path.empty()) return;
    const std::string key = canonical_claim_path(path);
    for (const std::string& have : out)
        if (canonical_claim_path(have) == key) return;
    out.push_back(path);
}

std::string phase_json(const Phase& p) {
    std::ostringstream out;
    out << "{\"phase\":" << quote(p.phase)
        << ",\"optional\":" << (p.optional ? "true" : "false")
        << ",\"planned_device\":" << quote(p.planned_device)
        << ",\"planned_device_name\":" << quote(p.planned_device_name)
        << ",\"actual_device\":" << quote(p.actual_device)
        << ",\"actual_device_name\":" << quote(p.actual_device_name)
        << ",\"output\":" << quote(p.output) << ",\"outputs\":[";
    for (size_t i = 0; i < p.outputs.size(); ++i) out << (i ? "," : "") << quote(p.outputs[i]);
    out << "],\"expected_outputs\":[";
    for (size_t i = 0; i < p.expected_outputs.size(); ++i)
        out << (i ? "," : "") << quote(p.expected_outputs[i]);
    out << "],\"args\":[";
    for (size_t i = 0; i < p.args.size(); ++i) out << (i ? "," : "") << quote(p.args[i]);
    out << "],\"payload\":" << quote(p.payload)
        << ",\"dataset_record\":" << quote(p.dataset_record)
        << ",\"outcome\":" << quote(p.outcome)
        << ",\"completed\":" << (p.completed ? "true" : "false")
        << ",\"exit_code\":" << p.exit_code
        << ",\"error\":" << quote(p.error) << "}";
    return out.str();
}

Phase parse_phase(const JsonValue& v) {
    if (v.type != JsonValue::Type::Object) throw std::runtime_error("scheduler state: invalid phase");
    Phase p;
    p.phase = string_field(v, "phase");
    p.optional = bool_field(v, "optional");
    p.planned_device = string_field(v, "planned_device");
    p.planned_device_name = string_field(v, "planned_device_name");
    p.actual_device = string_field(v, "actual_device");
    p.actual_device_name = string_field(v, "actual_device_name");
    p.output = raw_string_field(v, "output");
    p.outputs = path_array(v, "outputs");
    p.expected_outputs = path_array(v, "expected_outputs", false);
    p.args = string_array(v, "args");
    p.payload = string_field(v, "payload");
    p.dataset_record = string_field(v, "dataset_record", false);
    p.outcome = string_field(v, "outcome");
    p.completed = bool_field(v, "completed");
    p.exit_code = int_field(v, "exit_code");
    p.error = string_field(v, "error");
    return p;
}

void write_request_file(const app::worker::Request& r, const fs::path& path) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) throw std::runtime_error("cannot write request file");
    f << "{\n"
      << "  \"schema_version\": " << r.schema_version << ",\n"
      << "  \"project_root\": " << quote(r.project_root) << ",\n"
      << "  \"project_revision\": " << quote(r.project_revision) << ",\n"
      << "  \"project_revision_digest\": "
      << quote(r.project_revision_digest) << ",\n"
      << "  \"metadata_paths\": " << string_array_json(r.metadata_paths) << ",\n"
      << "  \"artifact_paths\": " << string_array_json(r.artifact_paths) << ",\n"
      << "  \"job_id\": " << quote(r.job_id) << ",\n"
      << "  \"attempt_id\": " << quote(r.attempt_id) << ",\n"
      << "  \"phase\": " << quote(r.phase) << ",\n"
      << "  \"device\": " << quote(r.device) << ",\n"
      << "  \"device_name\": " << quote(r.device_name) << ",\n"
      << "  \"work_dir\": " << quote(r.work_dir) << ",\n"
      << "  \"workspace\": " << quote(r.workspace) << ",\n"
      << "  \"result_path\": " << quote(r.result_path) << ",\n"
      << "  \"args\": " << string_array_json(r.args) << ",\n"
      << "  \"expected_outputs\": " << string_array_json(r.expected_outputs) << ",\n"
      << "  \"payload\": " << quote(r.payload) << ",\n"
      << "  \"dataset_record\": " << quote(r.dataset_record) << "\n}\n";
    f.flush();
    if (!f) throw std::runtime_error("cannot flush request file");
}

bool owns_claims(const Job& job) {
    return job.state == JobState::Queued ||
           job.state == JobState::Starting ||
           job.state == JobState::Running ||
           job.state == JobState::Stopping || job.pending_resume;
}

bool normalize_path(const std::string& value, const fs::path& base,
                    std::string& out, std::string& error,
                    bool require_directory = false) {
    if (value.empty() || value.find('\0') != std::string::npos) {
        error = "path is empty or contains NUL";
        return false;
    }
    try {
        std::error_code ec;
        fs::path path = fs::u8path(value);
        if (path.is_relative()) path = base / path;
        path = fs::absolute(path, ec).lexically_normal();
        if (ec) {
            error = "cannot make path absolute: " + ec.message();
            return false;
        }
        const fs::path canonical = fs::weakly_canonical(path, ec);
        if (!ec) path = canonical;
        if (require_directory && !fs::is_directory(path, ec)) {
            error = "work directory is unavailable: " + path.u8string();
            return false;
        }
        out = path.u8string();
        return true;
    } catch (const std::exception& e) {
        error = std::string("invalid path: ") + e.what();
        return false;
    }
}

}  // namespace

const char* to_string(JobState s) {
    switch (s) {
        case JobState::Queued: return "Queued";
        case JobState::Starting: return "Starting";
        case JobState::Running: return "Running";
        case JobState::Stopping: return "Stopping";
        case JobState::Succeeded: return "Succeeded";
        case JobState::Stopped: return "Stopped";
        case JobState::Failed: return "Failed";
        case JobState::Interrupted: return "Interrupted";
        case JobState::Blocked: return "Blocked";
    }
    return "Unknown";
}

std::string canonical_claim_path(const std::string& value) {
    if (value.empty()) return {};
    std::string out, error;
    std::error_code ec;
    const fs::path base = fs::current_path(ec);
    if (ec || !normalize_path(value, base, out, error)) return {};
#ifdef _WIN32
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
#endif
    return out;
}

bool path_claims_conflict(const PathClaim& aa, const PathClaim& bb) {
    if (aa.path.empty() || bb.path.empty()) return false;
    if (!aa.write && !bb.write) return false;
    const fs::path a = fs::u8path(canonical_claim_path(aa.path));
    const fs::path b = fs::u8path(canonical_claim_path(bb.path));
    auto ancestor = [](const fs::path& parent, const fs::path& child) {
        auto i = parent.begin(), j = child.begin();
        for (; i != parent.end() && j != child.end(); ++i, ++j)
            if (*i != *j) return false;
        return i == parent.end();
    };
    return ancestor(a, b) || ancestor(b, a);
}

JobScheduler::JobScheduler(std::string config_dir, std::string exe_path)
    : _config_dir(std::move(config_dir)), _exe_path(std::move(exe_path)) {
    _state_path = (fs::u8path(_config_dir) / "job-state.json").u8string();
    _lock_path = (fs::u8path(_config_dir) / "job-state.lock").u8string();
    std::error_code ec;
    fs::create_directories(fs::u8path(_config_dir), ec);
    acquire_state_lock();
    _dispatcher = std::thread([this] { dispatcher_main(); });
}

JobScheduler::~JobScheduler() {
    shutdown();
    release_state_lock();
}

bool JobScheduler::acquire_state_lock() {
#ifdef _WIN32
    HANDLE h = CreateFileW(fs::u8path(_lock_path).wstring().c_str(), GENERIC_READ | GENERIC_WRITE,
                           0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { _state_error = "scheduler state is owned by another application"; _paused.store(true); return false; }
    _state_lock = h;
    return true;
#else
    _state_lock = ::open(_lock_path.c_str(), O_CREAT | O_RDWR, 0666);
    if (_state_lock < 0 || flock(_state_lock, LOCK_EX | LOCK_NB) != 0) {
        if (_state_lock >= 0) { ::close(_state_lock); _state_lock = -1; }
        _state_error = "scheduler state is owned by another application"; _paused.store(true); return false;
    }
    return true;
#endif
}

void JobScheduler::release_state_lock() {
#ifdef _WIN32
    if (_state_lock) { CloseHandle(static_cast<HANDLE>(_state_lock)); _state_lock = nullptr; }
#else
    if (_state_lock >= 0) { flock(_state_lock, LOCK_UN); ::close(_state_lock); _state_lock = -1; }
#endif
}

void JobScheduler::dispatcher_main() {
    std::unique_lock<std::mutex> lk(_mu);
    for (;;) {
        _cv.wait(lk, [&] {
            if (_shutdown.load()) return true;
            if (has_eligible_job_locked()) return true;
            for (const auto& [_, a] : _active) if (a->finished.load()) return true;
            return false;
        });
        if (_shutdown.load()) return;
        lk.unlock();
        reap_finished();
        dispatch_one();
        lk.lock();
    }
}

std::string JobScheduler::new_job_id() { return "job-" + format_hex(nonce()); }
std::string JobScheduler::new_attempt_id() { return "att-" + format_hex(nonce()); }

std::string JobScheduler::now_iso() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02dZ", tm.tm_year + 1900,
                  tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    return buf;
}

void JobScheduler::set_event_callback(std::function<void(const Event&)> cb) {
    std::lock_guard<std::mutex> lk(_mu); _on_event = std::move(cb);
}

void JobScheduler::set_feature_result_validator(
    FeatureResultValidator validator) {
    std::lock_guard<std::mutex> lk(_mu);
    _feature_result_validator = std::move(validator);
}

void JobScheduler::drain_events() {
    std::deque<Event> events; std::function<void(const Event&)> cb;
    { std::lock_guard<std::mutex> lk(_mu); cb = _on_event; events.swap(_events); }
    if (cb) for (const Event& e : events) cb(e);
}

void JobScheduler::queue_event_locked(const Job& j, const std::string& line, const std::string& err) {
    Event e; e.job_id = j.job_id; e.state = j.state; e.line = line; e.error = err;
    _events.push_back(std::move(e));
    while (_events.size() > 4096) _events.pop_front();
}

void JobScheduler::transition_locked(Job& j, JobState s, std::string err) {
    j.state = s; j.error = std::move(err); queue_event_locked(j);
}

bool JobScheduler::valid_phase_order(const std::vector<Phase>& phases, std::string& error) {
    if (phases.empty()) { error = "workflow has no phases"; return false; }
    int previous = -1;
    bool merge = false;
    size_t work = 0;
    for (size_t i = 0; i < phases.size(); ++i) {
        const Phase& p = phases[i];
        const int rank = phase_rank(p.phase);
        if (rank < 0) { error = "unsupported workflow phase: " + p.phase; return false; }
        if (rank < previous || (rank == previous && rank != kVariantRank)) {
            error = "workflow phases are not ordered"; return false;
        }
        previous = rank;
        if (p.phase == "publish") {
            if (p.optional) { error = "publish phase cannot be optional"; return false; }
        } else {
            ++work;
        }
        merge = merge || p.phase == "merge";
    }
    if (merge && work != 1) { error = "merge phase must stand alone"; return false; }
    return true;
}

bool JobScheduler::migrate_legacy_publish_order(std::vector<Phase>& phases) {
    const auto publish = std::find_if(phases.begin(), phases.end(),
        [](const Phase& phase) { return phase.phase == "publish"; });
    const auto train = std::find_if(phases.begin(), phases.end(),
        [](const Phase& phase) { return phase.phase == "train"; });
    if (publish == phases.end() || train == phases.end() || publish > train)
        return false;
    Phase moved = std::move(*publish);
    phases.erase(publish);
    phases.push_back(std::move(moved));
    std::string error;
    return valid_phase_order(phases, error);
}

JobScheduler::Dependencies JobScheduler::dependencies_locked(const Job& job,
                                                            std::string* error) const {
    Dependencies worst = Dependencies::Satisfied;
    for (const std::string& id : job.depends_on) {
        const auto it = _jobs.find(id);
        if (it == _jobs.end()) {
            if (error) *error = "dependency " + id + " is missing";
            return Dependencies::Failed;
        }
        switch (it->second->state) {
            case JobState::Succeeded: break;
            case JobState::Queued: case JobState::Starting:
            case JobState::Running: case JobState::Stopping:
                worst = Dependencies::Waiting; break;
            default:
                if (error) *error = "dependency " + id + " did not succeed";
                return Dependencies::Failed;
        }
    }
    return worst;
}

// Paths belong to a job once it is admitted -- its leases taken -- not when it
// merely becomes eligible: waiters are admitted in submission order.
bool JobScheduler::holds_claims_locked(const Job& job) const {
    return owns_claims(job) && _claim_leases.count(job.job_id) != 0;
}

bool JobScheduler::claim_paths_locked(const Job& job, std::string& error) const {
    if (job.path_claims.empty()) {
        error = "workflow has no path claims";
        return false;
    }
    bool has_write = false;
    for (size_t i = 0; i < job.path_claims.size(); ++i) {
        const PathClaim& claim = job.path_claims[i];
        if (claim.path.empty()) { error = "empty path claim"; return false; }
        has_write = has_write || claim.write;
        for (size_t k = i + 1; k < job.path_claims.size(); ++k) {
            if (claim.write && job.path_claims[k].write &&
                path_claims_conflict(claim, job.path_claims[k])) {
                error = "workflow write claims overlap";
                return false;
            }
        }
        for (const auto& [id, other] : _jobs) {
            if (id == job.job_id || !holds_claims_locked(*other)) continue;
            for (const PathClaim& theirs : other->path_claims) {
                if (path_claims_conflict(claim, theirs)) {
                    error = "path claim overlaps job " + id;
                    return false;
                }
            }
        }
    }
    if (!has_write) { error = "workflow has no write claim"; return false; }
    return true;
}

bool JobScheduler::acquire_claim_leases_locked(const Job& job,
                                               std::string& error) {
    if (_claim_leases.count(job.job_id)) return true;
    std::vector<std::shared_ptr<OutputLease>> leases;
    for (const PathClaim& claim : job.path_claims) {
        if (!claim.write) continue;
        auto lease = std::make_shared<OutputLease>();
        if (!lease->acquire(fs::u8path(claim.path), error)) return false;
        leases.push_back(std::move(lease));
    }
    if (leases.empty()) {
        error = "workflow has no write claim";
        return false;
    }
    _claim_leases[job.job_id] = std::move(leases);
    return true;
}
void JobScheduler::release_claim_leases_locked(const std::string& job_id) {
    _claim_leases.erase(job_id);
}
std::string JobScheduler::submit(const SubmitOpts& o) {
    if (o.device.empty() || o.device == "auto") return {};
    WorkflowSubmitOpts w;
    static_cast<app::worker::ProjectReference&>(w) =
        static_cast<const app::worker::ProjectReference&>(o);
    w.work_dir = o.work_dir;
    w.path_claims = o.path_claims;
    auto add_claim = [&](const PathClaim& claim) {
        const std::string key = canonical_claim_path(claim.path);
        for (const PathClaim& existing : w.path_claims)
            if (existing.write == claim.write &&
                canonical_claim_path(existing.path) == key)
                return;
        w.path_claims.push_back(claim);
    };
    if (!o.output_dir.empty()) add_claim({o.output_dir, true});
    for (const char* key : {"--data", "--resume"}) {
        const std::string source = arg_value(o.args, key);
        if (!source.empty()) {
            w.source_paths.push_back(source);
            add_claim({source, false});
        }
    }
    Phase p;
    p.phase = o.phase; p.planned_device = o.device; p.planned_device_name = o.device_name;
    p.output = o.output_dir; p.args = o.args; p.payload = o.payload;
    w.phases.push_back(std::move(p));
    w.add_scheduler_publish = false;
    return submit(w);
}

std::string JobScheduler::submit(const WorkflowSubmitOpts& o) {
    if (o.phases.empty()) return {};
    try {
        app::worker::validate_project_reference(
            static_cast<const app::worker::ProjectReference&>(o));
    } catch (...) {
        return {};
    }

    std::vector<Phase> phases = o.phases;
    bool publish_seen = false;
    for (const Phase& phase : phases)
        publish_seen = publish_seen || phase.phase == "publish";
    if (o.add_scheduler_publish && !publish_seen) {
        Phase publish;
        publish.phase = "publish";
        phases.push_back(std::move(publish));
    }
    std::string phase_error;
    if (!valid_phase_order(phases, phase_error)) return {};
    size_t trains = 0;
    for (const Phase& phase : phases) {
        trains += phase.phase == "train";
        if (phase.phase == "merge" && !phase.planned_device.empty()) return {};
        if (!phase.dataset_record.empty() &&
            (o.workspace.empty() || (phase.phase != "prep" && phase.phase != "sfm" &&
                                     phase.phase != "dense" && phase.phase != "geometry")))
            return {};
    }
    auto j = std::make_shared<Job>();
    static_cast<app::worker::ProjectReference&>(*j) =
        static_cast<const app::worker::ProjectReference&>(o);
    j->job_id = new_job_id();
    std::error_code cwd_ec;
    const fs::path cwd = fs::current_path(cwd_ec);
    if (cwd_ec) return {};
    std::string path_error;
    if (!normalize_path(o.work_dir.empty() ? _config_dir : o.work_dir, cwd,
                        j->work_dir, path_error, true))
        return {};
    if (o.workspace.empty()) j->workspace = j->work_dir;
    else if (!normalize_path(o.workspace, fs::u8path(j->work_dir),
                             j->workspace, path_error))
        return {};
    j->source_paths = o.source_paths;
    if (!o.source.empty()) j->source_paths.push_back(o.source);
    for (std::string& source : j->source_paths) {
        std::string normalized;
        if (!normalize_path(source, fs::u8path(j->work_dir), normalized,
                            path_error))
            return {};
        source = std::move(normalized);
    }
    j->options_payload = o.options_payload;
    j->phases = std::move(phases);
    j->path_claims = o.path_claims;
    if (!j->project_root.empty()) {
        const fs::path project_root = fs::u8path(j->project_root);
        auto add_project_claim = [&](const std::string& relative) {
            const std::string path = canonical_claim_path(
                (project_root / fs::u8path(relative)).u8string());
            for (const PathClaim& claim : j->path_claims)
                if (canonical_claim_path(claim.path) == path) return;
            j->path_claims.push_back({path, false});
        };
        for (const std::string& path : j->metadata_paths)
            add_project_claim(path);
        for (const std::string& path : j->artifact_paths)
            add_project_claim(path);
    }
    for (Phase& phase : j->phases) {
        if (phase.phase == "train") {
            // Variants each name their run; one implicit name would be shared.
            if (phase.output.empty() && trains > 1) return {};
            if (phase.output.empty()) {
                set_arg_value(phase.args, "--output-dir-name", j->job_id);
            } else {
                fs::path output = fs::u8path(phase.output);
                if (output.is_relative()) output = fs::u8path(j->work_dir) / output;
                output = output.lexically_normal();
                if (output.filename().empty()) return {};
                set_arg_value(phase.args, "--output-dir-prefix", output.parent_path().u8string());
                set_arg_value(phase.args, "--output-dir-name", output.filename().u8string());
            }
            if (phase.output.empty()) {
                const std::string prefix = arg_value(phase.args, "--output-dir-prefix");
                const std::string name = arg_value(phase.args, "--output-dir-name");
                if (!prefix.empty() && !name.empty()) {
                    fs::path output = fs::u8path(prefix) / fs::u8path(name);
                    if (output.is_relative()) output = fs::u8path(j->work_dir) / output;
                    phase.output = canonical_claim_path(output.u8string());
                }
            }
        }
        if (!phase.output.empty()) {
            std::string normalized;
            if (!normalize_path(phase.output, fs::u8path(j->work_dir),
                                normalized, path_error))
                return {};
            phase.output = std::move(normalized);
        }
        if (phase.phase == "train" && !phase.output.empty()) {
            bool claimed =
                !o.workspace.empty() &&
                path_claims_conflict({j->workspace, true},
                                     {phase.output, true});
            for (const PathClaim& claim : j->path_claims)
                if (claim.write &&
                    path_claims_conflict(claim, {phase.output, true}))
                    claimed = true;
            if (!claimed) j->path_claims.push_back({phase.output, true});
        }
        for (std::string& output : phase.expected_outputs) {
            std::string normalized;
            if (!normalize_path(output, fs::u8path(j->work_dir), normalized,
                                path_error))
                return {};
            output = std::move(normalized);
        }
    }
    j->created_at = now_iso();
    j->state = JobState::Queued;
    j->current_phase = 0;
    j->completed_prefix = 0;
    j->phase = j->phases.front().phase;
    j->device = j->phases.front().planned_device;
    j->device_name = j->phases.front().planned_device_name;
    j->args = j->phases.front().args;
    j->output_dir = j->phases.front().output;
    if (j->phase == "train" && j->output_dir.empty()) {
        if (const fs::path output = training_output_dir(*j); !output.empty()) {
            fs::path resolved = output;
            if (resolved.is_relative()) resolved = fs::u8path(j->work_dir) / resolved;
            j->output_dir = canonical_claim_path(resolved.u8string());
        }
    }
    j->phases.front().output = j->output_dir;
    if (!o.workspace.empty()) {
        const PathClaim workspace_claim{j->workspace, true};
        bool present = false;
        for (const PathClaim& claim : j->path_claims)
            present = present || (claim.write &&
                canonical_claim_path(claim.path) ==
                    canonical_claim_path(workspace_claim.path));
        if (!present) j->path_claims.push_back(workspace_claim);
    }
    for (const std::string& source : j->source_paths) {
        PathClaim source_claim{source, false};
        bool present = false;
        for (const PathClaim& claim : j->path_claims)
            present = present || (!claim.write &&
                canonical_claim_path(claim.path) ==
                    canonical_claim_path(source_claim.path));
        if (!present) j->path_claims.push_back(std::move(source_claim));
    }
    for (PathClaim& claim : j->path_claims) {
        std::string normalized;
        if (!normalize_path(claim.path, fs::u8path(j->work_dir), normalized,
                            path_error))
            return {};
        claim.path = std::move(normalized);
    }
    std::vector<std::string> promised, train_outputs;
    for (size_t i = 0; i < j->phases.size(); ++i) {
        const Phase& phase = j->phases[i];
        if (phase.phase == "train") {
            for (const std::string& other : train_outputs)
                if (canonical_claim_path(other) == canonical_claim_path(phase.output))
                    return {};
            train_outputs.push_back(phase.output);
        }
        if (phase.phase == "mesh" && !phase.args.empty()) {
            std::string model;
            if (!normalize_path(phase.args.front(), fs::u8path(j->work_dir), model,
                                path_error))
                return {};
            for (size_t k = i + 1; k < j->phases.size(); ++k)
                if (j->phases[k].phase == "train" &&
                    canonical_claim_path(j->phases[k].output) == canonical_claim_path(model))
                    return {};
        }
        for (const std::string& output : phase.expected_outputs) {
            const size_t before = promised.size();
            append_unique(promised, output);
            if (promised.size() == before) return {};
            bool covered = false;
            for (const PathClaim& claim : j->path_claims)
                covered = covered || (claim.write && path_within(claim.path, output));
            if (!covered) return {};
        }
    }
    const fs::path dir = fs::u8path(_config_dir) / "jobs" / j->job_id;
    std::lock_guard<std::mutex> lk(_mu);
    if (!_state_error.empty()) return {};
    for (size_t i = 0; i < o.depends_on.size(); ++i) {
        const std::string& id = o.depends_on[i];
        if (!_jobs.count(id) ||
            std::find(o.depends_on.begin(), o.depends_on.begin() + (ptrdiff_t)i, id) !=
                o.depends_on.begin() + (ptrdiff_t)i)
            return {};
    }
    j->depends_on = o.depends_on;
    std::error_code ec;
    fs::create_directories(dir.parent_path(), ec);
    if (ec) return {};
    const bool created = fs::create_directory(dir, ec);
    if (ec || !created) return {};
    j->run_dir = dir.u8string();
    j->path_claims.push_back({j->run_dir, true});
    std::string claim_error;
    bool runnable = true;
    if (dependencies_locked(*j) == Dependencies::Satisfied) {
        runnable = claim_paths_locked(*j, claim_error);
        if (runnable) runnable = acquire_claim_leases_locked(*j, claim_error);
    }
    if (!runnable) {
        j->state = JobState::Blocked;
        j->error = claim_error.empty() ? "workflow paths are unavailable"
                                       : claim_error;
        j->phases.front().outcome = "failed";
        j->phases.front().error = j->error;
    }
    const uint64_t previous_order = _next_order;
    j->order = _next_order++;
    _jobs[j->job_id] = j;
    if (runnable) _queue.push_back(j->job_id);
    queue_event_locked(*j);
    if (!save_locked()) {
        _jobs.erase(j->job_id);
        if (runnable) _queue.pop_back();
        _next_order = previous_order;
        release_claim_leases_locked(j->job_id);
        if (created) fs::remove_all(dir, ec);
        return {};
    }
    _cv.notify_all();
    return j->job_id;
}

std::vector<Job> JobScheduler::list() const {
    std::lock_guard<std::mutex> lk(_mu);
    std::vector<Job> out; out.reserve(_jobs.size());
    for (const auto& [_, j] : _jobs) out.push_back(*j);
    std::sort(out.begin(), out.end(), [](const Job& a, const Job& b) { return a.order < b.order; });
    return out;
}

std::string JobScheduler::state_error() const { std::lock_guard<std::mutex> lk(_mu); return _state_error; }

void JobScheduler::stop_and_save(const std::string& job_id) {
    std::lock_guard<std::mutex> lk(_mu);
    auto it = _active.find(job_id); auto jit = _jobs.find(job_id);
    if (it == _active.end() || jit == _jobs.end()) return;
    if (jit->second->state == JobState::Starting || jit->second->state == JobState::Running) {
        jit->second->state = JobState::Stopping; queue_event_locked(*jit->second); save_locked();
    }
    it->second->pause_requested.store(false, std::memory_order_release);
    it->second->stop.store(true);
}

void JobScheduler::force_stop(const std::string& job_id) {
    std::lock_guard<std::mutex> lk(_mu);
    auto it = _active.find(job_id); auto jit = _jobs.find(job_id);
    if (it == _active.end() || jit == _jobs.end()) return;
    if (jit->second->state == JobState::Starting || jit->second->state == JobState::Running) {
        jit->second->state = JobState::Stopping; queue_event_locked(*jit->second); save_locked();
    }
    it->second->pause_requested.store(false, std::memory_order_release);
    it->second->cancel.store(true);
}

void JobScheduler::cancel(const std::string& job_id) {
    std::lock_guard<std::mutex> lk(_mu);
    auto it = _jobs.find(job_id); if (it == _jobs.end() || it->second->state != JobState::Queued) return;
    _queue.erase(std::remove(_queue.begin(), _queue.end(), job_id), _queue.end());
    transition_locked(*it->second, JobState::Stopped, "cancelled");
    it->second->pending_resume = false;
    release_claim_leases_locked(job_id);
    save_locked();
    _cv.notify_all();  // dependants of a cancelled job are blocked by the dispatcher
}

bool JobScheduler::request_pause(const std::string& job_id) {
    std::lock_guard<std::mutex> lk(_mu);
    if (_shutdown.load(std::memory_order_acquire)) return false;
    const auto attempt = _active.find(job_id);
    const auto job = _jobs.find(job_id);
    if (attempt == _active.end() || job == _jobs.end() ||
        job->second->current_phase >= job->second->phases.size())
        return false;
    const std::string& phase =
        job->second->phases[job->second->current_phase].phase;
    if ((phase != "sfm" && phase != "sfm-extract" && phase != "train") ||
        (job->second->state != JobState::Starting &&
         job->second->state != JobState::Running) ||
        attempt->second->stop.load(std::memory_order_acquire) ||
        attempt->second->cancel.load(std::memory_order_acquire))
        return false;
    attempt->second->pause_requested.store(true, std::memory_order_release);
    return true;
}

bool JobScheduler::request_resume(const std::string& job_id) {
    std::lock_guard<std::mutex> lk(_mu);
    if (_shutdown.load(std::memory_order_acquire)) return false;
    const auto attempt = _active.find(job_id);
    const auto job = _jobs.find(job_id);
    if (attempt == _active.end() || job == _jobs.end() ||
        job->second->current_phase >= job->second->phases.size())
        return false;
    const std::string& phase =
        job->second->phases[job->second->current_phase].phase;
    if ((phase != "sfm" && phase != "sfm-extract" && phase != "train") ||
        (job->second->state != JobState::Starting &&
         job->second->state != JobState::Running) ||
        attempt->second->stop.load(std::memory_order_acquire) ||
        attempt->second->cancel.load(std::memory_order_acquire))
        return false;
    attempt->second->pause_requested.store(false, std::memory_order_release);
    return true;
}

JobPauseStatus JobScheduler::pause_status(const std::string& job_id) const {
    std::lock_guard<std::mutex> lk(_mu);
    const auto attempt = _active.find(job_id);
    const auto job = _jobs.find(job_id);
    if (attempt == _active.end() || job == _jobs.end() ||
        job->second->current_phase >= job->second->phases.size())
        return JobPauseStatus::Running;
    const std::string& phase =
        job->second->phases[job->second->current_phase].phase;
    if ((phase != "sfm" && phase != "sfm-extract" && phase != "train") ||
        (job->second->state != JobState::Starting &&
         job->second->state != JobState::Running) ||
        attempt->second->stop.load(std::memory_order_acquire) ||
        attempt->second->cancel.load(std::memory_order_acquire))
        return JobPauseStatus::Running;
    if (attempt->second->pause_requested.load(std::memory_order_acquire))
        return attempt->second->acknowledged_paused.load(
                   std::memory_order_acquire)
                   ? JobPauseStatus::Paused
                   : JobPauseStatus::Pausing;
    return attempt->second->acknowledged_paused.load(
               std::memory_order_acquire)
               ? JobPauseStatus::Paused
               : JobPauseStatus::Running;
}

void JobScheduler::set_device(const std::string& job_id, const std::string& device, const std::string& device_name) {
    if (device.empty() || device == "auto") return;
    std::lock_guard<std::mutex> lk(_mu);
    auto it = _jobs.find(job_id); if (it == _jobs.end() || it->second->state != JobState::Queued) return;
    Job& j = *it->second;
    for (size_t i = j.current_phase; i < j.phases.size(); ++i) {
        if (!uses_device(j.phases[i].phase)) continue;
        j.phases[i].planned_device = device;
        if (!device_name.empty()) j.phases[i].planned_device_name = device_name;
    }
    if (j.current_phase < j.phases.size()) {
        j.device = j.phases[j.current_phase].planned_device;
        j.device_name = j.phases[j.current_phase].planned_device_name;
    }
    queue_event_locked(j); save_locked(); _cv.notify_all();
}

void JobScheduler::set_device_validator(DeviceValidator validator) { { std::lock_guard<std::mutex> lk(_mu); _device_validator = std::move(validator); } _cv.notify_all(); }

bool JobScheduler::try_reserve_foreground_device(const std::string& device) {
    if (device.empty()) return false;
    std::lock_guard<std::mutex> lk(_mu);
    if (_leases.count(device) || (!_foreground_device.empty() && _foreground_device != device)) return false;
    if (_foreground_device == device) return true;
    std::string error;
    if (!_foreground_lease.try_acquire(device, error)) return false;
    _foreground_device = device; return true;
}

void JobScheduler::set_foreground_device(const std::string& device) {
    {
        std::lock_guard<std::mutex> lk(_mu);
        if (_foreground_device == device) return;
        if (device.empty()) {
            _foreground_device.clear();
            _foreground_lease.release();
        } else {
            if (_leases.count(device)) return;
            DeviceLease lease;
            std::string error;
            if (!lease.try_acquire(device, error)) return;
            _foreground_device = device;
            _foreground_lease = std::move(lease);
        }
    }
    _cv.notify_all();
}

void JobScheduler::retry(const std::string& job_id) {
    {
        std::lock_guard<std::mutex> lk(_mu);
        auto jit = _jobs.find(job_id); if (jit == _jobs.end()) return;
        Job& j = *jit->second;
        if (j.state != JobState::Interrupted && j.state != JobState::Failed && j.state != JobState::Stopped && j.state != JobState::Blocked) return;
        try {
            app::worker::validate_project_reference(
                static_cast<const app::worker::ProjectReference&>(j));
        } catch (const std::exception& e) {
            transition_locked(j, JobState::Blocked, e.what());
            save_locked();
            return;
        }
        std::string claim_error;
        const Dependencies deps = dependencies_locked(j, &claim_error);
        if (deps == Dependencies::Failed ||
            (deps == Dependencies::Satisfied &&
             (!claim_paths_locked(j, claim_error) ||
              !acquire_claim_leases_locked(j, claim_error)))) {
            transition_locked(j, JobState::Blocked, claim_error);
            save_locked();
            return;
        }
        j.attempt_id.clear(); j.error.clear(); j.pending_resume = false;
        if (j.current_phase < j.phases.size()) {

            Phase& p = j.phases[j.current_phase]; p.completed = false; p.outcome = "pending"; p.error.clear(); p.exit_code = -1;
            j.phase = p.phase; j.device = p.planned_device; j.device_name = p.planned_device_name; j.args = p.args; j.output_dir = p.output;
            if (p.phase == "train") {
                const fs::path output = training_output_dir(j);
                try { const ckpt::ResolvedCheckpoint resolved = ckpt::resolve_checkpoint(output); ckpt::check_resumable(resolved.ckpt_dir); set_arg_value(j.args, "--resume", output.u8string()); p.args = j.args; } catch (...) {}
            }
        }
        j.state = JobState::Queued; _queue.push_back(job_id); queue_event_locked(j); save_locked();
    }
    _cv.notify_all();
}

void JobScheduler::remove(const std::string& job_id) {
    std::lock_guard<std::mutex> lk(_mu);
    auto jit = _jobs.find(job_id); if (jit == _jobs.end()) return;
    const Job& j = *jit->second;
    if (j.state == JobState::Running || j.state == JobState::Starting || j.state == JobState::Stopping) return;
    for (const auto& [id, other] : _jobs)
        if (other->state != JobState::Succeeded &&
            std::find(other->depends_on.begin(), other->depends_on.end(), job_id) !=
                other->depends_on.end())
            return;
    release_claim_leases_locked(job_id);
    _jobs.erase(jit); _queue.erase(std::remove(_queue.begin(), _queue.end(), job_id), _queue.end()); save_locked();
}

void JobScheduler::pause_dispatch(bool on) {
    {
        std::lock_guard<std::mutex> lk(_mu);
        _paused.store(on);
    }
    if (!on) _cv.notify_all();
}
bool JobScheduler::dispatch_paused() const { return _paused.load(); }

bool JobScheduler::save() { std::lock_guard<std::mutex> lk(_mu); return save_locked(); }

bool JobScheduler::save_locked() {
    if (!_state_error.empty()) return false;
    auto fail = [this](const char* reason) { _state_error = reason; _paused.store(true); return false; };
    const fs::path tmp = fs::u8path(_state_path + ".tmp");
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return fail("cannot write scheduler state");
        f << "{\n  \"schema_version\": 3,\n  \"jobs\": [\n";
        bool first_job = true;
        for (const auto& [_, jp] : _jobs) {
            const Job& j = *jp;
            if (!first_job) f << ",\n"; first_job = false;
            f << "    {\"order\":" << j.order << ",\"job_id\":" << quote(j.job_id)
              << ",\"project_root\":" << quote(j.project_root)
              << ",\"project_revision\":" << quote(j.project_revision)
              << ",\"project_revision_digest\":"
              << quote(j.project_revision_digest)
              << ",\"metadata_paths\":" << string_array_json(j.metadata_paths)
              << ",\"artifact_paths\":" << string_array_json(j.artifact_paths)
              << ",\"phase\":" << quote(j.phase) << ",\"device\":" << quote(j.device)
              << ",\"device_name\":" << quote(j.device_name) << ",\"work_dir\":" << quote(j.work_dir)
              << ",\"run_dir\":" << quote(j.run_dir) << ",\"output_dir\":" << quote(j.output_dir)
              << ",\"workspace\":" << quote(j.workspace) << ",\"source_paths\":"
              << string_array_json(j.source_paths);
            f << ",\"options_payload\":" << quote(j.options_payload)
              << ",\"created_at\":" << quote(j.created_at) << ",\"state\":" << quote(to_string(j.state))
              << ",\"attempt_id\":" << quote(j.attempt_id) << ",\"error\":" << quote(j.error)
              << ",\"pending_resume\":" << (j.pending_resume ? "true" : "false")
              << ",\"last_exit_code\":" << j.last_exit_code << ",\"completed_prefix\":" << j.completed_prefix
              << ",\"current_phase\":" << j.current_phase << ",\"args\":[";
            for (size_t i = 0; i < j.args.size(); ++i) f << (i ? "," : "") << quote(j.args[i]);
            f << "],\"depends_on\":[";
            for (size_t i = 0; i < j.depends_on.size(); ++i) f << (i ? "," : "") << quote(j.depends_on[i]);
            f << "],\"path_claims\":[";
            for (size_t i = 0; i < j.path_claims.size(); ++i) {
                if (i) f << ',';
                f << "{\"path\":" << quote(j.path_claims[i].path) << ",\"write\":" << (j.path_claims[i].write ? "true" : "false") << '}';
            }
            f << "],\"phases\":[";
            for (size_t i = 0; i < j.phases.size(); ++i) f << (i ? "," : "") << phase_json(j.phases[i]);
            f << "]}";
        }
        f << "\n  ]\n}\n"; f.flush();
        if (!f) { std::error_code ec; fs::remove(tmp, ec); return fail("cannot flush scheduler state"); }
    }
    const fs::path target = fs::u8path(_state_path); std::error_code ec;
    fs::rename(tmp, target, ec);
    if (!ec) return true;
    const fs::path backup = fs::u8path(_state_path + ".bak"); std::error_code backup_ec;
    fs::remove(backup, backup_ec); backup_ec.clear(); fs::rename(target, backup, backup_ec);
    if (backup_ec) { fs::remove(tmp, ec); return fail("cannot replace scheduler state"); }
    std::error_code replace_ec; fs::rename(tmp, target, replace_ec);
    if (replace_ec) { std::error_code restore_ec; fs::rename(backup, target, restore_ec); fs::remove(tmp, ec); return fail("cannot replace scheduler state"); }
    fs::remove(backup, backup_ec); return true;
}

void JobScheduler::load() {
    {
        std::lock_guard<std::mutex> lk(_mu);
        if (!_state_error.empty()) return;
    }
    const fs::path state_path = fs::u8path(_state_path), backup_path = fs::u8path(_state_path + ".bak");
    JsonValue root; std::string load_error; bool found_state = false, found_file = false; int loaded_schema = 0;
    auto read_state = [&](const fs::path& path, std::string& error) {
        const std::string text = read_file(path);
        if (text.empty()) { error = "scheduler state is empty"; return false; }
        try { root = json_parse(text); } catch (...) { error = "cannot parse scheduler state"; return false; }
        if (root.type != JsonValue::Type::Object) { error = "scheduler state root is not an object"; return false; }
        try {
        const JsonValue* schema = root.find("schema_version");
        if (!schema || schema->type != JsonValue::Type::Number || !finite_integer(schema->num) ||
            (schema->num != 1 && schema->num != 2 && schema->num != 3)) {
            error = "unsupported scheduler state schema";
            return false;
        }
        loaded_schema = (int)schema->num;
        const JsonValue* jobs = root.find("jobs");
        if (!jobs || jobs->type != JsonValue::Type::Array) { error = "scheduler state has no jobs array"; return false; }
        std::unordered_set<std::string> ids; std::unordered_set<uint64_t> orders;
        for (const JsonValue& el : jobs->arr) {
            if (el.type != JsonValue::Type::Object) { error = "scheduler state has an invalid job"; return false; }
            const double order = number_field(el, "order");
            const std::string id = string_field(el, "job_id");
            if (!finite_integer(order) || order < 0 || order >= std::ldexp(1.0, 64) || !ids.insert(id).second || !orders.insert((uint64_t)order).second) { error = "scheduler state has an invalid job"; return false; }
            const std::string phase = string_field(el, "phase");
            if (phase_rank(phase) < 0) { error = "scheduler state has an invalid job"; return false; }
            const std::string device = string_field(el, "device");
            if ((uses_device(phase) && device.empty()) || raw_string_field(el, "run_dir").empty() || string_field(el, "created_at").empty()) { error = "scheduler state has an invalid job"; return false; }
            (void)string_array(el, "depends_on", false);
            const std::string state = string_field(el, "state"); try { state_from_string(state); } catch (...) { error = "scheduler state has an invalid job"; return false; }
            if (!finite_integer(number_field(el, "last_exit_code"))) { error = "scheduler state has an invalid job"; return false; }
            if (loaded_schema >= 2) {
                if (loaded_schema == 3) {
                    (void)string_field(el, "project_revision_digest");
                    (void)string_field(el, "project_root");
                    (void)string_field(el, "project_revision");
                    (void)string_array(el, "metadata_paths");
                    (void)string_array(el, "artifact_paths");
                }
                const JsonValue* phases = el.find("phases");
                if (!phases || phases->type != JsonValue::Type::Array || phases->arr.empty()) { error = "scheduler state has no phases"; return false; }
                const double completed = number_field(el, "completed_prefix");
                const double current = number_field(el, "current_phase");
                if (!finite_integer(completed) || completed < 0 || completed > phases->arr.size() ||
                    !finite_integer(current) || current < 0 || current > phases->arr.size() ||
                    completed > current) {
                    error = "scheduler state has invalid phase cursor"; return false;
                }
                std::vector<Phase> persisted_phases;
                persisted_phases.reserve(phases->arr.size());
                for (const JsonValue& p : phases->arr)
                    persisted_phases.push_back(parse_phase(p));
                std::string order_error;
                if (!valid_phase_order(persisted_phases, order_error) &&
                    !migrate_legacy_publish_order(persisted_phases)) {
                    error = "scheduler state has invalid phase order";
                    return false;
                }
                const std::string persisted_root =
                    string_field(el, "project_root", false);
                const std::string persisted_revision =
                    string_field(el, "project_revision", false);
                const std::string persisted_digest =
                    string_field(el, "project_revision_digest", false);
                const std::vector<std::string> persisted_metadata =
                    string_array(el, "metadata_paths", false);
                const std::vector<std::string> persisted_artifacts =
                    string_array(el, "artifact_paths", false);
                if (loaded_schema == 2 &&
                    (!persisted_root.empty() || !persisted_revision.empty() ||
                     !persisted_digest.empty() || !persisted_metadata.empty() ||
                     !persisted_artifacts.empty())) {
                    error = "scheduler state project reference requires schema 3";
                    return false;
                }
                const JsonValue* claims = el.find("path_claims");
                if (!claims || claims->type != JsonValue::Type::Array) { error = "scheduler state has invalid path claims"; return false; }
                for (const JsonValue& c : claims->arr) { if (c.type != JsonValue::Type::Object || raw_string_field(c, "path").empty() || c.find("write") == nullptr) { error = "scheduler state has invalid path claim"; return false; } (void)bool_field(c, "write"); }
            }
        }
        return true;
        } catch (const std::exception& e) {
            error = e.what();
            return false;
        }
    };
    for (const fs::path& candidate : {state_path, backup_path}) {
        std::error_code ec; if (!fs::exists(candidate, ec) || ec) continue; found_file = true;
        if (read_state(candidate, load_error)) { found_state = true; break; }
    }
    if (!found_file) return;
    if (!found_state) { std::lock_guard<std::mutex> lk(_mu); _state_error = load_error.empty() ? "cannot load scheduler state" : load_error; _paused.store(true); return; }
    const JsonValue* jobs = root.find("jobs");
    std::lock_guard<std::mutex> lk(_mu);
    bool load_changed = loaded_schema < 3;
    for (const JsonValue& el : jobs->arr) {
        auto j = std::make_shared<Job>();
        j->order = (uint64_t)number_field(el, "order"); _next_order = std::max(_next_order, j->order + 1);
        j->job_id = string_field(el, "job_id");
        if (loaded_schema >= 2) {
            j->project_root = string_field(el, "project_root", false);
            j->project_revision = string_field(el, "project_revision", false);
            j->project_revision_digest =
                string_field(el, "project_revision_digest", false);
            j->metadata_paths = string_array(el, "metadata_paths", false);
            j->artifact_paths = string_array(el, "artifact_paths", false);
        }
        j->phase = string_field(el, "phase"); j->device = string_field(el, "device");
        j->device_name = string_field(el, "device_name", false); j->work_dir = raw_string_field(el, "work_dir"); j->run_dir = raw_string_field(el, "run_dir");
        j->output_dir = raw_string_field(el, "output_dir"); j->workspace = raw_string_field(el, "workspace", false); j->source_paths = path_array(el, "source_paths", false);
        j->options_payload = string_field(el, "options_payload", false); j->created_at = string_field(el, "created_at"); j->attempt_id = string_field(el, "attempt_id"); j->error = string_field(el, "error");
        j->args = string_array(el, "args");
        j->depends_on = string_array(el, "depends_on", false);
        j->last_exit_code = int_field(el, "last_exit_code");
        j->pending_resume = loaded_schema >= 2 ? bool_field(el, "pending_resume") : false;
        const JobState loaded_job_state = state_from_string(string_field(el, "state"));
        if (loaded_schema == 1) {
            Phase p; p.phase = j->phase; p.planned_device = j->device; p.planned_device_name = j->device_name; p.actual_device = j->device; p.actual_device_name = j->device_name; p.output = j->output_dir; p.args = j->args;
            p.outcome = loaded_job_state == JobState::Succeeded ? "success" : "pending"; p.completed = loaded_job_state == JobState::Succeeded; p.exit_code = j->last_exit_code;
            j->phases.push_back(std::move(p)); j->completed_prefix = j->phases.front().completed ? 1 : 0; j->current_phase = j->completed_prefix;
            if (!j->output_dir.empty()) j->path_claims.push_back({canonical_claim_path(j->output_dir), true});
            if (j->current_phase >= j->phases.size()) j->current_phase = j->phases.size() - 1;
        } else {
            const JsonValue& phases = *field(el, "phases");
            for (const JsonValue& p : phases.arr)
                j->phases.push_back(parse_phase(p));
            j->completed_prefix = (size_t)number_field(el, "completed_prefix");
            j->current_phase = (size_t)number_field(el, "current_phase");
            if (migrate_legacy_publish_order(j->phases)) {
                Phase& publish = j->phases.back();
                const Phase& train = j->phases[j->phases.size() - 2];
                if (train.completed) {
                    publish.output = train.output;
                    publish.outputs = train.outputs;
                    if (publish.outputs.empty() && !publish.output.empty())
                        publish.outputs.push_back(publish.output);
                } else {
                    publish.completed = false;
                    publish.outcome = "pending";
                    publish.output.clear();
                    publish.outputs.clear();
                    publish.error.clear();
                    publish.exit_code = -1;
                }
                j->completed_prefix = 0;
                while (j->completed_prefix < j->phases.size() &&
                       j->phases[j->completed_prefix].completed)
                    ++j->completed_prefix;
                j->current_phase = j->completed_prefix;
                load_changed = true;
            }
            for (const JsonValue& c : field(el, "path_claims")->arr)
                j->path_claims.push_back(
                    {raw_string_field(c, "path"), bool_field(c, "write")});
        }
        JobState s = loaded_job_state;
        if (s == JobState::Starting || s == JobState::Running || s == JobState::Stopping) {
            s = JobState::Interrupted;
            j->pending_resume = true;
            load_changed = true;
        }
        std::string path_error, normalized;
        bool paths_ok = true;
        if (!j->project_root.empty() || !j->project_revision.empty() ||
            !j->project_revision_digest.empty() ||
            !j->metadata_paths.empty() || !j->artifact_paths.empty()) {
            try {
                app::worker::validate_project_reference(
                    static_cast<const app::worker::ProjectReference&>(*j));
            } catch (const std::exception& e) {
                paths_ok = false;
                path_error = e.what();
            }
        }
        if (paths_ok)
            paths_ok = normalize_path(j->work_dir, fs::u8path(_config_dir),
                                      normalized, path_error, true);
        if (paths_ok) j->work_dir = normalized;
        if (paths_ok) {
            paths_ok = normalize_path(j->run_dir, fs::u8path(_config_dir),
                                      normalized, path_error);
            if (paths_ok) j->run_dir = normalized;
        }
        if (paths_ok && !j->workspace.empty()) {
            paths_ok = normalize_path(j->workspace, fs::u8path(j->work_dir),
                                      normalized, path_error);
            if (paths_ok) j->workspace = normalized;
        }
        if (paths_ok && !j->output_dir.empty()) {
            paths_ok = normalize_path(j->output_dir, fs::u8path(j->work_dir),
                                      normalized, path_error);
            if (paths_ok) j->output_dir = normalized;
        }
        for (std::string& source : j->source_paths) {
            if (!paths_ok) break;
            paths_ok = normalize_path(source, fs::u8path(j->work_dir),
                                      normalized, path_error);
            if (paths_ok) source = normalized;
        }
        for (PathClaim& claim : j->path_claims) {
            if (!paths_ok) break;
            paths_ok = normalize_path(claim.path, fs::u8path(j->work_dir),
                                      normalized, path_error);
            if (paths_ok) claim.path = normalized;
        }
        for (Phase& phase : j->phases) {
            if (!paths_ok) break;
            if (!phase.output.empty()) {
                paths_ok = normalize_path(phase.output, fs::u8path(j->work_dir),
                                          normalized, path_error);
                if (paths_ok) phase.output = normalized;
            }
            for (std::string& output : phase.outputs) {
                if (!paths_ok) break;
                paths_ok = normalize_path(output, fs::u8path(j->work_dir),
                                          normalized, path_error);
                if (paths_ok) output = normalized;
            }
            for (std::string& output : phase.expected_outputs) {
                if (!paths_ok) break;
                paths_ok = normalize_path(output, fs::u8path(j->work_dir),
                                          normalized, path_error);
                if (paths_ok) output = normalized;
            }
        }
        if (paths_ok && !j->project_root.empty()) {
            const fs::path project_root = fs::u8path(j->project_root);
            auto add_project_claim = [&](const std::string& relative) {
                const std::string path =
                    canonical_claim_path((project_root / fs::u8path(relative)).u8string());
                bool present = false;
                for (const PathClaim& claim : j->path_claims)
                    present = present ||
                        canonical_claim_path(claim.path) == path;
                if (!present) {
                    j->path_claims.push_back({path, false});
                    load_changed = true;
                }
            };
            for (const std::string& path : j->metadata_paths) add_project_claim(path);
            for (const std::string& path : j->artifact_paths) add_project_claim(path);
        }
        if (!paths_ok) {
            load_changed = true;
            s = JobState::Failed;
            j->pending_resume = false;
            j->error = "invalid persisted path: " + path_error;
            if (j->current_phase < j->phases.size()) {
                j->phases[j->current_phase].outcome = "failed";
                j->phases[j->current_phase].error = j->error;
            }
        }
        j->state = s;
        if (j->current_phase < j->phases.size()) {
            j->phase = j->phases[j->current_phase].phase;
            j->device = j->phases[j->current_phase].planned_device;
            j->device_name = j->phases[j->current_phase].planned_device_name;
            j->args = j->phases[j->current_phase].args;
            j->output_dir = j->phases[j->current_phase].output;
        }
        bool run_claim = false;
        for (const PathClaim& claim : j->path_claims)
            run_claim = run_claim || (claim.write &&
                canonical_claim_path(claim.path) ==
                    canonical_claim_path(j->run_dir));
        if (paths_ok && !run_claim && !j->run_dir.empty()) {
            j->path_claims.push_back({canonical_claim_path(j->run_dir), true});
            load_changed = true;
        }
        _jobs[j->job_id] = j;
    }
    std::vector<std::shared_ptr<Job>> ordered;
    ordered.reserve(_jobs.size());
    for (const auto& [_, job] : _jobs) ordered.push_back(job);
    std::sort(ordered.begin(), ordered.end(),
              [](const auto& a, const auto& b) { return a->order < b->order; });
    for (const auto& job : ordered) {
        for (size_t i = 0; i < job->depends_on.size(); ++i) {
            const std::string& id = job->depends_on[i];
            const auto dep = _jobs.find(id);
            const bool repeated = std::find(job->depends_on.begin(),
                                            job->depends_on.begin() + (ptrdiff_t)i, id) !=
                                  job->depends_on.begin() + (ptrdiff_t)i;
            if (repeated || id == job->job_id ||
                (dep != _jobs.end() && dep->second->order >= job->order)) {
                _state_error = "scheduler state has invalid job dependencies";
                _paused.store(true);
                return;
            }
        }
    }
    std::vector<std::shared_ptr<Job>> admit;
    for (const auto& job : ordered) {
        if (!owns_claims(*job)) continue;
        // Waiting or failed dependencies are settled by the dispatcher.
        if (job->state == JobState::Queued &&
            dependencies_locked(*job) != Dependencies::Satisfied)
            _queue.push_back(job->job_id);
        else admit.push_back(job);
    }
    // Claims are re-taken in submission order: a job holds nothing until it is
    // admitted, so a later job never displaces an earlier one.
    for (const auto& job : admit) {
        std::string lease_error;
        if (!claim_paths_locked(*job, lease_error) ||
            !acquire_claim_leases_locked(*job, lease_error)) {
            job->state = JobState::Blocked;
            job->error = lease_error;
            load_changed = true;
            if (job->current_phase < job->phases.size()) {
                job->phases[job->current_phase].outcome = "failed";
                job->phases[job->current_phase].error = lease_error;
            }
        } else if (job->state == JobState::Queued) {
            _queue.push_back(job->job_id);
        }
    }
    for (auto i = _jobs.begin(); i != _jobs.end(); ++i)
        for (auto j = std::next(i); j != _jobs.end(); ++j)
            for (const PathClaim& a : i->second->path_claims)
                for (const PathClaim& b : j->second->path_claims)
                    if (holds_claims_locked(*i->second) &&
                        holds_claims_locked(*j->second) &&
                        path_claims_conflict(a, b)) {
                        _state_error = "scheduler state has overlapping path claims";
                        _paused.store(true);
                        return;
                    }
    std::sort(_queue.begin(), _queue.end(), [this](const std::string& a, const std::string& b) { return _jobs.at(a)->order < _jobs.at(b)->order; });
    if (load_changed) save_locked();
    _cv.notify_all();
}

bool JobScheduler::has_eligible_job_locked() const {
    if (_paused.load() || _shutdown.load() || !_state_error.empty()) return false;
    for (const std::string& id : _queue) {
        auto it = _jobs.find(id); if (it == _jobs.end() || it->second->state != JobState::Queued) continue;
        const Job& j = *it->second;
        const Dependencies deps = dependencies_locked(j);
        if (deps == Dependencies::Waiting) continue;
        if (deps == Dependencies::Failed) return true;
        if (!_claim_leases.count(j.job_id)) return true;  // newly eligible: admit it
        if (j.current_phase >= j.phases.size()) return true;
        const Phase& p = j.phases[j.current_phase];
        if (!uses_device(p.phase)) return true;
        if (p.planned_device.empty() || p.planned_device == "auto" ||
            (!_leases.count(p.planned_device) &&
             p.planned_device != _foreground_device))
            return true;
    }
    return false;
}

void JobScheduler::reap_finished() {
    std::vector<std::shared_ptr<Attempt>> done;
    { std::lock_guard<std::mutex> lk(_mu); for (auto it = _active.begin(); it != _active.end();) { if (!it->second->finished.load()) { ++it; continue; } done.push_back(it->second); it = _active.erase(it); } }
    for (const auto& att : done) if (att->thread.joinable()) att->thread.join();
}

bool JobScheduler::advance_local_phase_locked(Job& j) {
    while (j.current_phase < j.phases.size() &&
           j.phases[j.current_phase].phase == "publish") {
        Phase& p = j.phases[j.current_phase];
        if (j.completed_prefix != j.current_phase) return false;
        if (j.current_phase == 0) return false;
        // Publication covers the final stage: every variant of it, each of
        // which must still hold what it produced.
        std::vector<std::string> outputs;
        size_t first = j.current_phase;
        while (first > 0 && phase_rank(j.phases[first - 1].phase) ==
                                phase_rank(j.phases[j.current_phase - 1].phase))
            --first;
        for (size_t k = first; k < j.current_phase; ++k) {
            const Phase& done = j.phases[k];
            const bool own_output = done.outputs.empty() || done.phase == "train";
            if (done.outputs.empty() && done.output.empty()) return false;
            std::string error;
            if (own_output && !done.output.empty() && !validate_output(j, done.output, error)) return false;
            for (const std::string& output : done.outputs)
                if (!validate_output(j, output, error)) return false;
            for (const std::string& output : done.expected_outputs)
                if (!app::worker::validate_artifact(output, error)) return false;
            if (own_output) append_unique(outputs, done.output);
            for (const std::string& output : done.outputs) append_unique(outputs, output);
        }
        p.outcome = "success";
        p.completed = true;
        p.error.clear();
        p.output = j.phases[j.current_phase - 1].output;
        p.outputs = std::move(outputs);
        j.completed_prefix++;
        j.current_phase++;
    }
    if (j.current_phase >= j.phases.size()) {
        j.state = JobState::Succeeded;
        j.phase = "publish";
        return true;
    }
    j.phase = j.phases[j.current_phase].phase;
    j.device = j.phases[j.current_phase].planned_device;
    j.device_name = j.phases[j.current_phase].planned_device_name;
    j.args = j.phases[j.current_phase].args;
    j.output_dir = j.phases[j.current_phase].output;
    if (j.phase == "train" && j.output_dir.empty()) {
        if (const fs::path output = training_output_dir(j); !output.empty()) {
            fs::path resolved = output;
            if (resolved.is_relative()) resolved = fs::u8path(j.work_dir) / resolved;
            j.output_dir = canonical_claim_path(resolved.u8string());
            j.phases[j.current_phase].output = j.output_dir;
            bool present = false;
            for (const PathClaim& claim : j.path_claims)
                if (claim.write && canonical_claim_path(claim.path) == canonical_claim_path(j.output_dir))
                    present = true;
            if (!present) j.path_claims.push_back({canonical_claim_path(j.output_dir), true});
        }
    }
    return true;
}

void JobScheduler::dispatch_one() {
    std::shared_ptr<Job> j; std::shared_ptr<Attempt> att;
    {
        std::lock_guard<std::mutex> lk(_mu);
        for (;;) {
            if (!has_eligible_job_locked()) return;
            size_t idx = _queue.size(); bool discarded = false;
            for (size_t i = 0; i < _queue.size(); ++i) {
                auto it = _jobs.find(_queue[i]); if (it == _jobs.end() || it->second->state != JobState::Queued) continue;
                Job& candidate_job = *it->second;
                if (candidate_job.current_phase >= candidate_job.phases.size()) { _queue.erase(_queue.begin() + (ptrdiff_t)i); candidate_job.state = JobState::Succeeded; save_locked(); discarded = true; break; }
                Phase& p = candidate_job.phases[candidate_job.current_phase];
                std::string dependency_error;
                const Dependencies deps = dependencies_locked(candidate_job, &dependency_error);
                if (deps == Dependencies::Waiting) continue;
                if (deps == Dependencies::Failed) { _queue.erase(_queue.begin() + (ptrdiff_t)i); p.error = dependency_error; transition_locked(candidate_job, JobState::Blocked, dependency_error); release_claim_leases_locked(candidate_job.job_id); save_locked(); discarded = true; break; }
                // Admission comes before device availability, in queue order, so a
                // later job cannot take paths an earlier one is waiting on a GPU for.
                if (!_claim_leases.count(candidate_job.job_id)) {
                    std::string admit_error;
                    if (!claim_paths_locked(candidate_job, admit_error) ||
                        !acquire_claim_leases_locked(candidate_job, admit_error)) {
                        if (admit_error.empty()) admit_error = "workflow paths are unavailable";
                        _queue.erase(_queue.begin() + (ptrdiff_t)i); p.error = admit_error; transition_locked(candidate_job, JobState::Blocked, admit_error); save_locked(); discarded = true; break;
                    }
                }
                const bool device = uses_device(p.phase);
                if (device && (_leases.count(p.planned_device) || p.planned_device == _foreground_device)) continue;
                std::string claim_error;
                if (!claim_paths_locked(candidate_job, claim_error)) { _queue.erase(_queue.begin() + (ptrdiff_t)i); p.error = claim_error; transition_locked(candidate_job, JobState::Blocked, claim_error); release_claim_leases_locked(candidate_job.job_id); save_locked(); discarded = true; break; }
                try {
                    app::worker::validate_project_reference(
                        static_cast<const app::worker::ProjectReference&>(candidate_job));
                } catch (const std::exception& e) {
                    _queue.erase(_queue.begin() + (ptrdiff_t)i);
                    p.error = e.what();
                    transition_locked(candidate_job, JobState::Blocked, p.error);
                    release_claim_leases_locked(candidate_job.job_id);
                    save_locked();
                    discarded = true;
                    break;
                }
                if (device && (p.planned_device.empty() || p.planned_device == "auto")) { _queue.erase(_queue.begin() + (ptrdiff_t)i); p.error = "device must be resolved before dispatch"; transition_locked(candidate_job, JobState::Blocked, p.error); release_claim_leases_locked(candidate_job.job_id); save_locked(); discarded = true; break; }
                if (!device && p.phase != "publish" && !p.planned_device.empty()) { _queue.erase(_queue.begin() + (ptrdiff_t)i); p.error = p.phase + " runs on the CPU and takes no device"; transition_locked(candidate_job, JobState::Blocked, p.error); release_claim_leases_locked(candidate_job.job_id); save_locked(); discarded = true; break; }
                if (device && _device_validator) {
                    std::string error; bool valid = false; try { valid = _device_validator(p.planned_device, error); } catch (const std::exception& e) { error = e.what(); }
                    if (!valid) { _queue.erase(_queue.begin() + (ptrdiff_t)i); p.error = error.empty() ? "device is unavailable" : error; transition_locked(candidate_job, JobState::Blocked, p.error); release_claim_leases_locked(candidate_job.job_id); save_locked(); discarded = true; break; }
                }
                idx = i; break;
            }
            if (discarded) continue;
            if (idx == _queue.size()) return;
            j = _jobs[_queue[idx]];
            Phase& p = j->phases[j->current_phase];
            if (p.phase == "publish") {
                _queue.erase(_queue.begin() + (ptrdiff_t)idx);
                if (advance_local_phase_locked(*j)) {
                    if (j->state != JobState::Succeeded) _queue.push_back(j->job_id);
                    else release_claim_leases_locked(j->job_id);
                    queue_event_locked(*j); save_locked();
                } else {
                    transition_locked(*j, JobState::Failed,
                                      "publish phase could not validate prior artifact");
                    if (j->current_phase < j->phases.size())
                        j->phases[j->current_phase].error = j->error;
                    release_claim_leases_locked(j->job_id);
                    save_locked();
                }
                continue;
            }
            auto candidate = std::make_shared<Attempt>();
            auto leases = _claim_leases.find(j->job_id);
            if (leases == _claim_leases.end()) {
                std::string error;
                if (!acquire_claim_leases_locked(*j, error)) {
                    _queue.erase(_queue.begin() + (ptrdiff_t)idx);
                    transition_locked(*j, JobState::Blocked,
                                      error.empty() ? "workflow paths are unavailable" : error);
                    save_locked();
                    continue;
                }
                leases = _claim_leases.find(j->job_id);
            }
            candidate->path_leases = leases->second;
            std::string device_error;
            if (uses_device(p.phase) &&
                !candidate->device_lease.try_acquire(p.planned_device, device_error)) {
                _queue.erase(_queue.begin() + (ptrdiff_t)idx);
                p.error = device_error;
                transition_locked(*j, JobState::Blocked, device_error);
                release_claim_leases_locked(j->job_id);
                save_locked();
                continue;
            }
            candidate->shutdown_grace_ms =
                p.phase == "train" ? 300000 : 30000;
            const JobState previous_state = j->state; const std::string previous_attempt = j->attempt_id; const std::string previous_error = j->error;
            j->attempt_id = new_attempt_id(); p.actual_device = p.planned_device; p.actual_device_name = p.planned_device_name; p.outcome = "running"; j->state = JobState::Starting; j->error.clear();
            if (!save_locked()) { j->state = previous_state; j->attempt_id = previous_attempt; j->error = previous_error; _paused.store(true); return; }
            _queue.erase(_queue.begin() + (ptrdiff_t)idx); if (uses_device(p.phase)) _leases[p.planned_device] = j->job_id;
            queue_event_locked(*j); att = std::move(candidate); att->id = j->attempt_id; att->job_id = j->job_id; att->phase_index = j->current_phase; _active[j->job_id] = att; break;
        }
    }
    try { att->thread = std::thread([this, att] { supervisor_main(att); }); }
    catch (const std::exception& e) { std::lock_guard<std::mutex> lk(_mu); _active.erase(j->job_id); if (j->current_phase < j->phases.size()) j->phases[j->current_phase].error = e.what(); transition_locked(*j, JobState::Failed, e.what()); release_claim_leases_locked(j->job_id); save_locked(); _leases.erase(att->device_lease.device()); att->device_lease.release(); }
}

void JobScheduler::supervisor_main(std::shared_ptr<Attempt> att) {
    std::shared_ptr<Job> j;
    Phase phase;
    FeatureResultValidator feature_validator;
    std::vector<std::string> prep_outputs;
    bool completed_prep = false;
    {
        std::lock_guard<std::mutex> lk(_mu);
        auto it = _jobs.find(att->job_id);
        if (it == _jobs.end() || att->phase_index >= it->second->phases.size()) {
            _leases.erase(att->device_lease.device());
            att->device_lease.release();
            att->finished.store(true);
            _cv.notify_all();
            return;
        }
        j = it->second;
        phase = j->phases[att->phase_index];
        feature_validator = _feature_result_validator;
        if (phase.phase == "sfm" && att->phase_index > 0) {
            const Phase& prep = j->phases[att->phase_index - 1];
            if (prep.phase == "prep" && prep.completed) {
                completed_prep = true;
                prep_outputs = prep.outputs;
            }
        }
        if (j->state == JobState::Starting) {
            j->state = JobState::Running;
            save_locked();
            queue_event_locked(*j);
        }
    }
    const fs::path run_dir = fs::u8path(j->run_dir); const fs::path req_path = run_dir / ("request-" + att->id + ".json"); const fs::path res_path = run_dir / ("result-" + att->id + ".json"); const fs::path log_path = run_dir / ("log-" + att->id + ".txt");
    app::worker::Request request;
    request.schema_version = j->project_root.empty() ? 2 : 3;
    static_cast<app::worker::ProjectReference&>(request) =
        static_cast<const app::worker::ProjectReference&>(*j);
    request.request_path = req_path.u8string();
    request.job_id = j->job_id;
    request.attempt_id = att->id;
    request.phase = phase.phase;
    request.device = phase.planned_device;
    request.device_name = phase.planned_device_name;
    request.work_dir = j->work_dir;
    request.workspace = j->workspace;
    request.result_path = res_path.u8string();
    request.args = phase.args;
    request.payload = phase.payload;
    request.expected_outputs = phase.expected_outputs;
    request.dataset_record = phase.dataset_record;
    try {
        if (completed_prep) bind_prep_masks(request.args, prep_outputs);
        app::worker::validate_request(request);
        write_request_file(request, req_path);
    }
    catch (const std::exception& e) { std::lock_guard<std::mutex> lk(_mu); if (att->phase_index < j->phases.size()) { j->phases[att->phase_index].outcome = "failed"; j->phases[att->phase_index].error = e.what(); } transition_locked(*j, JobState::Failed, e.what()); release_claim_leases_locked(j->job_id); att->finished.store(true); save_locked(); _leases.erase(att->device_lease.device()); att->device_lease.release(); _cv.notify_all(); return; }
    std::ofstream log_file(log_path, std::ios::binary | std::ios::trunc);
    proc::ProcessOptions opts; opts.argv = {_exe_path, "worker", "--request", req_path.u8string()}; opts.cwd = j->work_dir; opts.cancel = &att->cancel; opts.stop = &att->stop; opts.pause_requested = &att->pause_requested; opts.acknowledged_paused = &att->acknowledged_paused; opts.stop_token = "STOP\n"; opts.grace_period_ms = phase.phase == "train" ? 300000 : 30000; opts.env_overrides = {{"SS_WORKER_CONTROL", "1"}, {"SS_CRASH_DIR", j->run_dir}, {"SS_STATE_LOCK_HELD", "1"}};
    bool first_lease = true;
#ifdef _WIN32
    opts.inherit_handles.push_back(att->device_lease.native_handle());
#else
    opts.inherit_fds.push_back(att->device_lease.native_fd());
#endif
    for (const auto& lease : att->path_leases) {
        if (!lease || !lease->valid()) continue;
#ifdef _WIN32
        opts.inherit_handles.push_back(lease->native_handle());
        if (first_lease) opts.env_overrides.push_back({"SS_OUTPUT_LEASE_HANDLE", std::to_string(reinterpret_cast<uintptr_t>(lease->native_handle()))});
#else
        opts.inherit_fds.push_back(lease->native_fd());
        if (first_lease) opts.env_overrides.push_back({"SS_OUTPUT_LEASE_FD", std::to_string(lease->native_fd())});
#endif
        first_lease = false;
    }
    if (!first_lease) opts.env_overrides.push_back({"SS_OUTPUT_LEASE_HELD", "1"});
#ifdef _WIN32
    opts.inherit_handles.push_back(_state_lock);
    opts.env_overrides.push_back({"SS_STATE_LOCK_HANDLE", std::to_string(reinterpret_cast<uintptr_t>(_state_lock))});
#else
    opts.inherit_fds.push_back(_state_lock);
    opts.env_overrides.push_back({"SS_STATE_LOCK_FD", std::to_string(_state_lock)});
#endif
    opts.on_line = [this, &log_file, job_id = att->job_id](const std::string& line) { if (log_file) { log_file << line << '\n'; log_file.flush(); } std::lock_guard<std::mutex> lk(_mu); auto it = _jobs.find(job_id); if (it != _jobs.end()) queue_event_locked(*it->second, line); };
    const proc::ProcessResult process = proc::run_process(opts); if (log_file) log_file.flush();
    app::worker::Result result; bool result_ok = false; std::string message = process.error_message; int exit_code = process.exit_code;
    try { result = app::worker::parse_result(res_path.u8string()); result_ok = result.job_id == att->job_id && result.attempt_id == att->id && result.phase == phase.phase; if (result_ok) { message = result.message.empty() ? message : result.message; exit_code = result.exit_code; } } catch (...) {}
    std::string artifact_error;
    if (result_ok && (result.outcome == "success" || result.outcome == "partial" || result.outcome == "nonmetric")) {
        if (!validate_phase_result(*j, phase, result, feature_validator,
                                   artifact_error)) {
            result_ok = false;
            message = artifact_error;
        }
    }
    const bool has_next_phase = att->phase_index + 1 < j->phases.size();
    const bool outputs_consumed =
        has_next_phase && j->phases[att->phase_index + 1].phase != "publish";
    const bool publish_outputs =
        has_next_phase && j->phases[att->phase_index + 1].phase == "publish";
    const bool needs_rebind = outputs_consumed || publish_outputs;
    app::worker::ProjectReference rebound_reference;
    const bool successful_result =
        result_ok &&
        (result.outcome == "success" || result.outcome == "partial" ||
         result.outcome == "nonmetric") &&
        process.outcome == proc::ProcessOutcome::Success &&
        (exit_code == 0 || (phase.phase == "sfm" &&
                            (exit_code == 3 || exit_code == 4)));
    if (successful_result && needs_rebind &&
        !rebind_project_reference(*j, phase, result, outputs_consumed,
                                  publish_outputs, rebound_reference,
                                  artifact_error)) {
        result_ok = false;
        message = "project reference rebind failed: " + artifact_error;
    }
    {
        std::lock_guard<std::mutex> lk(_mu); auto it = _jobs.find(att->job_id);
        if (it != _jobs.end()) {
            Job& job = *it->second; Phase& saved = job.phases[att->phase_index]; saved.actual_device = phase.planned_device; saved.actual_device_name = phase.planned_device_name; saved.exit_code = exit_code;
            const bool cancelled = process.outcome == proc::ProcessOutcome::Cancelled; const bool stopped = process.outcome == proc::ProcessOutcome::Stopped; const bool spawn = process.outcome == proc::ProcessOutcome::SpawnFailed;
            if (cancelled) { saved.outcome = "interrupted"; saved.error = "force-stopped"; transition_locked(job, JobState::Interrupted, saved.error); job.pending_resume = true; }
            else if (result_ok && (result.outcome == "success" || result.outcome == "partial" || result.outcome == "nonmetric") && process.outcome == proc::ProcessOutcome::Success && (exit_code == 0 || (phase.phase == "sfm" && (exit_code == 3 || exit_code == 4)))) {
                if (needs_rebind && !job.project_root.empty()) {
                    static_cast<app::worker::ProjectReference&>(job) =
                        rebound_reference;
                    const fs::path project_root = fs::u8path(job.project_root);
                    auto add_project_claim = [&](const std::string& relative) {
                        const std::string path = canonical_claim_path(
                            (project_root / fs::u8path(relative)).u8string());
                        for (const PathClaim& claim : job.path_claims)
                            if (canonical_claim_path(claim.path) == path) return;
                        job.path_claims.push_back({path, false});
                    };
                    for (const std::string& path : job.metadata_paths)
                        add_project_claim(path);
                    for (const std::string& path : job.artifact_paths)
                        add_project_claim(path);
                }
                saved.outcome = result.outcome;
                saved.completed = true;
                saved.error.clear();
                saved.outputs = result.outputs;
                if (!result.sparse_path.empty()) {
                    saved.output = result.sparse_path;
                    saved.outputs.push_back(result.sparse_path);
                }
                for (const std::string& output : phase.expected_outputs)
                    append_unique(saved.outputs, output);
                job.completed_prefix =
                    std::max(job.completed_prefix, att->phase_index + 1);
                job.current_phase = att->phase_index + 1;
                job.attempt_id.clear();
                job.pending_resume = false;
                if (advance_local_phase_locked(job)) {
                    if (job.state != JobState::Succeeded) {
                        job.state = JobState::Queued;
                        _queue.push_back(job.job_id);
                    } else {
                        release_claim_leases_locked(job.job_id);
                    }
                    queue_event_locked(job);
                } else {
                    saved.error = "workflow could not advance";
                    transition_locked(job, JobState::Failed, saved.error);
                    release_claim_leases_locked(job.job_id);
                }
            } else if (result_ok && result.outcome == "stopped" && (process.outcome == proc::ProcessOutcome::Success || stopped)) { saved.outcome = "stopped"; saved.error = result.message; transition_locked(job, JobState::Stopped, saved.error); job.pending_resume = true; }
            else { saved.outcome = spawn ? "spawn_failed" : "failed"; saved.error = message.empty() ? "worker exited " + std::to_string(exit_code) : message; transition_locked(job, JobState::Failed, saved.error); release_claim_leases_locked(job.job_id); }
            job.last_exit_code = exit_code; if (job.current_phase < job.phases.size()) { job.phase = job.phases[job.current_phase].phase; job.device = job.phases[job.current_phase].planned_device; job.device_name = job.phases[job.current_phase].planned_device_name; job.args = job.phases[job.current_phase].args; job.output_dir = job.phases[job.current_phase].output; }
        }
        att->finished.store(true); save_locked();
        _leases.erase(att->device_lease.device());
        att->device_lease.release();
    }
    _cv.notify_all();
}

void JobScheduler::shutdown() {
    {
        std::lock_guard<std::mutex> lk(_mu);
        if (_shutdown.exchange(true)) return;
    }
    _cv.notify_all(); if (_dispatcher.joinable()) _dispatcher.join();
    std::vector<std::shared_ptr<Attempt>> live; { std::lock_guard<std::mutex> lk(_mu); for (auto& [_, a] : _active) live.push_back(a); }
    for (auto& a : live) {
        a->pause_requested.store(false, std::memory_order_release);
        a->stop.store(true);
    }
    int grace_ms = 0;
    for (const auto& a : live)
        grace_ms = std::max(grace_ms, a->shutdown_grace_ms);
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::milliseconds(grace_ms);
    for (;;) { bool done = true; for (const auto& a : live) done = done && a->finished.load(); if (done || std::chrono::steady_clock::now() >= deadline) break; std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
    for (auto& a : live) if (!a->finished.load()) a->cancel.store(true);
    for (auto& a : live) if (a->thread.joinable()) a->thread.join();
    std::lock_guard<std::mutex> lk(_mu); save_locked();
}

}  // namespace app::sched
