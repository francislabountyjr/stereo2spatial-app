#pragma once

#include "Runtime/NativeGenerationRuntime.h"

#include <filesystem>
#include <string>

namespace Stereo2Spatial
{
NativeGenerationModelResidency GetBrokeredNativeGenerationModelResidency();
NativeGenerationModelResidency LoadBrokeredNativeGenerationModel(
    std::filesystem::path const& bundlePath,
    std::string const& devicePreference = "auto");
void UnloadBrokeredNativeGenerationModel();
void ShutdownBrokeredNativeGenerationRuntime();
NativeGenerationResult RunBrokeredNativeGeneration(
    NativeGenerationRequest const& request,
    NativeGenerationProgressCallback const& progressCallback = {},
    NativeGenerationCancellationCallback const& cancellationCallback = {});
} // namespace Stereo2Spatial
