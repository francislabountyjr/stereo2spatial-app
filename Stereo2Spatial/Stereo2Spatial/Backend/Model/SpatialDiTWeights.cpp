#include "Backend/Model/SpatialDiTWeights.h"

#include <sstream>
#include <stdexcept>
#include <unordered_set>

#include "Backend/Model/SafeTensorsIndex.h"
#include "Backend/Model/SafeTensorsTensorLoader.h"

namespace s2s::model
{

namespace
{

std::string BundleKeyForModelKey(const std::string& modelKey)
{
    constexpr std::string_view needle = ".mlp.2.";
    const std::size_t position = modelKey.find(needle);
    if (position == std::string::npos)
    {
        return modelKey;
    }

    std::string bundleKey = modelKey;
    bundleKey.replace(position, needle.size(), ".mlp.3.");
    return bundleKey;
}

std::string ModelKeyForBundleKey(const std::string& bundleKey)
{
    constexpr std::string_view needle = ".mlp.3.";
    const std::size_t position = bundleKey.find(needle);
    if (position == std::string::npos)
    {
        return bundleKey;
    }

    std::string modelKey = bundleKey;
    modelKey.replace(position, needle.size(), ".mlp.2.");
    return modelKey;
}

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

SpatialDiTWeightLoadReport LoadSpatialDiTWeights(
    SpatialDiT& model,
    const std::filesystem::path& safetensorsPath,
    const bool strict)
{
    SafeTensorsFile file = SafeTensorsFile::LoadFromFile(safetensorsPath);
    SpatialDiTWeightLoadReport report;
    std::unordered_set<std::string> modelKeys;

    torch::NoGradGuard noGrad;
    auto namedParameters = model->named_parameters(true);
    for (const auto& item : namedParameters)
    {
        const std::string name = item.key();
        const torch::Tensor& parameter = item.value();
        modelKeys.insert(name);

        const std::string bundleKey = BundleKeyForModelKey(name);

        if (!file.Contains(bundleKey))
        {
            report.missingModelKeys.push_back(name);
            continue;
        }

        torch::Tensor loaded = LoadSafeTensorsTensor(
            file,
            bundleKey,
            parameter.device(),
            parameter.scalar_type());
        RequireSameShape(name, parameter, loaded);
        parameter.copy_(loaded);
        ++report.matchedParameters;
    }

    for (const auto& [name, descriptor] : file.Tensors())
    {
        static_cast<void>(descriptor);
        const std::string modelKey = ModelKeyForBundleKey(name);
        if (modelKeys.find(modelKey) == modelKeys.end())
        {
            report.unexpectedBundleKeys.push_back(name);
        }
    }

    if (strict &&
        (!report.missingModelKeys.empty() || !report.unexpectedBundleKeys.empty()))
    {
        std::ostringstream stream;
        stream << "SpatialDiT weight load mismatch.";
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
