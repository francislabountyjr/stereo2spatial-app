#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "Backend/Model/EarVaeModel.h"
#include "Backend/Model/WeightsOnlyStateDict.h"

namespace s2s::model
{

struct EarVaeWeightLoadReport
{
    std::size_t matchedParameters = 0;
    std::vector<std::string> missingModelKeys;
    std::vector<std::string> unexpectedCheckpointKeys;
    bool checkpointHasTransformer = false;
};

WeightsOnlyStateDict LoadEarVaeStateDict(const std::filesystem::path& checkpointPath);
bool EarVaeCheckpointHasTransformer(const WeightsOnlyStateDict& stateDict);

EarVaeWeightLoadReport LoadEarVaeWeights(
    EarVae& model,
    const WeightsOnlyStateDict& stateDict,
    bool strict = true);

EarVaeWeightLoadReport LoadEarVaeWeights(
    EarVae& model,
    const std::filesystem::path& checkpointPath,
    bool strict = true);

} // namespace s2s::model
