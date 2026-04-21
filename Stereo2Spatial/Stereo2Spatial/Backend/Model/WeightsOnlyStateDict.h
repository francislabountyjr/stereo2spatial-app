#pragma once

#include "Backend/Model/ZipArchive.h"

#include <torch/torch.h>

#include <string>
#include <vector>

namespace s2s::model
{

struct WeightsOnlyStateDictEntry
{
    std::string key;
    at::Tensor tensor;
};

struct WeightsOnlyStateDict
{
    std::vector<WeightsOnlyStateDictEntry> entries;
};

WeightsOnlyStateDict LoadWeightsOnlyStateDict(const ZipArchive& archive);

} // namespace s2s::model
