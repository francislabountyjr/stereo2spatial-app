#pragma once

#include "NativeGenerationRuntime.h"

#include <filesystem>

namespace Stereo2Spatial
{
struct ResolvedNativeGenerationRequestPaths
{
    std::filesystem::path canonicalBundlePath;
    std::filesystem::path canonicalInputAudioPath;
    std::filesystem::path canonicalOutputRoot;
    std::filesystem::path canonicalExistingSpatialArtifactPath;
};

struct ResolvedNativeGenerationInferenceOptions
{
    std::string solver;
    int64_t solverSteps = 0;
    std::string samplingOrder;
};

ResolvedNativeGenerationRequestPaths ResolveNativeGenerationRequestPaths(
    NativeGenerationRequest const& request);
ResolvedNativeGenerationInferenceOptions ResolveNativeGenerationInferenceOptions(
    NativeGenerationRequest const& request,
    std::string const& bundleSolver,
    int64_t bundleSolverSteps);
void ValidateNativeGenerationMixStyle(
    NativeGenerationRequest const& request,
    int64_t modelMixStyleDim);
} // namespace Stereo2Spatial
