#include "Backend/Model/EarVaeWeights.h"

#include "Backend/Model/WeightsOnlyStateDict.h"

#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace s2s::model
{
namespace
{

void RequireSameShape(
    const std::string& name,
    const torch::Tensor& expected,
    const torch::Tensor& actual)
{
    if (expected.sizes() == actual.sizes())
    {
        return;
    }

    std::ostringstream stream;
    stream << "Shape mismatch for parameter '" << name << "': expected [";
    for (int64_t index = 0; index < expected.dim(); ++index)
    {
        if (index > 0)
        {
            stream << ',';
        }
        stream << expected.size(index);
    }
    stream << "] but checkpoint provided [";
    for (int64_t index = 0; index < actual.dim(); ++index)
    {
        if (index > 0)
        {
            stream << ',';
        }
        stream << actual.size(index);
    }
    stream << ']';
    throw std::runtime_error(stream.str());
}

std::string JoinKeys(const std::vector<std::string>& keys)
{
    std::ostringstream stream;
    for (std::size_t index = 0; index < keys.size(); ++index)
    {
        if (index > 0)
        {
            stream << ", ";
        }
        stream << keys[index];
    }
    return stream.str();
}

} // namespace

WeightsOnlyStateDict LoadEarVaeStateDict(const std::filesystem::path& checkpointPath)
{
    const ZipArchive archive = OpenZipArchive(checkpointPath);
    return LoadWeightsOnlyStateDict(archive);
}

bool EarVaeCheckpointHasTransformer(const WeightsOnlyStateDict& stateDict)
{
    for (const auto& entry : stateDict.entries)
    {
        if (entry.key.rfind("transformers.", 0) == 0)
        {
            return true;
        }
    }
    return false;
}

EarVaeWeightLoadReport LoadEarVaeWeights(
    EarVae& model,
    const WeightsOnlyStateDict& stateDict,
    const bool strict)
{
    std::unordered_map<std::string, torch::Tensor> checkpointTensors;
    checkpointTensors.reserve(stateDict.entries.size());
    EarVaeWeightLoadReport report;
    for (const auto& entry : stateDict.entries)
    {
        checkpointTensors.emplace(entry.key, entry.tensor);
    }
    report.checkpointHasTransformer = EarVaeCheckpointHasTransformer(stateDict);

    std::unordered_set<std::string> modelKeys;
    torch::NoGradGuard noGrad;
    auto namedParameters = model->named_parameters(true);
    for (const auto& item : namedParameters)
    {
        const std::string name = item.key();
        const torch::Tensor& parameter = item.value();
        modelKeys.insert(name);

        const auto found = checkpointTensors.find(name);
        if (found == checkpointTensors.end())
        {
            report.missingModelKeys.push_back(name);
            continue;
        }

        torch::Tensor loaded =
            found->second.to(parameter.device(), parameter.scalar_type()).contiguous();
        RequireSameShape(name, parameter, loaded);
        parameter.copy_(loaded);
        ++report.matchedParameters;
    }

    for (const auto& entry : stateDict.entries)
    {
        if (modelKeys.find(entry.key) == modelKeys.end())
        {
            report.unexpectedCheckpointKeys.push_back(entry.key);
        }
    }

    if (strict &&
        (!report.missingModelKeys.empty() || !report.unexpectedCheckpointKeys.empty()))
    {
        std::ostringstream stream;
        stream << "EAR-VAE weight load mismatch.";
        if (!report.missingModelKeys.empty())
        {
            stream << " Missing model keys: " << JoinKeys(report.missingModelKeys) << '.';
        }
        if (!report.unexpectedCheckpointKeys.empty())
        {
            stream << " Unexpected checkpoint keys: " << JoinKeys(report.unexpectedCheckpointKeys)
                   << '.';
        }
        throw std::runtime_error(stream.str());
    }

    return report;
}

EarVaeWeightLoadReport LoadEarVaeWeights(
    EarVae& model,
    const std::filesystem::path& checkpointPath,
    const bool strict)
{
    const WeightsOnlyStateDict stateDict = LoadEarVaeStateDict(checkpointPath);
    return LoadEarVaeWeights(model, stateDict, strict);
}

} // namespace s2s::model
