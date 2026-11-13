#include "app/gui/BatchProcess.h"
#include "app/gui/TrainPreset.h"
#include "app/AppPaths.h"
#include "app/DatasetPrep.h"
#include "app/DatasetRecord.h"
#include "app/JobScheduler.h"
#include "core/SourcePath.h"
#include "data/ProjectManifest.h"
#include "i18n/catalog/Gui.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>

namespace fs = std::filesystem;

static int failures = 0;

#define SS_CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL %s:%d %s\n", SS_FILE, __LINE__, #condition); \
            failures++; \
        } \
    } while (0)

static bool close(float a, float b) { return std::abs(a - b) < 1e-6f; }

static void training_overrides(const fs::path& root) {
    gui::TrainPreset preset;
    train_apply_preset(preset.cfg, preset.base);
    preset.cfg.quality = "high";
    preset.cfg.floater_suppression = "moderate";
    preset.cfg.sh_reg = 0.25f;
    preset.touched = {"quality", "floater_suppression", "sh_reg"};
    preset.cfg.finish_command = "shutdown now";
    train_resolve_macros(preset.cfg, preset.touched);
    const std::string path = (root / "train.json").string();
    gui::save_preset(preset, path);

    gui::BatchRow row;
    row.runs.emplace_back();
    auto& run = row.runs.front();
    run.preset = {path, "saved"};
    TrainConfig cfg;
    std::string base, error;
    std::set<std::string> touched;
    auto build = [&] {
        return gui::batch_build_train_config(row, 0, root.string(), "external-images",
                                             "external-masks", true, cfg, base, error,
                                             &touched);
    };

    SS_CHECK(build());
    SS_CHECK(cfg.floater_suppression == "moderate");
    SS_CHECK(cfg.num_iterations == 50000 && cfg.cap_max == 3000000);
    SS_CHECK(close(cfg.depth_distortion_reg, 0.03f));
    SS_CHECK(close(cfg.sh_reg, 0.25f));
    SS_CHECK(cfg.image_dir == "external-images" && cfg.mask_dir == "external-masks");
    SS_CHECK(cfg.flip_mask && cfg.disable_viewer);
    SS_CHECK(cfg.output_dir_prefix == (root / "outputs").string());
    SS_CHECK(cfg.finish_command.empty());

    run.iterations = "12";
    run.cap_max = "12345";
    run.sh_degree = "0";
    run.floater_suppression = "mild";
    row.partition = (root / "partition.json").string();
    row.partition_part = 2;
    SS_CHECK(build());
    SS_CHECK(cfg.num_iterations == 12 && cfg.cap_max == 12345 && cfg.sh_degree == 0);
    SS_CHECK(cfg.partition == row.partition && cfg.partition_part == 2);
    SS_CHECK(cfg.floater_suppression == "mild");
    SS_CHECK(close(cfg.depth_distortion_reg, 0.01f) && close(cfg.sh_reg, 0.25f));
    SS_CHECK(touched.count("cap_max") && touched.count("num_iterations") &&
             touched.count("sh_degree") && touched.count("floater_suppression"));

    run.floater_suppression = "strong";
    SS_CHECK(build());
    SS_CHECK(cfg.pca_reg_neighbors == 31);
    SS_CHECK(close(cfg.depth_distortion_reg, 0.1f) && close(cfg.max_screen_size, 0.1f));

    run.floater_suppression = "off";
    SS_CHECK(build());
    TrainConfig stock;
    train_apply_preset(stock, base);
    SS_CHECK(cfg.pca_reg_neighbors == stock.pca_reg_neighbors);
    SS_CHECK(close(cfg.depth_distortion_reg, stock.depth_distortion_reg));
    SS_CHECK(close(cfg.rgb_distortion_reg, stock.rgb_distortion_reg));
    SS_CHECK(close(cfg.max_screen_size, stock.max_screen_size));
    SS_CHECK(close(cfg.sh_reg, 0.25f));

    run.floater_suppression = "invalid";
    SS_CHECK(!build());
    SS_CHECK(error.find("floater_suppression") != std::string::npos);
    gui::BatchCapabilities caps;
    caps.device = true;
    bool bad_floater = false;
    for (const auto& issue : gui::batch_check_row(row, {row}, 0, caps))
        bad_floater = bad_floater || (issue.fatal &&
                       issue.raw.find("floater_suppression") != std::string::npos);
    SS_CHECK(bad_floater);
    run.floater_suppression.clear();
    for (const auto& bad : {"0", "1x", "1000000001"}) {
        run.iterations = bad;
        SS_CHECK(!build());
    }
    run.iterations = "12";
    run.sh_degree = "5";
    SS_CHECK(!build());
    run.sh_degree = "0";
    run.preset.path = (root / "missing.json").string();
    SS_CHECK(!build());
}

