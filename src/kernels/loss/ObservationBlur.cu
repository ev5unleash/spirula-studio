// Declaration source for the Vulkan-only observation model. CUDA never silently
// accepts a requested correction. Null output calls remain cheap feature-off no-ops.
#include <core/Tensor.h>
#include <stdexcept>

/*[AutoHeaderGeneratorExport]*/
void observation_blur_taps(
    DeviceVector<float> u, DeviceVector<int32_t> rows,
    DeviceVector<float> downscales, float max_sigma,
    DeviceTensor2D<float> taps, DeviceTensor2D<float> dtaps
) {
    if (taps.data_ptr() || dtaps.data_ptr())
        throw std::runtime_error("observation blur is supported only by the Vulkan backend");
}

/*[AutoHeaderGeneratorExport]*/
void observation_blur_forward(
    const TorchTensorView& image, const TorchTensorView& masks,
    DeviceTensor2D<float> taps, const TorchTensorView& output,
    const TorchTensorView& norm, const TorchTensorView& scratch
) {
    if (std::get<0>(output))
        throw std::runtime_error("observation blur is supported only by the Vulkan backend");
}

/*[AutoHeaderGeneratorExport]*/
void observation_blur_adjoint(
    const TorchTensorView& grad_output, const TorchTensorView& masks,
    DeviceTensor2D<float> taps, const TorchTensorView& norm,
    const TorchTensorView& grad_input, const TorchTensorView& scratch
) {
    if (std::get<0>(grad_input))
        throw std::runtime_error("observation blur is supported only by the Vulkan backend");
}

/*[AutoHeaderGeneratorExport]*/
void observation_blur_backward(
    const TorchTensorView& image, const TorchTensorView& masks,
    DeviceTensor2D<float> taps, DeviceTensor2D<float> dtaps,
    const TorchTensorView& output, const TorchTensorView& norm,
    const TorchTensorView& grad_output, DeviceVector<int32_t> rows,
    const TorchTensorView& grad_input, DeviceVector<float> grad_u,
    const TorchTensorView& scratch, const TorchTensorView& scratch_du
) {
    if (std::get<0>(grad_input) || grad_u.data_ptr())
        throw std::runtime_error("observation blur is supported only by the Vulkan backend");
}
