// `spirula partition` -- split a dataset into parts that train separately
// (data/ScenePartition.h) and merge the trained parts back into one model
// (checkpoint/SplatMerge.h). Host-only; every build has it.

#include "app/Tools.h"

#include "app/FlagValues.h"
#include "checkpoint/SplatMerge.h"
#include "checkpoint/SplatPly.h"
#include "data/DatasetParser.h"
#include "data/RoiDocument.h"
#include "data/ScenePartition.h"
#include "data/SparseEdit.h"
#include "i18n/Locale.h"
#include "i18n/catalog/Partition.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
namespace P = spirula::i18n::msg::partition;

using spirula::i18n::format;

namespace {

void help_row(const char* flags, const spirula::i18n::Msg& m, int col = 30) {
    std::string left = std::string("    ") + flags;
    if (spirula::i18n::display_width(left) >= col + 4) {
        std::fprintf(stderr, "%s\n", left.c_str());
        left.clear();
    }
    left = spirula::i18n::pad_to(left, col + 4);
    for (const std::string& line : spirula::i18n::wrap(m.get(), 86 - col - 4)) {
        std::fprintf(stderr, "%s%s\n", left.c_str(), line.c_str());
        left.assign((size_t)col + 4, ' ');
    }
}

void usage() {
    const std::string prog = app::program_name();
    std::fprintf(stderr, "%s -- %s\n\n", prog.c_str(), P::tagline.get());
    std::fprintf(stderr, "    %s split <dataset> [options]\n", prog.c_str());
    std::fprintf(stderr, "    %s --rebalance <partition.json> -o <file> [--history-loader cpu|disk]\n", prog.c_str());
    std::fprintf(stderr, "    %s merge <partition.json> [options]\n\n", prog.c_str());
    for (const std::string& l : spirula::i18n::wrap(P::usage_intro.get(), 80))
        std::fprintf(stderr, "    %s\n", l.c_str());
    std::fputc('\n', stderr);
    for (const std::string& l : spirula::i18n::wrap(P::experimental_budgets.get(), 80))
        std::fprintf(stderr, "    %s\n", l.c_str());
    std::fprintf(stderr, "\n%s\n", P::head_split.get());
    help_row("--parts <n>", P::opt_parts);
    help_row("--weights <w1> <w2> ...", P::opt_weights);
    help_row("--speeds <a.json> <b.json> ...", P::opt_speeds);
    help_row("--history-loader cpu|disk", P::opt_history_loader);
    help_row("--full-steps <n> --full-cap <n>", P::opt_full_budget);
    help_row("--keep-fraction <fraction>", P::opt_keep_fraction);
    help_row("--max-images <n>", P::opt_max_images);
    help_row("--method graph|viewgraph|voronoi", P::opt_method);
    help_row("--ring <fraction>", P::opt_ring);
    help_row("--ring-min-points <n>", P::opt_ring_min);
    help_row("--max-seeds <n>", P::opt_max_seeds);
    help_row("--max-projected-points <n>", P::opt_max_projected);
    help_row("--projection-depth-slack <fraction>", P::opt_projection_depth);
    help_row("--source auto|tracks|projection|proximity", P::opt_source);
    help_row("--roi-region <name|file|off>", P::opt_roi_region);
    help_row("-o, --output <file>", P::opt_output);
    std::fprintf(stderr, "\n%s\n", P::head_merge.get());
    help_row("--runs <dir>", P::opt_runs);
    help_row("--part <k> <run|ply>", P::opt_merge_part);
    help_row("-o, --output <file>", P::opt_merge_output);
    std::fprintf(stderr, "\n%s --lang <code>\n", P::label_common.get());
}

int bad_value(const char* value, const char* flag) {
    std::fprintf(stderr, "%s\n", format(P::err_bad_value, {value, flag}).c_str());
    return 2;
}

bool parse_int(const char* value, int& out, int min) {
    char* end = nullptr;
    const long long x = std::strtoll(value, &end, 10);
    if (end == value || *end || x < min || x > std::numeric_limits<int>::max()) return false;
    out = (int)x;
    return true;
}

bool valid_history_loader(const std::string& mode) {
    return mode == "disk" || mode == "cpu";
}

void load_history(spirula::PartitionHistory& history, size_t part, const std::string& bench_path,
                  const fs::path& manifest_dir = {}) {
    if (bench_path.empty()) return;
    fs::path path(spirula::partition_calibration_path(bench_path));
    std::error_code ec;
    if (path.is_relative() && !manifest_dir.empty() && !fs::exists(path, ec))
        path = manifest_dir / path;
    if (!fs::exists(path, ec)) return;
    spirula::PartitionCalibration record;
    try {
        record = spirula::read_partition_calibration(path.string());
    } catch (const std::runtime_error&) {
        return;
    }
    if (!record.usable()) return;
    history.parts.resize(part + 1);
    history.parts[part] = std::move(record);
}

void print_budget(int k, const spirula::PartitionPartBudget& b) {
    char seconds[64] = "-";
    if (b.predicted_seconds)
        std::snprintf(seconds, sizeof seconds, "%.6g [%s]", *b.predicted_seconds, b.predicted_source.c_str());
    std::printf("%s\n", format(P::log_part_budget, {k, b.steps, b.cap, seconds}).c_str());
}

int run_split(int argc, char** argv) {
    spirula::PartitionOptions opt;
    std::string dataset, output, roi_setting, history_loader;
    std::vector<std::string> speed_paths;
    auto budget = [&]() -> spirula::PartitionBudgetOptions& {
        return opt.budget ? *opt.budget : opt.budget.emplace();
    };
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&]() -> const char* {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "%s needs a value\n", a.c_str());
                std::exit(2);
            }
            return argv[++i];
        };
        if (a == "--help" || a == "-h") { usage(); return 0; }
        else if (a == "--parts") {
            const char* value = next();
            if (!parse_int(value, opt.parts, 0)) return bad_value(value, "--parts");
        }
        else if (a == "--weights" || a == "--speeds") {
            if (!speed_paths.empty() || (opt.budget && !opt.budget->weights.empty()) ||
                i + 1 >= argc || argv[i + 1][0] == '-')
                return bad_value("", a.c_str());
            auto& b = budget();
            while (i + 1 < argc && argv[i + 1][0] != '-') {
                const char* value = next();
                if (a == "--speeds") {
                    speed_paths.emplace_back(value);
                } else {
                    const char* start = value;
                    for (;;) {
                        char* end = nullptr;
                        const double x = std::strtod(start, &end);
                        if (end == start || (*end && *end != ',') || !std::isfinite(x) || x <= 0)
                            return bad_value(value, a.c_str());
                        b.weights.push_back(x);
                        if (*end == '\0') break;
                        start = end + 1;
                    }
                }
            }
        }
        else if (a == "--history-loader") {
            history_loader = next();
            if (!valid_history_loader(history_loader)) return bad_value(history_loader.c_str(), a.c_str());
        }
        else if (a == "--full-steps" || a == "--full-cap") {
            auto& b = budget();
            const char* value = next();
            if (!parse_int(value, a == "--full-steps" ? b.full_steps : b.full_cap, 1))
                return bad_value(value, a.c_str());
        }
        else if (a == "--keep-fraction") {
            const char* value = next();
            char* end = nullptr;
            auto& b = budget();
            b.keep_fraction = std::strtod(value, &end);
            if (end == value || *end || !(b.keep_fraction > 0 && b.keep_fraction <= 1))
                return bad_value(value, a.c_str());
        }
        else if (a == "--max-images") app::number_flag(opt.max_images, next(), a);
        else if (a == "--ring") app::number_flag(opt.ring_fraction, next(), a);
        else if (a == "--ring-min-points") app::number_flag(opt.ring_min_points, next(), a);
        else if (a == "--max-seeds") app::number_flag(opt.max_seeds, next(), a);
        else if (a == "--max-projected-points") {
            app::number_flag(opt.max_projected_points, next(), a);
            if (opt.max_projected_points < 1) return bad_value("", "--max-projected-points");
        }
        else if (a == "--projection-depth-slack") {
            const char* value = next();
            char* end = nullptr;
            opt.projection_depth_slack = std::strtof(value, &end);
            if (end == value || *end || !std::isfinite(opt.projection_depth_slack) || opt.projection_depth_slack < 0)
                return bad_value(value, "--projection-depth-slack");
        }
        else if (a == "--method") {
            const char* v = next();
            if (!spirula::partition_method_from_name(v, opt.method)) return bad_value(v, "--method");
        }
        else if (a == "--source") {
            const char* v = next();
            if (!spirula::covisibility_source_from_name(v, opt.source)) return bad_value(v, "--source");
        } else if (a == "--roi-region") roi_setting = next();
        else if (a == "-o" || a == "--output") output = next();
        else if (!a.empty() && a[0] == '-') {
            std::fprintf(stderr, "unknown option '%s'\n\n", a.c_str());
            usage();
            return 2;
        } else if (dataset.empty()) dataset = a;
        else { usage(); return 2; }
    }
    if (dataset.empty()) {
        std::fprintf(stderr, "%s\n", format(P::err_usage, {app::program_name()}).c_str());
        return 2;
    }
    if (opt.parts < 0 || opt.max_images < 1 || opt.max_seeds < 1000 || opt.ring_fraction < 0)
        return bad_value("", opt.parts < 0 ? "--parts" : opt.max_images < 1 ? "--max-images"
                                          : opt.max_seeds < 1000 ? "--max-seeds" : "--ring");

    if (!history_loader.empty() && speed_paths.empty()) return bad_value(history_loader.c_str(), "--history-loader");
    if (opt.budget) {
        auto& b = *opt.budget;
        const size_t count = b.weights.empty() ? speed_paths.size() : b.weights.size();
        if (opt.method != spirula::PartitionMethod::ViewGraph)
            return bad_value(spirula::partition_method_name(opt.method), "--method");
        if (count < 2 || count > 254 || (opt.parts && (size_t)opt.parts != count))
            return bad_value("", speed_paths.empty() ? "--weights" : "--speeds");
        if (b.full_steps <= 0) return bad_value("", "--full-steps");
        if (b.full_cap <= 0) return bad_value("", "--full-cap");
        if (!history_loader.empty()) b.history.loader_mode = history_loader;
        for (const auto& path : speed_paths) {
            auto speed = spirula::read_partition_speed(path);
            speed.path = fs::absolute(path).lexically_normal().string();
            load_history(b.history, b.speeds.size(), speed.path);
            b.speeds.push_back(std::move(speed));
        }
    }

    std::printf("%s\n", format(P::log_reading, {dataset}).c_str());
    DatasetParserConfig dcfg;
    dcfg.require_image_files = false;
    const ParsedDataset ds = parse_dataset(dataset, dcfg, "");
    const spirula::SparseStats tracks = spirula::read_sparse_stats(dataset);
    std::printf("%s\n", format(P::log_dataset,
                               {(long long)ds.num_cameras, (long long)ds.points.num(),
                                tracks.empty() ? P::word_no.get() : P::word_yes.get()}).c_str());

    const spirula::RoiChoice roi_choice = spirula::resolve_roi_setting(roi_setting, dataset);
    const std::shared_ptr<const spirula::Region> roi = spirula::read_roi_choice(roi_choice);
    opt.roi_region = spirula::roi_setting_of(roi_choice, dataset);

    auto log = [](const std::string& s) { std::printf("%s\n", s.c_str()); };
    spirula::RegionCrop crop;
    if (roi) {
        if (opt.budget && !opt.budget->history.parts.empty())
            opt.budget->history_scene = spirula::partition_scene_key(ds);
        crop = spirula::crop_to_region(ds, &tracks, *roi, opt, log);
        std::printf("%s\n", format(P::log_roi, {roi_choice.path, (long long)crop.frames.size(),
                                                (long long)ds.num_cameras, (long long)crop.points.size(),
                                                (long long)ds.points.num()}).c_str());
    } else {
        crop.cov = spirula::build_covisibility(ds, &tracks, opt, log);
    }
    const spirula::Covisibility& cov = crop.cov;
    if (cov.camera_graph_built)
        std::printf("%s\n", format(P::log_covisibility,
                                   {spirula::covisibility_source_name(cov.source),
                                    (long long)(cov.cameras.adj.size() / 2)}).c_str());
    else
        std::printf("%s\n", format(P::log_covisibility_without_graph,
                                   {spirula::covisibility_source_name(cov.source)}).c_str());
    const spirula::ScenePartition part =
        roi ? spirula::uncrop_partition(spirula::partition_scene(crop.ds, cov, opt), ds, crop)
            : spirula::partition_scene(ds, cov, opt);
    char cut[32];
    std::snprintf(cut, sizeof cut, "%.1f", 100.0 * part.cut_fraction);
    std::printf("%s\n", format(P::log_summary, {part.num_parts, cut,
                                                 (long long)(part.field ? part.field->num_seeds() : 0)}).c_str());
    for (int k = 0; k < part.num_parts; k++) {
        std::printf("%s\n", format(P::log_part, {k, (long long)part.core_count(k),
                                                 (long long)part.ring[(size_t)k].size(),
                                                 (long long)part.part_points[(size_t)k].size(),
                                                 (long long)std::lround(100.0 * part.view_share[(size_t)k])})
                                .c_str());
        if (part.core_pieces[(size_t)k] > 1)
            std::printf("%s\n", format(P::log_part_pieces, {k, part.core_pieces[(size_t)k]}).c_str());
        if (part.budget) print_budget(k, part.budget->parts[(size_t)k]);
    }

    if (output.empty()) output = (fs::path(dataset) / "partition.json").string();
    std::error_code ec;
    const std::string dataset_abs = fs::absolute(dataset, ec).lexically_normal().string();
    spirula::write_partition(part, output, ec ? dataset : dataset_abs);
    std::printf("%s\n", format(P::log_written, {output}).c_str());
    std::string prog = app::program_name();
    const size_t sp = prog.find(' ');
    if (sp != std::string::npos) prog = prog.substr(0, sp);
    std::printf("%s\n", format(P::log_next, {prog, dataset, output}).c_str());
    return 0;
}

