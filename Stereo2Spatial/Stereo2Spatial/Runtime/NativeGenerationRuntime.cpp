#include "pch.h"

#include "Diagnostics/DiagnosticsService.h"
#include "NativeGenerationRequestContract.h"
#include "NativeGenerationRuntime.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <mutex>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <torch/torch.h>

#include "Backend/Audio/AudioFile.h"
#include "Backend/Audio/WavIO.h"
#include "Backend/Model/BinauralRenderer.h"
#include "Backend/Model/EarVaeConfig.h"
#include "Backend/Model/EarVaeModelManager.h"
#include "Backend/Model/HrtfBank.h"
#include "Backend/Model/SpatialDiTConfig.h"
#include "Backend/Model/SpatialDiTModelManager.h"
#include "Backend/Model/Stereo2SpatialPipeline.h"
#include "Backend/Model/TorchDevice.h"
#include "Backend/Platform/Windows/WasapiAudio.h"

#ifndef S2S_DEFAULT_HRTF_BANK_DIR
#define S2S_DEFAULT_HRTF_BANK_DIR ""
#endif

namespace
{
namespace fs = std::filesystem;
constexpr uint16_t kSpatialLayoutChannelCount = 12;

struct PreparedGenerationRequest
{
    Stereo2Spatial::NativeGenerationResult inspection;
    s2s::audio::AudioFileData inputAudio;
    s2s::model::SpatialBundleRuntimeConfig spatialConfig;
    s2s::model::ModelComputePolicy runtimeComputePolicy;
};

struct SharedGenerationRuntime
{
    std::mutex mutex;
    s2s::model::EarVaeModelManager earManager;
    s2s::model::SpatialDiTModelManager spatialManager;
    std::filesystem::path canonicalBundlePath;
    std::string devicePreference = "auto";
};

SharedGenerationRuntime& GenerationRuntimeCache()
{
    static SharedGenerationRuntime runtime;
    return runtime;
}

void EmitProgress(
    Stereo2Spatial::NativeGenerationProgressCallback const& progressCallback,
    std::string headline,
    std::string detail,
    std::string phase,
    std::string severity = "info")
{
    if (!progressCallback)
    {
        return;
    }

    progressCallback({
        .headline = std::move(headline),
        .detail = std::move(detail),
        .phase = std::move(phase),
        .severity = std::move(severity),
    });
}

std::string LowercaseAscii(std::string value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char const character)
        {
            return static_cast<char>(std::tolower(character));
        });
    return value;
}

bool IsGenerationResourceExhaustionMessage(std::string_view const message)
{
    auto const lowercase = LowercaseAscii(std::string(message));
    return lowercase.find("out of memory") != std::string::npos ||
           lowercase.find("not enough memory") != std::string::npos ||
           lowercase.find("bad_alloc") != std::string::npos ||
           lowercase.find("defaultcpuallocator") != std::string::npos;
}

[[noreturn]] void ThrowGenerationResourceExhaustion()
{
    throw std::runtime_error(
        "Generation exhausted available memory while processing this track. "
        "Stereo2Spatial no longer enforces a fixed duration cap, but this machine "
        "could not hold the tensors required for this job.");
}

void ThrowIfGenerationCancelled(
    Stereo2Spatial::NativeGenerationCancellationCallback const& cancellationCallback,
    std::string_view detail = "Generation was cancelled before completion.")
{
    if (cancellationCallback && cancellationCallback())
    {
        throw Stereo2Spatial::GenerationCancelledException(std::string(detail));
    }
}

std::string FormatSecondsOneDecimal(double value)
{
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << value;
    return stream.str();
}

fs::path CanonicalExistingPath(fs::path const& path, char const* description)
{
    if (path.empty())
    {
        throw std::runtime_error(std::string(description) + " path must not be empty");
    }
    if (!fs::exists(path))
    {
        throw std::runtime_error(std::string(description) + " path does not exist: " + path.string());
    }
    return fs::weakly_canonical(path);
}

s2s::audio::AudioFileLoadOptions BuildGenerationAudioLoadOptions(
    int64_t expectedSampleRate,
    uint16_t maxChannels)
{
    return {
        .targetSampleRate = static_cast<uint32_t>(expectedSampleRate),
        .maxChannels = maxChannels,
    };
}

