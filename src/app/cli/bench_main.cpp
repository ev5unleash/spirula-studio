#include "app/AppPaths.h"
#include "app/Tools.h"
#include "app/TrainerCore.h"
#include "app/cli/TrainConfigArgs.h"
#include "app/gui/Subprocess.h"
#include "backend/api/BackendRuntime.h"
#include "config/TrainConfigJson.h"
#include "core/AtomicFile.h"
#include "core/Sha256.h"
#include "data/JsonWrite.h"
#include "i18n/Locale.h"
#include "i18n/catalog/Bench.h"
#include "i18n/catalog/Cli.h"
#include "i18n/catalog/Log.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <optional>
#include <set>
#include <string_view>
#include <utility>

namespace {

using namespace spirula;
using i18n::format;
namespace fs = std::filesystem;
namespace bmsg = i18n::msg::bench;
namespace cmsg = i18n::msg::cli;
namespace lmsg = i18n::msg::log;

struct Options {
    TrainConfig cfg;
    TrainProbeWindow window{};
    std::string device;
    bool all = false;
    fs::path output;
    std::vector<std::string> forward;
};

bool wants_help(std::string_view arg) { return arg == "--help" || arg == "-h"; }

void print_help(const char* command) {
    const TrainProbeWindow w{};
    std::printf("%s DATASET (--device SELECTOR | --devices all) [-o PATH] [OPTIONS]\n\n", command);
    for (const auto& s : {std::string(bmsg::device_mode.get()), std::string(cmsg::train_device_help.get()),
                          std::string(bmsg::settings_help.get()), std::string(bmsg::counts_help.get()),
                          format(bmsg::window_help, {w.warmup_steps, w.timed_steps, w.views}),
                          std::string(bmsg::output_help.get())}) {
        for (const auto& line : i18n::wrap(s, 76)) std::puts(line.c_str());
        std::puts("");
    }
}

[[noreturn]] void bad_flag(const std::string& flag, std::string_view value = {}) {
    throw std::runtime_error(format(lmsg::err_bad_flag_value, {flag, std::string(value)}));
}

bool set_train_flag(TrainConfig& cfg, int argc, char** argv, int& i,
                    std::set<std::string>& seen) {
    std::string key = argv[i];
    if (key.rfind("--", 0) != 0) return false;
    const size_t eq = key.find('=');
    if (eq == std::string::npos) return train_cli::set_config_field(cfg, key, argc, argv, i, seen);
    const char* tokens[] = {argv[i], argv[i] + eq + 1};
    int at = 0;
    return train_cli::set_config_field(cfg, key.substr(0, eq), 2, tokens, at, seen);
}

constexpr std::string TrainConfig::* kDatasetPaths[] = {
    &TrainConfig::image_dir, &TrainConfig::mask_dir, &TrainConfig::depth_dir,
    &TrainConfig::normal_dir, &TrainConfig::seed_pointcloud, &TrainConfig::colmap_recon_dir,
    &TrainConfig::metashape_xml, &TrainConfig::metashape_ply, &TrainConfig::metashape_psx,
    &TrainConfig::roi_region, &TrainConfig::partition,
};

fs::path portable_path(std::string s) {
    if ((s.size() > 1 && s[1] == ':') || s.rfind("\\\\", 0) == 0)
        std::replace(s.begin(), s.end(), '\\', '/');
    return fs::path(s).lexically_normal();
}

fs::path relative_inside(const fs::path& path, const fs::path& root) {
    if (path.empty() || root.empty()) return {};
    auto relative = path.lexically_relative(root);
    return relative.empty() || *relative.begin() == ".." ? fs::path{} : relative;
}

fs::path outside_dataset(const fs::path& path, const std::string& dataset) {
    const auto output = fs::weakly_canonical(fs::absolute(path));
    const auto root = fs::canonical(dataset);
    for (auto p = output; !p.empty(); p = p.parent_path()) {
        if (p == root)
            throw std::runtime_error(format(bmsg::output_inside, {path.string()}));
        if (p == p.root_path()) break;
        if (fs::exists(p) && fs::equivalent(p, root))
            throw std::runtime_error(format(bmsg::output_inside, {path.string()}));
    }
    return output;
}

std::optional<Options> parse_args(int argc, char** argv) {
    if (argc > 1 && wants_help(argv[1])) {
        print_help(argv[0]);
        return std::nullopt;
    }
    if (argc < 2 || !argv[1][0] || argv[1][0] == '-')
        throw std::runtime_error(bmsg::dataset_required.get());
    Options opts;
    const auto dataset = fs::absolute(argv[1]).lexically_normal();
    opts.forward.push_back(dataset.string());
    std::string preset, config;
    std::optional<int> low;
    bool device_set = false;
    TrainConfig flags;
    std::set<std::string> ignored;
    std::vector<int> train_flags;
    for (int i = 2; i < argc; ++i) {
        const int start = i;
        const std::string arg = argv[i];
        if (wants_help(arg)) {
            print_help(argv[0]);
            return std::nullopt;
        }
        const size_t eq = arg.find('=');
        const std::string key = arg.substr(0, eq);
        auto take = [&]() -> std::string {
            if (eq != std::string::npos) return arg.substr(eq + 1);
            if (i + 1 == argc) bad_flag(key);
            return argv[++i];
        };
        if (key == "--device" || key == "--devices") {
            const std::string value = take();
            if (device_set || value.empty() || (key == "--devices" && value != "all"))
                throw std::runtime_error(bmsg::device_mode.get());
            device_set = true;
            opts.all = key == "--devices";
            if (!opts.all) opts.device = value;
            continue;
        }
        if (key == "--output" || key == "-o") {
            opts.output = take();
            if (opts.output.empty()) bad_flag(key);
            continue;
        }
        if (key == "--config" || key == "--preset") {
            auto& target = key == "--config" ? config : preset;
            if ((target = take()).empty()) bad_flag(key);
        } else if (key == "--low-splats") train_cli::parse_token(low.emplace(), "low-splats", take());
        else if (key == "--views") train_cli::parse_token(opts.window.views, "views", take());
        else if (key == "--steps") train_cli::parse_token(opts.window.timed_steps, "steps", take());
        else if (key == "--warmup") train_cli::parse_token(opts.window.warmup_steps, "warmup", take());
        else {
            train_flags.push_back(i);
            if (!set_train_flag(flags, argc, argv, i, ignored)) bad_flag(key, arg);
        }
        for (int j = start; j <= i; ++j) opts.forward.emplace_back(argv[j]);
    }
    if (!device_set || (opts.all && opts.output.empty()))
        throw std::runtime_error(bmsg::device_mode.get());

    const JsonValue saved = config.empty() ? JsonValue{} : json_parse_file(config);
    const JsonValue* nested = saved.find("config");
    const JsonValue& fields = nested ? *nested : saved;
    if (!config.empty() && !train_config_json_has_fields(fields))
        throw std::runtime_error(format(bmsg::bad_config, {config}));
    if (!preset.empty()) {
        if (!train_apply_preset(opts.cfg, preset)) bad_flag("--preset", preset);
    } else {
        const auto* base = saved.find("base_preset");
        if (!base) base = saved.find("preset");
        if (base) train_apply_preset(opts.cfg, base->as_string());
    }
    train_config_from_json(fields, opts.cfg);
    const auto old_root = portable_path(opts.cfg.data);
    for (const auto member : kDatasetPaths) {
        auto& path = opts.cfg.*member;
        if (auto rel = relative_inside(portable_path(path), old_root); !rel.empty())
            path = (dataset / rel).string();
    }
    opts.cfg.resume.clear();
    opts.cfg.init_ply.clear();
    std::set<std::string> seen;
#define SS_BENCH_FILE_FLAG(type, member, default_, section, tier, choices) \
    if (fields.has(#member)) seen.insert(#member);
    SS_CONFIG_FIELDS(SS_BENCH_FILE_FLAG)
#undef SS_BENCH_FILE_FLAG
    for (int i : train_flags) set_train_flag(opts.cfg, argc, argv, i, seen);
    if (!opts.cfg.resume.empty() || !opts.cfg.init_ply.empty())
        throw std::runtime_error(bmsg::seed_only.get());
    opts.cfg.data = dataset.string();
    train_resolve_macros(opts.cfg, seen);

    constexpr int million = 1000000;
    opts.window.high_splats = opts.cfg.cap_max;
    opts.window.low_splats = low.value_or(opts.cfg.cap_max > million ? million : opts.cfg.cap_max / 2);
    if (opts.window.low_splats <= 0 || opts.window.low_splats >= opts.window.high_splats)
        throw std::runtime_error(bmsg::bad_counts.get());
    if (opts.window.views <= 0 || opts.window.warmup_steps <= 0 || opts.window.timed_steps <= 0 ||
        (int64_t)opts.window.warmup_steps + opts.window.timed_steps > opts.cfg.num_iterations)
        throw std::runtime_error(bmsg::bad_window.get());
    if (!opts.output.empty()) opts.output = outside_dataset(opts.output, opts.cfg.data);
    if (!opts.all && !opts.output.empty() && fs::is_directory(opts.output)) bad_flag("--output", opts.output.string());
    return opts;
}

std::string settings_hash(TrainConfig cfg, const TrainProbeWindow& w) {
    const auto root = portable_path(cfg.data);
    for (const auto member : kDatasetPaths) {
        const auto path = portable_path(cfg.*member);
        const auto relative = relative_inside(path, root);
        cfg.*member = (relative.empty() ? path : relative).generic_string();
    }
    JsonWriter settings(false);
    settings.object().field("bench_version", 2).field("low_splats", w.low_splats)
        .field("high_splats", w.high_splats).field("views", w.views)
        .field("warmup", w.warmup_steps).field("steps", w.timed_steps);
    for (const auto& [key, value] : train_config_json_pairs(cfg)) {
        const std::string_view name(key);
        if (name == "data" || name == "cache_images" ||
            name == "output_dir_prefix" || name == "output_dir_name" ||
            name == "finish_command" || name == "log_performance" || name == "disable_viewer" ||
            name == "viewer_port" || name == "viewer_host" ||
            name == "keep_viewer_alive" || name == "lpips_checkpoints") continue;
        settings.field_raw(key, value);
    }
    const auto encoded = settings.end().str();
    Sha256 sha;
    sha.update(reinterpret_cast<const uint8_t*>(encoded.data()), encoded.size());
    return sha.hex();
}

std::pair<double, double> fit_times(double lo, double hi, double n_lo, double n_hi) {
    if (!std::isfinite(lo) || !std::isfinite(hi) || lo <= 0 || hi <= 0)
        throw std::runtime_error(bmsg::invalid_timing.get());
    if (hi <= lo) return {(lo + hi) / 2, 0};
    const double b = (hi - lo) / (n_hi - n_lo);
    const double a = lo - b * n_lo;
    // If noise pushes the intercept below zero, fit on the feasible axis.
    if (a < 0) return {0, (n_lo * lo + n_hi * hi) / (n_lo * n_lo + n_hi * n_hi)};
    return {a, b};
}

int probe_device(const Options& opts) {
    if (!backend::device_select_identity(opts.device.c_str()))
        throw std::runtime_error(backend::device_selection_error());
    const auto device = backend::device_info(backend::device_current());
    if (device.uuid.empty()) throw std::runtime_error(bmsg::no_devices.get());
    std::fprintf(stderr, "%s (%s)\n", device.name, device.uuid.c_str());

    TrainerSession session;
    session.cfg = opts.cfg;
    session.cfg.partition_budget = "full";
    session.cfg.output_dir_name.clear();
    session.cfg.output_dir_prefix.clear();
    session.log_fn = [](const std::string& s) { std::fprintf(stderr, "%s\n", s.c_str()); };
    session.check_config();
    session.load_dataset();
    fs::path scratch;
    if (!opts.output.empty()) {
        fs::path artifacts = opts.output;
        artifacts += ".bench";
        scratch = outside_dataset(TrainPerfLog::new_session_dir(artifacts), opts.cfg.data);
    }
    const auto& w = opts.window;
    const auto [lo, hi] = session.benchmark(w, scratch);
    const auto [a, b] = fit_times(lo, hi, w.low_splats, w.high_splats);
    JsonWriter result;
    result.object().field("device_name", device.name).field("device_uuid", device.uuid)
        .field("driver", device.driver).field("settings_hash", settings_hash(session.cfg, w))
        .field("training_settings_hash", session.calibration_workload_key)
        .field("a", a).field("b", b).field("low_splats", w.low_splats).field("high_splats", w.high_splats)
        .field("low_seconds_per_step", lo).field("high_seconds_per_step", hi)
        .field("warmup_steps", w.warmup_steps).field("timed_steps", w.timed_steps).end();
    const auto text = result.str();
    if (!opts.output.empty() && !write_file_atomic(opts.output, text.data(), text.size()))
        throw std::runtime_error(format(bmsg::write_error, {opts.output.string()}));
    return std::fputs(text.c_str(), stdout) == EOF || std::fflush(stdout) != 0 ? 1 : 0;
}

int probe_all(const Options& opts) {
    const auto exe = app::exe_path();
    if (exe.empty()) throw std::runtime_error(format(bmsg::device_failed, {app::kToolBench, gui::kSpawnFailed}));
    std::vector<std::string> child{exe, app::kToolBench, "--lang", i18n::code(i18n::current())};
    child.insert(child.end(), opts.forward.begin(), opts.forward.end());
    child.insert(child.end(), {"--device", "", "--output", ""});
    const std::atomic<bool> cancel{false};
    std::set<std::string> devices;
    bool ok = true;
    fs::create_directories(opts.output);
    for (int i = 0, n = backend::device_count(); i < n; ++i) {
        const auto d = backend::device_info(i);
        if (!d.usable || d.uuid.empty()) {
            std::fprintf(stderr, "%s: %s\n", d.name, cmsg::device_unusable.get());
            continue;
        }
        if (!devices.insert(d.uuid).second) continue;
        child[child.size() - 3] = d.uuid;
        child.back() = (opts.output / (d.uuid.substr(5) + ".json")).string();
        const int rc = gui::run_process(child, {}, [](const std::string& line) { std::puts(line.c_str()); }, cancel);
        if (rc != 0) {
            std::fprintf(stderr, "%s\n", format(bmsg::device_failed, {d.uuid, rc}).c_str());
            ok = false;
        }
    }
    if (devices.empty()) throw std::runtime_error(bmsg::no_devices.get());
    return ok ? 0 : 1;
}

}  // namespace

int spirula_bench_main(int argc, char** argv) {
    try {
        const auto opts = parse_args(argc, argv);
        if (!opts) return 0;
        return opts->all ? probe_all(*opts) : probe_device(*opts);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", format(cmsg::error_line, {e.what()}).c_str());
        return 1;
    }
}
