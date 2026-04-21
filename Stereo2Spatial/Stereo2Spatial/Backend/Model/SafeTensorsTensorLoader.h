#pragma once

#include "Backend/Model/SafeTensorsIndex.h"

#include <optional>

#include <torch/torch.h>

namespace s2s::model
{

torch::Tensor LoadSafeTensorsTensor(
    const TensorDescriptor& descriptor,
    const torch::Device& device,
    std::optional<torch::Dtype> targetDType = std::nullopt);

torch::Tensor LoadSafeTensorsTensor(
    const SafeTensorsFile& file,
    const std::string& name,
    const torch::Device& device,
    std::optional<torch::Dtype> targetDType = std::nullopt);

} // namespace s2s::model