int run_rebalance(int argc, char** argv) {
    std::string input, output;
    spirula::PartitionHistory history;
    for (int i = 1; i < argc; i++) {
        const std::string a = argv[i];
        if (a == "--help" || a == "-h") { usage(); return 0; }
        if (a == "--history-loader" || a == "-o" || a == "--output") {
            if (++i == argc || argv[i][0] == '-') return bad_value("", a.c_str());
            if (a == "--history-loader") {
                history.loader_mode = argv[i];
                if (!valid_history_loader(history.loader_mode)) return bad_value(argv[i], a.c_str());
            } else {
                output = argv[i];
            }
        } else if (input.empty() && !a.empty() && a[0] != '-') {
            input = a;
        } else {
            usage();
            return 2;
        }
    }
    if (input.empty() || output.empty()) { usage(); return 2; }

    std::printf("%s\n", format(P::log_reading, {input}).c_str());
    std::string dataset;
    auto part = spirula::read_partition(input, &dataset);
    if (part.budget) {
        const auto dir = fs::path(input).parent_path();
        for (size_t k = 0; k < part.budget->parts.size(); k++) {
            const auto& b = part.budget->parts[k];
            if (b.bench) load_history(history, k, b.bench->path, dir);
        }
    }
    spirula::rebalance_partition(part, history);
    for (int k = 0; k < part.num_parts; k++) print_budget(k, part.budget->parts[(size_t)k]);
    spirula::write_partition(part, output, dataset);
    std::printf("%s\n", format(P::log_written, {output}).c_str());
    return 0;
}