s2s::audio::AudioFileData LoadInputAudio(
    fs::path const& inputAudioPath,
    int64_t expectedSampleRate)
{
    auto const canonicalInputPath = CanonicalExistingPath(inputAudioPath, "Input audio");
    auto const audioData = s2s::audio::ReadAudioFile(
        canonicalInputPath,
        BuildGenerationAudioLoadOptions(expectedSampleRate, 2));

    if (audioData.sampleRate != expectedSampleRate)
    {
        throw std::runtime_error(
            "Decoded input sample rate " +
            std::to_string(audioData.sampleRate) +
            " did not match runtime sample rate " +
            std::to_string(expectedSampleRate));
    }
    if (audioData.channelCount != 1 && audioData.channelCount != 2)
    {
        throw std::runtime_error("Input audio must contain exactly 1 or 2 channels after decode");
    }
    if (audioData.frameCount == 0)
    {
        throw std::runtime_error("Input audio must contain at least one audio frame");
    }

    return audioData;
}

s2s::audio::AudioFileData LoadSpatialArtifactAudio(
    fs::path const& spatialArtifactPath,
    int64_t expectedSampleRate)
{
    auto const canonicalSpatialPath = CanonicalExistingPath(spatialArtifactPath, "Spatial artifact");
    auto const audioData = s2s::audio::ReadAudioFile(
        canonicalSpatialPath,
        BuildGenerationAudioLoadOptions(
            expectedSampleRate,
            kSpatialLayoutChannelCount));

    if (audioData.sampleRate != expectedSampleRate)
    {
        throw std::runtime_error(
            "Decoded spatial artifact sample rate " +
            std::to_string(audioData.sampleRate) +
            " did not match runtime sample rate " +
            std::to_string(expectedSampleRate));
    }
    if (audioData.channelCount != 12)
    {
        throw std::runtime_error("Spatial artifact must contain exactly 12 channels for the 7.1.4 layout.");
    }
    if (audioData.frameCount == 0)
    {
        throw std::runtime_error("Spatial artifact must contain at least one audio frame.");
    }

    return audioData;
}

torch::Tensor MakeAudioBatchTensor(s2s::audio::AudioFileData const& audioData)
{
    if (audioData.channelCount == 0 || audioData.frameCount == 0)
    {
        throw std::runtime_error("Input audio did not contain any frames");
    }
    if (audioData.channelCount != 1 && audioData.channelCount != 2)
    {
        throw std::runtime_error("Input audio must contain 1 or 2 channels");
    }
    if (audioData.interleavedSamples.size() !=
        audioData.frameCount * static_cast<std::size_t>(audioData.channelCount))
    {
        throw std::runtime_error("Input audio sample count did not match its channel/frame header");
    }

    std::vector<float> planar(audioData.interleavedSamples.size(), 0.0f);
    for (std::size_t frameIndex = 0; frameIndex < audioData.frameCount; ++frameIndex)
    {
        for (uint16_t channelIndex = 0; channelIndex < audioData.channelCount; ++channelIndex)
        {
            planar[static_cast<std::size_t>(channelIndex) * audioData.frameCount +
                   frameIndex] =
                audioData.interleavedSamples[frameIndex * audioData.channelCount +
                                             channelIndex];
        }
    }

    auto audio = torch::from_blob(
        planar.data(),
        {
            static_cast<int64_t>(audioData.channelCount),
            static_cast<int64_t>(audioData.frameCount),
        },
        torch::TensorOptions().dtype(torch::kFloat32));
    return audio.clone().unsqueeze(0).contiguous();
}

std::vector<float> InterleaveChannels(torch::Tensor const& audio)
{
    if (audio.dim() != 2 || !audio.device().is_cpu() || !audio.is_contiguous() || audio.scalar_type() != torch::kFloat32)
    {
        throw std::runtime_error("Audio tensor must be a contiguous CPU float32 tensor shaped [C,T]");
    }

    auto const channelCount = audio.size(0);
    auto const frameCount = audio.size(1);
    auto const* source = audio.data_ptr<float>();
    auto const channelStride = audio.stride(0);
    auto const frameStride = audio.stride(1);

    std::vector<float> interleaved(
        static_cast<std::size_t>(channelCount) * static_cast<std::size_t>(frameCount));
    for (int64_t frame = 0; frame < frameCount; ++frame)
    {
        for (int64_t channel = 0; channel < channelCount; ++channel)
        {
            interleaved[static_cast<std::size_t>(frame) * static_cast<std::size_t>(channelCount) +
                        static_cast<std::size_t>(channel)] =
                source[channel * channelStride + frame * frameStride];
        }
    }

    return interleaved;
}

std::vector<float> InterleaveCpuAudio(torch::Tensor const& audio)
{
    return InterleaveChannels(audio.to(torch::kCPU, torch::kFloat32).contiguous());
}

