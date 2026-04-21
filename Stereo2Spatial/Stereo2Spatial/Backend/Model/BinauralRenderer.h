#pragma once

#include <string>
#include <vector>

#include <torch/torch.h>

#include "Backend/Model/HrtfBank.h"

namespace s2s::model
{

const std::vector<std::string>& Expected714ChannelOrder();

torch::Tensor ReorderToExpected714(
    const torch::Tensor& audio,
    const std::vector<std::string>& sourceChannelOrder);

torch::Tensor RenderBinaural(
    const torch::Tensor& audio714,
    const torch::Tensor& hrtfLeft,
    const torch::Tensor& hrtfRight,
    bool normalizePeak);

torch::Tensor RenderBinaural(
    const torch::Tensor& audio714,
    const HrtfBankAsset& hrtfBank);

} // namespace s2s::model