int run_merge(int argc, char** argv) {
    std::string json, runs, output;
    std::vector<std::pair<int, std::string>> given;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&]() -> const char* {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "%s needs a value\n", a.c_str());
                std::exit(2);
            }
            return argv[++i];
        };
        if (a == "--help" || a == "-h") { usage(); return 0; }
        else if (a == "--runs") runs = next();
        else if (a == "--part") {
            const char* k = next();
            int part = 0;
            if (!app::parse_number(k, part) || part < 0) return bad_value(k, "--part");
            given.emplace_back(part, next());
        } else if (a == "-o" || a == "--output") output = next();
        else if (!a.empty() && a[0] == '-') {
            std::fprintf(stderr, "unknown option '%s'\n\n", a.c_str());
            usage();
            return 2;
        } else if (json.empty()) json = a;
        else { usage(); return 2; }
    }
    if (json.empty()) {
        std::fprintf(stderr, "%s\n", format(P::err_usage, {app::program_name()}).c_str());
        return 2;
    }
    std::printf("%s\n", format(P::log_reading, {json}).c_str());
    std::string dataset;
    const spirula::ScenePartition part = spirula::read_partition(json, &dataset);
    if (runs.empty()) runs = (fs::path(dataset.empty() ? fs::path(json).parent_path().string() : dataset) / "outputs").string();
    std::vector<std::string> paths = spirula::find_partition_runs(runs, json, part.num_parts);
    for (const auto& [k, path] : given) {
        if (k >= part.num_parts) return bad_value(std::to_string(k).c_str(), "--part");
        paths[(size_t)k] = path;
    }
    int found = 0;
    for (int k = 0; k < part.num_parts; k++) {
        if (paths[(size_t)k].empty())
            std::printf("%s\n", format(P::merge_part_missing, {k}).c_str());
        else
            found++;
    }
    if (found == 0) {
        std::fprintf(stderr, "%s\n", P::err_nothing_to_merge.get());
        return 1;
    }
    spirula::MergeStats stats;
    if (output.empty()) output = (fs::path(json).parent_path() / "merged.ply").string();
    spirula::merge_partition_splats_file(part, paths, output, stats);
    for (int k = 0; k < part.num_parts; k++) {
        const spirula::MergePartStats& s = stats.parts[(size_t)k];
        if (s.ply.empty()) continue;
        std::printf("%s\n", format(P::merge_part, {k, (long long)s.read, (long long)s.kept, s.ply}).c_str());
    }

    std::printf("%s\n", format(P::merge_written, {output, (long long)stats.total}).c_str());
    return 0;
}

}  // namespace

int spirula_partition_main(int argc, char** argv) {
    app::set_program_name(argc > 0 ? argv[0] : nullptr, "spirula partition");
    if (argc < 2) {
        usage();
        return 2;
    }
    const std::string verb = argv[1];
    if (verb == "--help" || verb == "-h") { usage(); return 0; }
    // argv[1] becomes the verb's argv[0], so the parsers above start at 1.
    try {
        if (verb == "split") return run_split(argc - 1, argv + 1);
        if (verb == "--rebalance") return run_rebalance(argc - 1, argv + 1);
        if (verb == "merge") return run_merge(argc - 1, argv + 1);
        std::error_code ec;
        if (fs::is_directory(verb, ec)) return run_split(argc, argv);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "%s\n", format(P::err_usage, {app::program_name()}).c_str());
    return 2;
}