torch::Tensor MakeCpuAudioTensor(s2s::audio::AudioFileData const& audioData)
{
    auto audio = torch::from_blob(
        const_cast<float*>(audioData.interleavedSamples.data()),
        {
            static_cast<int64_t>(audioData.frameCount),
            static_cast<int64_t>(audioData.channelCount),
        },
        torch::TensorOptions().dtype(torch::kFloat32));
    return audio.transpose(0, 1).contiguous().clone();
}

void AppendWarning(
    Stereo2Spatial::NativeGenerationResult& result,
    std::string warning)
{
    if (!warning.empty())
    {
        result.warnings.push_back(std::move(warning));
    }
}

void EmitInferenceProgress(
    Stereo2Spatial::NativeGenerationProgressCallback const& progressCallback,
    s2s::model::Stereo2SpatialPipelineProgress const& progress)
{
    if (progress.stage == "encode_start")
    {
        EmitProgress(
            progressCallback,
            "Running Inference",
            "Encoding conditioning audio with EAR-VAE before spatial generation.",
            "infer");
        return;
    }

    if (progress.stage == "sample_start")
    {
        EmitProgress(
            progressCallback,
            "Running Inference",
            "Sampling spatial latents across " +
                std::to_string(progress.totalChunkCount) +
                " chunk(s) using the trained 10s window and 2s overlap.",
            "infer");
        return;
    }

    if (progress.stage == "sample_chunk")
    {
        auto const startSeconds =
            static_cast<double>(progress.segmentStartFrame) /
            static_cast<double>(s2s::model::kDefaultInferenceLatentFps);
        auto const endSeconds =
            static_cast<double>(progress.segmentStartFrame + progress.segmentLengthFrames) /
            static_cast<double>(s2s::model::kDefaultInferenceLatentFps);

        EmitProgress(
            progressCallback,
            "Running Inference",
            "Sampling chunk " +
                std::to_string(progress.currentChunkIndex) +
                "/" +
                std::to_string(progress.totalChunkCount) +
                " (" +
                FormatSecondsOneDecimal(startSeconds) +
                "s to " +
                FormatSecondsOneDecimal(endSeconds) +
                "s).",
            "infer");
        return;
    }

    if (progress.stage == "decode_start")
    {
        EmitProgress(
            progressCallback,
            "Running Inference",
            "Decoding generated spatial latents back to 12-channel waveform audio.",
            "infer");
    }
}

void DeleteSpatialArtifactIfRequested(
    fs::path const& spatialArtifactPath,
    bool deleteSpatialArtifactAfterBinaural,
    Stereo2Spatial::NativeGenerationResult& result)
{
    if (!deleteSpatialArtifactAfterBinaural)
    {
        return;
    }

    if (spatialArtifactPath.empty() || !fs::exists(spatialArtifactPath))
    {
        return;
    }

    std::error_code error;
    fs::remove(spatialArtifactPath, error);
    if (error)
    {
        AppendWarning(
            result,
            "The 7.1.4 file could not be deleted after binaural generation: " + error.message());
        return;
    }

    result.spatialArtifactPath.clear();
}

Stereo2Spatial::NativeGenerationModelResidency MakeModelResidency(
    s2s::model::EarVaeActiveModelInfo const& earInfo,
    s2s::model::SpatialDiTActiveModelInfo const& spatialInfo,
    bool const requiresVae)
{
    Stereo2Spatial::NativeGenerationModelResidency residency;
    residency.loaded = spatialInfo.loaded && (!requiresVae || earInfo.loaded);
    if (!residency.loaded)
    {
        return residency;
    }

    residency.canonicalBundlePath =
        !spatialInfo.bundleRoot.empty() ? spatialInfo.bundleRoot : earInfo.bundleRoot;
    residency.canonicalDevice =
        !spatialInfo.canonicalDevice.empty() ? spatialInfo.canonicalDevice : earInfo.canonicalDevice;
    residency.spatialComputeDType = spatialInfo.computeDType;
    residency.earVaeComputeDType = earInfo.computeDType;
    return residency;
}

Stereo2Spatial::NativeGenerationModelResidency ActiveModelResidencyLocked(
    SharedGenerationRuntime const& runtime)
{
    auto const spatialInfo = runtime.spatialManager.ActiveModelInfo();
    bool requiresVae = false;
    if (spatialInfo.loaded)
    {
        requiresVae = runtime.spatialManager.ActiveRuntimeConfig().requiresVae;
    }
    return MakeModelResidency(
        runtime.earManager.ActiveModelInfo(),
        spatialInfo,
        requiresVae);
}

