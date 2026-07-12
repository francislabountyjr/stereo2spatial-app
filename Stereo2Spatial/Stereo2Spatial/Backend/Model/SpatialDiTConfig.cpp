#include "Backend/Model/SpatialDiTConfig.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>

namespace s2s::model
{

namespace
{

namespace fs = std::filesystem;

constexpr double kDefaultChunkSeconds = 10.0;
constexpr double kDefaultOverlapSeconds = 2.0;
constexpr int kDefaultSolverSteps = 64;
constexpr double kDefaultSolverRtol = 1.0e-5;
constexpr double kDefaultSolverAtol = 1.0e-5;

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

int64_t RequiredInt64(const nlohmann::json& object, const char* key)
{
    const nlohmann::json& value = RequireKey(object, key);
    if (!value.is_number_integer() && !value.is_number_unsigned())
    {
        throw std::runtime_error(std::string("Bundle config key '") + key + "' must be an integer.");
    }
    return value.get<int64_t>();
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

bool RequiredBoolean(const nlohmann::json& object, const char* key)
{
    const nlohmann::json& value = RequireKey(object, key);
    if (!value.is_boolean())
    {
        throw std::runtime_error(std::string("Bundle config key '") + key + "' must be a boolean.");
    }
    return value.get<bool>();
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

int OptionalInt(const nlohmann::json& object, const char* key, int defaultValue)
{
    const auto it = object.find(key);
    if (it == object.end() || it->is_null())
    {
        return defaultValue;
    }
    return RequiredInt(object, key);
}

int64_t OptionalInt64(const nlohmann::json& object, const char* key, int64_t defaultValue)
{
    const auto it = object.find(key);
    if (it == object.end() || it->is_null())
    {
        return defaultValue;
    }
    return RequiredInt64(object, key);
}

double OptionalDouble(const nlohmann::json& object, const char* key, double defaultValue)
{
    const auto it = object.find(key);
    if (it == object.end() || it->is_null())
    {
        return defaultValue;
    }
    return RequiredDouble(object, key);
}

std::optional<double> OptionalNullableDouble(
    const nlohmann::json& object,
    const char* key,
    std::optional<double> defaultValue)
{
    const auto it = object.find(key);
    if (it == object.end())
    {
        return defaultValue;
    }
    if (it->is_null())
    {
        return std::nullopt;
    }
    return RequiredDouble(object, key);
}

bool OptionalBoolean(const nlohmann::json& object, const char* key, bool defaultValue)
{
    const auto it = object.find(key);
    if (it == object.end() || it->is_null())
    {
        return defaultValue;
    }
    return RequiredBoolean(object, key);
}

std::string OptionalString(
    const nlohmann::json& object,
    const char* key,
    std::string defaultValue)
{
    const auto it = object.find(key);
    if (it == object.end() || it->is_null())
    {
        return defaultValue;
    }
    return RequiredString(object, key);
}

std::string NormalizeIdentifier(std::string value)
{
    const auto first = std::find_if_not(
        value.begin(),
        value.end(),
        [](unsigned char character)
        {
            return std::isspace(character) != 0;
        });
    const auto last = std::find_if_not(
                          value.rbegin(),
                          value.rend(),
                          [](unsigned char character)
                          {
                              return std::isspace(character) != 0;
                          })
                          .base();
    if (first >= last)
    {
        return {};
    }

    std::string normalized(first, last);
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](unsigned char character)
        {
            if (character == '-' || std::isspace(character) != 0)
            {
                return '_';
            }
            return static_cast<char>(std::tolower(character));
        });
    return normalized;
}

SpatialModelArchitecture ParseArchitecture(const nlohmann::json& payload)
{
    const nlohmann::json* architectureValue = nullptr;
    if (const auto architecture = payload.find("architecture"); architecture != payload.end())
    {
        architectureValue = &(*architecture);
    }
    else if (const auto modelVariant = payload.find("model_variant"); modelVariant != payload.end())
    {
        architectureValue = &(*modelVariant);
    }

    if (architectureValue == nullptr)
    {
        const bool hasLatentDim = payload.contains("latent_dim") && !payload.at("latent_dim").is_null();
        const bool hasPatchSize = payload.contains("patch_size") && !payload.at("patch_size").is_null();
        return hasLatentDim && !hasPatchSize
                   ? SpatialModelArchitecture::LegacyVae
                   : SpatialModelArchitecture::Waveform;
    }

    if (!architectureValue->is_string())
    {
        throw std::runtime_error("Bundle config key 'architecture' must be a string.");
    }

    const auto architecture = NormalizeIdentifier(architectureValue->get<std::string>());
    if (architecture == "waveform" ||
        architecture == "waveform_dit" ||
        architecture == "waveform_patch" ||
        architecture == "no_vae")
    {
        return SpatialModelArchitecture::Waveform;
    }
    if (architecture == "legacy_vae" ||
        architecture == "ear_vae_latent_v1" ||
        architecture == "vae_latent" ||
        architecture == "latent" ||
        architecture == "vae")
    {
        return SpatialModelArchitecture::LegacyVae;
    }

    throw std::runtime_error(
        "Bundle config architecture must resolve to 'waveform' or 'legacy_vae'.");
}

void ValidateBundleEnvelope(const nlohmann::json& payload)
{
    if (payload.contains("bundle_kind"))
    {
        const auto bundleKind = RequiredString(payload, "bundle_kind");
        if (bundleKind != "stereo2spatial_inference_bundle")
        {
            throw std::runtime_error("Bundle config used an unsupported bundle_kind.");
        }
    }

    if (payload.contains("bundle_schema_version") &&
        RequiredInt(payload, "bundle_schema_version") != 1)
    {
        throw std::runtime_error("Bundle config used an unsupported bundle_schema_version.");
    }
}

SpatialOutputMode ParseOutputMode(const nlohmann::json& payload, int targetChannels)
{
    auto const expected = targetChannels == 2
                              ? SpatialOutputMode::DirectBinaural
                              : SpatialOutputMode::SpeakerLayout;
    if (!payload.contains("output_kind"))
    {
        return expected;
    }

    const auto outputKind = NormalizeIdentifier(RequiredString(payload, "output_kind"));
    SpatialOutputMode explicitMode;
    if (outputKind == "direct_binaural")
    {
        explicitMode = SpatialOutputMode::DirectBinaural;
    }
    else if (outputKind == "speaker_layout")
    {
        explicitMode = SpatialOutputMode::SpeakerLayout;
    }
    else
    {
        throw std::runtime_error(
            "Bundle config output_kind must be 'direct_binaural' or 'speaker_layout'.");
    }

    if (explicitMode != expected)
    {
        throw std::runtime_error(
            "Bundle config output_kind contradicted target_channels.");
    }
    return explicitMode;
}

const nlohmann::json& InferenceObject(const nlohmann::json& payload)
{
    static const nlohmann::json kEmptyInference = nlohmann::json::object();
    const auto inference = payload.find("inference");
    if (inference == payload.end())
    {
        return kEmptyInference;
    }
    if (!inference->is_object())
    {
        throw std::runtime_error("Bundle config key 'inference' must be an object.");
    }
    return *inference;
}

const nlohmann::json& InferenceValueSource(
    const nlohmann::json& payload,
    const nlohmann::json& inference,
    const char* key)
{
    return inference.contains(key) ? inference : payload;
}

std::string NormalizeSamplingOrder(std::string value)
{
    const auto normalized = NormalizeIdentifier(std::move(value));
    if (normalized.empty() || normalized == "timestep_major")
    {
        return "timestep_major";
    }
    if (normalized == "window_major")
    {
        return "window_major";
    }
    throw std::runtime_error(
        "Bundle inference sampling_order must be 'timestep_major' or 'window_major'.");
}

std::string NormalizeFlowOneStepInput(std::string value)
{
    const auto normalized = NormalizeIdentifier(std::move(value));
    if (normalized.empty() || normalized == "zeros")
    {
        return "zeros";
    }
    if (normalized == "cond")
    {
        return "cond";
    }
    throw std::runtime_error(
        "Bundle inference flow_one_step_input must be 'zeros' or 'cond'.");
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

std::string_view SpatialModelArchitectureId(SpatialModelArchitecture architecture) noexcept
{
    return architecture == SpatialModelArchitecture::LegacyVae ? "legacy_vae" : "waveform";
}

std::string_view SpatialOutputModeId(SpatialOutputMode outputMode) noexcept
{
    return outputMode == SpatialOutputMode::DirectBinaural ? "direct_binaural" : "speaker_layout";
}

bool SpatialModelRequiresVae(SpatialModelArchitecture architecture) noexcept
{
    return architecture == SpatialModelArchitecture::LegacyVae;
}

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

    RequireFile(configPath, "config.json");
    RequireFile(modelWeightsPath, "model.safetensors");

    const nlohmann::json payload = ReadObjectJsonFile(configPath);
    ValidateBundleEnvelope(payload);

    SpatialBundleRuntimeConfig config;
    config.bundleRoot = NormalizePath(bundleRoot);
    config.modelWeightsPath = NormalizePath(modelWeightsPath);
    config.channelLayout = RequiredString(payload, "channel_layout");
    config.channelOrder = RequiredStringArray(payload, "channel_order");
    config.sampleRate = RequiredInt(payload, "sample_rate");

    config.model.architecture = ParseArchitecture(payload);
    config.model.targetChannels = RequiredInt(payload, "target_channels");
    config.model.condChannels = RequiredInt(payload, "cond_channels");
    config.model.hiddenDim = RequiredInt(payload, "hidden_dim");
    config.model.numLayers = RequiredInt(payload, "num_layers");
    config.model.numHeads = RequiredInt(payload, "num_heads");
    config.model.mlpRatio = RequiredDouble(payload, "mlp_ratio");
    config.model.dropout = OptionalDouble(payload, "dropout", 0.0);
    config.model.timestepEmbedDim = RequiredInt(payload, "timestep_embed_dim");
    config.model.timestepScale = RequiredDouble(payload, "timestep_scale");
    config.model.maxPeriod = RequiredDouble(payload, "max_period");
    config.model.numMemoryTokens =
        payload.contains("num_memory_tokens") ? RequiredInt(payload, "num_memory_tokens") : 0;

    config.requiresVae = SpatialModelRequiresVae(config.model.architecture);
    if (config.requiresVae)
    {
        config.model.latentDim = RequiredInt(payload, "latent_dim");
        config.model.patchSize = config.model.latentDim;
        config.latentFps = RequiredDouble(payload, "latent_fps");

        const fs::path vaeConfigPath = bundleRoot / "vae" / "ear_vae_v2.json";
        const fs::path vaeWeightsPath = bundleRoot / "vae" / "ear_vae_v2_48k.pyt";
        RequireFile(vaeConfigPath, "vae/ear_vae_v2.json");
        RequireFile(vaeWeightsPath, "vae/ear_vae_v2_48k.pyt");
        config.vaeConfigPath = NormalizePath(vaeConfigPath);
        config.vaeWeightsPath = NormalizePath(vaeWeightsPath);
    }
    else
    {
        config.model.patchSize = RequiredInt(payload, "patch_size");
        config.model.mixStyleDim = OptionalInt(payload, "mix_style_dim", 0);
        config.model.amplitudeGainConditioning = OptionalBoolean(
            payload,
            "amplitude_gain_conditioning",
            false);
        config.model.waveformLevelDepth = OptionalInt(payload, "waveform_level_depth", 0);
        config.model.waveformMicroPatchSize = OptionalInt(payload, "waveform_micro_patch_size", 16);
        config.model.waveformHiddenDim = OptionalInt(payload, "waveform_hidden_dim", 16);
        config.model.waveformNumHeads = OptionalInt(
            payload,
            "waveform_num_heads",
            config.model.numHeads);
        config.model.waveformMlpRatio = OptionalDouble(payload, "waveform_mlp_ratio", 2.0);
        config.model.finalOutputKernelSize = OptionalInt(payload, "final_output_kernel_size", 7);
        config.model.finalOutputZeroInit = OptionalBoolean(payload, "final_output_zero_init", false);
        config.model.ropeEnabled = OptionalBoolean(payload, "rope_enabled", true);
        config.model.ropeTheta = OptionalDouble(payload, "rope_theta", 10000.0);
        config.model.activationCheckpointing = OptionalBoolean(
            payload,
            "activation_checkpointing",
            false);
        config.latentFps = OptionalDouble(payload, "latent_fps", 0.0);
    }

    config.outputMode = ParseOutputMode(payload, config.model.targetChannels);

    const auto& inference = InferenceObject(payload);
    config.inference.sampleRate = OptionalInt(
        InferenceValueSource(payload, inference, "sample_rate"),
        "sample_rate",
        config.sampleRate);
    config.inference.chunkSeconds = OptionalDouble(
        InferenceValueSource(payload, inference, "chunk_seconds"),
        "chunk_seconds",
        kDefaultChunkSeconds);
    config.inference.overlapSeconds = OptionalDouble(
        InferenceValueSource(payload, inference, "overlap_seconds"),
        "overlap_seconds",
        kDefaultOverlapSeconds);
    config.inference.solver = OptionalString(
        InferenceValueSource(payload, inference, "solver"),
        "solver",
        "auto");
    config.inference.solverSteps = OptionalInt(
        InferenceValueSource(payload, inference, "solver_steps"),
        "solver_steps",
        kDefaultSolverSteps);
    config.inference.solverRtol = OptionalDouble(
        InferenceValueSource(payload, inference, "solver_rtol"),
        "solver_rtol",
        kDefaultSolverRtol);
    config.inference.solverAtol = OptionalDouble(
        InferenceValueSource(payload, inference, "solver_atol"),
        "solver_atol",
        kDefaultSolverAtol);
    config.inference.samplingOrder = NormalizeSamplingOrder(OptionalString(
        InferenceValueSource(payload, inference, "sampling_order"),
        "sampling_order",
        "timestep_major"));
    config.inference.seed = OptionalInt64(
        InferenceValueSource(payload, inference, "seed"),
        "seed",
        1337);
    config.inference.flowOneStep = OptionalBoolean(
        InferenceValueSource(payload, inference, "flow_one_step"),
        "flow_one_step",
        false);
    config.inference.flowOneStepInput = NormalizeFlowOneStepInput(OptionalString(
        InferenceValueSource(payload, inference, "flow_one_step_input"),
        "flow_one_step_input",
        "zeros"));

    config.amplitudeLift.enabled = OptionalBoolean(payload, "amplitude_lift_enabled", false);
    config.amplitudeLift.mode = NormalizeIdentifier(OptionalString(
        payload,
        "amplitude_lift_mode",
        "rms"));
    config.amplitudeLift.reference = NormalizeIdentifier(OptionalString(
        payload,
        "amplitude_lift_reference",
        "source"));
    config.amplitudeLift.targetRms = OptionalDouble(payload, "amplitude_lift_target_rms", 0.33);
    config.amplitudeLift.scale = OptionalDouble(payload, "amplitude_lift_scale", 3.0);
    config.amplitudeLift.clipValue = OptionalNullableDouble(
        payload,
        "amplitude_lift_clip_value",
        4.0);
    config.amplitudeLift.gainPower = OptionalDouble(payload, "amplitude_lift_gain_power", 1.0);
    config.amplitudeLift.gainMinValue = OptionalNullableDouble(
        payload,
        "amplitude_lift_gain_min_value",
        std::nullopt);
    config.amplitudeLift.waveformClamp = OptionalBoolean(
        payload,
        "amplitude_lift_waveform_clamp",
        true);
    config.amplitudeLift.peakLimit = OptionalDouble(payload, "amplitude_lift_peak_limit", 1.0);
    config.amplitudeLift.peakRescaleMinRms = OptionalDouble(
        payload,
        "amplitude_lift_peak_rescale_min_rms",
        0.3);
    config.amplitudeLift.outputLufs = OptionalDouble(payload, "amplitude_lift_output_lufs", -23.0);
    config.amplitudeLift.eps = OptionalDouble(payload, "amplitude_lift_eps", 1.0e-8);

    return config;
}

} // namespace s2s::model
