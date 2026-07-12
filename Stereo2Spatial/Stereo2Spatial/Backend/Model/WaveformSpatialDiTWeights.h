#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "Backend/Model/WaveformSpatialDiTModel.h"

namespace s2s::model
{

struct WaveformSpatialDiTWeightLoadReport
{
    std::size_t matchedParameters = 0;
    std::vector<std::string> missingModelKeys;
    std::vector<std::string> unexpectedBundleKeys;
};

std::vector<std::string> WaveformSpatialDiTParameterKeys(
    WaveformSpatialDiT& model);

WaveformSpatialDiTWeightLoadReport LoadWaveformSpatialDiTWeights(
    WaveformSpatialDiT& model,
    const std::filesystem::path& safetensorsPath,
    bool strict = true);

} // namespace s2s::model