Stereo2Spatial::NativeGenerationModelResidency EnsureRuntimeModelsLoadedLocked(
    SharedGenerationRuntime& runtime,
    fs::path const& bundlePath,
    std::string const& devicePreference)
{
    try
    {
        auto const spatialLoadResult = runtime.spatialManager.LoadModel(
            bundlePath,
            devicePreference,
            true,
            s2s::model::ModelComputeProfile::kParity);
        s2s::model::EarVaeActiveModelInfo earInfo;
        if (spatialLoadResult.runtimeConfig.requiresVae)
        {
            earInfo = runtime.earManager.LoadModel(
                                            bundlePath,
                                            devicePreference,
                                            true,
                                            s2s::model::ModelComputeProfile::kParity)
                          .info;
        }
        else
        {
            runtime.earManager.UnloadActiveModel();
        }

        runtime.canonicalBundlePath = spatialLoadResult.info.bundleRoot;
        runtime.devicePreference = devicePreference;

        return MakeModelResidency(
            earInfo,
            spatialLoadResult.info,
            spatialLoadResult.runtimeConfig.requiresVae);
    }
    catch (...)
    {
        runtime.earManager.UnloadActiveModel();
        runtime.spatialManager.UnloadActiveModel();
        runtime.canonicalBundlePath.clear();
        runtime.devicePreference = "auto";
        throw;
    }
}

void WriteBinauralArtifact(
    torch::Tensor const& decodedCpu,
    int64_t sampleRate,
    fs::path const& outputRoot,
    fs::path const& hrtfAssetPath,
    bool writeBinauralArtifact,
    bool deleteSpatialArtifactAfterBinaural,
    Stereo2Spatial::NativeGenerationCancellationCallback const& cancellationCallback,
    Stereo2Spatial::NativeGenerationResult& result)
{
    if (!writeBinauralArtifact)
    {
        result.binauralArtifactSkipped = true;
        if (deleteSpatialArtifactAfterBinaural)
        {
            AppendWarning(
                result,
                "Auto-delete for the 7.1.4 file was ignored because binaural output was disabled for this job.");
        }
        return;
    }

    auto hrtfBankRoot = hrtfAssetPath;
    if (!hrtfBankRoot.empty())
    {
        hrtfBankRoot = CanonicalExistingPath(hrtfBankRoot, "HRTF asset");
    }
    else
    {
        hrtfBankRoot = fs::path(S2S_DEFAULT_HRTF_BANK_DIR);
    }

    if (hrtfBankRoot.empty())
    {
        AppendWarning(
            result,
            "Binaural file generation was skipped because no HRTF was selected.");
        result.binauralArtifactSkipped = true;
        return;
    }

    ThrowIfGenerationCancelled(
        cancellationCallback,
        "Generation was cancelled before binaural rendering started.");
    auto const hrtfBank = s2s::model::LoadHrtfBankAsset(hrtfBankRoot);
    ThrowIfGenerationCancelled(
        cancellationCallback,
        "Generation was cancelled before binaural output was written.");
    auto const binauralOutput = s2s::model::RenderBinaural(decodedCpu, hrtfBank);
    auto const binauralOutputPath = outputRoot / "binaural.wav";
    s2s::audio::WriteWavFilePcm16(
        binauralOutputPath,
        static_cast<uint32_t>(sampleRate),
        2,
        InterleaveCpuAudio(binauralOutput));

    result.binauralArtifactPath = fs::weakly_canonical(binauralOutputPath);
    result.binauralArtifactSkipped = false;
    DeleteSpatialArtifactIfRequested(result.spatialArtifactPath, deleteSpatialArtifactAfterBinaural, result);
}

