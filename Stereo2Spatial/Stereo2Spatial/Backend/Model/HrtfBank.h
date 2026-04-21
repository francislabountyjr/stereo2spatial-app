#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <torch/torch.h>

namespace s2s::model
{

struct HrtfBankAsset
{
    std::string assetId;
    std::string assetVersion;
    std::string sourceSofaPath;
    std::string channelLayout;
    std::vector<std::string> channelOrder;
    int64_t sampleRate = 0;
    int64_t filterLength = 0;
    bool normalizePeak = true;
    torch::Tensor hrtfLeft;
    torch::Tensor hrtfRight;
};

HrtfBankAsset LoadHrtfBankAsset(const std::filesystem::path& path);

} // namespace s2s::model
