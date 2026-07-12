#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Backend/Model/EarVaeConfig.h"
#include "Backend/Model/SpatialDiTConfig.h"
#include "Backend/Model/Stereo2SpatialPipelineContract.h"

#include <nlohmann/json.hpp>

#include <Windows.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cwctype>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace
{
namespace fs = std::filesystem;

constexpr std::array<std::wstring_view, 2> kCommonRequiredBundleFiles = {
    L"config.json",
    L"model.safetensors",
};
constexpr std::array<std::wstring_view, 2> kLegacyVaeRequiredBundleFiles = {
    L"vae/ear_vae_v2.json",
    L"vae/ear_vae_v2_48k.pyt",
};

std::wstring Utf8ToWide(std::string_view value)
{
    if (value.empty())
    {
        return {};
    }

    auto const requiredSize = ::MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        value.data(),
        static_cast<int>(value.size()),
        nullptr,
        0);
    if (requiredSize <= 0)
    {
        throw std::runtime_error("Failed to convert a UTF-8 string to UTF-16.");
    }

    std::wstring converted(static_cast<size_t>(requiredSize), L'\0');
    auto const written = ::MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        value.data(),
        static_cast<int>(value.size()),
        converted.data(),
        requiredSize);
    if (written <= 0)
    {
        throw std::runtime_error("Failed to convert a UTF-8 string to UTF-16.");
    }

    converted.resize(static_cast<size_t>(written));
    return converted;
}

std::string WideToUtf8(std::wstring_view value)
{
    if (value.empty())
    {
        return {};
    }

    auto const requiredSize = ::WideCharToMultiByte(
        CP_UTF8,
        0,
        value.data(),
        static_cast<int>(value.size()),
        nullptr,
        0,
        nullptr,
        nullptr);
    if (requiredSize <= 0)
    {
        throw std::runtime_error("Failed to convert a UTF-16 string to UTF-8.");
    }

    std::string converted(static_cast<size_t>(requiredSize), '\0');
    auto const written = ::WideCharToMultiByte(
        CP_UTF8,
        0,
        value.data(),
        static_cast<int>(value.size()),
        converted.data(),
        requiredSize,
        nullptr,
        nullptr);
    if (written <= 0)
    {
        throw std::runtime_error("Failed to convert a UTF-16 string to UTF-8.");
    }

    converted.resize(static_cast<size_t>(written));
    return converted;
}

std::wstring NormalizePath(fs::path const& path)
{
    if (path.empty())
    {
        return {};
    }

    std::error_code error;
    auto normalized = fs::weakly_canonical(path, error);
    if (error)
    {
        error.clear();
        normalized = fs::absolute(path, error);
    }
    if (error)
    {
        normalized = path;
    }

    return normalized.lexically_normal().native();
}

bool MessageLooksLikeIncompleteBundle(std::wstring_view message)
{
    static constexpr std::wstring_view kMissingSpatial = L"Missing required bundle file:";
    static constexpr std::wstring_view kMissingVae = L"Missing required VAE bundle file:";
    static constexpr std::wstring_view kInvalidRoot = L"Bundle path must point to a bundle directory or to config.json.";
    static constexpr std::wstring_view kMissingFolder = L"Model bundle folder is no longer available.";

    return message.find(kMissingSpatial) != std::wstring_view::npos ||
           message.find(kMissingVae) != std::wstring_view::npos ||
           message.find(kInvalidRoot) != std::wstring_view::npos ||
           message.find(kMissingFolder) != std::wstring_view::npos;
}

std::wstring NormalizeIdentityToken(std::wstring_view value)
{
    std::wstring normalized(value);
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
    return normalized;
}

int64_t FileTimeToMilliseconds(fs::file_time_type const& timestamp) noexcept
{
    using namespace std::chrono;
    return static_cast<int64_t>(duration_cast<milliseconds>(timestamp.time_since_epoch()).count());
}

struct BundleRequiredFileSnapshot
{
    int64_t maxLastWriteMs = 0;
    uint64_t totalBytes = 0;
    size_t fileCount = 0;
};

