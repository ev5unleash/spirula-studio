#include "backend/vulkan/kernels/PoseCorrection.h"
#include "backend/vulkan/kernels/KernelCommon.h"

void pose_correction_dispatch(const char* entry, PoseCorrectionParams p) {
    vkk::dispatch_flat(entry, backend::vk::SpecList{}, p.n, 256,
                       &p, sizeof(p), &p.wgs_per_row);
}
