#pragma once

// What built the dataset in a workspace, kept beside it: the panel as it was
// when a run last started -- restored when the panel is pointed back at the
// folder -- and, per step, the settings that step's output on disk was made
// with, which is what DatasetPlan.h compares against. docs/notes/dataset-rerun.md

#include "app/DatasetPrep.h"
#include "data/Json.h"

#include <string>
#include <vector>

namespace app {

enum class Step { Frames, Masks, Model, Dense, Geometry };
inline constexpr int kNumSteps = 5;

// One setting a step's output depends on. `scope` is what it applies to -- an
// input, a camera folder -- and empty for the whole dataset. `value` is
// compared as text, so it is an identifier and never translated.
struct StepField {
    std::string key, scope, value;
    bool operator==(const StepField& o) const {
        return key == o.key && scope == o.scope && value == o.value;
    }
};
using StepFields = std::vector<StepField>;

struct StepRecord {
    bool present = false;
    // New each time the step writes its output, so a step made from an older
    // output of the one before it can tell (`frames_id` and so on).
    std::string id;
    std::string frames_id, masks_id, model_id;
    // False from the moment the step starts until it finishes.
    bool complete = false;
    StepFields fields;
    // Geometry: the kinds of map it finished, "normal" / "depth".
    std::vector<std::string> made;
    // Frames: the videos they were cut from. Not a field: how the stems were
    // numbered follows from the fields, it does not decide a reuse.
    std::vector<app::PrepCapture> captures;
};

struct DatasetRecord {
    bool present = false;
    // DatasetPreset's field table, each setting as the run that made its
    // step left it: one that kept the reconstruction does not speak for it.
    JsonValue settings;
    // encode_record_inputs, as the last run started, and as the run that
    // made each step did.
    JsonValue inputs;
    JsonValue step_inputs[kNumSteps];
    StepRecord steps[kNumSteps];
    const StepRecord& step(Step s) const { return steps[(int)s]; }
};

// Never throws: an unreadable file is no record.
DatasetRecord read_dataset_record(const std::string& workspace);

// Each rewrites only its own part of the file. `makes` names the steps the
// run starting now makes, which the settings are then recorded as making.
void write_record_settings(const std::string& workspace,
                           const std::string& settings_json,
                           const std::string& inputs_json,
                           const bool makes[kNumSteps]);
void write_step_record(const std::string& workspace, Step step,
                       const StepRecord& rec);
std::string new_step_id();

// The input rows' own settings (lens, rate, rig, order) -- not what a probe of
// the file will say again -- and the clicks drawn on them.
struct RecordInputs {
    std::vector<app::PrepInput> rows;
    std::vector<app::MaskClick> clicks;
};
std::string encode_record_inputs(const RecordInputs& in);
RecordInputs decode_record_inputs(const JsonValue& v);

// A stamp a workspace written before the record carries -- `.spirula-frames`,
// `.spirula-recon` -- as its tokens: the engine or decoder, then the flags and
// their values. Empty if none.
std::vector<std::string> read_legacy_stamp(const std::string& workspace,
                                           const char* file);

// What a runner writes into the record around a step it runs.
class StepRecorder {
public:
    StepRecorder(std::string workspace, const DatasetRecord& rec);
    // Marks the step started -- an interruption leaves it incomplete -- under
    // a new id that the steps after it are made from.
    void begin(Step s, StepFields fields, std::vector<std::string> made = {});
    // `captures`: the frames step's (StepRecord::captures).
    void finish(Step s, std::vector<app::PrepCapture> captures = {});
    const std::string& id(Step s) const { return _ids[(int)s]; }

private:
    std::string _ws;
    std::string _ids[kNumSteps];
    StepRecord _open[kNumSteps];
};

// The record writes a scheduled phase makes, frozen when it is queued: the
// panel's settings and inputs (write_record_settings) and each step it begins.
// No workspace: the phase's own frozen workspace is where they go.
struct DatasetRecordStep {
    Step step = Step::Frames;
    StepFields fields;
    std::vector<std::string> made;
};
struct DatasetRecordPlan {
    std::string settings_json, inputs_json;
    std::vector<DatasetRecordStep> steps;
};
std::string encode_dataset_record_plan(const DatasetRecordPlan& plan);
// Strict: "" is no plan (true, `plan` cleared); anything else must be one this
// encoder wrote, with JSON settings/inputs and each step at most once.
bool decode_dataset_record_plan(const std::string& text, DatasetRecordPlan& plan,
                                std::string& error);

}  // namespace app