// A run folder's config.json records its --finish-command; loading it as a
// preset must not arm that command for the next run.
static void finish_command_not_loaded(const fs::path& root) {
    const fs::path path = root / "config.json";
    std::ofstream(path) << R"({"preset": "3dgs", "sh_degree": 2, )"
                           R"("finish_command": "shutdown now"})";
    const gui::TrainPreset p = gui::load_preset(path.string());
    SS_CHECK(p.cfg.sh_degree == 2);
    SS_CHECK(p.cfg.finish_command.empty());
    SS_CHECK(!p.touched.count("finish_command"));
}

// Each run of one row trains in its own region; a region since deleted is
// caught before the queue starts rather than when that run loads.
static void region_per_run(const fs::path& root) {
    const fs::path ds = root / "roi-dataset";
    fs::create_directories(ds / "roi");
    std::ofstream(ds / "roi" / "castle.json") << "{}";
    gui::BatchRow row;
    row.dataset = ds.string();
    row.runs.resize(3);
    row.runs[1].roi_region = "roi/castle.json";
    row.runs[2].roi_region = "off";
    const char* want[] = {"", "roi/castle.json", "off"};
    for (int k = 0; k < 3; k++) {
        TrainConfig cfg;
        std::string base, error;
        SS_CHECK(gui::batch_build_train_config(row, k, ds.string(), {}, {}, false, cfg, base,
                                               error));
        SS_CHECK(cfg.roi_region == want[k]);
    }

    gui::BatchCapabilities caps;
    caps.device = true;
    auto duplicate = [&](const std::vector<gui::BatchRow>& all) {
        for (const auto& issue : gui::batch_check_row(all[0], all, 0, caps))
            if (issue.text == &spirula::i18n::msg::gui::chk_dataset_duplicate) return true;
        return false;
    };
    auto missing = [&](const char* name) {
        for (const auto& issue : gui::batch_check_row(row, {row}, 0, caps))
            if (issue.fatal && issue.raw.find(name) != std::string::npos) return true;
        return false;
    };
    gui::BatchRow other = row;
    SS_CHECK(duplicate({row, other}));
    other.runs[1].roi_region = "off";
    SS_CHECK(!duplicate({row, other}));

    SS_CHECK(!missing("castle.json"));
    row.runs[1].roi_region = "roi/gone.json";
    SS_CHECK(missing("gone.json"));
}

static void queue_roundtrip(const fs::path& root) {
    gui::BatchRow row;
    row.dataset = root.string();
    const char* regions[] = {"", "roi/castle.json", "off", "roi/castle.json", "off"};
    int n = 0;
    for (const auto& value : {"", "off", "mild", "moderate", "strong"}) {
        gui::BatchRun run;
        run.iterations = "123";
        run.cap_max = "456";
        run.sh_degree = "0";
        run.floater_suppression = value;
        run.roi_region = regions[n++];
        row.runs.push_back(run);
    }
    gui::save_batch_list({row});
    const auto loaded = gui::load_batch_list();
    SS_CHECK(loaded.size() == 1);
    if (loaded.size() != 1) return;
    SS_CHECK(loaded[0].runs.size() == row.runs.size());
    if (loaded[0].runs.size() != row.runs.size()) return;
    for (size_t i = 0; i < row.runs.size(); i++) {
        const auto& run = loaded[0].runs[i];
        SS_CHECK(run.floater_suppression == row.runs[i].floater_suppression);
        SS_CHECK(run.roi_region == row.runs[i].roi_region);
        SS_CHECK(run.iterations == "123" && run.cap_max == "456" && run.sh_degree == "0");
    }

    const fs::path file = fs::path(app::config_dir()) / "batch.json";
    std::ofstream(file) << R"({"rows":[{"runs":[{"preset":{"name":"3dgs"},"sh_degree":"0"}]}]})";
    const auto legacy = gui::load_batch_list();
    SS_CHECK(legacy.size() == 1);
    if (legacy.size() == 1 && !legacy[0].runs.empty()) {
        SS_CHECK(legacy[0].runs[0].floater_suppression.empty());
        SS_CHECK(legacy[0].runs[0].sh_degree == "0");
    } else {
        SS_CHECK(false);
    }
}

