#include "Shell/Generation/GenerationJobRunner.h"

#include "Backend/Model/SpatialDiTConfig.h"

#include <filesystem>
#include <system_error>

#include <winrt/base.h>

namespace Stereo2Spatial
{
NativeGenerationRequest BuildNativeGenerationRequest(PreparedGenerationJob const& job)
{
    NativeGenerationRequest request;
    request.bundlePath = std::filesystem::path(job.modelPath);
    request.inputAudioPath = std::filesystem::path(job.inputPath);
    request.hrtfAssetPath = std::filesystem::path(job.hrtfPath);
    request.outputRoot = std::filesystem::path(job.outputRoot);

    auto const runtimeConfig =
        s2s::model::LoadSpatialBundleRuntimeConfig(request.bundlePath.string());
    auto const directBinaural =
        runtimeConfig.outputMode == s2s::model::SpatialOutputMode::DirectBinaural;

    std::error_code error;
    auto const existingSpatialArtifactPath =
        std::filesystem::path(job.outputRoot) / "spatial_714.wav";
    if (!directBinaural &&
        !job.regenerateSpatialArtifact &&
        std::filesystem::is_regular_file(existingSpatialArtifactPath, error) &&
        !error)
    {
        request.existingSpatialArtifactPath = existingSpatialArtifactPath;
    }

    request.devicePreference = winrt::to_string(job.preferredDevice);
    request.solver = winrt::to_string(job.inferenceSolver);
    request.solverSteps = job.inferenceSolverSteps;
    request.samplingOrder = winrt::to_string(job.samplingOrder);
    request.mixStyle = job.mixStyle;
    request.mixStyleLabel = winrt::to_string(job.mixStyleLabel);
    request.seed = job.generationSeed;
    request.regenerateSpatialArtifact = job.regenerateSpatialArtifact;
    request.writeBinauralArtifact =
        directBinaural ||
        (job.writeBinauralArtifact && !job.hrtfPath.empty());
    request.deleteSpatialArtifactAfterBinaural =
        !directBinaural && job.deleteSpatialArtifactAfterBinaural;
    if (directBinaural)
    {
        request.hrtfAssetPath.clear();
    }
    return request;
}
} // namespace Stereo2Spatial