void AddRequiredFileToSnapshot(
    BundleRequiredFileSnapshot& snapshot,
    fs::path const& canonicalBundleRoot,
    std::wstring_view relativePathView)
{
    auto const relativePath = fs::path(relativePathView);
    auto const absolutePath = canonicalBundleRoot / relativePath;

    std::error_code error;
    auto const status = fs::symlink_status(absolutePath, error);
    if (error || !fs::exists(status) || !fs::is_regular_file(status))
    {
        throw std::runtime_error(
            "Model bundle metadata could not resolve a required file: " +
            WideToUtf8(relativePath.generic_wstring()));
    }

    auto const fileSize = fs::file_size(absolutePath, error);
    if (error)
    {
        throw std::runtime_error(
            "Model bundle metadata could not read required file size: " +
            WideToUtf8(relativePath.generic_wstring()));
    }

    auto const lastWriteTime = fs::last_write_time(absolutePath, error);
    if (error)
    {
        throw std::runtime_error(
            "Model bundle metadata could not read required file timestamp: " +
            WideToUtf8(relativePath.generic_wstring()));
    }

    snapshot.maxLastWriteMs = std::max(
        snapshot.maxLastWriteMs,
        FileTimeToMilliseconds(lastWriteTime));
    snapshot.totalBytes += fileSize;
    ++snapshot.fileCount;
}

BundleRequiredFileSnapshot CaptureBundleRequiredFileSnapshot(
    fs::path const& canonicalBundleRoot,
    s2s::model::SpatialModelArchitecture architecture)
{
    BundleRequiredFileSnapshot snapshot;
    for (auto const relativePath : kCommonRequiredBundleFiles)
    {
        AddRequiredFileToSnapshot(snapshot, canonicalBundleRoot, relativePath);
    }
    if (s2s::model::SpatialModelRequiresVae(architecture))
    {
        for (auto const relativePath : kLegacyVaeRequiredBundleFiles)
        {
            AddRequiredFileToSnapshot(snapshot, canonicalBundleRoot, relativePath);
        }
    }
    return snapshot;
}

std::wstring JsonPayloadToWideString(nlohmann::json const& payload)
{
    return Utf8ToWide(payload.dump());
}

Stereo2Spatial::ModelBundleIdentity BuildManagedInstallIdentity(
    fs::path const& canonicalBundleRoot,
    Stereo2Spatial::HuggingFaceBundleInstallManifestMetadata const& manifest,
    s2s::model::SpatialModelArchitecture architecture)
{
    Stereo2Spatial::ModelBundleIdentity identity;
    identity.canonicalBundlePath = canonicalBundleRoot.native();
    identity.provenanceKind = std::wstring(Stereo2Spatial::kManagedVerifiedInstallModelIdentityKind);
    identity.provenanceValue = JsonPayloadToWideString(nlohmann::json{
        {"model_class", "managed_verified"},
        {"architecture", std::string(s2s::model::SpatialModelArchitectureId(architecture))},
        {"provider", WideToUtf8(manifest.provider)},
        {"repo_id", WideToUtf8(manifest.repoId)},
        {"resolved_revision", WideToUtf8(manifest.resolvedRevision)},
        {"canonical_bundle_path", WideToUtf8(identity.canonicalBundlePath)},
    });
    return identity;
}

Stereo2Spatial::ModelBundleIdentity BuildLocalUnverifiedIdentity(
    fs::path const& canonicalBundleRoot,
    s2s::model::SpatialModelArchitecture architecture)
{
    auto const snapshot = CaptureBundleRequiredFileSnapshot(canonicalBundleRoot, architecture);

    Stereo2Spatial::ModelBundleIdentity identity;
    identity.canonicalBundlePath = canonicalBundleRoot.native();
    identity.provenanceKind = std::wstring(Stereo2Spatial::kLocalUnverifiedSnapshotModelIdentityKind);
    identity.provenanceValue = JsonPayloadToWideString(nlohmann::json{
        {"model_class", "local_unverified"},
        {"architecture", std::string(s2s::model::SpatialModelArchitectureId(architecture))},
        {"canonical_bundle_path", WideToUtf8(identity.canonicalBundlePath)},
        {"required_file_count", snapshot.fileCount},
        {"required_file_max_mtime_ms", snapshot.maxLastWriteMs},
        {"required_file_total_bytes", snapshot.totalBytes},
    });
    return identity;
}

void ValidateNonEmptyRegularFile(fs::path const& path, char const* label)
{
    std::error_code error;
    auto const status = fs::symlink_status(path, error);
    if (error || !fs::exists(status) || !fs::is_regular_file(status))
    {
        throw std::runtime_error(std::string(label) + " is missing.");
    }

    auto const fileSize = fs::file_size(path, error);
    if (error || fileSize == 0)
    {
        throw std::runtime_error(std::string(label) + " is empty.");
    }
}