static void scheduler_scenario(const char* exe) {
    auto check = [&](bool ok, const char* what) {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        failures += !ok;
    };
    try {
        const fs::path root = fs::current_path() / "batch-fixture";
        fs::create_directories(root / "dataset");
        std::ofstream(root / "dataset" / "transforms.json") << "{\"frames\":[]}";
        gui::BatchRow row;
        row.dataset = (root / "dataset").u8string();
        row.output_dir = (root / "output").u8string();
        row.device = "gpu-job";
        row.runs.push_back({});
        row.runs[0].iterations = "17";
        row.runs[0].cap_max = "1024";
        row.runs[0].sh_degree = "0";
        row.scheduler_ids = {"job-first", "job-second"};
        row.scheduler_active = true;
        fs::create_directories(fs::u8path(app::config_dir()));
        gui::save_batch_list({row});
        const auto persisted = gui::load_batch_list();
        check(persisted.size() == 1 &&
                  persisted[0].scheduler_ids == row.scheduler_ids &&
                  persisted[0].scheduler_active,
              "active scheduler ownership survives batch reload");
        gui::TrainPreset saved;
        saved.cfg.num_iterations = 40;
        saved.cfg.means_lr = 0.004f;
        saved.touched = {"num_iterations", "means_lr"};
        row.runs[0].preset.path = (root / "preset.json").u8string();
        gui::save_preset(saved, row.runs[0].preset.path);
        TrainConfig cfg;
        std::string preset, error;
        check(gui::batch_build_train_config(row, 0, row.dataset, "images", "masks", true,
                                            cfg, preset, error), "resolves batch overrides");
        check(cfg.num_iterations == 17 && cfg.cap_max == 1024 && cfg.sh_degree == 0 &&
                  cfg.means_lr == 0.004f && cfg.disable_viewer && cfg.flip_mask,
              "explicit overrides and mask polarity survive preset resolution");
        const auto frozen = gui::batch_config_args(cfg);
        app::sched::JobScheduler scheduler((root / "queue").u8string(), exe);
        scheduler.pause_dispatch(true);
        scheduler.set_foreground_device("gpu-desktop");
        app::sched::SubmitOpts opts;
        opts.phase = "train";
        opts.device = row.device;
        opts.work_dir = root.u8string();
        opts.args = frozen;
        const auto id = scheduler.submit(opts);
        check(!id.empty(), "submits resolved row without opening a GUI");
        row.runs[0].iterations = "99";
        row.device = "gpu-later";
        cfg.num_iterations = 99;
        const auto jobs = scheduler.list();
        auto value = [](const std::vector<std::string>& args, const std::string& flag) {
            const auto it = std::find(args.begin(), args.end(), flag);
            return it != args.end() && it + 1 != args.end() ? *(it + 1) : std::string();
        };
        check(jobs.size() == 1 && jobs[0].device == "gpu-job" &&
                  value(jobs[0].phases[0].args, "--num-iterations") == "17" &&
                  value(jobs[0].phases[0].args, "--means-lr") == value(frozen, "--means-lr"),
              "editing source row does not change submitted options or target");
        check(!scheduler.try_reserve_foreground_device("gpu-other"),
              "job submission preserves the independent foreground reservation");
        scheduler.cancel(id);
        const auto cancelled = scheduler.list();
        check(cancelled.size() == 1 && cancelled[0].state == app::sched::JobState::Stopped,
              "queued cancellation reaches a terminal stopped state");
        row.runs[0].iterations = "17oops";
        check(!gui::batch_build_train_config(row, 0, row.dataset, "", "", false,
                                             cfg, preset, error),
              "invalid typed override cannot become an executable configuration");
        gui::BatchCapabilities caps;
        caps.device = true;
        caps.builtin_sfm = true;
        row.stages[0] = false;
        row.stages[1] = false;
        row.stages[2] = true;
        check(gui::batch_has_error(gui::batch_check_row(row, {row}, 0, caps)),
              "unsupported scheduled meshing is rejected before submission");
        row.stages[2] = false;
        row.stages[0] = true;
        row.sources = {(root / "missing-input").u8string()};
        check(gui::batch_has_error(gui::batch_check_row(row, {row}, 0, caps)),
              "missing dataset source fails preflight");
        const auto conflicts = gui::batch_check_row(row, {row, row}, 0, caps);
        check(std::any_of(conflicts.begin(), conflicts.end(), [](const auto& issue) {
                  return issue.fatal && issue.text == &spirula::i18n::msg::gui::chk_dataset_collision;
              }), "competing dataset writers are rejected before launch");
        const fs::path provenance_root = root / "provenance";
        fs::create_directories(provenance_root / "images" / "cam");
        const fs::path original = provenance_root / "capture.bin";
        const fs::path exact_output =
            provenance_root / "images" / "cam" / "exact.jpg";
        const fs::path fallback_output =
            provenance_root / "images" / "cam" / "fallback.jpg";
        std::ofstream(original, std::ios::binary) << "original";
        std::ofstream(exact_output, std::ios::binary) << "exact";
        std::ofstream(fallback_output, std::ios::binary) << "fallback";

        app::PrepCapture capture;
        capture.subdir = "cam";
        capture.path = original.u8string();
        capture.source_id =
            spirula::project::make_source_record(original).source_id;
        app::PrepFrameSource exact;
        exact.output_name = "cam/exact.jpg";
        exact.output_source_id =
            spirula::project::make_source_record(exact_output).source_id;
        exact.export_ordinal = 9007199254740993ULL;
        exact.timing.kind = video::TimingKind::SourceExact;
        exact.timing.presentation_ordinal = 9007199254740993ULL;
        exact.timing.decode_ordinal = 9007199254740994ULL;
        exact.timing.pts = 9007199254740993LL;
        exact.timing.has_pts = true;
        exact.timing.time_base_num = 1;
        exact.timing.time_base_den = 90000;
        app::PrepFrameSource fallback;
        fallback.output_name = "cam/fallback.jpg";
        fallback.output_source_id =
            spirula::project::make_source_record(fallback_output).source_id;
        fallback.export_ordinal = 7;
        fallback.timing.kind = video::TimingKind::ExportDerived;
        capture.frames = {exact, fallback};

        std::string provenance_error;
        check(app::write_prep_provenance(
                  provenance_root.u8string(), {capture}, provenance_error),
              "publishes exact and fallback frame provenance");
        std::vector<app::PrepCapture> loaded;
        check(app::read_prep_provenance(
                  app::prep_provenance_path(provenance_root.u8string()),
                  loaded, provenance_error) &&
                  loaded.size() == 1 && loaded[0].frames.size() == 2 &&
                  loaded[0].frames[0].timing.presentation_ordinal ==
                      9007199254740993ULL &&
                  loaded[0].frames[1].timing.kind ==
                      video::TimingKind::ExportDerived,
              "round-trips exact integers and unsupported timing");
        std::ofstream(exact_output, std::ios::binary | std::ios::trunc)
            << "changed";
        check(!app::read_prep_provenance(
                  app::prep_provenance_path(provenance_root.u8string()),
                  loaded, provenance_error),
              "refuses provenance after an output changes");
        const fs::path resume_root = root / "provenance-resume";
        std::error_code resume_cleanup;
        fs::remove_all(resume_root, resume_cleanup);
        const auto make_resumed_capture =
            [&](const char* name) {
                app::PrepCapture resumed;
                const fs::path source = resume_root / (std::string(name) + ".mp4");
                const fs::path image_dir = resume_root / "images" / name;
                fs::create_directories(image_dir);
                std::ofstream(source, std::ios::binary) << name;
                resumed.subdir = name;
                resumed.path = source.u8string();
                resumed.source_id =
                    spirula::project::make_source_record(source).source_id;
                for (int i = 0; i < 2; ++i) {
                    const fs::path output =
                        image_dir / (std::to_string(i) + ".jpg");
                    std::ofstream(output, std::ios::binary)
                        << name << i;
                    app::PrepFrameSource frame;
                    frame.output_name =
                        std::string(name) + "/" + std::to_string(i) + ".jpg";
                    frame.output_source_id =
                        spirula::project::make_source_record(output).source_id;
                    frame.export_ordinal = static_cast<std::uint64_t>(i + 1);
                    frame.timing.kind = video::TimingKind::ExportDerived;
                    resumed.frames.push_back(std::move(frame));
                }
                return resumed;
            };
        const app::PrepCapture resumed_one = make_resumed_capture("one");
        const app::PrepCapture resumed_two = make_resumed_capture("two");
        check(app::write_prep_provenance(
                  resume_root.u8string(), {resumed_one, resumed_two},
                  provenance_error),
              "writes a multi-video resume sidecar");
        app::PrepJob resume_job;
        resume_job.workspace = resume_root.u8string();
        resume_job.force_external_decode = true;
        app::PrepInput resume_input_one;
        resume_input_one.path = resumed_one.path;
        resume_input_one.is_video = true;
        resume_input_one.subdir = resumed_one.subdir;
        app::PrepInput resume_input_two;
        resume_input_two.path = resumed_two.path;
        resume_input_two.is_video = true;
        resume_input_two.subdir = resumed_two.subdir;
        std::string resumed_error_seed;
        resume_job.inputs = {resume_input_one, resume_input_two};
        check(app::snapshot_frame_sources(resume_job, resumed_error_seed),
              "snapshots resumed video sources");
        app::StepRecord resumed_frames;
        resumed_frames.present = resumed_frames.complete = true;
        resumed_frames.id = "fixture";
        resumed_frames.fields = {{"source_content", "one", resume_job.source_content[0]},
                                 {"source_content", "two", resume_job.source_content[1]}};
        app::write_step_record(resume_job.workspace, app::Step::Frames, resumed_frames);
        std::atomic<bool> prep_cancel{false};
        app::DatasetPrep prep(prep_cancel, {});
        app::PrepResult resumed_result;
        std::string resumed_error;
        check(prep.run(resume_job, resumed_result, resumed_error),
              "resumes multiple videos from one verified sidecar");
        check(resumed_result.captures.size() == 2 &&
                  resumed_result.captures[0].path == resumed_one.path &&
                  resumed_result.captures[1].path == resumed_two.path,
              "multiple resumed videos reuse verified provenance");

        scheduler.shutdown();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "FAIL batch scenario: %s\n", e.what());
        ++failures;
    }
}

int main(int argc, char** argv) {
    if (argc != 2 || !fs::is_regular_file(fs::u8path(argv[1]))) {
        std::fprintf(stderr, "batch_process_test needs the built spirula executable\n");
        return 1;
    }
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path root = fs::temp_directory_path() /
                          ("spirula-batch-test-" + std::to_string(stamp));
    fs::create_directories(root);
#ifdef _WIN32
    _putenv_s("APPDATA", root.string().c_str());
#else
    setenv("XDG_CONFIG_HOME", root.string().c_str(), 1);
#endif
    training_overrides(root);
    finish_command_not_loaded(root);
    region_per_run(root);
    queue_roundtrip(root);
    scheduler_scenario(argv[1]);
    fs::remove_all(root);
    std::printf("batch_process_test: %d failures\n", failures);
    return failures ? 1 : 0;
}
