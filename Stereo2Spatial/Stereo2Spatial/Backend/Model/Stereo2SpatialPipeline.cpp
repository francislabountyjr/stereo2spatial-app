#include "Backend/Model/Stereo2SpatialPipeline.h"

#include "Backend/Model/TorchDevice.h"
#include <torch/cuda.h>

#include <cmath>
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace s2s::model
{
namespace
{

void RunCancellationCheckpoint(const std::function<void()>& cancellationCheckpoint);

void SeedInferenceRng(const torch::Device& device, const int64_t seed)
{
    torch::manual_seed(seed);
    if (device.is_cuda())
    {
        torch::cuda::manual_seed(seed);
    }
}

torch::Tensor ChunkWeight(
    const int64_t chunkLength,
    const int64_t overlapFrames,
    const bool isFirst,
    const bool isLast,
    const torch::Device& device)
{
    torch::Tensor weight = torch::ones(
        {chunkLength},
        torch::TensorOptions().dtype(torch::kFloat32).device(device));
    if (overlapFrames <= 0)
    {
        return weight;
    }

    const int64_t fadeLength = std::min(overlapFrames, chunkLength);
    if (fadeLength <= 1)
    {
        return weight;
    }

    if (!isFirst)
    {
        weight.slice(0, 0, fadeLength) *= torch::linspace(
            0.0,
            1.0,
            fadeLength,
            torch::TensorOptions().dtype(torch::kFloat32).device(device));
    }
    if (!isLast)
    {
        weight.slice(0, chunkLength - fadeLength, chunkLength) *= torch::linspace(
            1.0,
            0.0,
            fadeLength,
            torch::TensorOptions().dtype(torch::kFloat32).device(device));
    }
    return weight;
}

torch::Tensor ReduceStereoToMono(const torch::Tensor& stereo)
{
    if (stereo.dim() == 3 && stereo.size(0) == 1 && stereo.size(1) == 2)
    {
        return stereo.squeeze(0).mean(0, true);
    }
    if (stereo.dim() == 2 && stereo.size(0) == 2)
    {
        return stereo.mean(0, true);
    }
    throw std::runtime_error("Expected decoded EAR-VAE stereo tensor shaped [2,S] or [1,2,S]");
}

int64_t RoundToInt64(const double value)
{
    return static_cast<int64_t>(std::llround(value));
}

struct EarVaeDecodeProfile
{
    int64_t chunkFrames = kDefaultEarVaeDecodeChunkFramesVeryHighVram;
    int64_t overlapFrames = kDefaultEarVaeDecodeChunkFramesVeryHighVram / 8;
};

double EffectiveAvailableAcceleratorMemoryGiB(const torch::Device& device)
{
    const double availableGiB = DetectedAcceleratorAvailableMemoryGiB(device);
    if (availableGiB > 0.0)
    {
        return availableGiB;
    }

    return DetectedAcceleratorMemoryGiB(device);
}

torch::Tensor NormalizeAudioForEarVae(
    const torch::Tensor& audioBatch,
    const int64_t expectedChannels)
{
    if (audioBatch.dim() != 3 || audioBatch.size(0) != 1)
    {
        throw std::runtime_error("EAR-VAE input must be shaped [1,C,S]");
    }

    if (audioBatch.size(1) == expectedChannels)
    {
        return audioBatch;
    }

    if (audioBatch.size(1) == 1 && expectedChannels == 2)
    {
        return audioBatch.repeat({1, 2, 1});
    }

    throw std::runtime_error(
        "EAR-VAE input channel count did not match the expected runtime config");
}

int64_t DefaultEncodeChunkSizeSamples(
    const int64_t sampleRate,
    const torch::Device& device)
{
    const double memoryGiB = EffectiveAvailableAcceleratorMemoryGiB(device);
    const double seconds =
        memoryGiB >= 16.0
            ? kDefaultEarVaeEncodeChunkSecVeryHighVram
        : memoryGiB >= 10.0
            ? kDefaultEarVaeEncodeChunkSecHighVram
        : memoryGiB >= 7.0
            ? kDefaultEarVaeEncodeChunkSecMediumVram
        : memoryGiB >= 5.0
            ? kDefaultEarVaeEncodeChunkSecLowVram
            : kDefaultEarVaeEncodeChunkSecMinimum;
    return std::max<int64_t>(1, RoundToInt64(seconds * static_cast<double>(sampleRate)));
}

int64_t DefaultEncodeOverlapSamples(const int64_t sampleRate)
{
    return std::max<int64_t>(
        0,
        RoundToInt64(kDefaultEarVaeEncodeOverlapSec * static_cast<double>(sampleRate)));
}

torch::Tensor ChunkedEncodeConditioningLatent(
    EarVaeModelManager& earManager,
    const torch::Tensor& audioBatch,
    const int64_t sampleRate,
    const bool useSample,
    const bool offloadLatentToCpu,
    const std::function<void()>& cancellationCheckpoint)
{
    const auto earInfo = earManager.ActiveModelInfo();
    const auto earConfig = earManager.ActiveRuntimeConfig();
    const torch::Device device = BuildTorchDevice(earInfo.canonicalDevice);

    torch::Tensor audioBcs =
        NormalizeAudioForEarVae(audioBatch, earConfig.model.ioChannels)
            .contiguous()
            .to(device, torch::kFloat32);

    const int64_t chunkSizeSamples = DefaultEncodeChunkSizeSamples(sampleRate, device);
    const int64_t overlapSamples = DefaultEncodeOverlapSamples(sampleRate);
    const int64_t totalSamples = audioBcs.size(-1);
    if (totalSamples <= chunkSizeSamples)
    {
        RunCancellationCheckpoint(cancellationCheckpoint);
        torch::Tensor latents = earManager.Encode(audioBcs, useSample);
        if (offloadLatentToCpu)
        {
            latents = latents.cpu();
        }
        return latents.squeeze(0).contiguous();
    }

    const int64_t stride = chunkSizeSamples - 2 * overlapSamples;
    if (stride <= 0)
    {
        throw std::runtime_error(
            "EAR-VAE encode chunk size must be > 2 * overlap size");
    }

    const int64_t numSteps = static_cast<int64_t>(std::ceil(
        static_cast<double>(totalSamples) / static_cast<double>(stride)));
    std::vector<torch::Tensor> latentChunks;
    latentChunks.reserve(static_cast<std::size_t>(numSteps));
    double downsampleFactor = 0.0;

    for (int64_t step = 0; step < numSteps; ++step)
    {
        RunCancellationCheckpoint(cancellationCheckpoint);
        const int64_t coreStart = step * stride;
        const int64_t coreEnd = std::min(coreStart + stride, totalSamples);
        const int64_t winStart = std::max<int64_t>(0, coreStart - overlapSamples);
        const int64_t winEnd = std::min(totalSamples, coreEnd + overlapSamples);

        const torch::Tensor audioChunk = audioBcs.slice(2, winStart, winEnd);
        const torch::Tensor latentChunk = earManager.Encode(audioChunk, useSample);

        if (downsampleFactor == 0.0)
        {
            downsampleFactor =
                static_cast<double>(audioChunk.size(-1)) /
                static_cast<double>(latentChunk.size(-1));
        }

        const int64_t addedStart = coreStart - winStart;
        const int64_t trimStart = RoundToInt64(
            static_cast<double>(addedStart) / downsampleFactor);
        const int64_t addedEnd = winEnd - coreEnd;
        const int64_t trimEnd = RoundToInt64(
            static_cast<double>(addedEnd) / downsampleFactor);

        const int64_t latentLength = latentChunk.size(-1);
        const int64_t endIndex = trimEnd > 0 ? latentLength - trimEnd : latentLength;
        torch::Tensor latentCore = latentChunk.slice(2, trimStart, endIndex);
        if (offloadLatentToCpu)
        {
            latentCore = latentCore.cpu();
        }
        latentChunks.push_back(std::move(latentCore));
    }

    torch::Tensor latents = torch::cat(latentChunks, 2).squeeze(0).contiguous();
    EmptyDeviceCache(device);
    return latents;
}

torch::Tensor EncodeChannelsIndependent(
    EarVaeModelManager& earManager,
    const torch::Tensor& audioBatch,
    const int64_t sampleRate,
    const std::function<void()>& cancellationCheckpoint)
{
    if (audioBatch.dim() != 3 || audioBatch.size(0) != 1)
    {
        throw std::runtime_error(
            "Per-channel EAR-VAE input must be shaped [1,C,S]");
    }

    std::vector<torch::Tensor> channelLatents;
    channelLatents.reserve(static_cast<std::size_t>(audioBatch.size(1)));
    for (int64_t channelIndex = 0; channelIndex < audioBatch.size(1); ++channelIndex)
    {
        channelLatents.push_back(ChunkedEncodeConditioningLatent(
            earManager,
            audioBatch.slice(1, channelIndex, channelIndex + 1),
            sampleRate,
            false,
            false,
            cancellationCheckpoint));
    }

    const auto expectedShape = channelLatents.front().sizes();
    for (const auto& latent : channelLatents)
    {
        if (latent.sizes() != expectedShape)
        {
            throw std::runtime_error(
                "Per-channel EAR-VAE latent shapes did not match");
        }
    }
    return torch::stack(channelLatents, 0).contiguous();
}

torch::Tensor ChunkedDecodeStereo(
    EarVaeModelManager& earManager,
    const torch::Tensor& latents,
    const int64_t chunkSizeFrames,
    const int64_t overlapFrames,
    const bool offloadWavToCpu,
    const std::function<void()>& cancellationCheckpoint)
{
    if (latents.dim() != 2 && latents.dim() != 3)
    {
        throw std::runtime_error("EAR-VAE decode latents must be shaped [D,T] or [B,D,T]");
    }

    const bool inputWas2d = latents.dim() == 2;
    torch::Tensor latentsBdt = inputWas2d ? latents.unsqueeze(0) : latents;

    const auto earInfo = earManager.ActiveModelInfo();
    const torch::Device device = BuildTorchDevice(earInfo.canonicalDevice);
    latentsBdt = latentsBdt.contiguous().to(device, torch::kFloat32);

    const int64_t totalFrames = latentsBdt.size(-1);
    if (totalFrames <= chunkSizeFrames)
    {
        RunCancellationCheckpoint(cancellationCheckpoint);
        torch::Tensor audio = earManager.Decode(latentsBdt);
        if (offloadWavToCpu)
        {
            audio = audio.cpu();
        }
        return inputWas2d ? audio.squeeze(0).contiguous() : audio.contiguous();
    }

    const int64_t stride = chunkSizeFrames - 2 * overlapFrames;
    if (stride <= 0)
    {
        throw std::runtime_error(
            "EAR-VAE decode chunk size must be > 2 * overlap size");
    }

    const int64_t numSteps = static_cast<int64_t>(std::ceil(
        static_cast<double>(totalFrames) / static_cast<double>(stride)));
    std::vector<torch::Tensor> audioChunks;
    audioChunks.reserve(static_cast<std::size_t>(numSteps));
    double upsampleFactor = 0.0;

    for (int64_t step = 0; step < numSteps; ++step)
    {
        RunCancellationCheckpoint(cancellationCheckpoint);
        const int64_t coreStart = step * stride;
        const int64_t coreEnd = std::min(coreStart + stride, totalFrames);
        const int64_t winStart = std::max<int64_t>(0, coreStart - overlapFrames);
        const int64_t winEnd = std::min(totalFrames, coreEnd + overlapFrames);

        const torch::Tensor latentChunk = latentsBdt.slice(2, winStart, winEnd);
        const torch::Tensor audioChunk = earManager.Decode(latentChunk);

        if (upsampleFactor == 0.0)
        {
            upsampleFactor =
                static_cast<double>(audioChunk.size(-1)) /
                static_cast<double>(latentChunk.size(-1));
        }

        const int64_t addedStart = coreStart - winStart;
        const int64_t trimStart = RoundToInt64(
            static_cast<double>(addedStart) * upsampleFactor);
        const int64_t addedEnd = winEnd - coreEnd;
        const int64_t trimEnd = RoundToInt64(
            static_cast<double>(addedEnd) * upsampleFactor);

        const int64_t audioLength = audioChunk.size(-1);
        const int64_t endIndex = trimEnd > 0 ? audioLength - trimEnd : audioLength;
        torch::Tensor audioCore = audioChunk.slice(2, trimStart, endIndex);
        if (offloadWavToCpu)
        {
            audioCore = audioCore.cpu();
        }
        audioChunks.push_back(std::move(audioCore));
    }

    torch::Tensor audio = torch::cat(audioChunks, 2).contiguous();
    EmptyDeviceCache(device);
    return inputWas2d ? audio.squeeze(0).contiguous() : audio;
}

EarVaeDecodeProfile DefaultDecodeProfile(const torch::Device& device)
{
    EarVaeDecodeProfile profile;
    const double memoryGiB = EffectiveAvailableAcceleratorMemoryGiB(device);

    if (memoryGiB >= 16.0)
    {
        profile.chunkFrames = kDefaultEarVaeDecodeChunkFramesVeryHighVram;
    }
    else if (memoryGiB >= 10.0)
    {
        profile.chunkFrames = kDefaultEarVaeDecodeChunkFramesHighVram;
    }
    else if (memoryGiB >= 7.0)
    {
        profile.chunkFrames = kDefaultEarVaeDecodeChunkFramesMediumVram;
    }
    else if (memoryGiB >= 5.0)
    {
        profile.chunkFrames = kDefaultEarVaeDecodeChunkFramesLowVram;
    }
    else
    {
        profile.chunkFrames = kDefaultEarVaeDecodeChunkFramesMinimum;
    }

    profile.overlapFrames = std::max<int64_t>(32, profile.chunkFrames / 8);
    if (profile.overlapFrames >= profile.chunkFrames)
    {
        profile.overlapFrames = std::max<int64_t>(0, profile.chunkFrames - 1);
    }

    return profile;
}

constexpr double kCleanPredictionEpsilon = 1.0e-4;
constexpr double kIntegrationEnd = 1.0 - kCleanPredictionEpsilon;

torch::Dtype DtypeFromName(const std::string& name)
{
    if (name == "fp16")
    {
        return torch::kFloat16;
    }
    if (name == "bf16")
    {
        return torch::kBFloat16;
    }
    return torch::kFloat32;
}

torch::Tensor ExtractFixedWindow(
    const torch::Tensor& signal,
    const FixedInferenceWindowSpec& spec)
{
    torch::Tensor window = signal.slice(-1, spec.startFrame, spec.EndFrame());
    if (spec.PaddedFrames() <= 0)
    {
        return window.contiguous();
    }

    auto padShape = signal.sizes().vec();
    padShape.back() = spec.PaddedFrames();
    const torch::Tensor padding = torch::zeros(padShape, signal.options());
    return torch::cat({window, padding}, -1).contiguous();
}

torch::Tensor CleanPredictionToVelocity(
    const torch::Tensor& cleanPrediction,
    const torch::Tensor& zState,
    const double tValue)
{
    const double denominator = std::max(1.0 - tValue, kCleanPredictionEpsilon);
    return (cleanPrediction - zState) / denominator;
}

torch::Tensor WeightedSum(
    const std::vector<double>& weights,
    const std::vector<torch::Tensor>& values)
{
    if (values.empty())
    {
        throw std::runtime_error("Solver weighted sum requires at least one value");
    }
    torch::Tensor result = torch::zeros_like(values.front());
    const auto count = std::min(weights.size(), values.size());
    for (std::size_t index = 0; index < count; ++index)
    {
        if (weights[index] != 0.0)
        {
            result = result + weights[index] * values[index];
        }
    }
    return result;
}

using CleanPredictionFunction =
    std::function<torch::Tensor(double, const torch::Tensor&)>;
using SolverStepProgressCallback = std::function<void(int64_t, int64_t)>;

bool ShouldEmitSolverStepProgress(
    const int64_t currentStep,
    const int64_t totalSteps,
    const int64_t maximumIntermediateUpdates)
{
    const int64_t updateBudget = std::max<int64_t>(1, maximumIntermediateUpdates);
    if (currentStep <= 1 || currentStep >= totalSteps || totalSteps <= updateBudget)
    {
        return true;
    }

    const int64_t stride = std::max<int64_t>(
        1,
        (totalSteps + updateBudget - 1) / updateBudget);
    return (currentStep - 1) % stride == 0;
}

torch::Tensor IntegrateCleanPredictionField(
    const torch::Tensor& initialState,
    const std::string& solver,
    const int64_t solverSteps,
    const CleanPredictionFunction& predictClean,
    const std::function<void()>& cancellationCheckpoint,
    const SolverStepProgressCallback& solverStepProgressCallback)
{
    if (solverSteps <= 0)
    {
        throw std::runtime_error("solverSteps must be > 0");
    }

    const auto canonicalSolver = CanonicalizePipelineSolver(solver);
    const double dt = kIntegrationEnd / static_cast<double>(solverSteps);
    torch::Tensor zState = initialState;
    auto predictVelocity = [&](const double tValue, const torch::Tensor& state)
    {
        return CleanPredictionToVelocity(predictClean(tValue, state), state, tValue);
    };
    auto reportSolverStepStarted = [&](const int64_t stepIndex)
    {
        if (solverStepProgressCallback)
        {
            solverStepProgressCallback(stepIndex + 1, solverSteps);
        }
    };

    if (canonicalSolver == "heun")
    {
        for (int64_t stepIndex = 0; stepIndex < solverSteps; ++stepIndex)
        {
            RunCancellationCheckpoint(cancellationCheckpoint);
            reportSolverStepStarted(stepIndex);
            const double t0 = static_cast<double>(stepIndex) * dt;
            const torch::Tensor v0 = predictVelocity(t0, zState);
            if (stepIndex + 1 == solverSteps)
            {
                // A terminal Heun probe makes clean-to-velocity ill-conditioned.
                // Midpoint RK2 keeps second-order accuracy without querying t ~= 1.
                const double tMid = t0 + 0.5 * dt;
                const torch::Tensor zMid = zState + 0.5 * dt * v0;
                zState = zState + dt * predictVelocity(tMid, zMid);
            }
            else
            {
                const double t1 = static_cast<double>(stepIndex + 1) * dt;
                const torch::Tensor zEuler = zState + dt * v0;
                const torch::Tensor v1 = predictVelocity(t1, zEuler);
                zState = zState + 0.5 * dt * (v0 + v1);
            }
        }
        return zState;
    }

    if (canonicalSolver == "unipc")
    {
        torch::Tensor previousVelocity;
        for (int64_t stepIndex = 0; stepIndex < solverSteps; ++stepIndex)
        {
            RunCancellationCheckpoint(cancellationCheckpoint);
            reportSolverStepStarted(stepIndex);
            const double t0 = static_cast<double>(stepIndex) * dt;
            const double t1 = static_cast<double>(stepIndex + 1) * dt;
            const torch::Tensor v0 = predictVelocity(t0, zState);
            const torch::Tensor zPred = previousVelocity.defined()
                                            ? zState + dt * (1.5 * v0 - 0.5 * previousVelocity)
                                            : zState + dt * v0;
            const torch::Tensor v1 = predictVelocity(t1, zPred);
            zState = previousVelocity.defined()
                         ? zState + dt * ((5.0 / 12.0) * v1 +
                                          (2.0 / 3.0) * v0 -
                                          (1.0 / 12.0) * previousVelocity)
                         : zState + 0.5 * dt * (v0 + v1);
            previousVelocity = v0;
        }
        return zState;
    }

    if (canonicalSolver == "euler")
    {
        for (int64_t stepIndex = 0; stepIndex < solverSteps; ++stepIndex)
        {
            RunCancellationCheckpoint(cancellationCheckpoint);
            reportSolverStepStarted(stepIndex);
            const double t0 = static_cast<double>(stepIndex) * dt;
            zState = zState + dt * predictVelocity(t0, zState);
        }
        return zState;
    }

    if (canonicalSolver == "midpoint_rk2")
    {
        for (int64_t stepIndex = 0; stepIndex < solverSteps; ++stepIndex)
        {
            RunCancellationCheckpoint(cancellationCheckpoint);
            reportSolverStepStarted(stepIndex);
            const double t0 = static_cast<double>(stepIndex) * dt;
            const double tMid = std::min(t0 + 0.5 * dt, kIntegrationEnd);
            const torch::Tensor v0 = predictVelocity(t0, zState);
            const torch::Tensor zMid = zState + 0.5 * dt * v0;
            zState = zState + dt * predictVelocity(tMid, zMid);
        }
        return zState;
    }

    if (canonicalSolver == "res6s")
    {
        // Two Bogacki-Shampine RK3 half-steps expressed as one consistent
        // six-stage third-order tableau. The largest stage time is 7/8.
        const std::vector<double> c{0.0, 1.0 / 4.0, 3.0 / 8.0, 1.0 / 2.0, 3.0 / 4.0, 7.0 / 8.0};
        const std::vector<std::vector<double>> a{
            {0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
            {1.0 / 4.0, 0.0, 0.0, 0.0, 0.0, 0.0},
            {0.0, 3.0 / 8.0, 0.0, 0.0, 0.0, 0.0},
            {1.0 / 9.0, 1.0 / 6.0, 2.0 / 9.0, 0.0, 0.0, 0.0},
            {1.0 / 9.0, 1.0 / 6.0, 2.0 / 9.0, 1.0 / 4.0, 0.0, 0.0},
            {1.0 / 9.0, 1.0 / 6.0, 2.0 / 9.0, 0.0, 3.0 / 8.0, 0.0},
        };
        const std::vector<double> b{
            1.0 / 9.0,
            1.0 / 6.0,
            2.0 / 9.0,
            1.0 / 9.0,
            1.0 / 6.0,
            2.0 / 9.0,
        };

        for (int64_t stepIndex = 0; stepIndex < solverSteps; ++stepIndex)
        {
            RunCancellationCheckpoint(cancellationCheckpoint);
            reportSolverStepStarted(stepIndex);
            const double tBase = static_cast<double>(stepIndex) * dt;
            std::vector<torch::Tensor> velocities;
            velocities.reserve(c.size());
            for (std::size_t stageIndex = 0; stageIndex < c.size(); ++stageIndex)
            {
                const torch::Tensor zStage = stageIndex == 0
                                                 ? zState
                                                 : zState + dt * WeightedSum(a[stageIndex], velocities);
                const double tStage = std::min(tBase + c[stageIndex] * dt, kIntegrationEnd);
                velocities.push_back(predictVelocity(tStage, zStage));
            }
            zState = zState + dt * WeightedSum(b, velocities);
        }
        return zState;
    }

    throw std::runtime_error("Unsupported native solver: " + canonicalSolver);
}

void EmitPipelineProgress(
    const Stereo2SpatialPipelineOptions& options,
    const Stereo2SpatialPipelineProgress& progress)
{
    if (options.progressCallback)
    {
        options.progressCallback(progress);
    }
}

void RunCancellationCheckpoint(const std::function<void()>& cancellationCheckpoint)
{
    if (cancellationCheckpoint)
    {
        cancellationCheckpoint();
    }
}

torch::Tensor MakeValidMask(
    const FixedInferenceWindowSpec& spec,
    const torch::Device& device)
{
    torch::Tensor validMask = torch::zeros(
        {1, spec.windowFrames},
        torch::TensorOptions().dtype(torch::kBool).device(device));
    validMask.slice(1, 0, spec.validFrames).fill_(true);
    return validMask;
}

std::tuple<int64_t, int64_t> ResolvePipelineWindowFrames(
    const SpatialBundleRuntimeConfig& runtimeConfig,
    const int64_t totalFrames,
    const Stereo2SpatialPipelineOptions& options)
{
    const double framesPerSecond = runtimeConfig.model.architecture == SpatialModelArchitecture::LegacyVae
                                       ? runtimeConfig.latentFps
                                       : static_cast<double>(runtimeConfig.sampleRate) /
                                             static_cast<double>(runtimeConfig.model.patchSize);
    if (framesPerSecond <= 0.0)
    {
        throw std::runtime_error("Bundle frame rate must be > 0");
    }

    const int64_t chunkFrames = options.chunkFrames > 0
                                    ? options.chunkFrames
                                    : std::max<int64_t>(
                                          1,
                                          RoundToInt64(runtimeConfig.inference.chunkSeconds * framesPerSecond));
    const int64_t overlapFrames = options.overlapFrames >= 0
                                      ? options.overlapFrames
                                      : std::max<int64_t>(
                                            0,
                                            RoundToInt64(runtimeConfig.inference.overlapSeconds * framesPerSecond));
    if (overlapFrames >= chunkFrames)
    {
        throw std::runtime_error("overlapFrames must be smaller than chunkFrames");
    }
    if (totalFrames <= 0)
    {
        throw std::runtime_error("Conditioning signal must contain at least one frame");
    }
    return {chunkFrames, overlapFrames};
}

torch::Tensor BuildInitialNoise(
    const SpatialBundleRuntimeConfig& runtimeConfig,
    const int64_t totalFrames,
    const torch::Device& device,
    const torch::Dtype dtype,
    const Stereo2SpatialPipelineOptions& options)
{
    const std::vector<int64_t> expectedSizes{
        1,
        runtimeConfig.model.targetChannels,
        runtimeConfig.model.patchSize,
        totalFrames,
    };
    if (options.initialNoise.defined())
    {
        torch::Tensor initialNoise = options.initialNoise.to(device, dtype).contiguous();
        if (initialNoise.sizes() != expectedSizes)
        {
            throw std::runtime_error("initialNoise shape did not match the model representation");
        }
        return initialNoise;
    }
    return torch::randn(
        expectedSizes,
        torch::TensorOptions().dtype(dtype).device(device));
}

torch::Tensor SampleWindowMajor(
    SpatialDiTModelManager& spatialManager,
    const torch::Tensor& condSignal,
    const torch::Tensor& amplitudeGain,
    const std::vector<FixedInferenceWindowSpec>& specs,
    const int64_t overlapFrames,
    const Stereo2SpatialPipelineOptions& options)
{
    const auto runtimeConfig = spatialManager.ActiveRuntimeConfig();
    const auto modelInfo = spatialManager.ActiveModelInfo();
    const torch::Device device = BuildTorchDevice(modelInfo.canonicalDevice);
    const torch::Dtype dtype = DtypeFromName(modelInfo.computeDType);
    const torch::Tensor cond = condSignal.to(device, dtype).contiguous();
    const int64_t totalFrames = cond.size(-1);
    SeedInferenceRng(device, options.seed);
    const torch::Tensor initialNoise = BuildInitialNoise(
        runtimeConfig,
        totalFrames,
        device,
        dtype,
        options);
    torch::Tensor assembled = torch::zeros(
        {
            runtimeConfig.model.targetChannels,
            runtimeConfig.model.patchSize,
            totalFrames,
        },
        torch::TensorOptions().dtype(torch::kFloat32).device(torch::kCPU));
    torch::Tensor weightSum = torch::zeros(
        {totalFrames},
        torch::TensorOptions().dtype(torch::kFloat32).device(torch::kCPU));

    torch::Tensor mem;
    if (runtimeConfig.model.numMemoryTokens > 0)
    {
        mem = spatialManager.InitMemory(1, dtype);
    }
    for (std::size_t index = 0; index < specs.size(); ++index)
    {
        RunCancellationCheckpoint(options.cancellationCheckpoint);
        const auto& spec = specs[index];
        EmitPipelineProgress(
            options,
            {
                .stage = "sample_chunk",
                .currentChunkIndex = static_cast<int64_t>(index + 1),
                .totalChunkCount = static_cast<int64_t>(specs.size()),
                .segmentStartFrame = spec.startFrame,
                .segmentLengthFrames = spec.validFrames,
                .totalFrames = totalFrames,
            });
        const torch::Tensor condChunk = ExtractFixedWindow(cond, spec).unsqueeze(0);
        const torch::Tensor z0Chunk = ExtractFixedWindow(initialNoise, spec);
        const torch::Tensor validMask = MakeValidMask(spec, device);
        const torch::Tensor fixedMemory = mem;
        auto predictClean = [&](const double tValue, const torch::Tensor& state)
        {
            const torch::Tensor t = torch::full(
                {1},
                tValue,
                torch::TensorOptions().dtype(torch::kFloat32).device(device));
            return spatialManager.PredictClean(
                state,
                t,
                condChunk,
                validMask,
                options.mixStyle,
                amplitudeGain,
                fixedMemory);
        };

        torch::Tensor finalState;
        if (runtimeConfig.inference.flowOneStep)
        {
            if (runtimeConfig.inference.flowOneStepInput == "cond")
            {
                if (runtimeConfig.model.condChannels != runtimeConfig.model.targetChannels)
                {
                    throw std::runtime_error(
                        "flow_one_step_input='cond' requires matching conditioning and target channels");
                }
                finalState = condChunk.clone();
            }
            else
            {
                finalState = torch::zeros_like(z0Chunk);
            }
        }
        else
        {
            auto const reportSolverStepStarted =
                [&](const int64_t currentSolverStepIndex,
                    const int64_t totalSolverStepCount)
            {
                if (!ShouldEmitSolverStepProgress(
                        currentSolverStepIndex,
                        totalSolverStepCount,
                        4))
                {
                    return;
                }
                EmitPipelineProgress(
                    options,
                    {
                        .stage = "sample_step",
                        .currentChunkIndex = static_cast<int64_t>(index + 1),
                        .totalChunkCount = static_cast<int64_t>(specs.size()),
                        .currentSolverStepIndex = currentSolverStepIndex,
                        .totalSolverStepCount = totalSolverStepCount,
                        .segmentStartFrame = spec.startFrame,
                        .segmentLengthFrames = spec.validFrames,
                        .totalFrames = totalFrames,
                    });
            };
            finalState = IntegrateCleanPredictionField(
                z0Chunk,
                options.solver,
                options.solverSteps,
                predictClean,
                options.cancellationCheckpoint,
                reportSolverStepStarted);
        }

        const double finalTime = runtimeConfig.inference.flowOneStep ? 1.0 : kIntegrationEnd;
        const torch::Tensor tFinal = torch::full(
            {1},
            finalTime,
            torch::TensorOptions().dtype(torch::kFloat32).device(device));
        if (runtimeConfig.inference.flowOneStep)
        {
            EmitPipelineProgress(
                options,
                {
                    .stage = "sample_step",
                    .currentChunkIndex = static_cast<int64_t>(index + 1),
                    .totalChunkCount = static_cast<int64_t>(specs.size()),
                    .currentSolverStepIndex = 1,
                    .totalSolverStepCount = 1,
                    .segmentStartFrame = spec.startFrame,
                    .segmentLengthFrames = spec.validFrames,
                    .totalFrames = totalFrames,
                });
        }
        torch::Tensor cleanChunk;
        if (mem.defined())
        {
            std::tie(cleanChunk, mem) = spatialManager.PredictCleanWithMemory(
                finalState,
                tFinal,
                condChunk,
                validMask,
                options.mixStyle,
                amplitudeGain,
                mem);
        }
        else
        {
            cleanChunk = spatialManager.PredictClean(
                finalState,
                tFinal,
                condChunk,
                validMask,
                options.mixStyle,
                amplitudeGain);
        }
        const torch::Tensor predChunk = cleanChunk.squeeze(0)
                                            .slice(2, 0, spec.validFrames)
                                            .detach()
                                            .cpu()
                                            .to(torch::kFloat32)
                                            .contiguous();
        const torch::Tensor weight = ChunkWeight(
            spec.validFrames,
            overlapFrames,
            index == 0,
            index + 1 == specs.size(),
            torch::Device(torch::kCPU));
        assembled.slice(2, spec.startFrame, spec.EndFrame()) +=
            predChunk * weight.view({1, 1, -1});
        weightSum.slice(0, spec.startFrame, spec.EndFrame()) += weight;
    }
    assembled = assembled / weightSum.clamp_min(1e-8).view({1, 1, -1});
    return assembled.contiguous();
}

torch::Tensor SampleTimestepMajor(
    SpatialDiTModelManager& spatialManager,
    const torch::Tensor& condSignal,
    const torch::Tensor& amplitudeGain,
    const std::vector<FixedInferenceWindowSpec>& specs,
    const int64_t overlapFrames,
    const Stereo2SpatialPipelineOptions& options)
{
    const auto runtimeConfig = spatialManager.ActiveRuntimeConfig();
    const auto modelInfo = spatialManager.ActiveModelInfo();
    const torch::Device device = BuildTorchDevice(modelInfo.canonicalDevice);
    const torch::Dtype dtype = DtypeFromName(modelInfo.computeDType);
    const torch::Tensor cond = condSignal.to(device, dtype).contiguous();
    const int64_t totalFrames = cond.size(-1);
    SeedInferenceRng(device, options.seed);
    torch::Tensor zState = BuildInitialNoise(
        runtimeConfig,
        totalFrames,
        device,
        dtype,
        options);

    auto predictCleanGlobal = [&](const double tValue, const torch::Tensor& globalState)
    {
        torch::Tensor mem;
        if (runtimeConfig.model.numMemoryTokens > 0)
        {
            mem = spatialManager.InitMemory(1, dtype);
        }
        torch::Tensor assembled = torch::zeros(
            {1, runtimeConfig.model.targetChannels, runtimeConfig.model.patchSize, totalFrames},
            torch::TensorOptions().dtype(torch::kFloat32).device(device));
        torch::Tensor weightSum = torch::zeros(
            {totalFrames},
            torch::TensorOptions().dtype(torch::kFloat32).device(device));

        for (std::size_t index = 0; index < specs.size(); ++index)
        {
            RunCancellationCheckpoint(options.cancellationCheckpoint);
            const auto& spec = specs[index];
            const torch::Tensor stateWindow = ExtractFixedWindow(globalState, spec);
            const torch::Tensor condWindow = ExtractFixedWindow(cond, spec).unsqueeze(0);
            const torch::Tensor validMask = MakeValidMask(spec, device);
            const torch::Tensor t = torch::full(
                {1},
                tValue,
                torch::TensorOptions().dtype(torch::kFloat32).device(device));
            torch::Tensor cleanWindow;
            if (mem.defined())
            {
                std::tie(cleanWindow, mem) = spatialManager.PredictCleanWithMemory(
                    stateWindow,
                    t,
                    condWindow,
                    validMask,
                    options.mixStyle,
                    amplitudeGain,
                    mem);
            }
            else
            {
                cleanWindow = spatialManager.PredictClean(
                    stateWindow,
                    t,
                    condWindow,
                    validMask,
                    options.mixStyle,
                    amplitudeGain);
            }

            const torch::Tensor cleanValid = cleanWindow.slice(3, 0, spec.validFrames)
                                                 .to(torch::kFloat32);
            const torch::Tensor weight = ChunkWeight(
                spec.validFrames,
                overlapFrames,
                index == 0,
                index + 1 == specs.size(),
                device);
            assembled.slice(3, spec.startFrame, spec.EndFrame()) +=
                cleanValid * weight.view({1, 1, 1, -1});
            weightSum.slice(0, spec.startFrame, spec.EndFrame()) += weight;
        }
        return (assembled / weightSum.clamp_min(1.0e-8).view({1, 1, 1, -1}))
            .to(globalState.dtype());
    };

    if (runtimeConfig.inference.flowOneStep)
    {
        if (runtimeConfig.inference.flowOneStepInput == "cond")
        {
            if (runtimeConfig.model.condChannels != runtimeConfig.model.targetChannels)
            {
                throw std::runtime_error(
                    "flow_one_step_input='cond' requires matching conditioning and target channels");
            }
            zState = cond.unsqueeze(0).clone();
        }
        else
        {
            zState = torch::zeros_like(zState);
        }
        EmitPipelineProgress(
            options,
            {
                .stage = "sample_step",
                .currentChunkIndex = 0,
                .totalChunkCount = static_cast<int64_t>(specs.size()),
                .currentSolverStepIndex = 1,
                .totalSolverStepCount = 1,
                .segmentStartFrame = 0,
                .segmentLengthFrames = totalFrames,
                .totalFrames = totalFrames,
            });
        auto const clean = predictCleanGlobal(1.0, zState)[0]
                               .detach()
                               .cpu()
                               .to(torch::kFloat32)
                               .contiguous();
        return clean;
    }

    auto const reportSolverStepStarted =
        [&](const int64_t currentSolverStepIndex,
            const int64_t totalSolverStepCount)
    {
        if (!ShouldEmitSolverStepProgress(
                currentSolverStepIndex,
                totalSolverStepCount,
                16))
        {
            return;
        }
        EmitPipelineProgress(
            options,
            {
                .stage = "sample_step",
                .currentChunkIndex = 0,
                .totalChunkCount = static_cast<int64_t>(specs.size()),
                .currentSolverStepIndex = currentSolverStepIndex,
                .totalSolverStepCount = totalSolverStepCount,
                .segmentStartFrame = 0,
                .segmentLengthFrames = totalFrames,
                .totalFrames = totalFrames,
            });
    };
    zState = IntegrateCleanPredictionField(
        zState,
        options.solver,
        options.solverSteps,
        predictCleanGlobal,
        options.cancellationCheckpoint,
        reportSolverStepStarted);
    return predictCleanGlobal(kIntegrationEnd, zState)[0]
        .detach()
        .cpu()
        .to(torch::kFloat32)
        .contiguous();
}

torch::Tensor GenerateSpatialSignal(
    SpatialDiTModelManager& spatialManager,
    const torch::Tensor& condSignal,
    const torch::Tensor& amplitudeGain,
    const Stereo2SpatialPipelineOptions& options,
    int64_t& chunkFrames,
    int64_t& overlapFrames)
{
    if (condSignal.dim() != 3)
    {
        throw std::runtime_error("condSignal must be shaped [C,P,T]");
    }
    const auto runtimeConfig = spatialManager.ActiveRuntimeConfig();
    if (condSignal.size(0) != runtimeConfig.model.condChannels ||
        condSignal.size(1) != runtimeConfig.model.patchSize)
    {
        throw std::runtime_error("Conditioning signal shape does not match the model config");
    }

    std::tie(chunkFrames, overlapFrames) = ResolvePipelineWindowFrames(
        runtimeConfig,
        condSignal.size(-1),
        options);
    const auto specs = BuildFixedInferenceWindowSpecs(
        condSignal.size(-1),
        chunkFrames,
        overlapFrames);
    Stereo2SpatialPipelineOptions resolvedOptions = options;
    if (resolvedOptions.solver.empty() || resolvedOptions.solver == "auto")
    {
        resolvedOptions.solver = runtimeConfig.inference.solver;
    }
    if (resolvedOptions.solverSteps <= 0)
    {
        resolvedOptions.solverSteps = runtimeConfig.inference.solverSteps;
    }
    if (resolvedOptions.samplingOrder.empty() || resolvedOptions.samplingOrder == "auto")
    {
        resolvedOptions.samplingOrder = runtimeConfig.inference.samplingOrder;
    }
    resolvedOptions.solverRtol = resolvedOptions.solverRtol > 0.0
                                     ? resolvedOptions.solverRtol
                                     : runtimeConfig.inference.solverRtol;
    resolvedOptions.solverAtol = resolvedOptions.solverAtol > 0.0
                                     ? resolvedOptions.solverAtol
                                     : runtimeConfig.inference.solverAtol;

    EmitPipelineProgress(
        resolvedOptions,
        {
            .stage = "sample_start",
            .currentChunkIndex = 0,
            .totalChunkCount = static_cast<int64_t>(specs.size()),
            .segmentStartFrame = 0,
            .segmentLengthFrames = chunkFrames,
            .totalFrames = condSignal.size(-1),
        });

    const auto samplingOrder = CanonicalizePipelineSamplingOrder(resolvedOptions.samplingOrder);
    return samplingOrder == "timestep_major"
               ? SampleTimestepMajor(
                     spatialManager,
                     condSignal,
                     amplitudeGain,
                     specs,
                     overlapFrames,
                     resolvedOptions)
               : SampleWindowMajor(
                     spatialManager,
                     condSignal,
                     amplitudeGain,
                     specs,
                     overlapFrames,
                     resolvedOptions);
}

struct WaveformConditioning
{
    torch::Tensor signal;
    torch::Tensor amplitudeGain;
    torch::Tensor effectiveGain;
    int64_t inputSamples = 0;
    bool amplitudeLiftEnabled = false;
    std::string amplitudeLiftMode;
};

torch::Tensor PrepareConditioningChannels(
    const torch::Tensor& audio,
    const int64_t condChannels)
{
    if (audio.dim() != 2 || (audio.size(0) != 1 && audio.size(0) != 2))
    {
        throw std::runtime_error("Waveform conditioning audio must be mono or stereo [C,S]");
    }
    if (condChannels == 1)
    {
        return audio.size(0) == 2 ? audio.mean(0, true) : audio;
    }
    if (condChannels == 2)
    {
        return audio.size(0) == 1 ? audio.expand({2, -1}).contiguous() : audio;
    }
    throw std::runtime_error("Waveform inference currently supports one or two conditioning channels");
}

torch::Tensor ResolveEffectiveAmplitudeGain(
    const torch::Tensor& rawGain,
    const SpatialAmplitudeLiftConfig& config)
{
    torch::Tensor effective = rawGain.to(torch::kFloat32).clamp_min(config.eps);
    if (config.gainPower != 1.0)
    {
        effective = torch::pow(effective, config.gainPower);
    }
    if (config.gainMinValue.has_value() && *config.gainMinValue > 0.0)
    {
        effective = effective.clamp_min(*config.gainMinValue);
    }
    if (config.clipValue.has_value() && *config.clipValue > 0.0)
    {
        effective = effective.clamp_max(*config.clipValue);
    }
    return effective * config.scale;
}

WaveformConditioning PrepareWaveformConditioning(
    const torch::Tensor& audioBatch,
    const SpatialBundleRuntimeConfig& runtimeConfig)
{
    if (audioBatch.dim() != 3 || audioBatch.size(0) != 1)
    {
        throw std::runtime_error("Waveform input must be shaped [1,C,S]");
    }
    torch::Tensor audio = PrepareConditioningChannels(
                              audioBatch.squeeze(0).to(torch::kCPU, torch::kFloat32),
                              runtimeConfig.model.condChannels)
                              .contiguous();
    WaveformConditioning prepared;
    prepared.inputSamples = audio.size(-1);
    prepared.amplitudeLiftEnabled = runtimeConfig.amplitudeLift.enabled;
    prepared.amplitudeLiftMode = runtimeConfig.amplitudeLift.mode;

    if (runtimeConfig.amplitudeLift.enabled)
    {
        const auto& lift = runtimeConfig.amplitudeLift;
        const torch::Tensor rms = audio.pow(2).mean().add(lift.eps).sqrt();
        torch::Tensor rawGain;
        if (lift.mode == "scale")
        {
            rawGain = torch::ones({}, torch::TensorOptions().dtype(torch::kFloat32));
        }
        else if (lift.mode == "rms" || lift.mode == "wavflow")
        {
            rawGain = torch::full_like(rms, lift.targetRms) / rms;
        }
        else
        {
            throw std::runtime_error("Unsupported amplitude lift mode: " + lift.mode);
        }

        if (lift.mode == "wavflow")
        {
            torch::Tensor normalized = audio * rawGain;
            const torch::Tensor peak = normalized.abs().amax();
            const torch::Tensor peakScale = torch::where(
                peak > lift.peakLimit,
                torch::full_like(peak, lift.peakLimit) / peak.clamp_min(lift.eps),
                torch::ones_like(peak));
            prepared.effectiveGain = rawGain * peakScale * lift.scale;
            audio = normalized * peakScale * lift.scale;
        }
        else
        {
            auto effectiveLift = lift;
            if (lift.mode == "scale")
            {
                // The Python inference boundary treats scale mode as a pure
                // global multiplier. The RMS-gain ceiling is intentionally not
                // applied when there is no dynamic RMS gain to constrain.
                effectiveLift.clipValue.reset();
            }
            prepared.effectiveGain = ResolveEffectiveAmplitudeGain(
                rawGain,
                effectiveLift);
            audio = audio * prepared.effectiveGain;
        }
        prepared.amplitudeGain = torch::log(
                                     prepared.effectiveGain.clamp_min(lift.eps))
                                     .reshape({1, 1});
    }

    const int64_t patchSize = runtimeConfig.model.patchSize;
    const int64_t frameCount = std::max<int64_t>(
        1,
        (prepared.inputSamples + patchSize - 1) / patchSize);
    const int64_t paddedSamples = frameCount * patchSize;
    if (paddedSamples != prepared.inputSamples)
    {
        audio = torch::cat(
            {
                audio,
                torch::zeros(
                    {audio.size(0), paddedSamples - prepared.inputSamples},
                    audio.options()),
            },
            -1);
    }
    prepared.signal = audio.reshape({audio.size(0), frameCount, patchSize})
                          .permute({0, 2, 1})
                          .contiguous();
    return prepared;
}

torch::Tensor UnpatchWaveform(
    const torch::Tensor& patchedAudio,
    const int64_t sampleCount)
{
    if (patchedAudio.dim() != 3)
    {
        throw std::runtime_error("Patched waveform must be shaped [C,P,T]");
    }
    return patchedAudio.permute({0, 2, 1})
        .contiguous()
        .reshape({patchedAudio.size(0), -1})
        .slice(1, 0, sampleCount)
        .contiguous();
}

struct BiquadCoefficients
{
    double b0 = 0.0;
    double b1 = 0.0;
    double b2 = 0.0;
    double a0 = 1.0;
    double a1 = 0.0;
    double a2 = 0.0;
};

torch::Tensor ApplyBiquad(
    const torch::Tensor& input,
    const BiquadCoefficients& coefficients)
{
    const torch::Tensor source = input.to(torch::kCPU, torch::kFloat32).contiguous();
    torch::Tensor output = torch::empty_like(source);
    const auto sourceData = source.accessor<float, 2>();
    auto outputData = output.accessor<float, 2>();
    for (int64_t channel = 0; channel < source.size(0); ++channel)
    {
        double x1 = 0.0;
        double x2 = 0.0;
        double y1 = 0.0;
        double y2 = 0.0;
        for (int64_t sample = 0; sample < source.size(1); ++sample)
        {
            const double x0 = sourceData[channel][sample];
            const double y0 =
                (coefficients.b0 * x0 +
                 coefficients.b1 * x1 +
                 coefficients.b2 * x2 -
                 coefficients.a1 * y1 -
                 coefficients.a2 * y2) /
                coefficients.a0;
            outputData[channel][sample] =
                static_cast<float>(std::clamp(y0, -1.0, 1.0));
            x2 = x1;
            x1 = x0;
            y2 = y1;
            y1 = y0;
        }
    }
    return output;
}

double IntegratedLoudnessLkfs(
    const torch::Tensor& audio,
    const int64_t sampleRate)
{
    if (audio.dim() != 2 || audio.size(0) <= 0 || audio.size(0) > 5 || sampleRate <= 0)
    {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const int64_t gateSamples = std::max<int64_t>(1, RoundToInt64(0.4 * sampleRate));
    const int64_t stepSamples = std::max<int64_t>(1, RoundToInt64(gateSamples * 0.25));
    if (audio.size(1) < gateSamples)
    {
        return std::numeric_limits<double>::quiet_NaN();
    }

    const double pi = std::acos(-1.0);
    const double trebleW0 = 2.0 * pi * 1500.0 / static_cast<double>(sampleRate);
    const double trebleAlpha = std::sin(trebleW0) / (2.0 / std::sqrt(2.0));
    const double trebleA = std::exp(4.0 / 40.0 * std::log(10.0));
    const double temp1 = 2.0 * std::sqrt(trebleA) * trebleAlpha;
    const double temp2 = (trebleA - 1.0) * std::cos(trebleW0);
    const double temp3 = (trebleA + 1.0) * std::cos(trebleW0);
    const BiquadCoefficients treble{
        .b0 = trebleA * ((trebleA + 1.0) + temp2 + temp1),
        .b1 = -2.0 * trebleA * ((trebleA - 1.0) + temp3),
        .b2 = trebleA * ((trebleA + 1.0) + temp2 - temp1),
        .a0 = (trebleA + 1.0) - temp2 + temp1,
        .a1 = 2.0 * ((trebleA - 1.0) - temp3),
        .a2 = (trebleA + 1.0) - temp2 - temp1,
    };

    const double highpassW0 = 2.0 * pi * 38.0 / static_cast<double>(sampleRate);
    const double highpassAlpha = std::sin(highpassW0);
    const BiquadCoefficients highpass{
        .b0 = (1.0 + std::cos(highpassW0)) / 2.0,
        .b1 = -1.0 - std::cos(highpassW0),
        .b2 = (1.0 + std::cos(highpassW0)) / 2.0,
        .a0 = 1.0 + highpassAlpha,
        .a1 = -2.0 * std::cos(highpassW0),
        .a2 = 1.0 - highpassAlpha,
    };
    const torch::Tensor weighted = ApplyBiquad(ApplyBiquad(audio, treble), highpass);
    const auto samples = weighted.accessor<float, 2>();
    const int64_t blockCount = 1 + (weighted.size(1) - gateSamples) / stepSamples;
    std::vector<std::vector<double>> energies(
        static_cast<std::size_t>(blockCount),
        std::vector<double>(static_cast<std::size_t>(weighted.size(0)), 0.0));
    std::vector<double> blockLoudness(static_cast<std::size_t>(blockCount), 0.0);
    const std::array<double, 5> channelWeights{1.0, 1.0, 1.0, 1.41, 1.41};
    for (int64_t block = 0; block < blockCount; ++block)
    {
        const int64_t start = block * stepSamples;
        double weightedEnergy = 0.0;
        for (int64_t channel = 0; channel < weighted.size(0); ++channel)
        {
            double energy = 0.0;
            for (int64_t sample = start; sample < start + gateSamples; ++sample)
            {
                const double value = samples[channel][sample];
                energy += value * value;
            }
            energy /= static_cast<double>(gateSamples);
            energies[static_cast<std::size_t>(block)][static_cast<std::size_t>(channel)] = energy;
            weightedEnergy += channelWeights[static_cast<std::size_t>(channel)] * energy;
        }
        blockLoudness[static_cast<std::size_t>(block)] =
            -0.691 + 10.0 * std::log10(weightedEnergy);
    }

    auto gatedLoudness = [&](const double relativeGate, const bool useRelativeGate)
    {
        std::vector<double> channelEnergy(static_cast<std::size_t>(weighted.size(0)), 0.0);
        int64_t includedBlocks = 0;
        for (int64_t block = 0; block < blockCount; ++block)
        {
            const double loudness = blockLoudness[static_cast<std::size_t>(block)];
            if (!(loudness > -70.0) || (useRelativeGate && !(loudness > relativeGate)))
            {
                continue;
            }
            ++includedBlocks;
            for (int64_t channel = 0; channel < weighted.size(0); ++channel)
            {
                channelEnergy[static_cast<std::size_t>(channel)] +=
                    energies[static_cast<std::size_t>(block)][static_cast<std::size_t>(channel)];
            }
        }
        if (includedBlocks == 0)
        {
            return std::numeric_limits<double>::quiet_NaN();
        }
        double weightedEnergy = 0.0;
        for (int64_t channel = 0; channel < weighted.size(0); ++channel)
        {
            weightedEnergy += channelWeights[static_cast<std::size_t>(channel)] *
                              channelEnergy[static_cast<std::size_t>(channel)] /
                              static_cast<double>(includedBlocks);
        }
        return -0.691 + 10.0 * std::log10(weightedEnergy);
    };

    const double absoluteGated = gatedLoudness(0.0, false);
    if (!std::isfinite(absoluteGated))
    {
        return absoluteGated;
    }
    return gatedLoudness(absoluteGated - 10.0, true);
}

torch::Tensor RestoreWaveformAmplitude(
    const torch::Tensor& decodedAudio,
    const WaveformConditioning& conditioning,
    const SpatialAmplitudeLiftConfig& lift,
    const int64_t sampleRate)
{
    if (!conditioning.amplitudeLiftEnabled || !conditioning.effectiveGain.defined())
    {
        return decodedAudio.to(torch::kFloat32).contiguous();
    }

    if (conditioning.amplitudeLiftMode != "wavflow")
    {
        return (decodedAudio.to(torch::kFloat32) /
                conditioning.effectiveGain.clamp_min(lift.eps))
            .contiguous();
    }

    torch::Tensor restored = decodedAudio.to(torch::kFloat32) /
                             std::max(lift.scale, lift.eps);
    double measuredLoudness = IntegratedLoudnessLkfs(restored, sampleRate);
    if (!std::isfinite(measuredLoudness))
    {
        const torch::Tensor rms = restored.pow(2).mean().sqrt();
        if (torch::isfinite(rms).item<bool>() && rms.item<double>() > lift.eps)
        {
            measuredLoudness = 20.0 * std::log10(rms.item<double>());
        }
    }
    if (std::isfinite(measuredLoudness))
    {
        const double gain = std::pow(
            10.0,
            (lift.outputLufs - measuredLoudness) / 20.0);
        restored = restored * gain;
    }
    return restored.contiguous();
}

torch::Tensor DecodeChannelsIndependent(
    EarVaeModelManager& earManager,
    const torch::Tensor& channelLatents,
    const std::function<void()>& cancellationCheckpoint)
{
    if (channelLatents.dim() != 3)
    {
        throw std::runtime_error("channelLatents must be shaped [C,D,T]");
    }

    const auto earInfo = earManager.ActiveModelInfo();
    const torch::Device device = BuildTorchDevice(earInfo.canonicalDevice);
    const auto decodeProfile = DefaultDecodeProfile(device);
    const torch::Tensor channelLatentsDevice =
        channelLatents.to(device, torch::kFloat32).contiguous();

    std::vector<torch::Tensor> reconstructed;
    reconstructed.reserve(static_cast<std::size_t>(channelLatents.size(0)));
    int64_t minLength = -1;

    for (int64_t channelIndex = 0; channelIndex < channelLatents.size(0); ++channelIndex)
    {
        RunCancellationCheckpoint(cancellationCheckpoint);
        const torch::Tensor stereo = ChunkedDecodeStereo(
            earManager,
            channelLatentsDevice[channelIndex],
            decodeProfile.chunkFrames,
            decodeProfile.overlapFrames,
            true,
            cancellationCheckpoint);
        torch::Tensor mono = ReduceStereoToMono(stereo);
        minLength = minLength < 0 ? mono.size(-1) : std::min(minLength, mono.size(-1));
        reconstructed.push_back(std::move(mono));
    }

    for (auto& tensor : reconstructed)
    {
        tensor = tensor.slice(1, 0, minLength);
    }
    return torch::cat(reconstructed, 0).contiguous();
}

} // namespace

Stereo2SpatialPipelineOutputs RunStereo2SpatialPipeline(
    EarVaeModelManager& earManager,
    SpatialDiTModelManager& spatialManager,
    const torch::Tensor& audio,
    const Stereo2SpatialPipelineOptions& options)
{
    torch::Tensor audioBatch = audio;
    if (audioBatch.dim() == 2)
    {
        audioBatch = audioBatch.unsqueeze(0);
    }
    if (audioBatch.dim() != 3)
    {
        throw std::runtime_error("audio must be shaped [C,S] or [B,C,S]");
    }
    if (audioBatch.size(0) != 1)
    {
        throw std::runtime_error("Current native inference path expects batch_size=1");
    }
    if (audioBatch.size(1) != 1 && audioBatch.size(1) != 2)
    {
        throw std::runtime_error("Input audio must have 1 or 2 channels");
    }

    EmitPipelineProgress(
        options,
        {
            .stage = "encode_start",
            .currentChunkIndex = 0,
            .totalChunkCount = 0,
            .segmentStartFrame = 0,
            .segmentLengthFrames = 0,
            .totalFrames = 0,
        });
    RunCancellationCheckpoint(options.cancellationCheckpoint);
    const auto runtimeConfig = spatialManager.ActiveRuntimeConfig();
    torch::Tensor conditioningSignal;
    WaveformConditioning waveformConditioning;
    if (runtimeConfig.model.architecture == SpatialModelArchitecture::LegacyVae)
    {
        if (runtimeConfig.model.condChannels == 1)
        {
            conditioningSignal = ChunkedEncodeConditioningLatent(
                                     earManager,
                                     audioBatch.contiguous(),
                                     runtimeConfig.sampleRate,
                                     false,
                                     false,
                                     options.cancellationCheckpoint)
                                     .unsqueeze(0)
                                     .contiguous();
        }
        else
        {
            const torch::Tensor conditioningAudio =
                audioBatch.size(1) == 1
                    ? audioBatch.repeat({1, runtimeConfig.model.condChannels, 1})
                    : audioBatch;
            conditioningSignal = EncodeChannelsIndependent(
                earManager,
                conditioningAudio.contiguous(),
                runtimeConfig.sampleRate,
                options.cancellationCheckpoint);
        }
    }
    else
    {
        waveformConditioning = PrepareWaveformConditioning(
            audioBatch.contiguous(),
            runtimeConfig);
        conditioningSignal = waveformConditioning.signal;
    }
    RunCancellationCheckpoint(options.cancellationCheckpoint);
    EmitPipelineProgress(
        options,
        {
            .stage = "encode_complete",
            .currentChunkIndex = 0,
            .totalChunkCount = 0,
            .segmentStartFrame = 0,
            .segmentLengthFrames = 0,
            .totalFrames = conditioningSignal.size(-1),
        });
    int64_t chunkFrames = 0;
    int64_t overlapFrames = 0;
    const torch::Tensor predictedSignal = GenerateSpatialSignal(
        spatialManager,
        conditioningSignal,
        waveformConditioning.amplitudeGain,
        options,
        chunkFrames,
        overlapFrames);
    RunCancellationCheckpoint(options.cancellationCheckpoint);
    EmitPipelineProgress(
        options,
        {
            .stage = "decode_start",
            .currentChunkIndex = 0,
            .totalChunkCount = 0,
            .segmentStartFrame = 0,
            .segmentLengthFrames = 0,
            .totalFrames = predictedSignal.size(-1),
        });
    torch::Tensor decodedAudio;
    if (runtimeConfig.model.architecture == SpatialModelArchitecture::LegacyVae)
    {
        decodedAudio = DecodeChannelsIndependent(
            earManager,
            predictedSignal,
            options.cancellationCheckpoint);
        decodedAudio = decodedAudio.slice(1, 0, audioBatch.size(-1)).contiguous();
    }
    else
    {
        decodedAudio = UnpatchWaveform(
            predictedSignal,
            waveformConditioning.inputSamples);
        decodedAudio = RestoreWaveformAmplitude(
            decodedAudio,
            waveformConditioning,
            runtimeConfig.amplitudeLift,
            runtimeConfig.sampleRate);
    }
    RunCancellationCheckpoint(options.cancellationCheckpoint);
    EmitPipelineProgress(
        options,
        {
            .stage = "decode_complete",
            .currentChunkIndex = 0,
            .totalChunkCount = 0,
            .segmentStartFrame = 0,
            .segmentLengthFrames = 0,
            .totalFrames = decodedAudio.size(-1),
        });

    Stereo2SpatialPipelineOutputs outputs;
    outputs.conditioningLatent = conditioningSignal;
    outputs.predictedLatent = predictedSignal;
    outputs.decodedAudio = decodedAudio;
    outputs.chunkFrames = chunkFrames;
    outputs.overlapFrames = overlapFrames;
    outputs.architecture = runtimeConfig.model.architecture;
    outputs.outputMode = runtimeConfig.outputMode;
    return outputs;
}

} // namespace s2s::model