void WriteOutputArtifacts(
    torch::Tensor const& decodedAudio,
    int64_t sampleRate,
    s2s::model::SpatialOutputMode outputMode,
    fs::path const& outputRoot,
    fs::path const& hrtfAssetPath,
    bool writeBinauralArtifact,
    bool deleteSpatialArtifactAfterBinaural,
    Stereo2Spatial::NativeGenerationCancellationCallback const& cancellationCallback,
    Stereo2Spatial::NativeGenerationResult& result)
{
    std::error_code error;
    fs::create_directories(outputRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to create output root: " + outputRoot.string());
    }

    ThrowIfGenerationCancelled(
        cancellationCallback,
        "Generation was cancelled before the output files were saved.");
    auto const decodedCpu = decodedAudio.to(torch::kCPU, torch::kFloat32).contiguous();
    result.outputChannelCount = decodedCpu.size(0);
    result.outputFrameCount = decodedCpu.size(1);
    result.outputDurationSeconds =
        sampleRate == 0
            ? 0.0
            : static_cast<double>(decodedCpu.size(1)) / static_cast<double>(sampleRate);

    if (outputMode == s2s::model::SpatialOutputMode::DirectBinaural)
    {
        if (decodedCpu.size(0) != 2)
        {
            throw std::runtime_error(
                "A direct-binaural model must produce exactly two output channels.");
        }
        auto const binauralOutputPath = outputRoot / "binaural.wav";
        s2s::audio::WriteWavFilePcm16(
            binauralOutputPath,
            static_cast<uint32_t>(sampleRate),
            2,
            InterleaveCpuAudio(decodedCpu));
        result.spatialArtifactPath.clear();
        result.binauralArtifactPath = fs::weakly_canonical(binauralOutputPath);
        result.binauralArtifactSkipped = false;
        return;
    }

    if (decodedCpu.size(0) != kSpatialLayoutChannelCount)
    {
        throw std::runtime_error(
            "The Windows app currently requires speaker-layout models to produce 7.1.4 (12 channels).");
    }
    auto const spatialOutputPath = outputRoot / "spatial_714.wav";
    s2s::audio::WriteWavFilePcm16Extensible(
        spatialOutputPath,
        static_cast<uint32_t>(sampleRate),
        static_cast<uint16_t>(decodedCpu.size(0)),
        s2s::windows_audio::WaveExtensibleChannelMask(s2s::windows_audio::BedLayout::k7_1_4),
        InterleaveCpuAudio(decodedCpu));

    result.spatialArtifactPath = fs::weakly_canonical(spatialOutputPath);
    WriteBinauralArtifact(
        decodedCpu,
        sampleRate,
        outputRoot,
        hrtfAssetPath,
        writeBinauralArtifact,
        deleteSpatialArtifactAfterBinaural,
        cancellationCallback,
        result);
}

void ReuseExistingSpatialArtifact(
    fs::path const& spatialArtifactPath,
    int64_t sampleRate,
    fs::path const& outputRoot,
    fs::path const& hrtfAssetPath,
    bool writeBinauralArtifact,
    bool deleteSpatialArtifactAfterBinaural,
    Stereo2Spatial::NativeGenerationCancellationCallback const& cancellationCallback,
    Stereo2Spatial::NativeGenerationResult& result)
{
    ThrowIfGenerationCancelled(
        cancellationCallback,
        "Generation was cancelled before the existing 7.1.4 file could be reused.");
    auto const spatialAudio = LoadSpatialArtifactAudio(spatialArtifactPath, sampleRate);
    auto const canonicalSpatialPath = spatialAudio.canonicalPath;
    auto const decodedCpu = MakeCpuAudioTensor(spatialAudio);

    result.spatialArtifactPath = canonicalSpatialPath;
    result.outputChannelCount = decodedCpu.size(0);
    result.outputFrameCount = decodedCpu.size(1);
    result.outputDurationSeconds =
        sampleRate == 0
            ? 0.0
            : static_cast<double>(decodedCpu.size(1)) / static_cast<double>(sampleRate);
    result.spatialArtifactReused = true;

    auto const existingBinauralPath = outputRoot / "binaural.wav";
    if (!writeBinauralArtifact)
    {
        result.noOp = true;
        result.binauralArtifactSkipped = true;
        return;
    }

    if (fs::exists(existingBinauralPath))
    {
        result.binauralArtifactPath = fs::weakly_canonical(existingBinauralPath);
        result.binauralArtifactSkipped = false;
        result.noOp = true;
        return;
    }

    WriteBinauralArtifact(
        decodedCpu,
        sampleRate,
        outputRoot,
        hrtfAssetPath,
        writeBinauralArtifact,
        deleteSpatialArtifactAfterBinaural,
        cancellationCallback,
        result);

    if (result.binauralArtifactSkipped)
    {
        result.noOp = true;
    }
}

