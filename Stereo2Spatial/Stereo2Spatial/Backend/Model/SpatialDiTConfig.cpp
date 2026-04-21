#include "Backend/Model/SpatialDiTConfig.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace s2s::model
{

namespace
{

namespace fs = std::filesystem;

std::string NormalizePath(const fs::path& path)
{
    if (path.empty())
    {
        return {};
    }

    std::error_code error;
    fs::path normalized = fs::weakly_canonical(path, error);
    if (error)
    {
        error.clear();
        normalized = fs::absolute(path, error);
    }
    if (error)
    {
        normalized = path;
    }

    return normalized.lexically_normal().generic_string();
}

fs::path ResolveBundleRoot(const std::string& bundlePath)
{
    if (bundlePath.empty())
    {
        return {};
    }

    const fs::path candidate(bundlePath);
    std::error_code error;
    if (fs::is_directory(candidate, error))
    {
        return candidate;
    }

    error.clear();
    if (fs::is_regular_file(candidate, error) && candidate.filename() == "config.json")
    {
        return candidate.parent_path();
    }

    return {};
}

void RequireFile(const fs::path& path, const char* label)
{
    std::error_code error;
    if (!fs::exists(path, error) || error)
    {
        throw std::runtime_error(std::string("Missing required bundle file: ") + label);
    }
}

const nlohmann::json& RequireKey(const nlohmann::json& object, const char* key)
{
    const auto it = object.find(key);
    if (it == object.end())
    {
        throw std::runtime_error(std::string("Bundle config is missing required key '") + key + "'.");
    }
    return *it;
}

int RequiredInt(const nlohmann::json& object, const char* key)
{
    const nlohmann::json& value = RequireKey(object, key);
    if (!value.is_number_integer() && !value.is_number_unsigned())
    {
        throw std::runtime_error(std::string("Bundle config key '") + key + "' must be an integer.");
    }
    return value.get<int>();
}

double RequiredDouble(const nlohmann::json& object, const char* key)
{
    const nlohmann::json& value = RequireKey(object, key);
    if (!value.is_number())
    {
        throw std::runtime_error(std::string("Bundle config key '") + key + "' must be numeric.");
    }
    return value.get<double>();
}

std::string RequiredString(const nlohmann::json& object, const char* key)
{
    const nlohmann::json& value = RequireKey(object, key);
    if (!value.is_string())
    {
        throw std::runtime_error(std::string("Bundle config key '") + key + "' must be a string.");
    }
    return value.get<std::string>();
}

std::vector<std::string> RequiredStringArray(const nlohmann::json& object, const char* key)
{
    const nlohmann::json& value = RequireKey(object, key);
    if (!value.is_array())
    {
        throw std::runtime_error(std::string("Bundle config key '") + key + "' must be an array.");
    }

    std::vector<std::string> values;
    values.reserve(value.size());
    for (const nlohmann::json& entry : value)
    {
        if (!entry.is_string())
        {
            throw std::runtime_error(
                std::string("Bundle config array '") + key + "' must only contain strings.");
        }
        values.push_back(entry.get<std::string>());
    }
    return values;
}

nlohmann::json ReadObjectJsonFile(const fs::path& path)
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

} // namespace

SpatialBundleRuntimeConfig LoadSpatialBundleRuntimeConfig(const std::string& bundlePath)
{
    const fs::path bundleRoot = ResolveBundleRoot(bundlePath);
    if (bundleRoot.empty())
    {
        throw std::runtime_error(
            "Bundle path must point to a bundle directory or to config.json.");
    }

    const fs::path configPath = bundleRoot / "config.json";
    const fs::path modelWeightsPath = bundleRoot / "model.safetensors";
    const fs::path vaeConfigPath = bundleRoot / "vae" / "ear_vae_v2.json";
    const fs::path vaeWeightsPath = bundleRoot / "vae" / "ear_vae_v2_48k.pyt";

    RequireFile(configPath, "config.json");
    RequireFile(modelWeightsPath, "model.safetensors");
    RequireFile(vaeConfigPath, "vae/ear_vae_v2.json");
    RequireFile(vaeWeightsPath, "vae/ear_vae_v2_48k.pyt");

    const nlohmann::json payload = ReadObjectJsonFile(configPath);

    SpatialBundleRuntimeConfig config;
    config.bundleRoot = NormalizePath(bundleRoot);
    config.modelWeightsPath = NormalizePath(modelWeightsPath);
    config.vaeConfigPath = NormalizePath(vaeConfigPath);
    config.vaeWeightsPath = NormalizePath(vaeWeightsPath);
    config.channelLayout = RequiredString(payload, "channel_layout");
    config.channelOrder = RequiredStringArray(payload, "channel_order");
    config.sampleRate = RequiredInt(payload, "sample_rate");
    config.latentFps = RequiredDouble(payload, "latent_fps");

    config.model.targetChannels = RequiredInt(payload, "target_channels");
    config.model.condChannels = RequiredInt(payload, "cond_channels");
    config.model.latentDim = RequiredInt(payload, "latent_dim");
    config.model.hiddenDim = RequiredInt(payload, "hidden_dim");
    config.model.numLayers = RequiredInt(payload, "num_layers");
    config.model.numHeads = RequiredInt(payload, "num_heads");
    config.model.mlpRatio = RequiredDouble(payload, "mlp_ratio");
    config.model.timestepEmbedDim = RequiredInt(payload, "timestep_embed_dim");
    config.model.timestepScale = RequiredDouble(payload, "timestep_scale");
    config.model.maxPeriod = RequiredDouble(payload, "max_period");
    config.model.numMemoryTokens =
        payload.contains("num_memory_tokens") ? RequiredInt(payload, "num_memory_tokens") : 0;

    return config;
}

} // namespace s2s::model
