#pragma once
// What a dataset folder, or a preset from outside Spirula's preset folder, is
// not trusted to set, and the log lines that say what was left out.

#include "app/gui/ColmapRunner.h"
#include "app/gui/SfmRunner.h"
#include "i18n/catalog/Log.h"

#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace gui {

struct IgnoredNotes {
    std::mutex mu;
    std::set<std::string> seen;
    std::vector<std::string> pending;
};

inline IgnoredNotes& ignored_notes() {
    static IgnoredNotes notes;
    return notes;
}

// Queued once per line, however often the same file is read.
inline void note_ignored(std::string line) {
    IgnoredNotes& n = ignored_notes();
    std::lock_guard<std::mutex> lock(n.mu);
    if (n.seen.insert(line).second) n.pending.push_back(std::move(line));
}

inline void note_ignored_setting(const std::string& setting, const std::string& source) {
    note_ignored(spirula::i18n::format(spirula::i18n::msg::log::ignored_saved_setting,
                                       {setting, source}));
}

inline std::vector<std::string> take_ignored_notes() {
    IgnoredNotes& n = ignored_notes();
    std::lock_guard<std::mutex> lock(n.mu);
    return std::exchange(n.pending, {});
}

// A value that a child could read as a flag of its own.
inline bool is_flag_text(const std::string& s) { return s.compare(0, 2, "--") == 0; }

// Empty, or a lens either reconstruction engine knows.
inline bool known_camera_model(const std::string& m) {
    if (m.empty()) return true;
    for (const char* k : kSfmCameraModels)
        if (m == k) return true;
    for (const char* k : kColmapCameraModels)
        if (m == k) return true;
    return false;
}

}  // namespace gui