void ReuseExistingDirectBinauralArtifact(
    fs::path const& binauralArtifactPath,
    int64_t const sampleRate,
    Stereo2Spatial::NativeGenerationCancellationCallback const& cancellationCallback,
    Stereo2Spatial::NativeGenerationResult& result)
{
    ThrowIfGenerationCancelled(
        cancellationCallback,
        "Generation was cancelled before the existing direct-binaural file could be reused.");
    auto const audio = LoadInputAudio(binauralArtifactPath, sampleRate);
    if (audio.channelCount != 2)
    {
        throw std::runtime_error(
            "The existing direct-binaural artifact must contain exactly two channels.");
    }
    result.spatialArtifactPath.clear();
    result.binauralArtifactPath = fs::weakly_canonical(binauralArtifactPath);
    result.binauralArtifactSkipped = false;
    result.outputChannelCount = audio.channelCount;
    result.outputFrameCount = static_cast<int64_t>(audio.frameCount);
    result.outputDurationSeconds = sampleRate == 0
                                       ? 0.0
                                       : static_cast<double>(audio.frameCount) /
                                             static_cast<double>(sampleRate);
    result.noOp = true;
}

PreparedGenerationRequest PrepareGenerationRequest(
    Stereo2Spatial::NativeGenerationRequest const& request,
    Stereo2Spatial::ResolvedNativeGenerationRequestPaths const& resolvedPaths,
    Stereo2Spatial::NativeGenerationProgressCallback const& progressCallback)
{
    EmitProgress(
        progressCallback,
        "Validating Bundle",
        "Checking the exported bundle and runtime config before model execution.",
        "validate");

    PreparedGenerationRequest prepared;
    prepared.inspection.canonicalBundlePath = resolvedPaths.canonicalBundlePath;
    prepared.inspection.canonicalOutputRoot = resolvedPaths.canonicalOutputRoot;

    prepared.spatialConfig =
        s2s::model::LoadSpatialBundleRuntimeConfig(prepared.inspection.canonicalBundlePath.string());
    Stereo2Spatial::ValidateNativeGenerationMixStyle(
        request,
        prepared.spatialConfig.model.mixStyleDim);
    prepared.runtimeComputePolicy =
        s2s::model::ResolveModelComputePolicy(
            request.devicePreference,
            s2s::model::ModelComputeProfile::kParity);

    prepared.inspection.canonicalDevice = prepared.runtimeComputePolicy.canonicalDevice;
    prepared.inspection.spatialComputeDType =
        s2s::model::TorchDTypeName(prepared.runtimeComputePolicy.spatialDiTDType);
    prepared.inspection.earVaeComputeDType =
        s2s::model::TorchDTypeName(prepared.runtimeComputePolicy.earVaeDType);
    prepared.inspection.cudaBFloat16Supported =
        prepared.runtimeComputePolicy.cudaBFloat16Supported;
    prepared.inspection.sampleRate = prepared.spatialConfig.sampleRate;

    EmitProgress(
        progressCallback,
        "Validating Input Audio",
        "Inspecting and decoding the selected source track before model execution.",
        "validate");

    prepared.inspection.canonicalInputAudioPath =
        resolvedPaths.canonicalInputAudioPath;
    prepared.inputAudio = LoadInputAudio(
        prepared.inspection.canonicalInputAudioPath,
        prepared.spatialConfig.sampleRate);
    prepared.inspection.inputChannelCount = prepared.inputAudio.channelCount;
    prepared.inspection.inputFrameCount =
        static_cast<int64_t>(prepared.inputAudio.frameCount);
    prepared.inspection.inputDurationSeconds =
        prepared.inputAudio.sampleRate == 0
            ? 0.0
            : static_cast<double>(prepared.inputAudio.frameCount) /
                  static_cast<double>(prepared.inputAudio.sampleRate);

    if (prepared.spatialConfig.requiresVae)
    {
        auto const earConfig = s2s::model::LoadEarVaeRuntimeConfig(
            prepared.inspection.canonicalBundlePath.string());
        if (earConfig.vaeWeightsPath.empty() || earConfig.vaeConfigPath.empty())
        {
            throw std::runtime_error("Bundle EAR-VAE runtime config is incomplete.");
        }
    }

    return prepared;
}

fs::path ResolveExistingSpatialArtifactPath(
    Stereo2Spatial::ResolvedNativeGenerationRequestPaths const& resolvedPaths,
    Stereo2Spatial::NativeGenerationResult const& inspection)
{
    if (!resolvedPaths.canonicalExistingSpatialArtifactPath.empty())
    {
        return resolvedPaths.canonicalExistingSpatialArtifactPath;
    }

    return inspection.canonicalOutputRoot / "spatial_714.wav";
}
} // namespace

