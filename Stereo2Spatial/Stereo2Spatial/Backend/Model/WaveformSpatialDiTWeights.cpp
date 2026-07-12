#include "Backend/Model/WaveformSpatialDiTWeights.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

#include "Backend/Model/SafeTensorsIndex.h"
#include "Backend/Model/SafeTensorsTensorLoader.h"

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
    stream << "Shape mismatch for waveform parameter '" << name << "': expected [";
    for (int64_t index = 0; index < expected.dim(); ++index)
    {
        if (index > 0)
        {
            stream << ',';
        }
        stream << expected.size(index);
    }
    stream << "] but bundle provided [";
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

std::vector<std::string> WaveformSpatialDiTParameterKeys(
    WaveformSpatialDiT& model)
{
    std::vector<std::string> keys;
    const auto parameters = model->named_parameters(true);
    keys.reserve(parameters.size());
    for (const auto& item : parameters)
    {
        keys.push_back(item.key());
    }
    std::sort(keys.begin(), keys.end());
    return keys;
}

WaveformSpatialDiTWeightLoadReport LoadWaveformSpatialDiTWeights(
    WaveformSpatialDiT& model,
    const std::filesystem::path& safetensorsPath,
    const bool strict)
{
    const SafeTensorsFile file = SafeTensorsFile::LoadFromFile(safetensorsPath);
    WaveformSpatialDiTWeightLoadReport report;
    std::unordered_set<std::string> modelKeys;

    torch::NoGradGuard noGrad;
    auto namedParameters = model->named_parameters(true);
    for (const auto& item : namedParameters)
    {
        const std::string name = item.key();
        const torch::Tensor& parameter = item.value();
        modelKeys.insert(name);

        if (!file.Contains(name))
        {
            report.missingModelKeys.push_back(name);
            continue;
        }

        const torch::Tensor loaded = LoadSafeTensorsTensor(
            file,
            name,
            parameter.device(),
            parameter.scalar_type());
        RequireSameShape(name, parameter, loaded);
        parameter.copy_(loaded);
        ++report.matchedParameters;
    }

    for (const auto& [name, descriptor] : file.Tensors())
    {
        static_cast<void>(descriptor);
        if (modelKeys.find(name) == modelKeys.end())
        {
            report.unexpectedBundleKeys.push_back(name);
        }
    }

    std::sort(report.missingModelKeys.begin(), report.missingModelKeys.end());
    std::sort(report.unexpectedBundleKeys.begin(), report.unexpectedBundleKeys.end());

    if (strict &&
        (!report.missingModelKeys.empty() || !report.unexpectedBundleKeys.empty()))
    {
        std::ostringstream stream;
        stream << "Waveform SpatialDiT weight load mismatch.";
        if (!report.missingModelKeys.empty())
        {
            stream << " Missing model keys: " << JoinKeys(report.missingModelKeys) << '.';
        }
        if (!report.unexpectedBundleKeys.empty())
        {
            stream << " Unexpected bundle keys: " << JoinKeys(report.unexpectedBundleKeys) << '.';
        }
        throw std::runtime_error(stream.str());
    }

    return report;
}

} // namespace s2s::model
