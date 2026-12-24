#pragma once
// Writes the headers the codec decoder tests feed in, and reports their cases.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <string>
#include <vector>

namespace bits {

using Bytes = std::vector<uint8_t>;

inline Bytes operator+(Bytes a, const Bytes& b) { a.insert(a.end(), b.begin(), b.end()); return a; }

struct Writer {
    Bytes out;
    int used = 0;

    Writer& u(int n, uint64_t v) {
        for (int i = n - 1; i >= 0; --i) {
            if (used % 8 == 0) out.push_back(0);
            out.back() |= uint8_t(((v >> i) & 1u) << (7 - used++ % 8));
        }
        return *this;
    }
    Writer& zeros(int n) {
        for (; n > 0; --n) u(1, 0);
        return *this;
    }
    Writer& ue(uint32_t v) {
        int len = 0;
        while ((uint64_t(v) + 1) >> (len + 1)) ++len;
        return zeros(len).u(len + 1, uint64_t(v) + 1);
    }
    // A NAL unit: header, then the payload with its stop bit and emulation prevention.
    Bytes nal(Bytes header) {
        u(1, 1);
        int run = 0;
        for (uint8_t b : out) {
            if (run >= 2 && b <= 3) {
                header.push_back(3);
                run = 0;
            }
            run = b ? 0 : run + 1;
            header.push_back(b);
        }
        return header;
    }
};

// 16-bit length, then the unit: the entry of an avcC or hvcC record.
inline Bytes sized16(const Bytes& nal) {
    return Bytes{uint8_t(nal.size() >> 8), uint8_t(nal.size())} + nal;
}

// 4-byte length prefix, as in an MP4 sample.
inline Bytes sample(const Bytes& nal) { return Bytes{0, 0} + sized16(nal); }

inline int failures = 0;
inline const char* only = nullptr;   // optional: run the cases whose name contains this

inline void check(const char* name, bool ok, const std::string& what) {
    std::printf("%s %s: %s\n", ok ? "ok  " : "FAIL", name, what.c_str());
    std::fflush(stdout);
    failures += !ok;
}

template <class F>
void run(const char* name, F&& body) {
    if (only && !std::strstr(name, only)) return;
    std::printf("     %s\n", name);
    std::fflush(stdout);
    try {
        body();
    } catch (const std::exception& e) {
        check(name, false, e.what());
    }
}

}  // namespace bits
