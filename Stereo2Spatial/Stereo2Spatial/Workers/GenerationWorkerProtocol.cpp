#include "pch.h"

#include "GenerationWorkerProtocol.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <stdexcept>

#include <winrt/base.h>

namespace
{
std::string WideToUtf8(std::wstring_view value)
{
    return winrt::to_string(winrt::hstring(value));
}

std::wstring Utf8ToWide(std::string_view value)
{
    auto const wide = winrt::to_hstring(value);
    return std::wstring(wide.c_str(), wide.size());
}

std::string JsonStringValue(
    nlohmann::json const& payload,
    char const* key)
{
    auto const entry = payload.find(key);
    if (entry == payload.end() || !entry->is_string())
    {
        return {};
    }

    return entry->get<std::string>();
}

bool TryWriteExact(
    HANDLE const handle,
    void const* buffer,
    DWORD byteCount)
{
    auto const* bytes = static_cast<uint8_t const*>(buffer);
    DWORD totalWritten = 0;
    while (totalWritten < byteCount)
    {
        DWORD bytesWritten = 0;
        if (!::WriteFile(
                handle,
                bytes + totalWritten,
                byteCount - totalWritten,
                &bytesWritten,
                nullptr))
        {
            return false;
        }

        if (bytesWritten == 0)
        {
            return false;
        }

        totalWritten += bytesWritten;
    }

    return true;
}

std::optional<std::chrono::steady_clock::time_point> BuildReadDeadline(
    Stereo2Spatial::GenerationWorkerReadOptions const& options)
{
    if (options.idleTimeout == std::chrono::milliseconds::max())
    {
        return std::nullopt;
    }

    return std::chrono::steady_clock::now() + options.idleTimeout;
}

DWORD RemainingWaitTimeoutMilliseconds(
    std::optional<std::chrono::steady_clock::time_point> const& deadline)
{
    if (!deadline.has_value())
    {
        return INFINITE;
    }

    auto const remaining =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            *deadline - std::chrono::steady_clock::now());
    if (remaining <= std::chrono::milliseconds::zero())
    {
        return 0;
    }

    auto const remainingCount = remaining.count();
    auto const maxWaitCount = static_cast<int64_t>(MAXDWORD - 1);
    return static_cast<DWORD>(remainingCount > maxWaitCount ? maxWaitCount : remainingCount);
}

constexpr auto kReadPollInterval = std::chrono::milliseconds(25);

enum class ReadExactStatus
{
    Progress,
    WouldBlock,
    BrokenPipe,
    Error,
};

struct ReadExactOutcome
{
    ReadExactStatus status = ReadExactStatus::Progress;
    DWORD error = ERROR_SUCCESS;
    DWORD bytesRead = 0;
};

ReadExactOutcome TryReadAvailableBytes(
    HANDLE const handle,
    uint8_t* const bytes,
    DWORD const byteCount)
{
    DWORD bytesAvailable = 0;
    if (!::PeekNamedPipe(
            handle,
            nullptr,
            0,
            nullptr,
            &bytesAvailable,
            nullptr))
    {
        auto const error = ::GetLastError();
        if (error == ERROR_BROKEN_PIPE || error == ERROR_PIPE_NOT_CONNECTED)
        {
            return ReadExactOutcome{.status = ReadExactStatus::BrokenPipe};
        }

        return ReadExactOutcome{
            .status = ReadExactStatus::Error,
            .error = error,
        };
    }

    if (bytesAvailable == 0)
    {
        return ReadExactOutcome{.status = ReadExactStatus::WouldBlock};
    }

    DWORD bytesRead = 0;
    auto const bytesToRead = std::min(byteCount, bytesAvailable);
    if (!::ReadFile(
            handle,
            bytes,
            bytesToRead,
            &bytesRead,
            nullptr))
    {
        auto const error = ::GetLastError();
        if (error == ERROR_BROKEN_PIPE)
        {
            return ReadExactOutcome{.status = ReadExactStatus::BrokenPipe};
        }

        return ReadExactOutcome{
            .status = ReadExactStatus::Error,
            .error = error,
        };
    }

    if (bytesRead == 0)
    {
        return ReadExactOutcome{.status = ReadExactStatus::BrokenPipe};
    }

    return ReadExactOutcome{
        .status = ReadExactStatus::Progress,
        .bytesRead = bytesRead,
    };
}

