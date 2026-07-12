#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "Backend/Model/InferenceDefaults.h"

namespace Stereo2Spatial
{
struct NativeGenerationRequest
{
    std::filesystem::path bundlePath;
    std::filesystem::path inputAudioPath;
    std::filesystem::path hrtfAssetPath;
    std::filesystem::path existingSpatialArtifactPath;
    std::filesystem::path outputRoot;
    std::string devicePreference = "auto";
    std::string solver = "auto";
    std::string samplingOrder = "timestep_major";
    std::optional<std::vector<float>> mixStyle;
    std::string mixStyleLabel;
    bool regenerateSpatialArtifact = false;
    bool writeBinauralArtifact = true;
    bool deleteSpatialArtifactAfterBinaural = false;
    int64_t solverSteps = s2s::model::kDefaultInferenceSolverSteps;
    int64_t seed = s2s::model::kDefaultInferenceSeed;
};

struct NativeGenerationProgress
{
    std::string headline;
    std::string detail;
    std::string phase;
    std::string severity = "info";
};

struct NativeGenerationResult
{
    std::filesystem::path canonicalBundlePath;
    std::filesystem::path canonicalInputAudioPath;
    std::filesystem::path canonicalOutputRoot;
    std::string canonicalDevice;
    std::string spatialComputeDType;
    std::string earVaeComputeDType;
    bool cudaBFloat16Supported = false;
    int64_t sampleRate = 0;
    int64_t inputChannelCount = 0;
    int64_t inputFrameCount = 0;
    double inputDurationSeconds = 0.0;
    int64_t outputChannelCount = 0;
    int64_t outputFrameCount = 0;
    double outputDurationSeconds = 0.0;
    std::filesystem::path spatialArtifactPath;
    std::filesystem::path binauralArtifactPath;
    bool binauralArtifactSkipped = true;
    bool spatialArtifactReused = false;
    bool noOp = false;
    std::vector<std::string> warnings;
};

struct NativeGenerationModelResidency
{
    bool loaded = false;
    std::filesystem::path canonicalBundlePath;
    std::string canonicalDevice;
    std::string spatialComputeDType;
    std::string earVaeComputeDType;
};

using NativeGenerationProgressCallback =
    std::function<void(NativeGenerationProgress const&)>;
using NativeGenerationCancellationCallback = std::function<bool()>;

struct GenerationCancelledException : std::runtime_error
{
    using std::runtime_error::runtime_error;
};

NativeGenerationModelResidency GetNativeGenerationModelResidency();
NativeGenerationModelResidency LoadNativeGenerationModel(
    std::filesystem::path const& bundlePath,
    std::string const& devicePreference = "auto");
void UnloadNativeGenerationModel();

NativeGenerationResult RunNativeGeneration(
    NativeGenerationRequest const& request,
    NativeGenerationProgressCallback const& progressCallback = {},
    NativeGenerationCancellationCallback const& cancellationCallback = {});
} // namespace Stereo2Spatial
