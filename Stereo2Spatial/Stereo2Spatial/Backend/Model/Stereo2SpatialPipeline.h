#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <tuple>

#include <torch/torch.h>

#include "Backend/Model/EarVaeModelManager.h"
#include "Backend/Model/InferenceDefaults.h"
#include "Backend/Model/SpatialDiTModelManager.h"
#include "Backend/Model/Stereo2SpatialPipelineContract.h"

namespace s2s::model
{

struct Stereo2SpatialPipelineProgress
{
    std::string stage;
    int64_t currentChunkIndex = 0;
    int64_t totalChunkCount = 0;
    int64_t currentSolverStepIndex = 0;
    int64_t totalSolverStepCount = 0;
    int64_t segmentStartFrame = 0;
    int64_t segmentLengthFrames = 0;
    int64_t totalFrames = 0;
};

struct Stereo2SpatialPipelineOptions
{
    std::string solver = kDefaultInferenceSolver;
    int64_t solverSteps = kDefaultInferenceSolverSteps;
    double solverRtol = 1.0e-5;
    double solverAtol = 1.0e-5;
    std::string samplingOrder = "timestep_major";
    // Values <= 0 select the model-bundle window defaults. Short inputs still
    // use the full trained window and are padded, matching training.
    int64_t chunkFrames = 0;
    int64_t overlapFrames = -1;
    int64_t seed = 0;
    torch::Tensor initialNoise;
    torch::Tensor mixStyle;
    std::function<void(const Stereo2SpatialPipelineProgress&)> progressCallback;
    std::function<void()> cancellationCheckpoint;
};

struct Stereo2SpatialPipelineOutputs
{
    torch::Tensor conditioningLatent;
    torch::Tensor predictedLatent;
    torch::Tensor decodedAudio;
    torch::Tensor memoryTokens;
    int64_t chunkFrames = 0;
    int64_t overlapFrames = 0;
    SpatialModelArchitecture architecture = SpatialModelArchitecture::LegacyVae;
    SpatialOutputMode outputMode = SpatialOutputMode::SpeakerLayout;
};

Stereo2SpatialPipelineOutputs RunStereo2SpatialPipeline(
    EarVaeModelManager& earManager,
    SpatialDiTModelManager& spatialManager,
    const torch::Tensor& audio,
    const Stereo2SpatialPipelineOptions& options);

} // namespace s2s::model
