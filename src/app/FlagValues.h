#pragma once
// `--flag=value` as two words, the way `spirula sfm` reads its arguments.

#include <string>
#include <vector>

namespace app {

// Splits every `--flag=value` from index `from` on, at its first `=`.
inline std::vector<std::string> split_flag_values(const std::vector<std::string>& in,
                                                  size_t from) {
    std::vector<std::string> out;
    for (size_t i = 0; i < in.size(); i++) {
        const std::string& a = in[i];
        const size_t eq = a.find('=');
        if (i >= from && eq != std::string::npos && eq > 2 && a.compare(0, 2, "--") == 0) {
            out.push_back(a.substr(0, eq));
            out.push_back(a.substr(eq + 1));
        } else {
            out.push_back(a);
        }
    }
    return out;
}

// Whether a child reading `argv` would find a command to run after it ends.
inline bool has_finish_command(const std::vector<std::string>& argv) {
    for (const std::string& a : split_flag_values(argv, 0))
        if (a == "--finish-command") return true;
    return false;
}

}  // namespace app