void ValidateSpatialRuntimeContract(s2s::model::SpatialBundleRuntimeConfig const& spatialConfig)
{
    auto const& model = spatialConfig.model;
    auto const& inference = spatialConfig.inference;
    if (spatialConfig.sampleRate <= 0 ||
        spatialConfig.channelLayout.empty() ||
        spatialConfig.channelOrder.empty())
    {
        throw std::runtime_error("Spatial bundle config did not describe a usable runtime.");
    }
    if (model.targetChannels != 2 && model.targetChannels != 12)
    {
        throw std::runtime_error(
            "The Windows app supports 2-channel direct binaural or "
            "12-channel 7.1.4 model output.");
    }
    if ((model.condChannels != 1 && model.condChannels != 2) ||
        model.hiddenDim <= 0 ||
        model.numLayers <= 0 ||
        model.numHeads <= 0 ||
        model.hiddenDim % model.numHeads != 0 ||
        !std::isfinite(model.mlpRatio) ||
        model.mlpRatio <= 0.0 ||
        !std::isfinite(model.dropout) ||
        model.dropout < 0.0 ||
        model.dropout >= 1.0 ||
        model.timestepEmbedDim <= 0 ||
        !std::isfinite(model.timestepScale) ||
        model.timestepScale <= 0.0 ||
        !std::isfinite(model.maxPeriod) ||
        model.maxPeriod <= 1.0 ||
        model.numMemoryTokens < 0)
    {
        throw std::runtime_error("Spatial bundle config did not describe a supported native runtime.");
    }
    if (spatialConfig.channelOrder.size() !=
        static_cast<size_t>(model.targetChannels))
    {
        throw std::runtime_error(
            "Spatial bundle channel_order did not match target_channels.");
    }
    if (std::any_of(
            spatialConfig.channelOrder.begin(),
            spatialConfig.channelOrder.end(),
            [](std::string const& channel)
            {
                return channel.empty();
            }))
    {
        throw std::runtime_error("Spatial bundle channel_order contained an empty channel label.");
    }
    if (model.targetChannels == 12)
    {
        static const std::vector<std::string> kSpatial714ChannelOrder{
            "FL",
            "FR",
            "FC",
            "LFE",
            "BL",
            "BR",
            "SL",
            "SR",
            "TFL",
            "TFR",
            "TBL",
            "TBR",
        };
        if (spatialConfig.channelLayout != "7.1.4" ||
            spatialConfig.channelOrder != kSpatial714ChannelOrder)
        {
            throw std::runtime_error(
                "12-channel speaker bundles must use the app's canonical 7.1.4 channel layout.");
        }
    }

    auto const expectedOutputMode = model.targetChannels == 2
                                        ? s2s::model::SpatialOutputMode::DirectBinaural
                                        : s2s::model::SpatialOutputMode::SpeakerLayout;
    if (spatialConfig.outputMode != expectedOutputMode ||
        spatialConfig.requiresVae != s2s::model::SpatialModelRequiresVae(model.architecture))
    {
        throw std::runtime_error("Spatial bundle capabilities were inconsistent with the model config.");
    }

    if (model.architecture == s2s::model::SpatialModelArchitecture::LegacyVae)
    {
        if (model.latentDim <= 0 ||
            model.patchSize != model.latentDim ||
            !std::isfinite(spatialConfig.latentFps) ||
            spatialConfig.latentFps <= 0.0)
        {
            throw std::runtime_error(
                "Legacy VAE bundle config did not describe supported latent dimensions.");
        }
    }
    else
    {
        if (model.patchSize <= 0 ||
            model.mixStyleDim < 0 ||
            model.waveformLevelDepth < 0 ||
            model.waveformMicroPatchSize <= 0 ||
            model.waveformHiddenDim <= 0 ||
            model.waveformNumHeads <= 0 ||
            !std::isfinite(model.waveformMlpRatio) ||
            model.waveformMlpRatio <= 0.0 ||
            model.finalOutputKernelSize <= 0 ||
            model.finalOutputKernelSize % 2 == 0)
        {
            throw std::runtime_error(
                "Waveform bundle config did not describe supported model dimensions.");
        }
        if (model.ropeEnabled &&
            (!std::isfinite(model.ropeTheta) ||
             model.ropeTheta <= 1.0 ||
             (model.hiddenDim / model.numHeads) % 2 != 0))
        {
            throw std::runtime_error(
                "Waveform bundle RoPE dimensions were invalid.");
        }
        if (model.waveformLevelDepth > 0 &&
            (model.patchSize % model.waveformMicroPatchSize != 0 ||
             model.hiddenDim % model.waveformNumHeads != 0 ||
             (model.ropeEnabled &&
              (model.hiddenDim / model.waveformNumHeads) % 2 != 0)))
        {
            throw std::runtime_error(
                "Waveform bundle hierarchical dimensions were invalid.");
        }
    }

    (void)s2s::model::CanonicalizePipelineSolver(inference.solver);
    if (inference.sampleRate <= 0 ||
        inference.sampleRate != spatialConfig.sampleRate ||
        !std::isfinite(inference.chunkSeconds) ||
        inference.chunkSeconds <= 0.0 ||
        !std::isfinite(inference.overlapSeconds) ||
        inference.overlapSeconds < 0.0 ||
        inference.overlapSeconds >= inference.chunkSeconds ||
        inference.solver.empty() ||
        inference.solverSteps <= 0 ||
        !std::isfinite(inference.solverRtol) ||
        inference.solverRtol <= 0.0 ||
        !std::isfinite(inference.solverAtol) ||
        inference.solverAtol <= 0.0 ||
        (inference.samplingOrder != "timestep_major" &&
         inference.samplingOrder != "window_major") ||
        inference.seed < 0 ||
        inference.seed > 2147483647 ||
        (inference.flowOneStepInput != "zeros" &&
         inference.flowOneStepInput != "cond") ||
        (inference.flowOneStep &&
         inference.flowOneStepInput == "cond" &&
         model.targetChannels != model.condChannels) ||
        (inference.flowOneStep &&
         model.architecture == s2s::model::SpatialModelArchitecture::LegacyVae))
    {
        throw std::runtime_error("Spatial bundle inference defaults were invalid.");
    }

    auto const& amplitudeLift = spatialConfig.amplitudeLift;
    auto const optionalPositive = [](std::optional<double> const& value)
    {
        return !value.has_value() || (std::isfinite(*value) && *value > 0.0);
    };
    if ((amplitudeLift.mode != "rms" &&
         amplitudeLift.mode != "scale" &&
         amplitudeLift.mode != "wavflow") ||
        (amplitudeLift.reference != "source" &&
         amplitudeLift.reference != "target") ||
        !std::isfinite(amplitudeLift.targetRms) ||
        amplitudeLift.targetRms <= 0.0 ||
        !std::isfinite(amplitudeLift.scale) ||
        amplitudeLift.scale <= 0.0 ||
        !optionalPositive(amplitudeLift.clipValue) ||
        !std::isfinite(amplitudeLift.gainPower) ||
        amplitudeLift.gainPower < 0.0 ||
        !optionalPositive(amplitudeLift.gainMinValue) ||
        !std::isfinite(amplitudeLift.peakLimit) ||
        amplitudeLift.peakLimit <= 0.0 ||
        !std::isfinite(amplitudeLift.peakRescaleMinRms) ||
        amplitudeLift.peakRescaleMinRms <= 0.0 ||
        !std::isfinite(amplitudeLift.outputLufs) ||
        !std::isfinite(amplitudeLift.eps) ||
        amplitudeLift.eps <= 0.0 ||
        (model.amplitudeGainConditioning && !amplitudeLift.enabled) ||
        (amplitudeLift.enabled &&
         model.architecture == s2s::model::SpatialModelArchitecture::LegacyVae) ||
        (amplitudeLift.enabled &&
         amplitudeLift.mode != "wavflow" &&
         amplitudeLift.reference != "source"))
    {
        throw std::runtime_error("Spatial bundle amplitude-lift defaults were invalid.");
    }

    ValidateNonEmptyRegularFile(spatialConfig.modelWeightsPath, "Spatial bundle weights file");
}

