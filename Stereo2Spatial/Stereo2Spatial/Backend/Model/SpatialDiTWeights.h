#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "Backend/Model/SpatialDiTModel.h"

namespace s2s::model
{

struct SpatialDiTWeightLoadReport
{
    std::size_t matchedParameters = 0;
    std::vector<std::string> missingModelKeys;
    std::vector<std::string> unexpectedBundleKeys;
};

SpatialDiTWeightLoadReport LoadSpatialDiTWeights(
    SpatialDiT& model,
    const std::filesystem::path& safetensorsPath,
    bool strict = true);

} // namespace s2s::model
