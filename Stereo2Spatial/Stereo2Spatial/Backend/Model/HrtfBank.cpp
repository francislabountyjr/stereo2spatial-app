#include "Backend/Model/HrtfBank.h"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "Backend/Model/BinauralRenderer.h"
#include "Backend/Model/SafeTensorsIndex.h"
#include "Backend/Model/SafeTensorsTensorLoader.h"

namespace s2s::model
{
namespace
{

constexpr const char* kMetadataFilename = "metadata.json";

std::string NormalizePath(const std::filesystem::path& path)
{
    if (path.empty())
    {
        return {};
    }

    std::error_code error;
    std::filesystem::path normalized = std::filesystem::weakly_canonical(path, error);
    if (error)
    {
        error.clear();
        normalized = std::filesystem::absolute(path, error);
    }
    if (error)
    {
        normalized = path;
    }
    return normalized.lexically_normal().generic_string();
}

std::filesystem::path ResolveAssetRoot(const std::filesystem::path& path)
{
    std::error_code error;
    if (std::filesystem::is_directory(path, error))
    {
        return path;
    }
    if (error)
    {
        throw std::runtime_error("Failed to inspect HRTF asset path: " + NormalizePath(path));
    }
    return path.parent_path();
}

nlohmann::json ReadObjectJsonFile(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error("Failed to open " + NormalizePath(path));
    }

    nlohmann::json document;
    stream >> document;
    if (!document.is_object())
    {
        throw std::runtime_error("JSON root must be an object: " + NormalizePath(path));
    }
    return document;
}

std::string ReadRequiredString(const nlohmann::json& document, const std::string& key)
{
    if (!document.contains(key) || !document.at(key).is_string())
    {
        throw std::runtime_error("HRTF asset metadata missing string key: " + key);
    }
    return document.at(key).get<std::string>();
}

std::string ReadOptionalString(
    const nlohmann::json& document,
    const std::string& key,
    const std::string& defaultValue = {})
{
    if (!document.contains(key))
    {
        return defaultValue;
    }

    if (!document.at(key).is_string())
    {
        throw std::runtime_error("HRTF asset metadata string key had a non-string value: " + key);
    }

    return document.at(key).get<std::string>();
}

int64_t ReadRequiredInteger(const nlohmann::json& document, const std::string& key)
{
    if (!document.contains(key) || !document.at(key).is_number_integer())
    {
        throw std::runtime_error("HRTF asset metadata missing integer key: " + key);
    }
    return document.at(key).get<int64_t>();
}

bool ReadRequiredBoolean(const nlohmann::json& document, const std::string& key)
{
    if (!document.contains(key) || !document.at(key).is_boolean())
    {
        throw std::runtime_error("HRTF asset metadata missing boolean key: " + key);
    }
    return document.at(key).get<bool>();
}

std::vector<std::string> ReadRequiredStringArray(
    const nlohmann::json& document,
    const std::string& key)
{
    if (!document.contains(key) || !document.at(key).is_array())
    {
        throw std::runtime_error("HRTF asset metadata missing array key: " + key);
    }

    std::vector<std::string> values;
    for (const auto& entry : document.at(key))
    {
        if (!entry.is_string())
        {
            throw std::runtime_error("HRTF asset metadata array contains non-string value for key: " + key);
        }
        values.push_back(entry.get<std::string>());
    }
    return values;
}

void ValidateAssetMetadata(const HrtfBankAsset& asset)
{
    if (asset.channelLayout != "7.1.4")
    {
        throw std::runtime_error("Unsupported HRTF asset channel layout: " + asset.channelLayout);
    }
    if (asset.channelOrder != Expected714ChannelOrder())
    {
        throw std::runtime_error("HRTF asset channel order did not match expected 7.1.4 order");
    }
    if (asset.sampleRate != 48000)
    {
        throw std::runtime_error("HRTF asset sample rate must be 48000");
    }
    if (asset.filterLength <= 0)
    {
        throw std::runtime_error("HRTF asset filter length must be > 0");
    }
}

void ValidateBankTensor(
    const torch::Tensor& tensor,
    const int64_t expectedFilterLength,
    const std::string& label)
{
    const std::vector<int64_t> expectedSizes = {12, expectedFilterLength};
    if (tensor.sizes() != expectedSizes)
    {
        throw std::runtime_error(
            label + " must be shaped [12," + std::to_string(expectedFilterLength) + "]");
    }
}

} // namespace

HrtfBankAsset LoadHrtfBankAsset(const std::filesystem::path& path)
{
    const std::filesystem::path assetRoot = ResolveAssetRoot(path);
    const nlohmann::json metadata = ReadObjectJsonFile(assetRoot / kMetadataFilename);
    const std::string assetKind = ReadRequiredString(metadata, "asset_kind");
    if (assetKind != "stereo2spatial_hrtf_bank")
    {
        throw std::runtime_error("Unsupported HRTF asset kind: " + assetKind);
    }
    const std::string tensorFilename = ReadRequiredString(metadata, "tensor_filename");

    HrtfBankAsset asset;
    asset.assetId = ReadRequiredString(metadata, "asset_id");
    asset.assetVersion = ReadRequiredString(metadata, "asset_version");
    asset.sourceSofaPath = ReadOptionalString(
        metadata,
        "source_sofa_path",
        ReadOptionalString(metadata, "source_sofa_name"));
    asset.channelLayout = ReadRequiredString(metadata, "channel_layout");
    asset.channelOrder = ReadRequiredStringArray(metadata, "channel_order");
    asset.sampleRate = ReadRequiredInteger(metadata, "sample_rate");
    asset.filterLength = ReadRequiredInteger(metadata, "filter_length");
    asset.normalizePeak = ReadRequiredBoolean(metadata, "normalize_peak_default");
    ValidateAssetMetadata(asset);

    const SafeTensorsFile bankFile = SafeTensorsFile::LoadFromFile(assetRoot / tensorFilename);
    asset.hrtfLeft = LoadSafeTensorsTensor(bankFile, "hrtf_left", torch::Device(torch::kCPU), torch::kFloat32);
    asset.hrtfRight = LoadSafeTensorsTensor(bankFile, "hrtf_right", torch::Device(torch::kCPU), torch::kFloat32);

    ValidateBankTensor(asset.hrtfLeft, asset.filterLength, "hrtf_left");
    ValidateBankTensor(asset.hrtfRight, asset.filterLength, "hrtf_right");
    return asset;
}

} // namespace s2s::model
