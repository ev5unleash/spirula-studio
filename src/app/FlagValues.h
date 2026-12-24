#pragma once
// `--flag=value` as two words, the way `spirula sfm` reads its arguments, and
// the whole-string number reading every tool applies to those values.

#include "i18n/catalog/Partition.h"

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>

namespace app {

// All of `text` as a finite number that fits T; `out` is untouched otherwise.
template <class T>
bool parse_number(const std::string& text, T& out) {
    static_assert(std::is_signed_v<T>);
    if (text.empty() || std::isspace((unsigned char)text[0])) return false;
    const char* end_of_text = text.c_str() + text.size();
    char* end = nullptr;
    if constexpr (std::is_floating_point_v<T>) {
        const double v = std::strtod(text.c_str(), &end);
        if (end != end_of_text || !std::isfinite(v) ||
            std::fabs(v) > (double)std::numeric_limits<T>::max())
            return false;
        out = (T)v;
    } else {
        errno = 0;
        const long long v = std::strtoll(text.c_str(), &end, 10);
        if (end != end_of_text || errno == ERANGE || v < std::numeric_limits<T>::min() ||
            v > std::numeric_limits<T>::max())
            return false;
        out = (T)v;
    }
    return true;
}

// `text` as exactly `n` numbers, each pair split by one of `separators`; blanks
// around a list's items are allowed.
template <class T>
bool parse_numbers(const std::string& text, const char* separators, T* out, int n) {
    size_t at = 0;
    for (int i = 0; i < n; i++) {
        const size_t sep = text.find_first_of(separators, at);
        if ((sep == std::string::npos) != (i + 1 == n)) return false;
        std::string item = text.substr(at, sep == std::string::npos ? sep : sep - at);
        item.erase(0, item.find_first_not_of(' '));
        item.erase(item.find_last_not_of(' ') + 1);
        if (!parse_number(item, out[i])) return false;
        at = sep + 1;
    }
    return true;
}

// Ends the run with the usage status, naming the flag whose value is not a number.
[[noreturn]] inline void reject_value(const std::string& value, const std::string& flag) {
    namespace P = spirula::i18n::msg::partition;
    std::fprintf(stderr, "%s\n",
                 spirula::i18n::format(P::err_bad_value, {value, flag}).c_str());
    std::exit(2);
}

template <class T>
void number_flag(T& out, const std::string& value, const std::string& flag) {
    if (!parse_number(value, out)) reject_value(value, flag);
}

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