namespace Stereo2Spatial
{
NativeGenerationModelResidency GetNativeGenerationModelResidency()
{
    auto& runtime = GenerationRuntimeCache();
    std::lock_guard<std::mutex> const lock(runtime.mutex);
    return ActiveModelResidencyLocked(runtime);
}

NativeGenerationModelResidency LoadNativeGenerationModel(
    std::filesystem::path const& bundlePath,
    std::string const& devicePreference)
{
    auto const canonicalBundlePath = CanonicalExistingPath(bundlePath, "Bundle");
    auto& runtime = GenerationRuntimeCache();
    std::lock_guard<std::mutex> const lock(runtime.mutex);
    auto const residency = EnsureRuntimeModelsLoadedLocked(runtime, canonicalBundlePath, devicePreference);
    ::Stereo2Spatial::LogDiagnosticsInfo(
        L"native_generation.model_loaded",
        L"Native generation runtime models loaded.",
        L"bundle=" + canonicalBundlePath.native() +
            L"; device=" + winrt::to_hstring(residency.canonicalDevice).c_str());
    return residency;
}

void UnloadNativeGenerationModel()
{
    auto& runtime = GenerationRuntimeCache();
    std::lock_guard<std::mutex> const lock(runtime.mutex);
    auto const earInfo = runtime.earManager.ActiveModelInfo();
    auto const spatialInfo = runtime.spatialManager.ActiveModelInfo();
    auto const bundlePath = runtime.canonicalBundlePath;
    runtime.earManager.UnloadActiveModel();
    runtime.spatialManager.UnloadActiveModel();
    runtime.canonicalBundlePath.clear();
    runtime.devicePreference = "auto";

    std::optional<std::string> releasedDevice;
    if (earInfo.loaded && !earInfo.canonicalDevice.empty())
    {
        s2s::model::EmptyDeviceCache(s2s::model::BuildTorchDevice(earInfo.canonicalDevice));
        releasedDevice = earInfo.canonicalDevice;
    }
    if (spatialInfo.loaded &&
        !spatialInfo.canonicalDevice.empty() &&
        (!releasedDevice.has_value() || *releasedDevice != spatialInfo.canonicalDevice))
    {
        s2s::model::EmptyDeviceCache(s2s::model::BuildTorchDevice(spatialInfo.canonicalDevice));
    }

    ::Stereo2Spatial::LogDiagnosticsInfo(
        L"native_generation.model_unloaded",
        L"Native generation runtime models unloaded.",
        L"bundle=" + bundlePath.native());
}

NativeGenerationResult RunNativeGeneration(
    NativeGenerationRequest const& request,
    NativeGenerationProgressCallback const& progressCallback,
    NativeGenerationCancellationCallback const& cancellationCallback)
{
    try
    {
        EmitProgress(
            progressCallback,
            "Runtime Booted",
            "Generation started successfully.",
            "boot");

        ThrowIfGenerationCancelled(cancellationCallback);
        auto const resolvedPaths =
            ResolveNativeGenerationRequestPaths(request);
        auto prepared =
            PrepareGenerationRequest(request, resolvedPaths, progressCallback);
        NativeGenerationResult result = prepared.inspection;

        if (prepared.spatialConfig.outputMode == s2s::model::SpatialOutputMode::DirectBinaural)
        {
            auto const directBinauralPath = prepared.inspection.canonicalOutputRoot / "binaural.wav";
            if (!request.regenerateSpatialArtifact && fs::exists(directBinauralPath))
            {
                EmitProgress(
                    progressCallback,
                    "Reusing Existing Binaural",
                    "The direct-binaural output already exists for this track.",
                    "report");
                ReuseExistingDirectBinauralArtifact(
                    directBinauralPath,
                    prepared.spatialConfig.sampleRate,
                    cancellationCallback,
                    result);
                EmitProgress(
                    progressCallback,
                    "Runtime Succeeded",
                    "The requested direct-binaural file already existed, so nothing else was needed.",
                    "complete");
                return result;
            }
        }
        else
        {
            auto const existingSpatialArtifactPath =
                ResolveExistingSpatialArtifactPath(resolvedPaths, prepared.inspection);
            if (!request.regenerateSpatialArtifact &&
                !existingSpatialArtifactPath.empty() &&
                fs::exists(existingSpatialArtifactPath))
            {
                EmitProgress(
                    progressCallback,
                    "Reusing Existing Spatial",
                    "Skipping 7.1.4 generation because a file already exists for this track.",
                    "report");

                ReuseExistingSpatialArtifact(
                    existingSpatialArtifactPath,
                    prepared.spatialConfig.sampleRate,
                    prepared.inspection.canonicalOutputRoot,
                    request.hrtfAssetPath,
                    request.writeBinauralArtifact,
                    request.deleteSpatialArtifactAfterBinaural,
                    cancellationCallback,
                    result);

                EmitProgress(
                    progressCallback,
                    "Runtime Succeeded",
                    result.noOp
                        ? "The requested output files already existed, so nothing else was needed."
                        : "Reused the existing 7.1.4 file and finished the remaining binaural work.",
                    "complete");

                return result;
            }
        }

        EmitProgress(
            progressCallback,
            "Loading Models",
            "Loading the selected model.",
            "load");

        ThrowIfGenerationCancelled(cancellationCallback);
        torch::manual_seed(request.seed);
        auto& runtime = GenerationRuntimeCache();
        std::unique_lock<std::mutex> runtimeLock(runtime.mutex);
        auto const modelResidency = EnsureRuntimeModelsLoadedLocked(
            runtime,
            prepared.inspection.canonicalBundlePath,
            request.devicePreference);

        prepared.inspection.canonicalDevice = modelResidency.canonicalDevice;
        prepared.inspection.spatialComputeDType = modelResidency.spatialComputeDType;
        prepared.inspection.earVaeComputeDType = modelResidency.earVaeComputeDType;

        EmitProgress(
            progressCallback,
            "Compute Precision",
            "Preparing the selected model on " +
                modelResidency.canonicalDevice +
                ".",
            "load");

        ThrowIfGenerationCancelled(cancellationCallback);
        EmitProgress(
            progressCallback,
            "Running Inference",
            "Running generation on the selected track.",
            "infer");

        auto const inputAudio = MakeAudioBatchTensor(prepared.inputAudio);
        auto const inferenceOptions = ResolveNativeGenerationInferenceOptions(
            request,
            prepared.spatialConfig.inference.solver,
            prepared.spatialConfig.inference.solverSteps);
        s2s::model::Stereo2SpatialPipelineOptions pipelineOptions;
        pipelineOptions.solver = inferenceOptions.solver;
        pipelineOptions.solverSteps = inferenceOptions.solverSteps;
        pipelineOptions.solverRtol = prepared.spatialConfig.inference.solverRtol;
        pipelineOptions.solverAtol = prepared.spatialConfig.inference.solverAtol;
        pipelineOptions.samplingOrder = inferenceOptions.samplingOrder;
        if (request.mixStyle.has_value())
        {
            auto const mixStyleDevice =
                s2s::model::BuildTorchDevice(modelResidency.canonicalDevice);
            pipelineOptions.mixStyle = torch::tensor(
                                           *request.mixStyle,
                                           torch::TensorOptions()
                                               .dtype(torch::kFloat32)
                                               .device(mixStyleDevice))
                                           .reshape({1, prepared.spatialConfig.model.mixStyleDim});
        }
        pipelineOptions.chunkFrames = 0;
        pipelineOptions.overlapFrames = -1;
        pipelineOptions.seed = request.seed;
        pipelineOptions.progressCallback =
            [&](s2s::model::Stereo2SpatialPipelineProgress const& progress)
        {
            EmitInferenceProgress(progressCallback, progress);
        };
        pipelineOptions.cancellationCheckpoint =
            [&cancellationCallback]()
        {
            ThrowIfGenerationCancelled(
                cancellationCallback,
                "Generation was cancelled during inference.");
        };

        auto const outputs = s2s::model::RunStereo2SpatialPipeline(
            runtime.earManager,
            runtime.spatialManager,
            inputAudio,
            pipelineOptions);

        ThrowIfGenerationCancelled(cancellationCallback);
        EmitProgress(
            progressCallback,
            "Writing Artifacts",
            "Saving generated output files.",
            "report");

        WriteOutputArtifacts(
            outputs.decodedAudio,
            prepared.spatialConfig.sampleRate,
            prepared.spatialConfig.outputMode,
            prepared.inspection.canonicalOutputRoot,
            request.hrtfAssetPath,
            request.writeBinauralArtifact,
            request.deleteSpatialArtifactAfterBinaural,
            cancellationCallback,
            result);

        EmitProgress(
            progressCallback,
            "Runtime Succeeded",
            "Generation finished and saved the output files.",
            "complete");

        return result;
    }
    catch (std::bad_alloc const&)
    {
        ThrowGenerationResourceExhaustion();
    }
    catch (c10::Error const& error)
    {
        if (IsGenerationResourceExhaustionMessage(error.what()))
        {
            ThrowGenerationResourceExhaustion();
        }
        throw;
    }
}
} // namespace Stereo2Spatial
