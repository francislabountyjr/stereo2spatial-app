#include "Shell/Generation/GenerationJobRunner.h"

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

    std::error_code error;
    auto const existingSpatialArtifactPath =
        std::filesystem::path(job.outputRoot) / "spatial_714.wav";
    if (!job.regenerateSpatialArtifact &&
        std::filesystem::is_regular_file(existingSpatialArtifactPath, error) &&
        !error)
    {
        request.existingSpatialArtifactPath = existingSpatialArtifactPath;
    }

    request.devicePreference = winrt::to_string(job.preferredDevice);
    request.solver = winrt::to_string(job.inferenceSolver);
    request.solverSteps = job.inferenceSolverSteps;
    request.seed = job.generationSeed;
    request.regenerateSpatialArtifact = job.regenerateSpatialArtifact;
    request.writeBinauralArtifact = job.writeBinauralArtifact && !job.hrtfPath.empty();
    request.deleteSpatialArtifactAfterBinaural = job.deleteSpatialArtifactAfterBinaural;
    return request;
}
} // namespace Stereo2Spatial
