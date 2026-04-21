#include "Backend/Model/Stereo2SpatialPipeline.h"

#include "Backend/Model/TorchDevice.h"
#include <torch/cuda.h>

#include <cmath>
#include <algorithm>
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

std::vector<int64_t> SegmentStarts(
    const int64_t totalFrames,
    const int64_t windowFrames,
    const int64_t strideFrames)
{
    if (totalFrames <= windowFrames)
    {
        return {0};
    }

    std::vector<int64_t> starts;
    for (int64_t start = 0; start <= totalFrames - windowFrames; start += strideFrames)
    {
        starts.push_back(start);
    }

    const int64_t lastStart = totalFrames - windowFrames;
    if (starts.empty() || starts.back() != lastStart)
    {
        starts.push_back(lastStart);
    }
    return starts;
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

std::tuple<torch::Tensor, torch::Tensor> SampleChunkLatent(
    SpatialDiTModelManager& spatialManager,
    const torch::Tensor& condChunk,
    const torch::Tensor& validMask,
    const torch::Tensor& z0Chunk,
    const std::string& solver,
    const int64_t solverSteps,
    const torch::Tensor& mem,
    const std::function<void()>& cancellationCheckpoint)
{
    if (condChunk.size(0) != 1)
    {
        throw std::runtime_error("Current native inference path expects batch_size=1");
    }

    const auto canonicalSolver = CanonicalizePipelineSolver(solver);
    torch::Tensor zState = z0Chunk;

    if (canonicalSolver == "heun" || canonicalSolver == "euler")
    {
        const float dt = 1.0f / static_cast<float>(solverSteps);
        for (int64_t stepIndex = 0; stepIndex < solverSteps; ++stepIndex)
        {
            RunCancellationCheckpoint(cancellationCheckpoint);
            const float t0 = static_cast<float>(stepIndex) * dt;
            const float t1 = static_cast<float>(stepIndex + 1) * dt;
            const auto options =
                torch::TensorOptions().dtype(zState.dtype()).device(zState.device());
            const torch::Tensor tBatch0 = torch::full({1}, t0, options);

            if (canonicalSolver == "euler")
            {
                torch::Tensor v0;
                if (mem.defined())
                {
                    v0 = std::get<0>(spatialManager.InferWithMemory(
                        zState,
                        tBatch0,
                        condChunk,
                        validMask,
                        mem));
                }
                else
                {
                    v0 = spatialManager.Infer(zState, tBatch0, condChunk, validMask);
                }
                zState = zState + dt * v0;
                continue;
            }

            const torch::Tensor tBatch1 = torch::full({1}, t1, options);
            torch::Tensor v0;
            torch::Tensor v1;
            if (mem.defined())
            {
                v0 = std::get<0>(spatialManager.InferWithMemory(
                    zState,
                    tBatch0,
                    condChunk,
                    validMask,
                    mem));
                const torch::Tensor zEuler = zState + dt * v0;
                v1 = std::get<0>(spatialManager.InferWithMemory(
                    zEuler,
                    tBatch1,
                    condChunk,
                    validMask,
                    mem));
            }
            else
            {
                v0 = spatialManager.Infer(zState, tBatch0, condChunk, validMask);
                const torch::Tensor zEuler = zState + dt * v0;
                v1 = spatialManager.Infer(zEuler, tBatch1, condChunk, validMask);
            }
            zState = zState + 0.5f * dt * (v0 + v1);
        }
    }
    else if (canonicalSolver == "unipc")
    {
        const float dt = 1.0f / static_cast<float>(solverSteps);
        torch::Tensor previousVelocity;
        for (int64_t stepIndex = 0; stepIndex < solverSteps; ++stepIndex)
        {
            RunCancellationCheckpoint(cancellationCheckpoint);
            const float t0 = static_cast<float>(stepIndex) * dt;
            const float t1 = static_cast<float>(stepIndex + 1) * dt;
            const auto options =
                torch::TensorOptions().dtype(zState.dtype()).device(zState.device());
            const torch::Tensor tBatch0 = torch::full({1}, t0, options);
            const torch::Tensor tBatch1 = torch::full({1}, t1, options);

            torch::Tensor v0;
            if (mem.defined())
            {
                v0 = std::get<0>(spatialManager.InferWithMemory(
                    zState,
                    tBatch0,
                    condChunk,
                    validMask,
                    mem));
            }
            else
            {
                v0 = spatialManager.Infer(zState, tBatch0, condChunk, validMask);
            }

            torch::Tensor zPred;
            if (!previousVelocity.defined())
            {
                zPred = zState + dt * v0;
            }
            else
            {
                zPred = zState + dt * (1.5f * v0 - 0.5f * previousVelocity);
            }

            torch::Tensor v1;
            if (mem.defined())
            {
                v1 = std::get<0>(spatialManager.InferWithMemory(
                    zPred,
                    tBatch1,
                    condChunk,
                    validMask,
                    mem));
            }
            else
            {
                v1 = spatialManager.Infer(zPred, tBatch1, condChunk, validMask);
            }

            if (!previousVelocity.defined())
            {
                zState = zState + 0.5f * dt * (v0 + v1);
            }
            else
            {
                zState = zState + dt * ((5.0f / 12.0f) * v1 +
                                        (2.0f / 3.0f) * v0 -
                                        (1.0f / 12.0f) * previousVelocity);
            }
            previousVelocity = v0;
        }
    }
    else
    {
        throw std::runtime_error("Unsupported native solver: " + canonicalSolver);
    }

    if (!mem.defined())
    {
        return {zState, torch::Tensor()};
    }

    const auto options = torch::TensorOptions().dtype(zState.dtype()).device(zState.device());
    const torch::Tensor ones = torch::ones({1}, options);
    torch::Tensor ignoredVelocity;
    torch::Tensor memOut;
    std::tie(ignoredVelocity, memOut) =
        spatialManager.InferWithMemory(zState, ones, condChunk, validMask, mem);
    return {zState, memOut};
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

std::tuple<torch::Tensor, torch::Tensor> GenerateSpatialLatent(
    SpatialDiTModelManager& spatialManager,
    const torch::Tensor& condLatent,
    const Stereo2SpatialPipelineOptions& options)
{
    if (condLatent.dim() != 3 || condLatent.size(0) != 1)
    {
        throw std::runtime_error("condLatent must be shaped [1,D,T]");
    }
    if (options.solverSteps <= 0)
    {
        throw std::runtime_error("solverSteps must be > 0");
    }

    const auto runtimeConfig = spatialManager.ActiveRuntimeConfig();
    const int64_t totalFrames = condLatent.size(-1);
    int64_t chunkFrames = 0;
    int64_t overlapFrames = 0;
    std::tie(chunkFrames, overlapFrames) = ResolveRequestedChunkFrames(
        totalFrames,
        options.chunkFrames,
        options.overlapFrames);

    const torch::Tensor condLatentFloat = condLatent.contiguous().to(torch::kFloat32);
    const int64_t strideFrames = chunkFrames - overlapFrames;
    if (strideFrames <= 0)
    {
        throw std::runtime_error("overlapFrames must be smaller than chunkFrames");
    }

    const auto starts = SegmentStarts(totalFrames, chunkFrames, strideFrames);
    const torch::Device device = condLatentFloat.device();
    SeedInferenceRng(device, options.seed);

    EmitPipelineProgress(
        options,
        {
            .stage = "sample_start",
            .currentChunkIndex = 0,
            .totalChunkCount = static_cast<int64_t>(starts.size()),
            .segmentStartFrame = 0,
            .segmentLengthFrames = chunkFrames,
            .totalFrames = totalFrames,
        });

    torch::Tensor assembled = torch::zeros(
        {
            runtimeConfig.model.targetChannels,
            runtimeConfig.model.latentDim,
            totalFrames,
        },
        torch::TensorOptions().dtype(torch::kFloat32).device(torch::kCPU));
    torch::Tensor weightSum = torch::zeros(
        {totalFrames},
        torch::TensorOptions().dtype(torch::kFloat32).device(torch::kCPU));

    torch::Tensor z0Full;
    if (options.initialNoise.defined())
    {
        z0Full = options.initialNoise.to(device, torch::kFloat32).contiguous();
        const auto expectedSizes = std::vector<int64_t>{
            1,
            runtimeConfig.model.targetChannels,
            runtimeConfig.model.latentDim,
            totalFrames,
        };
        if (z0Full.sizes() != expectedSizes)
        {
            throw std::runtime_error("initialNoise shape did not match expected z0_full shape");
        }
    }
    else
    {
        z0Full = torch::randn(
            {
                1,
                runtimeConfig.model.targetChannels,
                runtimeConfig.model.latentDim,
                totalFrames,
            },
            torch::TensorOptions().dtype(torch::kFloat32).device(device));
    }

    torch::Tensor mem;
    if (runtimeConfig.model.numMemoryTokens > 0)
    {
        mem = spatialManager.InitMemory(1, torch::kFloat32);
    }

    for (std::size_t index = 0; index < starts.size(); ++index)
    {
        RunCancellationCheckpoint(options.cancellationCheckpoint);
        const int64_t start = starts[index];
        const int64_t segmentLength = std::min(chunkFrames, totalFrames - start);
        const int64_t end = std::min(start + chunkFrames, totalFrames);

        EmitPipelineProgress(
            options,
            {
                .stage = "sample_chunk",
                .currentChunkIndex = static_cast<int64_t>(index + 1),
                .totalChunkCount = static_cast<int64_t>(starts.size()),
                .segmentStartFrame = start,
                .segmentLengthFrames = segmentLength,
                .totalFrames = totalFrames,
            });

        torch::Tensor condChunk = condLatentFloat.slice(2, start, end);
        torch::Tensor z0Chunk = z0Full.slice(3, start, end);

        if (segmentLength < chunkFrames)
        {
            const int64_t padFrames = chunkFrames - segmentLength;
            const torch::Tensor padCond = torch::zeros(
                {1, condLatentFloat.size(1), padFrames},
                torch::TensorOptions().dtype(torch::kFloat32).device(device));
            const torch::Tensor padZ0 = torch::randn(
                {
                    1,
                    runtimeConfig.model.targetChannels,
                    runtimeConfig.model.latentDim,
                    padFrames,
                },
                torch::TensorOptions().dtype(torch::kFloat32).device(device));
            condChunk = torch::cat({condChunk, padCond}, 2);
            z0Chunk = torch::cat({z0Chunk, padZ0}, 3);
        }

        condChunk = condChunk.unsqueeze(1);
        torch::Tensor validMask = torch::zeros(
            {1, chunkFrames},
            torch::TensorOptions().dtype(torch::kBool).device(device));
        validMask.slice(1, 0, segmentLength).fill_(true);

        torch::Tensor z1Chunk;
        torch::Tensor memOut;
        std::tie(z1Chunk, memOut) = SampleChunkLatent(
            spatialManager,
            condChunk,
            validMask,
            z0Chunk,
            options.solver,
            options.solverSteps,
            mem,
            options.cancellationCheckpoint);
        mem = memOut;

        const torch::Tensor predChunk =
            z1Chunk.squeeze(0).slice(2, 0, segmentLength).detach().cpu().contiguous();
        const torch::Tensor weight = ChunkWeight(
            segmentLength,
            overlapFrames,
            index == 0,
            index + 1 == starts.size(),
            torch::Device(torch::kCPU));

        assembled.slice(2, start, start + segmentLength) += predChunk * weight.view({1, 1, -1});
        weightSum.slice(0, start, start + segmentLength) += weight;
    }

    assembled = assembled / weightSum.clamp_min(1e-8).view({1, 1, -1});
    return {
        assembled.contiguous(),
        mem.defined() ? mem.detach().cpu().contiguous() : torch::Tensor(),
    };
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
    const int64_t sampleRate = spatialManager.ActiveRuntimeConfig().sampleRate;
    const torch::Tensor conditioningLatent = ChunkedEncodeConditioningLatent(
                                                 earManager,
                                                 audioBatch.contiguous(),
                                                 sampleRate,
                                                 false,
                                                 false,
                                                 options.cancellationCheckpoint)
                                                 .unsqueeze(0)
                                                 .contiguous();
    RunCancellationCheckpoint(options.cancellationCheckpoint);
    EmitPipelineProgress(
        options,
        {
            .stage = "encode_complete",
            .currentChunkIndex = 0,
            .totalChunkCount = 0,
            .segmentStartFrame = 0,
            .segmentLengthFrames = 0,
            .totalFrames = conditioningLatent.size(-1),
        });
    torch::Tensor predictedLatent;
    torch::Tensor memoryTokens;
    std::tie(predictedLatent, memoryTokens) = GenerateSpatialLatent(
        spatialManager,
        conditioningLatent,
        options);
    RunCancellationCheckpoint(options.cancellationCheckpoint);
    EmitPipelineProgress(
        options,
        {
            .stage = "decode_start",
            .currentChunkIndex = 0,
            .totalChunkCount = 0,
            .segmentStartFrame = 0,
            .segmentLengthFrames = 0,
            .totalFrames = predictedLatent.size(-1),
        });
    const torch::Tensor decodedAudio = DecodeChannelsIndependent(
        earManager,
        predictedLatent,
        options.cancellationCheckpoint);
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
    outputs.conditioningLatent = conditioningLatent;
    outputs.predictedLatent = predictedLatent;
    outputs.decodedAudio = decodedAudio;
    outputs.memoryTokens = memoryTokens;
    std::tie(outputs.chunkFrames, outputs.overlapFrames) = ResolveRequestedChunkFrames(
        conditioningLatent.size(-1),
        options.chunkFrames,
        options.overlapFrames);
    return outputs;
}

} // namespace s2s::model
