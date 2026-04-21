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

ResolvedNativeGenerationRequestPaths ResolveNativeGenerationRequestPaths(
    NativeGenerationRequest const& request);
} // namespace Stereo2Spatial