[[noreturn]] void ThrowReadTimeout(
    Stereo2Spatial::GenerationWorkerReadOptions const& options)
{
    if (!options.timeoutMessage.empty())
    {
        throw std::runtime_error(options.timeoutMessage);
    }

    throw std::runtime_error(
        "Reading from the generation worker timed out.");
}

void WaitForReadProgress(
    Stereo2Spatial::GenerationWorkerReadOptions const& options,
    std::optional<std::chrono::steady_clock::time_point> const& deadline)
{
    auto const remainingWait = RemainingWaitTimeoutMilliseconds(deadline);
    if (remainingWait == 0)
    {
        ThrowReadTimeout(options);
    }

    auto const pollWait = static_cast<DWORD>(std::min<int64_t>(
        remainingWait,
        kReadPollInterval.count()));

    if (options.processHandle != nullptr)
    {
        auto const waitResult = ::WaitForSingleObject(
            static_cast<HANDLE>(options.processHandle),
            pollWait);
        if (waitResult == WAIT_OBJECT_0 || waitResult == WAIT_TIMEOUT)
        {
            return;
        }

        throw std::runtime_error(
            "Waiting for the generation worker transport reader failed.");
    }

    ::Sleep(pollWait);
}

bool TryReadExact(
    HANDLE const handle,
    void* buffer,
    DWORD byteCount,
    Stereo2Spatial::GenerationWorkerReadOptions const& options)
{
    auto* bytes = static_cast<uint8_t*>(buffer);
    auto const deadline = BuildReadDeadline(options);
    DWORD totalRead = 0;
    while (totalRead < byteCount)
    {
        auto const outcome = TryReadAvailableBytes(
            handle,
            bytes + totalRead,
            byteCount - totalRead);
        switch (outcome.status)
        {
        case ReadExactStatus::Progress:
            totalRead += outcome.bytesRead;
            break;
        case ReadExactStatus::WouldBlock:
            WaitForReadProgress(options, deadline);
            break;
        case ReadExactStatus::BrokenPipe:
            return false;
        case ReadExactStatus::Error:
        default:
            throw std::runtime_error("Reading from the generation worker failed.");
        }
    }

    return true;
}
} // namespace

