#pragma once

#include "app/EvalGuard.h"
#include "core/Tensor.h"

#include <cstdint>

namespace spirula {

constexpr int kEvalRenderGuardWordsPerGroup = 3;

EvalRenderIssue eval_render_issue_vulkan(const TorchTensorView& pred, const TorchTensorView& ref,
                                        const TorchTensorView& mask, uint32_t* partials);

}  // namespace spirula