void ValidateEarVaeRuntimeContract(s2s::model::EarVaeRuntimeConfig const& earConfig)
{
    if (earConfig.model.latentDim <= 0 ||
        earConfig.model.ioChannels <= 0 ||
        earConfig.model.downsamplingRatio <= 0 ||
        earConfig.model.encoder.inChannels <= 0 ||
        earConfig.model.encoder.channels <= 0 ||
        earConfig.model.encoder.latentDim <= 0 ||
        earConfig.model.decoder.outChannels <= 0 ||
        earConfig.model.decoder.channels <= 0 ||
        earConfig.model.decoder.latentDim <= 0)
    {
        throw std::runtime_error("EAR-VAE config did not describe a usable runtime.");
    }
    ValidateNonEmptyRegularFile(earConfig.vaeWeightsPath, "EAR-VAE weights file");
}

Stereo2Spatial::ModelBundleCapabilities BuildModelBundleCapabilities(
    s2s::model::SpatialBundleRuntimeConfig const& spatialConfig)
{
    return Stereo2Spatial::ModelBundleCapabilities{
        .architecture = spatialConfig.model.architecture,
        .outputMode = spatialConfig.outputMode,
        .requiresVae = spatialConfig.requiresVae,
        .targetChannels = spatialConfig.model.targetChannels,
        .mixStyleDim = spatialConfig.model.mixStyleDim,
        .sampleRate = spatialConfig.sampleRate,
        .channelLayout = Utf8ToWide(spatialConfig.channelLayout),
        .samplingOrder = Utf8ToWide(spatialConfig.inference.samplingOrder),
    };
}
} // namespace