namespace Stereo2Spatial
{
std::string PathToUtf8(std::filesystem::path const& path)
{
    return WideToUtf8(path.native());
}

std::filesystem::path PathFromUtf8(std::string_view const path)
{
    return std::filesystem::path(Utf8ToWide(path));
}

nlohmann::json SerializeGenerationWorkerHello()
{
    return {
        {"message_type", "hello"},
        {"protocol_version", kGenerationWorkerProtocolVersion},
    };
}

nlohmann::json SerializeNativeGenerationRequestPayload(
    NativeGenerationRequest const& request)
{
    nlohmann::json payload = {
        {"bundle_path", PathToUtf8(request.bundlePath)},
        {"input_audio_path", PathToUtf8(request.inputAudioPath)},
        {"hrtf_asset_path", PathToUtf8(request.hrtfAssetPath)},
        {"existing_spatial_artifact_path", PathToUtf8(request.existingSpatialArtifactPath)},
        {"output_root", PathToUtf8(request.outputRoot)},
        {"device_preference", request.devicePreference},
        {"solver", request.solver},
        {"sampling_order", request.samplingOrder},
        {"mix_style_label", request.mixStyleLabel},
        {"regenerate_spatial_artifact", request.regenerateSpatialArtifact},
        {"write_binaural_artifact", request.writeBinauralArtifact},
        {"delete_spatial_artifact_after_binaural", request.deleteSpatialArtifactAfterBinaural},
        {"solver_steps", request.solverSteps},
        {"seed", request.seed},
    };
    payload["mix_style"] = request.mixStyle.has_value()
                               ? nlohmann::json(*request.mixStyle)
                               : nlohmann::json(nullptr);
    return payload;
}

NativeGenerationRequest DeserializeNativeGenerationRequestPayload(
    nlohmann::json const& payload)
{
    NativeGenerationRequest request;
    request.bundlePath = PathFromUtf8(JsonStringValue(payload, "bundle_path"));
    request.inputAudioPath = PathFromUtf8(JsonStringValue(payload, "input_audio_path"));
    request.hrtfAssetPath = PathFromUtf8(JsonStringValue(payload, "hrtf_asset_path"));
    request.existingSpatialArtifactPath = PathFromUtf8(
        JsonStringValue(payload, "existing_spatial_artifact_path"));
    request.outputRoot = PathFromUtf8(JsonStringValue(payload, "output_root"));
    request.devicePreference = JsonStringValue(payload, "device_preference");
    request.solver = JsonStringValue(payload, "solver");
    request.samplingOrder = payload.value("sampling_order", request.samplingOrder);
    request.mixStyleLabel = payload.value("mix_style_label", std::string{});
    if (auto const mixStyle = payload.find("mix_style");
        mixStyle != payload.end() && !mixStyle->is_null())
    {
        if (!mixStyle->is_array())
        {
            throw std::runtime_error("Generation worker mix_style must be an array or null.");
        }
        request.mixStyle = mixStyle->get<std::vector<float>>();
    }
    request.regenerateSpatialArtifact =
        payload.value("regenerate_spatial_artifact", false);
    request.writeBinauralArtifact =
        payload.value("write_binaural_artifact", true);
    request.deleteSpatialArtifactAfterBinaural =
        payload.value("delete_spatial_artifact_after_binaural", false);
    request.solverSteps = payload.value("solver_steps", request.solverSteps);
    request.seed = payload.value("seed", request.seed);
    return request;
}

nlohmann::json SerializeNativeGenerationProgressPayload(
    NativeGenerationProgress const& progress)
{
    return {
        {"headline", progress.headline},
        {"detail", progress.detail},
        {"phase", progress.phase},
        {"severity", progress.severity},
    };
}

NativeGenerationProgress DeserializeNativeGenerationProgressPayload(
    nlohmann::json const& payload)
{
    NativeGenerationProgress progress;
    progress.headline = JsonStringValue(payload, "headline");
    progress.detail = JsonStringValue(payload, "detail");
    progress.phase = JsonStringValue(payload, "phase");
    progress.severity = JsonStringValue(payload, "severity");
    return progress;
}

nlohmann::json SerializeNativeGenerationResultPayload(
    NativeGenerationResult const& result)
{
    return {
        {"canonical_bundle_path", PathToUtf8(result.canonicalBundlePath)},
        {"canonical_input_audio_path", PathToUtf8(result.canonicalInputAudioPath)},
        {"canonical_output_root", PathToUtf8(result.canonicalOutputRoot)},
        {"canonical_device", result.canonicalDevice},
        {"spatial_compute_dtype", result.spatialComputeDType},
        {"ear_vae_compute_dtype", result.earVaeComputeDType},
        {"cuda_bfloat16_supported", result.cudaBFloat16Supported},
        {"sample_rate", result.sampleRate},
        {"input_channel_count", result.inputChannelCount},
        {"input_frame_count", result.inputFrameCount},
        {"input_duration_seconds", result.inputDurationSeconds},
        {"output_channel_count", result.outputChannelCount},
        {"output_frame_count", result.outputFrameCount},
        {"output_duration_seconds", result.outputDurationSeconds},
        {"spatial_artifact_path", PathToUtf8(result.spatialArtifactPath)},
        {"binaural_artifact_path", PathToUtf8(result.binauralArtifactPath)},
        {"binaural_artifact_skipped", result.binauralArtifactSkipped},
        {"spatial_artifact_reused", result.spatialArtifactReused},
        {"no_op", result.noOp},
        {"warnings", result.warnings},
    };
}

NativeGenerationResult DeserializeNativeGenerationResultPayload(
    nlohmann::json const& payload)
{
    NativeGenerationResult result;
    result.canonicalBundlePath = PathFromUtf8(
        JsonStringValue(payload, "canonical_bundle_path"));
    result.canonicalInputAudioPath = PathFromUtf8(
        JsonStringValue(payload, "canonical_input_audio_path"));
    result.canonicalOutputRoot = PathFromUtf8(
        JsonStringValue(payload, "canonical_output_root"));
    result.canonicalDevice = JsonStringValue(payload, "canonical_device");
    result.spatialComputeDType = JsonStringValue(payload, "spatial_compute_dtype");
    result.earVaeComputeDType = JsonStringValue(payload, "ear_vae_compute_dtype");
    result.cudaBFloat16Supported = payload.value("cuda_bfloat16_supported", false);
    result.sampleRate = payload.value("sample_rate", static_cast<int64_t>(0));
    result.inputChannelCount = payload.value("input_channel_count", static_cast<int64_t>(0));
    result.inputFrameCount = payload.value("input_frame_count", static_cast<int64_t>(0));
    result.inputDurationSeconds = payload.value("input_duration_seconds", 0.0);
    result.outputChannelCount = payload.value("output_channel_count", static_cast<int64_t>(0));
    result.outputFrameCount = payload.value("output_frame_count", static_cast<int64_t>(0));
    result.outputDurationSeconds = payload.value("output_duration_seconds", 0.0);
    result.spatialArtifactPath = PathFromUtf8(
        JsonStringValue(payload, "spatial_artifact_path"));
    result.binauralArtifactPath = PathFromUtf8(
        JsonStringValue(payload, "binaural_artifact_path"));
    result.binauralArtifactSkipped = payload.value("binaural_artifact_skipped", true);
    result.spatialArtifactReused = payload.value("spatial_artifact_reused", false);
    result.noOp = payload.value("no_op", false);
    if (auto const warnings = payload.find("warnings");
        warnings != payload.end() && warnings->is_array())
    {
        result.warnings = warnings->get<std::vector<std::string>>();
    }
    return result;
}

nlohmann::json SerializeNativeGenerationResidencyPayload(
    NativeGenerationModelResidency const& residency)
{
    return {
        {"loaded", residency.loaded},
        {"canonical_bundle_path", PathToUtf8(residency.canonicalBundlePath)},
        {"canonical_device", residency.canonicalDevice},
        {"spatial_compute_dtype", residency.spatialComputeDType},
        {"ear_vae_compute_dtype", residency.earVaeComputeDType},
    };
}

NativeGenerationModelResidency DeserializeNativeGenerationResidencyPayload(
    nlohmann::json const& payload)
{
    NativeGenerationModelResidency residency;
    residency.loaded = payload.value("loaded", false);
    residency.canonicalBundlePath = PathFromUtf8(
        JsonStringValue(payload, "canonical_bundle_path"));
    residency.canonicalDevice = JsonStringValue(payload, "canonical_device");
    residency.spatialComputeDType = JsonStringValue(payload, "spatial_compute_dtype");
    residency.earVaeComputeDType = JsonStringValue(payload, "ear_vae_compute_dtype");
    return residency;
}

bool TryWriteGenerationWorkerMessage(
    void* const handleValue,
    nlohmann::json const& message)
{
    auto const handle = static_cast<HANDLE>(handleValue);
    auto const payload = message.dump();
    auto const payloadLength = static_cast<uint32_t>(payload.size());
    if (!TryWriteExact(handle, &payloadLength, sizeof(payloadLength)))
    {
        return false;
    }

    if (!payload.empty() &&
        !TryWriteExact(
            handle,
            payload.data(),
            static_cast<DWORD>(payload.size())))
    {
        return false;
    }

    return true;
}

std::optional<nlohmann::json> TryReadGenerationWorkerMessage(
    void* const handleValue,
    GenerationWorkerReadOptions const& options)
{
    auto const handle = static_cast<HANDLE>(handleValue);

    uint32_t payloadLength = 0;
    if (!TryReadExact(handle, &payloadLength, sizeof(payloadLength), options))
    {
        return std::nullopt;
    }

    if (payloadLength > options.maxPayloadBytes)
    {
        throw std::runtime_error(
            "The generation worker message exceeded the allowed payload size.");
    }

    std::string payload(payloadLength, '\0');
    if (payloadLength > 0 &&
        !TryReadExact(
            handle,
            payload.data(),
            payloadLength,
            options))
    {
        return std::nullopt;
    }

    return nlohmann::json::parse(payload, nullptr, true, true);
}
} // namespace Stereo2Spatial
