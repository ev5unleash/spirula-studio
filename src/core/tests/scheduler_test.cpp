// scheduler_test -- admission, persistence, recovery and prepared request dispatch.
// Tiny RGBA inputs exercise prep; reconstruction/training stop before GPU work.

#include "app/JobScheduler.h"
#include "app/DatasetPrep.h"
#include "app/OutputLease.h"
#include "data/ProjectManifest.h"
#include "external/stb_image.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
namespace sched = app::sched;

namespace {

int failures = 0;

void check(bool c, const char* m) {
    if (c) std::printf("ok   %s\n", m);
    else { std::printf("FAIL %s\n", m); ++failures; }
}

bool wait_for(const std::function<bool()>& pred, int timeout_ms = 8000) {
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::milliseconds(timeout_ms);
    while (std::chrono::steady_clock::now() < deadline) {
        if (pred()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }
    return pred();
}
void write_rgba_bmp(const fs::path& path, unsigned char alpha) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    unsigned char header[54] = {};
    auto put16 = [&](size_t at, unsigned value) {
        header[at] = static_cast<unsigned char>(value);
        header[at + 1] = static_cast<unsigned char>(value >> 8);
    };
    auto put32 = [&](size_t at, unsigned value) {
        for (int i = 0; i < 4; ++i)
            header[at + i] = static_cast<unsigned char>(value >> (i * 8));
    };
    constexpr unsigned width = 2, height = 2, bytes_per_pixel = 4;
    constexpr unsigned pixel_bytes = width * height * bytes_per_pixel;
    header[0] = 'B'; header[1] = 'M';
    put32(2, 54 + pixel_bytes);
    put32(10, 54);
    put32(14, 40);
    put32(18, width); put32(22, height);
    put16(26, 1); put16(28, 32);
    put32(34, pixel_bytes);
    out.write(reinterpret_cast<const char*>(header), sizeof header);
    for (unsigned i = 0; i < width * height; ++i) {
        const unsigned char pixel[4] = {
            0, 0, 255, i == 0 ? alpha : static_cast<unsigned char>(255)};
        out.write(reinterpret_cast<const char*>(pixel), sizeof pixel);
    }
}

bool find_request(const fs::path& run_dir, const std::string& phase,
                  app::worker::Request& out) {
    std::error_code ec;
    for (fs::directory_iterator it(run_dir, ec), end; !ec && it != end;
         it.increment(ec)) {
        if (!it->is_regular_file(ec) ||
            it->path().filename().u8string().rfind("request-", 0) != 0 ||
            it->path().extension() != ".json")
            continue;
        try {
            app::worker::Request request =
                app::worker::parse_request(it->path().u8string());
            if (request.phase == phase) {
                out = std::move(request);
                return true;
            }
        } catch (...) {
        }
    }
    return false;
}


}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc != 2 || !fs::is_regular_file(fs::u8path(argv[1]))) {
        std::fprintf(stderr, "Usage: scheduler_test <built spirula executable>\n");
        return 1;
    }
    const std::string exe = fs::absolute(fs::u8path(argv[1])).u8string();
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path root = fs::temp_directory_path() /
        ("spirula_scheduler_test_" + std::to_string(nonce));
    std::error_code ec;
    fs::create_directories(root, ec);

    std::vector<sched::Event> events;
    std::mutex events_mu;

    {
        app::OutputLease first;
        app::OutputLease second;
        const fs::path output = root / "lease";
        std::string error;
        check(first.acquire(output, error), "first output lease acquired");
        check(fs::exists(output / ".spirula-output.lock"),
              "output lease creates lock file");
        check(!second.acquire(output, error),
              "second output lease rejects active owner");
        first.release();
        check(second.acquire(output, error),
              "output lease becomes available after release");
    }

    {
        const fs::path migration = root / "migration";
        fs::create_directories(migration);
        const fs::path state = migration / "job-state.json";
        std::ofstream(state, std::ios::binary | std::ios::trunc)
            << R"({"schema_version":1,"jobs":[{"order":0,"job_id":"legacy-job","phase":"train","device":"gpu-legacy","device_name":"Legacy GPU","work_dir":")"
            << migration.generic_u8string()
            << R"(","run_dir":")" << (migration / "run").generic_u8string()
            << R"(","output_dir":"","created_at":"created","state":"Queued","attempt_id":"","error":"","pending_resume":false,"last_exit_code":-1,"args":["--help"]}]})";
        sched::JobScheduler migrated(migration.u8string(), exe);
        migrated.pause_dispatch(true);
        migrated.load();
        const auto rows = migrated.list();
        check(rows.size() == 1 && rows[0].phases.size() == 1 &&
                  rows[0].completed_prefix == 0,
              "schema-1 row migrates to one queued phase");
        migrated.save();
        std::ifstream in(state, std::ios::binary);
        std::ostringstream text;
        text << in.rdbuf();
        check(text.str().find("\"schema_version\": 3") != std::string::npos,
              "migration writes schema 3 with legacy rows readable");
    }
    {
        const fs::path project = root / "reference-project";
        const fs::path queue = root / "reference-queue";
        fs::create_directories(project);
        std::ofstream(project / "artifact.bin", std::ios::binary) << "artifact";
        spirula::project::ProjectRevision revision;
        revision.name = "revision-a";
        revision.artifacts = {{"artifact.bin", "test", "identity"}};
        spirula::project::publish_revision(project, revision);
        const app::worker::ProjectReference reference =
            app::worker::make_project_reference(project.u8string(), revision.name);
        std::string job_id;
        {
            sched::JobScheduler scheduler(queue.u8string(), exe);
            scheduler.pause_dispatch(true);
            sched::WorkflowSubmitOpts workflow;
            workflow.project_root = reference.project_root;
            workflow.project_revision = reference.project_revision;
            workflow.project_revision_digest = reference.project_revision_digest;
            workflow.metadata_paths = reference.metadata_paths;
            workflow.artifact_paths = reference.artifact_paths;
            workflow.work_dir = queue.u8string();
            workflow.workspace = (queue / "workspace").u8string();
            workflow.path_claims.push_back({workflow.workspace, true});
            workflow.add_scheduler_publish = false;
            sched::Phase phase;
            phase.phase = "train";
            phase.planned_device = "gpu-reference";
            phase.args = {"--help"};
            workflow.phases.push_back(std::move(phase));
            job_id = scheduler.submit(workflow);
            const auto rows = scheduler.list();
            check(!job_id.empty() && rows.size() == 1 &&
                      rows[0].project_root == reference.project_root &&
                      rows[0].project_revision == reference.project_revision &&
                      rows[0].project_revision_digest ==
                          reference.project_revision_digest,
                  "scheduler persists the immutable project reference digest");
            check(rows[0].path_claims.size() >= 3,
                  "scheduler adds revision and artifact read claims");
            check(scheduler.save(), "scheduler saves project reference state");
        }
        spirula::project::ProjectRevision later = revision;
        later.name = "revision-b";
        spirula::project::publish_revision(project, later);
        sched::JobScheduler recovered(queue.u8string(), exe);
        recovered.pause_dispatch(true);
        recovered.load();
        const auto rows = recovered.list();
        check(rows.size() == 1 && rows[0].job_id == job_id &&
                  rows[0].project_revision == reference.project_revision &&
                  rows[0].project_revision_digest ==
                      reference.project_revision_digest &&
                  rows[0].metadata_paths == reference.metadata_paths &&
                  rows[0].artifact_paths == reference.artifact_paths,
              "scheduler reload keeps the exact revision digest after current changes");
        recovered.cancel(job_id);
        recovered.retry(job_id);
        const auto retried = recovered.list();
        check(retried.size() == 1 && retried[0].state == sched::JobState::Queued &&
                  retried[0].project_revision == reference.project_revision &&
                  retried[0].project_revision_digest ==
                      reference.project_revision_digest,
              "scheduler retry preserves the exact revision digest");
    }
    {
        const fs::path migration = root / "publish-order-migration";
        const fs::path workspace = migration / "workspace";
        fs::create_directories(workspace);
        const fs::path state = migration / "job-state.json";
        const auto phase = [](const char* name) {
            return std::string("{\"phase\":\"") + name +
                   "\",\"optional\":false,\"planned_device\":\"gpu-legacy\","
                   "\"planned_device_name\":\"Legacy GPU\",\"actual_device\":\"\","
                   "\"actual_device_name\":\"\",\"output\":\"\",\"outputs\":[],"
                   "\"args\":[],\"payload\":\"\",\"outcome\":\"pending\","
                   "\"completed\":false,\"exit_code\":-1,\"error\":\"\"}";
        };
        std::ofstream(state, std::ios::binary | std::ios::trunc)
            << R"({"schema_version":2,"jobs":[{"order":0,"job_id":"legacy-order","phase":"publish","device":"gpu-legacy","device_name":"Legacy GPU","work_dir":")"
            << migration.generic_u8string() << R"(","run_dir":")"
            << (migration / "run").generic_u8string()
            << R"(","output_dir":"","workspace":")"
            << workspace.generic_u8string()
            << R"(","source_paths":[],"options_payload":"","created_at":"created","state":"Queued","attempt_id":"","error":"","pending_resume":false,"last_exit_code":-1,"completed_prefix":0,"current_phase":0,"args":[],"path_claims":[{"path":")"
            << workspace.generic_u8string()
            << R"(","write":true}],"phases":[)"
            << phase("publish") << ',' << phase("train") << "]}]}";
        sched::JobScheduler migrated(migration.u8string(), exe);
        migrated.pause_dispatch(true);
        migrated.load();
        const auto rows = migrated.list();
        check(migrated.state_error().empty() && rows.size() == 1 &&
                  rows[0].phases.size() == 2 &&
                  rows[0].phases[0].phase == "train" &&
                  rows[0].phases[1].phase == "publish",
              "legacy publish-before-train order migrates");
    }
    {
        const fs::path publish_root = root / "publish-artifact-validation";
        const fs::path workspace = publish_root / "workspace";
        const fs::path missing = workspace / "missing-output";
        fs::create_directories(workspace);
        std::ofstream(publish_root / "job-state.json",
                      std::ios::binary | std::ios::trunc)
            << R"({"schema_version":2,"jobs":[{"order":0,"job_id":"publish-missing","phase":"publish","device":"gpu-publish","device_name":"Publish GPU","work_dir":")"
            << publish_root.generic_u8string() << R"(","run_dir":")"
            << (publish_root / "run").generic_u8string()
            << R"(","output_dir":"","workspace":")"
            << workspace.generic_u8string()
            << R"(","source_paths":[],"options_payload":"","created_at":"created","state":"Queued","attempt_id":"","error":"","pending_resume":false,"last_exit_code":0,"completed_prefix":1,"current_phase":1,"args":[],"path_claims":[{"path":")"
            << workspace.generic_u8string()
            << R"(","write":true}],"phases":[{"phase":"geometry","optional":false,"planned_device":"gpu-publish","planned_device_name":"Publish GPU","actual_device":"gpu-publish","actual_device_name":"Publish GPU","output":")"
            << missing.generic_u8string() << R"(","outputs":[")"
            << missing.generic_u8string()
            << R"("],"args":[],"payload":"{}","outcome":"success","completed":true,"exit_code":0,"error":""},{"phase":"publish","optional":false,"planned_device":"","planned_device_name":"","actual_device":"","actual_device_name":"","output":"","outputs":[],"args":[],"payload":"{}","outcome":"pending","completed":false,"exit_code":-1,"error":""}]}]})";
        sched::JobScheduler scheduler(publish_root.u8string(), exe);
        scheduler.pause_dispatch(true);
        scheduler.load();
        scheduler.pause_dispatch(false);
        check(wait_for([&] {
            const auto jobs = scheduler.list();
            return jobs.size() == 1 &&
                   jobs[0].state == sched::JobState::Failed &&
                   jobs[0].completed_prefix == 1 &&
                   jobs[0].phases[0].completed &&
                   !jobs[0].phases[1].completed;
        }), "publish rejects a vanished final artifact");
    }
    {
        const fs::path invalid = root / "invalid-path";
        fs::create_directories(invalid);
        const fs::path state = invalid / "job-state.json";
        std::ofstream(state, std::ios::binary | std::ios::trunc)
            << R"({"schema_version":1,"jobs":[{"order":0,"job_id":"bad-path","phase":"train","device":"gpu-path","device_name":"Path GPU","work_dir":"\u0000","run_dir":")"
            << (invalid / "run").generic_u8string()
            << R"(","output_dir":"","created_at":"created","state":"Queued","attempt_id":"","error":"","pending_resume":false,"last_exit_code":-1,"args":["--help"]}]})";
        sched::JobScheduler scheduler(invalid.u8string(), exe);
        scheduler.pause_dispatch(true);
        scheduler.load();
        const auto rows = scheduler.list();
        check(rows.size() == 1 && rows[0].state == sched::JobState::Failed &&
                  rows[0].error.find("invalid persisted path") !=
                      std::string::npos,
              "malformed persisted path durably fails its job");
        check(rows.size() == 1 && rows[0].phases.size() == 1 &&
                  rows[0].phases[0].outcome == "failed" &&
                  rows[0].phases[0].error == rows[0].error,
              "malformed persisted path records the phase error");
    }
    {
        app::PrepResult planned;
        planned.mask_dir = (root / "planned-masks").u8string();
        const app::PrepResult actual = app::resolve_prep_outputs(
            planned,
            {(root / "images").u8string(),
             (root / ".spirula" / "prep-provenance.json").u8string()});
        check(actual.image_dir == (root / "images").u8string() &&
                  actual.mask_dir.empty() &&
                  actual.provenance_sidecar ==
                      (root / ".spirula" / "prep-provenance.json").u8string(),
              "prep provenance sidecar is not bound as a mask");
    }
    {
        const app::PrepResult with_masks = app::resolve_prep_outputs(
            {}, {(root / "images").u8string(), (root / "masks").u8string(),
                 (root / app::kFeatureMaskDirName).u8string()});
        const app::PrepResult feature_only = app::resolve_prep_outputs(
            {}, {(root / "images").u8string(),
                 (root / app::kFeatureMaskDirName).u8string()});
        check(with_masks.mask_dir == (root / "masks").u8string() &&
                  with_masks.feature_mask_dir ==
                      (root / app::kFeatureMaskDirName).u8string() &&
                  feature_only.mask_dir.empty() &&
                  feature_only.feature_mask_dir ==
                      (root / app::kFeatureMaskDirName).u8string(),
              "prep feature-mask output binds feature_mask_dir, never mask_dir");
    }
    check(!sched::path_claims_conflict({(root / "dataset").u8string(), false},
                                       {(root / "dataset-copy").u8string(), true}),
          "non-overlapping path claims stay independent");
    check(!sched::path_claims_conflict({(root / "dataset").u8string(), false},
                                       {(root / "dataset").u8string(), false}),
          "read-only path claims share");
    check(sched::path_claims_conflict({(root / "dataset").u8string(), false},
                                      {(root / "dataset" / "child").u8string(), true}),
          "write descendant conflicts with read ancestor");

    {
        const fs::path order_root = root / "phase-order";
        const fs::path workspace = order_root / "workspace";
        sched::JobScheduler scheduler(order_root.u8string(), exe);
        scheduler.pause_dispatch(true);

        sched::WorkflowSubmitOpts workflow;
        workflow.work_dir = order_root.u8string();
        workflow.workspace = workspace.u8string();
        for (const char* name : {"prep", "sfm-extract", "sfm", "geometry", "train"}) {
            sched::Phase phase;
            phase.phase = name;
            phase.planned_device = "gpu-order";
            if (phase.phase == "train")
                phase.args = {"--output-dir-prefix",
                              (workspace / "outputs").u8string()};
            workflow.phases.push_back(std::move(phase));
        }
        const std::string workflow_id = scheduler.submit(workflow);
        const auto workflow_rows = scheduler.list();
        check(!workflow_id.empty() && workflow_rows.size() == 1 &&
                  workflow_rows[0].state == sched::JobState::Queued,
              "linked training workflow submits without nested claim conflict");
        check(workflow_rows.size() == 1 && workflow_rows[0].phases.size() == 6 &&
                  workflow_rows[0].phases[0].phase == "prep" &&
                  workflow_rows[0].phases[1].phase == "sfm-extract" &&
                  workflow_rows[0].phases[2].phase == "sfm" &&
                  workflow_rows[0].phases[3].phase == "geometry" &&
                  workflow_rows[0].phases[4].phase == "train" &&
                  workflow_rows[0].phases[5].phase == "publish",
              "scheduler publishes only after linked training");

        const fs::path dataset = order_root / "dataset";
        const fs::path outputs = order_root / "independent-outputs";
        fs::create_directories(dataset);
        sched::SubmitOpts train;
        train.phase = "train";
        train.device = "gpu-order";
        train.work_dir = order_root.u8string();
        train.args = {"--data", dataset.u8string(),
                      "--output-dir-prefix", outputs.u8string()};
        const std::string first = scheduler.submit(train);
        const std::string second = scheduler.submit(train);
        const auto all = scheduler.list();
        const auto find_job = [&](const std::string& id) -> const sched::Job* {
            for (const sched::Job& job : all)
                if (job.job_id == id) return &job;
            return nullptr;
        };
        const sched::Job* first_job = find_job(first);
        const sched::Job* second_job = find_job(second);
        check(first_job && second_job &&
                  first_job->state == sched::JobState::Queued &&
                  second_job->state == sched::JobState::Queued,
              "independent runs may share an output prefix");
        check(first_job && second_job &&
                  first_job->output_dir != second_job->output_dir,
              "independent runs claim unique job output directories");
    }

    {
        const fs::path order_root = root / "phase-order";
        sched::JobScheduler recovered(order_root.u8string(), exe);
        recovered.pause_dispatch(true);
        recovered.load();
        bool persisted = false;
        for (const auto& job : recovered.list()) {
            if (job.phases.size() != 6 || job.phases[1].phase != "sfm-extract")
                continue;
            persisted = job.state == sched::JobState::Queued &&
                        job.completed_prefix == 0 &&
                        job.current_phase == 0 &&
                        job.phases[0].phase == "prep" &&
                        job.phases[2].phase == "sfm" &&
                        job.phases[5].phase == "publish";
        }
        check(persisted, "sfm-extract phase order survives scheduler reload");
    }

    {
        const fs::path failure_root = root / "submit_failure";
        const fs::path state_tmp = failure_root / "job-state.json.tmp";
        const fs::path jobs_root = failure_root / "jobs";
        auto job_dir_count = [](const fs::path& path) {
            size_t count = 0;
            std::error_code iter_ec;
            for (const auto& entry : fs::directory_iterator(path, iter_ec))
                if (entry.is_directory(iter_ec)) ++count;
            return count;
        };
        sched::SubmitOpts failed_submit;
        failed_submit.phase = "train";
        failed_submit.device = "gpu-failure";
        failed_submit.work_dir = failure_root.u8string();
        failed_submit.args = {"--help"};

        {
            sched::JobScheduler blocked(failure_root.u8string(), exe);
            blocked.pause_dispatch(true);
            std::error_code mkdir_ec;
            check(fs::create_directory(state_tmp, mkdir_ec) && !mkdir_ec,
                  "scheduler state temp path becomes unusable");
            check(blocked.submit(failed_submit).empty(),
                  "submit rejects unwritable scheduler state");
            check(blocked.list().empty(),
                  "failed submit leaves no in-memory job record");
            check(job_dir_count(jobs_root) == 0,
                  "failed submit removes its run directory");
            check(!fs::exists(failure_root / "job-state.json"),
                  "failed submit leaves no state record");
        }

        std::error_code restore_ec;
        fs::remove(state_tmp, restore_ec);
        check(!restore_ec && !fs::exists(state_tmp),
              "scheduler state temp path becomes writable again");
        sched::JobScheduler restored(failure_root.u8string(), exe);
        restored.pause_dispatch(true);
        const std::string restored_id = restored.submit(failed_submit);
        const auto restored_jobs = restored.list();
        check(!restored_id.empty(), "next submit succeeds after state recovery");
        check(restored_jobs.size() == 1 && restored_jobs[0].order == 0,
              "next submit does not consume an order");
    }

    {
        const fs::path ownership_root = root / "ownership";
        auto read_text = [](const fs::path& path) {
            std::ifstream in(path, std::ios::binary);
            std::ostringstream text;
            text << in.rdbuf();
            return text.str();
        };
        auto job_dir_count = [](const fs::path& path) {
            size_t count = 0;
            std::error_code iter_ec;
            for (const auto& entry : fs::directory_iterator(path, iter_ec))
                if (entry.is_directory(iter_ec)) ++count;
            return count;
        };

        sched::JobScheduler owner(ownership_root.u8string(), exe);
        owner.pause_dispatch(true);
        sched::SubmitOpts existing;
        existing.phase = "train";
        existing.device = "gpu-owner";
        existing.work_dir = ownership_root.u8string();
        existing.args = {"--help"};
        const std::string owner_id = owner.submit(existing);
        check(!owner_id.empty(), "state owner persists an initial job");

        const fs::path state = ownership_root / "job-state.json";
        const std::string before = read_text(state);
        const size_t job_dirs_before = job_dir_count(ownership_root / "jobs");
        sched::JobScheduler contender(ownership_root.u8string(), exe);
        check(contender.submit(existing).empty(),
              "second scheduler rejects submit");
        check(contender.list().empty(),
              "second scheduler does not add an in-memory job");
        check(!contender.save(), "second scheduler rejects save");
        check(read_text(state) == before,
              "second scheduler leaves persisted collection intact");
        check(job_dir_count(ownership_root / "jobs") == job_dirs_before,
              "second scheduler creates no job directory");
        const auto owner_jobs = owner.list();
        check(owner_jobs.size() == 1 && owner_jobs[0].job_id == owner_id,
              "first scheduler retains its job");
    }

    {
        const fs::path alpha_input = root / "scheduler-alpha-input";
        fs::create_directories(alpha_input);
        for (int i = 0; i < 3; ++i)
            write_rgba_bmp(alpha_input / ("photo-" + std::to_string(i) + ".bmp"),
                           i == 0 ? 0 : 255);

        const fs::path retarget_root = root / "retarget";
        const fs::path retarget_workspace = retarget_root / "workspace";
        std::string retarget_id;
        app::worker::Request retarget_prep_request;
        app::worker::Request retarget_sfm_request;
        {
            sched::JobScheduler scheduler(retarget_root.u8string(), exe);
            check(scheduler.try_reserve_foreground_device("gpu-retarget-old"),
                  "retarget test reserves the foreground target");

            app::PrepJob prep_job;
            prep_job.workspace = fs::absolute(retarget_workspace).u8string();
            prep_job.device = "gpu-retarget-prep";
            prep_job.resume = false;
            app::PrepInput input;
            input.path = fs::absolute(alpha_input).u8string();
            prep_job.inputs.push_back(std::move(input));

            sched::WorkflowSubmitOpts workflow;
            workflow.work_dir = retarget_root.u8string();
            workflow.workspace = retarget_workspace.u8string();
            workflow.path_claims.push_back({workflow.workspace, true});
            workflow.add_scheduler_publish = false;

            sched::Phase prep;
            prep.phase = "prep";
            prep.planned_device = "gpu-retarget-prep";
            prep.planned_device_name = "Prep GPU";
            prep.payload = app::worker::serialize_prep_job(prep_job);
            workflow.phases.push_back(std::move(prep));

            sched::Phase sfm;
            sfm.phase = "sfm";
            sfm.planned_device = "gpu-retarget-old";
            sfm.planned_device_name = "Old GPU";
            sfm.args = {"auto", "--definitely-invalid"};
            workflow.phases.push_back(std::move(sfm));

            sched::Phase train;
            train.phase = "train";
            train.planned_device = "gpu-retarget-old";
            train.planned_device_name = "Old GPU";
            train.args = {"--help"};
            workflow.phases.push_back(std::move(train));

            retarget_id = scheduler.submit(workflow);
            check(!retarget_id.empty(),
                  "queued retarget workflow submits");
            check(wait_for([&] {
                for (const auto& job : scheduler.list())
                    if (job.job_id == retarget_id &&
                        job.current_phase == 1 &&
                        job.state == sched::JobState::Queued)
                        return true;
                return false;
            }), "retarget workflow leaves completed prep queued behind foreground");

            scheduler.set_device(retarget_id, "gpu-retarget-new", "New GPU");
            bool completed_prefix_unchanged = false;
            bool future_retargeted = false;
            for (const auto& job : scheduler.list()) {
                if (job.job_id != retarget_id || job.phases.size() != 3)
                    continue;
                completed_prefix_unchanged =
                    job.completed_prefix == 1 &&
                    job.phases[0].completed &&
                    job.phases[0].planned_device == "gpu-retarget-prep" &&
                    job.phases[0].planned_device_name == "Prep GPU" &&
                    job.phases[0].actual_device == "gpu-retarget-prep";
                future_retargeted =
                    job.phases[1].planned_device == "gpu-retarget-new" &&
                    job.phases[1].planned_device_name == "New GPU" &&
                    job.phases[2].planned_device == "gpu-retarget-new" &&
                    job.phases[2].planned_device_name == "New GPU";
            }
            check(completed_prefix_unchanged,
                  "retarget leaves completed phase target and observation unchanged");
            check(future_retargeted,
                  "retarget updates every remaining phase target");
            check(scheduler.try_reserve_foreground_device("gpu-retarget-old"),
                  "retarget preserves the foreground reservation");
            check(!scheduler.try_reserve_foreground_device("gpu-retarget-other"),
                  "retarget does not transfer foreground ownership");
            check(scheduler.save(),
                  "retarget persists the future target");
            check(wait_for([&] {
                for (const auto& job : scheduler.list())
                    if (job.job_id == retarget_id &&
                        job.state == sched::JobState::Failed)
                        return true;
                return false;
            }), "retargeted worker reaches a terminal state");

            fs::path run_dir;
            for (const auto& job : scheduler.list())
                if (job.job_id == retarget_id)
                    run_dir = fs::u8path(job.run_dir);
            check(find_request(run_dir, "prep", retarget_prep_request) &&
                      retarget_prep_request.device == "gpu-retarget-prep",
                  "retarget preserves the original prep worker device");
            check(find_request(run_dir, "sfm", retarget_sfm_request) &&
                      retarget_sfm_request.device == "gpu-retarget-new",
                  "retarget dispatches the current worker on the new device");
            scheduler.set_foreground_device("");
        }
        {
            sched::JobScheduler recovered(retarget_root.u8string(), exe);
            recovered.load();
            bool persisted = false;
            for (const auto& job : recovered.list()) {
                if (job.job_id != retarget_id || job.phases.size() != 3)
                    continue;
                persisted =
                    job.completed_prefix == 1 &&
                    job.phases[0].planned_device == "gpu-retarget-prep" &&
                    job.phases[0].actual_device == "gpu-retarget-prep" &&
                    job.phases[1].planned_device == "gpu-retarget-new" &&
                    job.phases[1].planned_device_name == "New GPU" &&
                    job.phases[2].planned_device == "gpu-retarget-new" &&
                    job.phases[2].planned_device_name == "New GPU";
            }
            check(persisted,
                  "retargeted future target and completed prefix survive reload");
        }

        auto run_mask_case = [&](const fs::path& case_root,
                                 std::vector<std::string> sfm_args) {
            const fs::path workspace = case_root / "workspace";
            app::PrepJob prep_job;
            prep_job.workspace = fs::absolute(workspace).u8string();
            prep_job.device = "gpu-mask-prep";
            prep_job.resume = false;
            app::PrepInput input;
            input.path = fs::absolute(alpha_input).u8string();
            prep_job.inputs.push_back(std::move(input));

            sched::WorkflowSubmitOpts workflow;
            workflow.work_dir = case_root.u8string();
            workflow.workspace = workspace.u8string();
            workflow.path_claims.push_back({workflow.workspace, true});
            workflow.add_scheduler_publish = false;

            sched::Phase prep;
            prep.phase = "prep";
            prep.planned_device = "gpu-mask-prep";
            prep.payload = app::worker::serialize_prep_job(prep_job);
            workflow.phases.push_back(std::move(prep));

            sched::Phase sfm;
            sfm.phase = "sfm";
            sfm.planned_device = "gpu-mask-sfm";
            sfm.args = std::move(sfm_args);
            workflow.phases.push_back(std::move(sfm));

            app::worker::Request request;
            std::string id;
            {
                sched::JobScheduler scheduler(case_root.u8string(), exe);
                id = scheduler.submit(workflow);
                check(!id.empty(), "mask binding workflow submits");
                check(wait_for([&] {
                    for (const auto& job : scheduler.list())
                        if (job.job_id == id &&
                            job.state == sched::JobState::Failed)
                            return true;
                    return false;
                }), "mask binding worker observes the dispatched SfM request");
                fs::path run_dir;
                for (const auto& job : scheduler.list())
                    if (job.job_id == id)
                        run_dir = fs::u8path(job.run_dir);
                check(find_request(run_dir, "sfm", request),
                      "mask binding reads the actual SfM worker request");
            }
            return std::pair<app::worker::Request, fs::path>(
                std::move(request), workspace);
        };

        const fs::path explicit_root = root / "mask-explicit";
        auto explicit_case = run_mask_case(
            explicit_root,
            {"auto", "--masks", (explicit_root / "stale-a").u8string(),
             "--flip-mask", "--no-masks", "--mask-dir",
             (explicit_root / "stale-b").u8string(), "--definitely-invalid"});
        const std::vector<std::string> explicit_expected = {
            "auto", "--definitely-invalid", "--no-masks"};
        check(explicit_case.first.args == explicit_expected,
              "explicit no-masks wins over aliases and inversion");

        const fs::path actual_mask_dir =
            fs::absolute(explicit_case.second / "masks");
        check(fs::is_directory(actual_mask_dir),
              "prep publishes an actual alpha-derived mask directory");
        bool readable_alpha_mask = false;
        for (const auto& entry : fs::directory_iterator(actual_mask_dir)) {
            int width = 0, height = 0, channels = 0;
            unsigned char* pixels = stbi_load(entry.path().u8string().c_str(),
                                              &width, &height, &channels, 1);
            if (pixels && width == 2 && height == 2) {
                int zero = 0, opaque = 0;
                for (int i = 0; i < 4; ++i) {
                    zero += pixels[i] == 0;
                    opaque += pixels[i] == 255;
                }
                readable_alpha_mask |= zero + opaque == 4 && zero > 0 && opaque > 0;
            }
            stbi_image_free(pixels);
        }
        check(readable_alpha_mask, "published alpha mask decodes with both transparent and opaque pixels");

        const fs::path implicit_root = root / "mask-implicit";
        auto implicit_case = run_mask_case(
            implicit_root,
            {"auto", "--mask-dir", (implicit_root / "stale-a").u8string(),
             "--flip-mask", "--masks",
             (implicit_root / "stale-b").u8string(), "--definitely-invalid"});
        const std::string implicit_mask_dir =
            fs::absolute(implicit_case.second / "masks").u8string();
        const std::vector<std::string> implicit_expected = {
            "auto", "--definitely-invalid", "--masks", implicit_mask_dir,
            "--flip-mask"};
        check(implicit_case.first.args == implicit_expected,
              "without disable canonical args consume actual masks and inversion");
    }

    {
        sched::JobScheduler s(root.u8string(), exe);
        s.set_event_callback([&](const sched::Event& e) {
            std::lock_guard<std::mutex> lk(events_mu);
            events.push_back(e);
        });
        app::OutputLease workspace_hold;
        const fs::path workflow_workspace = root / "workflow-workspace";
        std::string workspace_error;
        check(workspace_hold.acquire(workflow_workspace, workspace_error),
              "test holds workflow workspace");
        sched::WorkflowSubmitOpts workflow;
        workflow.work_dir = root.u8string();
        workflow.workspace = workflow_workspace.u8string();
        workflow.path_claims.push_back({workflow.workspace, true});
        workflow.add_scheduler_publish = false;
        sched::Phase prep;
        prep.phase = "prep";
        prep.planned_device = "gpu-workflow";
        prep.output = (root / "source-images").u8string();
        workflow.phases.push_back(std::move(prep));
        const std::string workflow_id = s.submit(workflow);
        check(wait_for([&] {
            for (const auto& job : s.list())
                if (job.job_id == workflow_id &&
                    job.state == sched::JobState::Blocked)
                    return true;
            return false;
        }), "dataset phase leases its workspace");
        for (const auto& job : s.list())
            if (job.job_id == workflow_id)
                check(job.path_claims.size() == 2,
                      "workflow and scheduler run retain ownership claims");
        check(!fs::exists(root / "source-images" / ".spirula-output.lock"),
              "dataset phase does not lock its read-only artifact");
        workspace_hold.release();
        s.remove(workflow_id);


        sched::SubmitOpts a;
        a.phase = "train";
        a.device = "gpu-a";
        a.work_dir = root.u8string();
        a.args = {"--help"};
        const std::string a_id = s.submit(a);

        sched::SubmitOpts b;
        b.phase = "train";
        b.device = "gpu-b";
        b.work_dir = root.u8string();
        b.args = {"--help"};
        const std::string b_id = s.submit(b);

        sched::SubmitOpts a2;    // same GPU as A; must wait behind A
        a2.phase = "train";
        a2.device = "gpu-a";
        a2.work_dir = root.u8string();
        a2.args = {"--help"};
        const std::string a2_id = s.submit(a2);

        check(!a_id.empty() && a_id != b_id && a_id != a2_id,
              "submitted three jobs with distinct ids");
        sched::SubmitOpts unresolved;
        unresolved.phase = "train";
        unresolved.device = "auto";
        unresolved.work_dir = root.u8string();
        unresolved.args = {"--help"};
        check(s.submit(unresolved).empty(),
              "unresolved auto device is rejected at submission");

        // A and B run concurrently; A2 queues behind A.
        check(wait_for([&] {
            auto lst = s.list();
            bool a_done = false, b_done = false;
            bool a2_queued_or_later = false;
            for (const auto& j : lst) {
                if (j.job_id == a_id && j.state == sched::JobState::Failed) a_done = true;
                if (j.job_id == b_id && j.state == sched::JobState::Failed) b_done = true;
                if (j.job_id == a2_id) a2_queued_or_later = true;
            }
            return a_done && b_done && a2_queued_or_later;
        }), "A and B complete while A2 waits its turn");

        check(wait_for([&] {
            auto lst = s.list();
            for (const auto& j : lst)
                if (j.job_id == a2_id && j.state == sched::JobState::Failed)
                    return true;
            return false;
        }), "A2 released and completed after A freed gpu-a");

        check(s.try_reserve_foreground_device("gpu-f"),
              "foreground reservation succeeds on idle device");
        check(s.try_reserve_foreground_device("gpu-f"),
              "same foreground reservation is idempotent");
        check(!s.try_reserve_foreground_device("gpu-other"),
              "foreground reservation rejects device changes");
        sched::SubmitOpts foreground;
        foreground.phase = "train";
        foreground.device = "gpu-f";
        foreground.work_dir = root.u8string();
        foreground.args = {"--help"};
        const std::string foreground_id = s.submit(foreground);
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        bool foreground_queued = false;
        for (const auto& j : s.list())
            if (j.job_id == foreground_id && j.state == sched::JobState::Queued)
                foreground_queued = true;
        check(foreground_queued, "scheduled job waits behind foreground device");
        s.set_foreground_device("");
        check(wait_for([&] {
            for (const auto& j : s.list())
                if (j.job_id == foreground_id && j.state == sched::JobState::Failed)
                    return true;
            return false;
        }), "scheduled job runs after foreground release");

        s.set_device_validator([](const std::string& device, std::string& error) {
            if (device == "gpu-bad") {
                error = "test device unavailable";
                return false;
            }
            return true;
        });
        sched::SubmitOpts invalid;
        invalid.phase = "train";
        invalid.device = "gpu-bad";
        invalid.work_dir = root.u8string();
        invalid.args = {"--help"};
        const std::string invalid_id = s.submit(invalid);
        check(wait_for([&] {
            for (const auto& j : s.list())
                if (j.job_id == invalid_id && j.state == sched::JobState::Blocked)
                    return true;
            return false;
        }), "dispatch-time device validation blocks unavailable target");

        const fs::path conflict_output = root / "conflict-output";
        app::OutputLease held_output;
        std::string output_error;
        check(held_output.acquire(conflict_output, output_error),
              "test holds scheduler output target");
        sched::SubmitOpts conflict;
        conflict.phase = "train";
        conflict.device = "gpu-c";
        conflict.work_dir = root.u8string();
        conflict.output_dir = conflict_output.u8string();
        conflict.args = {"--help"};
        const std::string conflict_id = s.submit(conflict);
        check(wait_for([&] {
            for (const auto& j : s.list())
                if (j.job_id == conflict_id && j.state == sched::JobState::Blocked)
                    return true;
            return false;
        }), "output conflict blocks before worker launch");

        s.drain_events();
        {
            std::lock_guard<std::mutex> lk(events_mu);
            check(!events.empty(), "events drain on owning thread");
        }
        s.save();
    }   // destructor: shutdown

    // Recovery: a fresh scheduler reopens state.
    {
        sched::JobScheduler s2(root.u8string(), exe);
        s2.load();
        auto lst = s2.list();
        check(lst.size() == 6, "state reloaded with all 6 jobs");
        int failed = 0;
        bool saw_unpublished = false;
        for (const auto& j : lst)
            if (j.state == sched::JobState::Failed) {
                ++failed;
                saw_unpublished = saw_unpublished ||
                    j.error == "training worker produced no output directory";
            }
        check(failed == 4, "terminal states persisted across restart");
        check(saw_unpublished, "success without published training output is rejected");
        bool saw_blocked = false;
        for (const auto& j : lst)
            if (j.state == sched::JobState::Blocked &&
                j.error == "test device unavailable")
                saw_blocked = true;
        check(saw_blocked, "blocked device reason persists across restart");
        bool saw_output_blocked = false;
        for (const auto& j : lst)
            if (j.state == sched::JobState::Blocked &&
                j.error.find("output directory is already in use") != std::string::npos)
                saw_output_blocked = true;
        check(saw_output_blocked, "output conflict reason persists across restart");

        // Fabricate an Interrupted row, write it by hand, and reload.
    }
    {
        const fs::path state = root / "job-state.json";
        const fs::path backup = root / "job-state.json.bak";
        std::ostringstream saved;
        {
            std::ifstream in(state, std::ios::binary);
            saved << in.rdbuf();
        }
        std::ofstream(backup, std::ios::binary | std::ios::trunc) << saved.str();
        std::ofstream(state, std::ios::binary | std::ios::trunc)
            << "{not valid scheduler state";
        sched::JobScheduler recovered(root.u8string(), exe);
        recovered.load();
        check(recovered.state_error().empty() && recovered.list().size() == 6,
              "valid scheduler backup replaces corrupt primary on load");
    }
    {
        const fs::path state = root / "job-state.json";
        const fs::path backup = root / "job-state.json.bak";
        std::string saved;
        {
            std::ifstream in(state, std::ios::binary);
            std::ostringstream ss;
            ss << in.rdbuf();
            saved = ss.str();
        }
        std::ofstream(backup, std::ios::binary | std::ios::trunc) << saved;
        std::ofstream(state, std::ios::binary | std::ios::trunc)
            << R"({"schema_version":1,"jobs":[{"order":0,"job_id":"bad","phase":"invalid","device":"auto","device_name":"","work_dir":"","run_dir":"run","output_dir":"","created_at":"created","state":"Queued","attempt_id":"","error":"","pending_resume":false,"last_exit_code":-1,"args":[]}]})";
        sched::JobScheduler recovered(root.u8string(), exe);
        recovered.load();
        check(recovered.state_error().empty() && recovered.list().size() == 6,
              "parseable invalid job row falls back to valid scheduler backup");
    }
    // Synthetic recovery: Running persisted, must come back Interrupted.
    {
        const fs::path p = root / "job-state.json";
        std::string text;
        {
            std::ifstream in(p, std::ios::binary);
            std::ostringstream ss; ss << in.rdbuf(); text = ss.str();
        }
        // Flip one row to Running, save-as, then reload.
        const size_t pos = text.find("\"Failed\"");
        check(pos != std::string::npos, "state file contains a Failed row");
        if (pos != std::string::npos) {
            text.replace(pos, 8, "\"Running\"");
            std::ofstream out(p, std::ios::binary | std::ios::trunc);
            out << text;
        }
        sched::JobScheduler s3(root.u8string(), exe);
        s3.pause_dispatch(true);
        s3.load();
        auto lst = s3.list();
        bool saw_interrupted = false;
        std::string interrupted_claim;
        for (const auto& j : lst)
            if (j.state == sched::JobState::Interrupted) {
                saw_interrupted = true;
                check(j.pending_resume, "interrupted row has pending_resume set");
                for (const auto& claim : j.path_claims)
                    if (claim.write && interrupted_claim.empty())
                        interrupted_claim = claim.path;
            }
        check(saw_interrupted, "persisted Running reloads as Interrupted");
        app::OutputLease second_owner;
        std::string second_owner_error;
        check(!interrupted_claim.empty() &&
                  !second_owner.acquire(fs::u8path(interrupted_claim),
                                        second_owner_error),
              "interrupted row retains its output lease");
        sched::SubmitOpts overlapping;
        overlapping.phase = "train";
        overlapping.device = "gpu-overlap";
        overlapping.work_dir = root.u8string();
        overlapping.output_dir = interrupted_claim;
        overlapping.args = {"--help"};
        const std::string overlapping_id = s3.submit(overlapping);
        bool overlap_blocked = false;
        for (const auto& j : s3.list())
            if (j.job_id == overlapping_id &&
                j.state == sched::JobState::Blocked)
                overlap_blocked = true;
        check(overlap_blocked,
              "interrupted row rejects a second output owner");
    }

    // Blocked-retry: submit on a busy device with dispatch paused, retry.
    {
        sched::JobScheduler s4(root.u8string(), exe);
        s4.pause_dispatch(true);
        sched::SubmitOpts x;
        x.phase = "train";
        x.device = "gpu-x";
        x.work_dir = root.u8string();
        x.args = {"--help"};
        const std::string xid = s4.submit(x);
        check(!xid.empty(), "submit under paused dispatch");
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        auto lst = s4.list();
        bool still_queued = false;
        for (const auto& j : lst)
            if (j.job_id == xid && j.state == sched::JobState::Queued)
                still_queued = true;
        check(still_queued, "paused dispatch leaves job queued");
        s4.pause_dispatch(false);
        check(wait_for([&] {
            auto l2 = s4.list();
            for (const auto& j : l2)
                if (j.job_id == xid && j.state == sched::JobState::Failed)
                    return true;
            return false;
        }), "unpausing dispatch runs the queued job");
    }

    if (failures) {
        std::printf("FAILED with %d error(s)\n", failures);
        return 1;
    }
    std::printf("All scheduler tests passed.\n");
    return 0;
}
