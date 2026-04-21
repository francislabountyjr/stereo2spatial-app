#include "Backend/Model/BinauralRenderer.h"

#include <algorithm>
#include <array>
#include <stdexcept>

#include <torch/nn/functional/conv.h>
#include <torch/nn/functional/padding.h>

namespace s2s::model
{
namespace
{

constexpr int64_t kExpectedChannelCount = 12;
constexpr int64_t kLfeChannelIndex = 3;

const std::array<const char*, kExpectedChannelCount> kExpectedOrder = {
    "FL",
    "FR",
    "FC",
    "LFE",
    "BL",
    "BR",
    "SL",
    "SR",
    "TFL",
    "TFR",
    "TBL",
    "TBR",
};

std::string TensorShapeString(const torch::Tensor& tensor)
{
    std::string result = "[";
    for (int64_t index = 0; index < tensor.dim(); ++index)
    {
        if (index > 0)
        {
            result += ",";
        }
        result += std::to_string(tensor.size(index));
    }
    result += "]";
    return result;
}

void ValidateChannelFirstTensor(const torch::Tensor& tensor, const std::string& label)
{
    if (tensor.dim() != 2 || tensor.size(0) != kExpectedChannelCount)
    {
        throw std::runtime_error(
            label + " must be shaped [12,T], got " + TensorShapeString(tensor));
    }
}

int64_t SourceIndexForChannel(
    const std::vector<std::string>& sourceChannelOrder,
    const std::string& expectedChannel)
{
    const auto iterator = std::find(
        sourceChannelOrder.begin(),
        sourceChannelOrder.end(),
        expectedChannel);
    if (iterator == sourceChannelOrder.end())
    {
        throw std::runtime_error("Source channel order is missing expected channel " + expectedChannel);
    }
    return static_cast<int64_t>(std::distance(sourceChannelOrder.begin(), iterator));
}

} // namespace

const std::vector<std::string>& Expected714ChannelOrder()
{
    static const std::vector<std::string> order = {
        kExpectedOrder.begin(),
        kExpectedOrder.end(),
    };
    return order;
}

torch::Tensor ReorderToExpected714(
    const torch::Tensor& audio,
    const std::vector<std::string>& sourceChannelOrder)
{
    ValidateChannelFirstTensor(audio, "audio");
    if (sourceChannelOrder.size() != kExpectedChannelCount)
    {
        throw std::runtime_error("sourceChannelOrder must contain exactly 12 channels");
    }

    if (sourceChannelOrder == Expected714ChannelOrder())
    {
        return audio.contiguous();
    }

    std::vector<int64_t> indices;
    indices.reserve(kExpectedChannelCount);
    for (const std::string& channel : Expected714ChannelOrder())
    {
        indices.push_back(SourceIndexForChannel(sourceChannelOrder, channel));
    }

    const torch::Tensor indexTensor = torch::tensor(
        indices,
        torch::TensorOptions().dtype(torch::kInt64).device(audio.device()));
    return audio.index_select(0, indexTensor).contiguous();
}

torch::Tensor RenderBinaural(
    const torch::Tensor& audio714,
    const torch::Tensor& hrtfLeft,
    const torch::Tensor& hrtfRight,
    const bool normalizePeak)
{
    ValidateChannelFirstTensor(audio714, "audio714");
    ValidateChannelFirstTensor(hrtfLeft, "hrtfLeft");
    ValidateChannelFirstTensor(hrtfRight, "hrtfRight");
    if (hrtfLeft.sizes() != hrtfRight.sizes())
    {
        throw std::runtime_error("hrtfLeft and hrtfRight must have the same shape");
    }

    const torch::Device device = audio714.device();
    const torch::Tensor audio = audio714.to(device, torch::kFloat32).contiguous();
    const torch::Tensor left = hrtfLeft.to(device, torch::kFloat32).contiguous();
    const torch::Tensor right = hrtfRight.to(device, torch::kFloat32).contiguous();

    const int64_t signalLength = audio.size(1);
    const int64_t filterLength = left.size(1);
    torch::Tensor output = torch::zeros(
        {2, signalLength + filterLength - 1},
        torch::TensorOptions().dtype(torch::kFloat32).device(device));

    for (int64_t channelIndex = 0; channelIndex < kExpectedChannelCount; ++channelIndex)
    {
        const torch::Tensor signal = audio[channelIndex].view({1, 1, signalLength});
        if (channelIndex == kLfeChannelIndex)
        {
            const torch::Tensor lfe = 0.5f * audio[channelIndex].view({1, signalLength});
            output.index({0}).slice(0, 0, signalLength).add_(lfe.squeeze(0));
            output.index({1}).slice(0, 0, signalLength).add_(lfe.squeeze(0));
            continue;
        }

        const torch::Tensor padded = torch::nn::functional::pad(
            signal,
            torch::nn::functional::PadFuncOptions({filterLength - 1, filterLength - 1}));
        const torch::Tensor leftKernel = left[channelIndex].flip(0).view({1, 1, filterLength});
        const torch::Tensor rightKernel = right[channelIndex].flip(0).view({1, 1, filterLength});

        output.index({0}).add_(
            torch::nn::functional::conv1d(
                padded,
                leftKernel,
                torch::nn::functional::Conv1dFuncOptions())
                .view({-1}));
        output.index({1}).add_(
            torch::nn::functional::conv1d(
                padded,
                rightKernel,
                torch::nn::functional::Conv1dFuncOptions())
                .view({-1}));
    }

    if (normalizePeak)
    {
        output = output / output.abs().add(1.0e-6f).max();
    }
    return output.contiguous();
}

torch::Tensor RenderBinaural(
    const torch::Tensor& audio714,
    const HrtfBankAsset& hrtfBank)
{
    return RenderBinaural(
        audio714,
        hrtfBank.hrtfLeft,
        hrtfBank.hrtfRight,
        hrtfBank.normalizePeak);
}

} // namespace s2s::model