namespace Stereo2Spatial
{
ModelBundleValidationResult ValidateModelBundle(fs::path const& bundleRoot)
{
    ModelBundleValidationResult result;

    if (bundleRoot.empty())
    {
        result.status = L"Incomplete";
        result.summary = L"Model bundle path is empty.";
        return result;
    }

    std::error_code error;
    if (!fs::exists(bundleRoot, error) || error || !fs::is_directory(bundleRoot, error))
    {
        result.status = L"Incomplete";
        result.summary = L"Model bundle folder is no longer available.";
        result.canonicalBundlePath = NormalizePath(bundleRoot);
        return result;
    }

    try
    {
        auto const normalizedBundleRoot = NormalizePath(bundleRoot);
        auto const spatialConfig = s2s::model::LoadSpatialBundleRuntimeConfig(WideToUtf8(normalizedBundleRoot));

        ValidateSpatialRuntimeContract(spatialConfig);
        if (spatialConfig.requiresVae)
        {
            auto const earConfig = s2s::model::LoadEarVaeRuntimeConfig(WideToUtf8(normalizedBundleRoot));
            ValidateEarVaeRuntimeContract(earConfig);
        }

        result.isValid = true;
        result.status = L"Validated";
        result.summary = L"Validated bundle structure; runtime load verifies compatibility.";
        result.canonicalBundlePath = Utf8ToWide(spatialConfig.bundleRoot);
        result.capabilities = BuildModelBundleCapabilities(spatialConfig);
        return result;
    }
    catch (std::exception const& error)
    {
        result.status = L"Invalid";
        result.summary = Utf8ToWide(error.what());
        result.canonicalBundlePath = NormalizePath(bundleRoot);
        if (MessageLooksLikeIncompleteBundle(result.summary))
        {
            result.status = L"Incomplete";
        }
        return result;
    }
    catch (...)
    {
        result.status = L"Invalid";
        result.summary = L"Model bundle validation failed.";
        result.canonicalBundlePath = NormalizePath(bundleRoot);
        return result;
    }
}

ModelBundleIdentity ResolveModelBundleIdentityForQueueing(fs::path const& bundleRoot)
{
    auto const validation = ValidateModelBundle(bundleRoot);
    if (!validation.isValid)
    {
        throw std::runtime_error(WideToUtf8(validation.summary));
    }

    auto canonicalBundleRoot = fs::path(validation.canonicalBundlePath);
    if (canonicalBundleRoot.empty())
    {
        canonicalBundleRoot = fs::path(NormalizePath(bundleRoot));
    }
    canonicalBundleRoot = canonicalBundleRoot.lexically_normal();
    if (!validation.capabilities.has_value())
    {
        throw std::runtime_error("Validated model bundle did not expose capabilities.");
    }
    auto const architecture = validation.capabilities->architecture;

    if (auto const manifest =
            TryLoadHuggingFaceBundleInstallManifestMetadata(canonicalBundleRoot);
        manifest.has_value())
    {
        return BuildManagedInstallIdentity(canonicalBundleRoot, *manifest, architecture);
    }

    return BuildLocalUnverifiedIdentity(canonicalBundleRoot, architecture);
}

ModelBundleIdentity CaptureModelBundleIdentity(fs::path const& bundleRoot)
{
    return ResolveModelBundleIdentityForQueueing(bundleRoot);
}

bool ModelBundleIdentityMatches(
    ModelBundleIdentity const& left,
    ModelBundleIdentity const& right) noexcept
{
    return NormalizeIdentityToken(left.provenanceKind) == NormalizeIdentityToken(right.provenanceKind) &&
           NormalizeIdentityToken(left.provenanceValue) == NormalizeIdentityToken(right.provenanceValue);
}

void ThrowIfModelBundleInvalid(fs::path const& bundleRoot)
{
    auto const validation = ValidateModelBundle(bundleRoot);
    if (validation.isValid)
    {
        return;
    }

    throw std::runtime_error(WideToUtf8(validation.summary));
}
} // namespace Stereo2Spatial
