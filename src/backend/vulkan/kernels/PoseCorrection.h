#pragma once
#include <cstdint>

// Shared host/Slang ABI for the three pose-correction operations. No allocations.
struct PoseCorrectionParams {
    uint64_t base, xi, rows, ids, output, view_grad, grad, observed, centers;
    uint32_t n, post_count, wgs_per_row;
    float rotation_scale, translation_scale;
};
static_assert(sizeof(PoseCorrectionParams) == 96, "Slang pose ABI");
void pose_correction_dispatch(const char* entry, PoseCorrectionParams params);
