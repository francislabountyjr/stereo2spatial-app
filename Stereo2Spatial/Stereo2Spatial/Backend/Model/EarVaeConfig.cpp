#include "Backend/Model/EarVaeConfig.h"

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
        throw std::runtime_error(std::string("Missing required VAE bundle file: ") + label);
    }
}

const nlohmann::json& RequireKey(const nlohmann::json& object, const char* key)
{
    const auto it = object.find(key);
    if (it == object.end())
    {
        throw std::runtime_error(std::string("EAR-VAE config is missing key '") + key + "'.");
    }
    return *it;
}

int64_t RequiredInt64(const nlohmann::json& object, const char* key)
{
    const auto& value = RequireKey(object, key);
    if (!value.is_number_integer() && !value.is_number_unsigned())
    {
        throw std::runtime_error(std::string("EAR-VAE config key '") + key + "' must be an integer.");
    }
    return value.get<int64_t>();
}

bool OptionalBool(const nlohmann::json& object, const char* key, const bool fallback)
{
    const auto it = object.find(key);
    if (it == object.end())
    {
        return fallback;
    }
    if (!it->is_boolean())
    {
        throw std::runtime_error(std::string("EAR-VAE config key '") + key + "' must be a boolean.");
    }
    return it->get<bool>();
}

std::vector<int64_t> RequiredInt64Array(const nlohmann::json& object, const char* key)
{
    const auto& value = RequireKey(object, key);
    if (!value.is_array())
    {
        throw std::runtime_error(std::string("EAR-VAE config key '") + key + "' must be an array.");
    }

    std::vector<int64_t> values;
    values.reserve(value.size());
    for (const auto& entry : value)
    {
        if (!entry.is_number_integer() && !entry.is_number_unsigned())
        {
            throw std::runtime_error(
                std::string("EAR-VAE config array '") + key + "' must only contain integers.");
        }
        values.push_back(entry.get<int64_t>());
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

EarVaeEncoderConfig ParseEncoderConfig(const nlohmann::json& object)
{
    EarVaeEncoderConfig config;
    config.inChannels = RequiredInt64(object, "in_channels");
    config.channels = RequiredInt64(object, "channels");
    config.cMults = RequiredInt64Array(object, "c_mults");
    config.strides = RequiredInt64Array(object, "strides");
    config.latentDim = RequiredInt64(object, "latent_dim");
    config.useSnake = OptionalBool(object, "use_snake", false);
    config.antialiasActivation = OptionalBool(object, "antialias_activation", false);
    config.bias = OptionalBool(object, "bias", true);
    return config;
}

EarVaeDecoderConfig ParseDecoderConfig(const nlohmann::json& object)
{
    EarVaeDecoderConfig config;
    config.outChannels = RequiredInt64(object, "out_channels");
    config.channels = RequiredInt64(object, "channels");
    config.cMults = RequiredInt64Array(object, "c_mults");
    config.strides = RequiredInt64Array(object, "strides");
    config.latentDim = RequiredInt64(object, "latent_dim");
    config.useSnake = OptionalBool(object, "use_snake", false);
    config.antialiasActivation = OptionalBool(object, "antialias_activation", false);
    config.useNearestUpsample = OptionalBool(object, "use_nearest_upsample", false);
    config.finalTanh = OptionalBool(object, "final_tanh", true);
    config.bias = OptionalBool(object, "bias", true);
    return config;
}

} // namespace

EarVaeRuntimeConfig LoadEarVaeRuntimeConfig(const std::string& bundlePath)
{
    const fs::path bundleRoot = ResolveBundleRoot(bundlePath);
    if (bundleRoot.empty())
    {
        throw std::runtime_error(
            "Bundle path must point to a bundle directory or to config.json.");
    }

    const fs::path vaeConfigPath = bundleRoot / "vae" / "ear_vae_v2.json";
    const fs::path vaeWeightsPath = bundleRoot / "vae" / "ear_vae_v2_48k.pyt";

    RequireFile(vaeConfigPath, "vae/ear_vae_v2.json");
    RequireFile(vaeWeightsPath, "vae/ear_vae_v2_48k.pyt");

    const nlohmann::json payload = ReadObjectJsonFile(vaeConfigPath);

    EarVaeRuntimeConfig config;
    config.bundleRoot = NormalizePath(bundleRoot);
    config.vaeConfigPath = NormalizePath(vaeConfigPath);
    config.vaeWeightsPath = NormalizePath(vaeWeightsPath);
    config.model.latentDim = RequiredInt64(payload, "latent_dim");
    config.model.downsamplingRatio = RequiredInt64(payload, "downsampling_ratio");
    config.model.ioChannels = RequiredInt64(payload, "io_channels");

    const auto& encoder = RequireKey(RequireKey(payload, "encoder"), "config");
    const auto& decoder = RequireKey(RequireKey(payload, "decoder"), "config");
    config.model.encoder = ParseEncoderConfig(encoder);
    config.model.decoder = ParseDecoderConfig(decoder);

    const auto transformerIt = payload.find("transformer");
    if (transformerIt != payload.end() && !transformerIt->is_null())
    {
        if (!transformerIt->is_object())
        {
            throw std::runtime_error("EAR-VAE config key 'transformer' must be an object or null.");
        }
        config.model.transformerConfigured = true;
        config.model.transformerEnabled = true;
        config.model.transformerDepth = RequiredInt64(*transformerIt, "depth");
        const auto configIt = transformerIt->find("config");
        if (configIt != transformerIt->end() && !configIt->is_null())
        {
            if (!configIt->is_object())
            {
                throw std::runtime_error("EAR-VAE transformer config must be an object.");
            }
            config.model.transformerDimHeads = RequiredInt64(*configIt, "dim_heads");
            config.model.transformerRotaryPosEmb =
                OptionalBool(*configIt, "rotary_pos_emb", false);
        }
    }

    return config;
}

} // namespace s2s::model
