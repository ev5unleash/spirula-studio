#pragma once

#include "core/Tensor.h"

// Adjoint input and output buffers must be distinct; grad_u accumulates.


/* == AUTO HEADER GENERATOR - DO NOT EDIT THIS LINE OR ANYTHING BELOW THIS LINE == */



void observation_blur_taps(
    DeviceVector<float> u, DeviceVector<int32_t> rows,
    DeviceVector<float> downscales, float max_sigma,
    DeviceTensor2D<float> taps, DeviceTensor2D<float> dtaps
);


void observation_blur_forward(
    const TorchTensorView& image, const TorchTensorView& masks,
    DeviceTensor2D<float> taps, const TorchTensorView& output,
    const TorchTensorView& norm, const TorchTensorView& scratch
);


void observation_blur_adjoint(
    const TorchTensorView& grad_output, const TorchTensorView& masks,
    DeviceTensor2D<float> taps, const TorchTensorView& norm,
    const TorchTensorView& grad_input, const TorchTensorView& scratch
);


void observation_blur_backward(
    const TorchTensorView& image, const TorchTensorView& masks,
    DeviceTensor2D<float> taps, DeviceTensor2D<float> dtaps,
    const TorchTensorView& output, const TorchTensorView& norm,
    const TorchTensorView& grad_output, DeviceVector<int32_t> rows,
    const TorchTensorView& grad_input, DeviceVector<float> grad_u,
    const TorchTensorView& scratch, const TorchTensorView& scratch_du
);
