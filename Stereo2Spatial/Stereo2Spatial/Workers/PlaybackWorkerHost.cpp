#include "pch.h"

#include "PlaybackWorkerHost.h"

#include "Diagnostics/DiagnosticsService.h"
#include "GenerationWorkerProtocol.h"
#include "Runtime/NativePlaybackService.h"
#include "PlaybackWorkerProtocol.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <atomic>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>

namespace
{
constexpr char const* kMessageType = "message_type";
#if defined(STEREO2SPATIAL_INTERNAL_AUTOMATION) || defined(STEREO2SPATIAL_UNIT_TESTS)
constexpr wchar_t kPlaybackWorkerTestHelloDelayMsEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_TEST_HELLO_DELAY_MS";
constexpr wchar_t kPlaybackWorkerTestStallAfterHelloEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_TEST_STALL_AFTER_HELLO";
constexpr wchar_t kPlaybackWorkerTestExitAfterHelloEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_TEST_EXIT_AFTER_HELLO";
constexpr wchar_t kPlaybackWorkerTestExitAfterPlayAckEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_TEST_EXIT_AFTER_PLAY_ACK";

std::wstring ReadEnvironmentVariable(std::wstring_view name)
{
    auto const requiredSize =
        ::GetEnvironmentVariableW(name.data(), nullptr, 0);
    if (requiredSize == 0)
    {
        return {};
    }

    std::wstring value(requiredSize - 1, L'\0');
    auto const written = ::GetEnvironmentVariableW(
        name.data(),
        value.data(),
        requiredSize);
    if (written == 0 || written >= requiredSize)
    {
        return {};
    }

    return value;
}

std::optional<std::chrono::milliseconds> PlaybackWorkerHelloDelay()
{
    auto const value =
        ReadEnvironmentVariable(kPlaybackWorkerTestHelloDelayMsEnv);
    if (value.empty())
    {
        return std::nullopt;
    }

    try
    {
        size_t consumed = 0;
        auto const parsed = std::stoull(value, &consumed, 10);
        if (consumed != value.size())
        {
            return std::nullopt;
        }

        return std::chrono::milliseconds(parsed);
    }
    catch (...)
    {
        return std::nullopt;
    }
}

bool PlaybackWorkerShouldStallAfterHello()
{
    auto const value =
        ReadEnvironmentVariable(kPlaybackWorkerTestStallAfterHelloEnv);
    return !value.empty() &&
           value != L"0" &&
           value != L"false" &&
           value != L"False" &&
           value != L"FALSE";
}

bool PlaybackWorkerShouldExitAfterHello()
{
    auto const value =
        ReadEnvironmentVariable(kPlaybackWorkerTestExitAfterHelloEnv);
    return !value.empty() &&
           value != L"0" &&
           value != L"false" &&
           value != L"False" &&
           value != L"FALSE";
}

bool PlaybackWorkerShouldExitAfterPlayAck()
{
    auto const value =
        ReadEnvironmentVariable(kPlaybackWorkerTestExitAfterPlayAckEnv);
    return !value.empty() &&
           value != L"0" &&
           value != L"false" &&
           value != L"False" &&
           value != L"FALSE";
}

void ApplyPlaybackWorkerHelloDelayTestHook()
{
    auto const delay = PlaybackWorkerHelloDelay();
    if (!delay.has_value())
    {
        return;
    }

    Stereo2Spatial::LogDiagnosticsInfo(
        L"playback_worker.test_hello_delay",
        L"Delaying the playback worker hello handshake for deterministic supervision testing.",
        L"delay_ms=" + std::to_wstring(delay->count()));
    std::this_thread::sleep_for(*delay);
}

[[noreturn]] void ApplyPlaybackWorkerStallAfterHelloTestHook()
{
    Stereo2Spatial::LogDiagnosticsInfo(
        L"playback_worker.test_stall_after_hello",
        L"Stalling the playback worker after hello for deterministic supervision testing.");

    for (;;)
    {
        std::this_thread::sleep_for(std::chrono::hours(1));
    }
}

void LogPlaybackWorkerExitAfterHelloTestHook()
{
    Stereo2Spatial::LogDiagnosticsInfo(
        L"playback_worker.test_exit_after_hello",
        L"Exiting the playback worker immediately after hello for deterministic supervision testing.");
}

void LogPlaybackWorkerExitAfterPlayAckTestHook()
{
    Stereo2Spatial::LogDiagnosticsInfo(
        L"playback_worker.test_exit_after_play_ack",
        L"Exiting the playback worker immediately after the play acknowledgement for deterministic supervision testing.");
}
#else
void ApplyPlaybackWorkerHelloDelayTestHook()
{
}

void ApplyPlaybackWorkerStallAfterHelloTestHook()
{
}

bool PlaybackWorkerShouldStallAfterHello()
{
    return false;
}

bool PlaybackWorkerShouldExitAfterHello()
{
    return false;
}

bool PlaybackWorkerShouldExitAfterPlayAck()
{
    return false;
}

void LogPlaybackWorkerExitAfterHelloTestHook()
{
}

void LogPlaybackWorkerExitAfterPlayAckTestHook()
{
}
#endif

std::optional<std::string> JsonStringValue(
    nlohmann::json const& message,
    char const* key)
{
    auto const entry = message.find(key);
    if (entry == message.end() || !entry->is_string())
    {
        return std::nullopt;
    }

    return entry->get<std::string>();
}

std::optional<uint64_t> JsonUInt64Value(
    nlohmann::json const& message,
    char const* key)
{
    auto const entry = message.find(key);
    if (entry == message.end() || !entry->is_number_unsigned())
    {
        return std::nullopt;
    }

    return entry->get<uint64_t>();
}

bool TryWritePlaybackWorkerMessage(
    HANDLE const outputHandle,
    std::mutex& outputMutex,
    nlohmann::json const& message)
{
    std::lock_guard const guard(outputMutex);
    return Stereo2Spatial::TryWriteGenerationWorkerMessage(outputHandle, message);
}

bool TryWriteErrorMessage(
    HANDLE const outputHandle,
    std::mutex& outputMutex,
    std::optional<uint64_t> const requestId,
    std::string_view const category,
    std::string_view const errorMessage)
{
    nlohmann::json message{
        {kMessageType, std::string(Stereo2Spatial::PlaybackWorkerMessageTypeToken(
                           Stereo2Spatial::PlaybackWorkerMessageType::Error))},
        {"category", std::string(category)},
        {"message", std::string(errorMessage)},
    };
    if (requestId.has_value())
    {
        message["request_id"] = *requestId;
    }

    return TryWritePlaybackWorkerMessage(outputHandle, outputMutex, message);
}

bool TryWriteAckMessage(
    HANDLE const outputHandle,
    std::mutex& outputMutex,
    uint64_t const requestId,
    std::string_view const operation,
    std::optional<uint64_t> const sessionId = std::nullopt)
{
    nlohmann::json message{
        {kMessageType, std::string(Stereo2Spatial::PlaybackWorkerMessageTypeToken(
                           Stereo2Spatial::PlaybackWorkerMessageType::Ack))},
        {"request_id", requestId},
        {"operation", std::string(operation)},
    };
    if (sessionId.has_value())
    {
        message["session_id"] = *sessionId;
    }

    return TryWritePlaybackWorkerMessage(outputHandle, outputMutex, message);
}

bool HandlePlaybackWorkerMessage(
    HANDLE const outputHandle,
    std::mutex& outputMutex,
    Stereo2Spatial::NativePlaybackService& playbackService,
    std::atomic<uint64_t>& nextSessionId,
    nlohmann::json const& message)
{
    auto const messageTypeToken = JsonStringValue(message, kMessageType);
    auto const requestId = JsonUInt64Value(message, "request_id");
    auto const messageType =
        messageTypeToken.has_value()
            ? Stereo2Spatial::TryParsePlaybackWorkerMessageType(*messageTypeToken)
            : std::optional<Stereo2Spatial::PlaybackWorkerMessageType>{};
    if (!messageType.has_value() || !requestId.has_value())
    {
        return TryWriteErrorMessage(
            outputHandle,
            outputMutex,
            std::nullopt,
            "protocol",
            "The playback worker received a malformed command message.");
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::Play)
    {
        auto const requestEntry = message.find("request");
        if (requestEntry == message.end() || !requestEntry->is_object())
        {
            return TryWriteErrorMessage(
                outputHandle,
                outputMutex,
                requestId,
                "protocol",
                "The playback worker play request was missing its payload.");
        }

        auto const playbackSessionId = ++nextSessionId;
        auto const request =
            Stereo2Spatial::DeserializeNativePlaybackRequestPayload(*requestEntry);

        std::lock_guard const guard(outputMutex);
        playbackService.Play(
            request,
            [outputHandle, &outputMutex, playbackSessionId](
                Stereo2Spatial::NativePlaybackProgress const& progress)
            {
                (void)TryWritePlaybackWorkerMessage(
                    outputHandle,
                    outputMutex,
                    {
                        {kMessageType, std::string(Stereo2Spatial::PlaybackWorkerMessageTypeToken(
                                           Stereo2Spatial::PlaybackWorkerMessageType::Progress))},
                        {"session_id", playbackSessionId},
                        {"progress", Stereo2Spatial::SerializeNativePlaybackProgressPayload(progress)},
                    });
            },
            [outputHandle, &outputMutex, playbackSessionId](
                Stereo2Spatial::NativePlaybackResult const& result)
            {
                (void)TryWritePlaybackWorkerMessage(
                    outputHandle,
                    outputMutex,
                    {
                        {kMessageType, std::string(Stereo2Spatial::PlaybackWorkerMessageTypeToken(
                                           Stereo2Spatial::PlaybackWorkerMessageType::Result))},
                        {"session_id", playbackSessionId},
                        {"result", Stereo2Spatial::SerializeNativePlaybackResultPayload(result)},
                    });
            });

        auto const acknowledged = Stereo2Spatial::TryWriteGenerationWorkerMessage(
            outputHandle,
            {
                {kMessageType, std::string(Stereo2Spatial::PlaybackWorkerMessageTypeToken(
                                   Stereo2Spatial::PlaybackWorkerMessageType::Ack))},
                {"request_id", *requestId},
                {"operation", "play"},
                {"session_id", playbackSessionId},
            });
        if (!acknowledged)
        {
            return false;
        }

        if (PlaybackWorkerShouldExitAfterPlayAck())
        {
            LogPlaybackWorkerExitAfterPlayAckTestHook();
            return false;
        }

        return true;
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::Pause)
    {
        playbackService.Pause();
        return TryWriteAckMessage(outputHandle, outputMutex, *requestId, "pause");
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::Resume)
    {
        playbackService.Resume();
        return TryWriteAckMessage(outputHandle, outputMutex, *requestId, "resume");
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::Stop)
    {
        playbackService.Stop();
        return TryWriteAckMessage(outputHandle, outputMutex, *requestId, "stop");
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::Seek)
    {
        playbackService.SeekToSeconds(message.value("position_seconds", 0.0));
        return TryWriteAckMessage(outputHandle, outputMutex, *requestId, "seek");
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::SetVolume)
    {
        playbackService.SetVolume(message.value("volume", 1.0));
        return TryWriteAckMessage(outputHandle, outputMutex, *requestId, "set_volume");
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::SetComparisonChannelVolumes)
    {
        playbackService.SetComparisonChannelVolumes(
            message.value("left_volume", 1.0),
            message.value("right_volume", 1.0));
        return TryWriteAckMessage(
            outputHandle,
            outputMutex,
            *requestId,
            "set_comparison_channel_volumes");
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::SwapComparisonSides)
    {
        playbackService.SwapComparisonSides();
        return TryWriteAckMessage(
            outputHandle,
            outputMutex,
            *requestId,
            "swap_comparison_sides");
    }

    if (*messageType == Stereo2Spatial::PlaybackWorkerMessageType::Shutdown)
    {
        if (!TryWriteAckMessage(outputHandle, outputMutex, *requestId, "shutdown"))
        {
            return false;
        }

        return false;
    }

    return TryWriteErrorMessage(
        outputHandle,
        outputMutex,
        requestId,
        "protocol",
        "The playback worker received an unsupported message type.");
}
} // namespace

namespace Stereo2Spatial
{
int RunPlaybackWorkerProcess(AppProcessLaunchOptions const& options) noexcept
{
    try
    {
        if (!options.runPlaybackWorker)
        {
            return 1;
        }

        auto const inputHandle = ::GetStdHandle(STD_INPUT_HANDLE);
        auto const outputHandle = ::GetStdHandle(STD_OUTPUT_HANDLE);
        if (inputHandle == nullptr ||
            inputHandle == INVALID_HANDLE_VALUE ||
            outputHandle == nullptr ||
            outputHandle == INVALID_HANDLE_VALUE)
        {
            throw std::runtime_error(
                "The playback worker started without valid stdio handles.");
        }

        std::mutex outputMutex;
        NativePlaybackService playbackService;
        std::atomic<uint64_t> nextSessionId{0};

        ApplyPlaybackWorkerHelloDelayTestHook();
        if (!TryWritePlaybackWorkerMessage(
                outputHandle,
                outputMutex,
                SerializePlaybackWorkerHello()))
        {
            throw std::runtime_error(
                "The playback worker could not send its startup handshake.");
        }

        if (PlaybackWorkerShouldStallAfterHello())
        {
            ApplyPlaybackWorkerStallAfterHelloTestHook();
        }

        if (PlaybackWorkerShouldExitAfterHello())
        {
            LogPlaybackWorkerExitAfterHelloTestHook();
            return 0;
        }

        while (true)
        {
            auto const message = TryReadGenerationWorkerMessage(inputHandle);
            if (!message.has_value())
            {
                return 0;
            }

            try
            {
                if (!HandlePlaybackWorkerMessage(
                        outputHandle,
                        outputMutex,
                        playbackService,
                        nextSessionId,
                        *message))
                {
                    return 0;
                }
            }
            catch (std::exception const& error)
            {
                LogDiagnosticsException(
                    L"playback_worker.command_failed",
                    L"Playback worker command failed.",
                    error);
                auto const failedRequestId = JsonUInt64Value(*message, "request_id");
                if (!TryWriteErrorMessage(
                        outputHandle,
                        outputMutex,
                        failedRequestId,
                        "runtime",
                        error.what()))
                {
                    return 0;
                }
            }
            catch (...)
            {
                LogDiagnosticsUnknownException(
                    L"playback_worker.command_failed",
                    L"Playback worker command failed.");
                auto const failedRequestId = JsonUInt64Value(*message, "request_id");
                if (!TryWriteErrorMessage(
                        outputHandle,
                        outputMutex,
                        failedRequestId,
                        "runtime",
                        "The playback worker command failed unexpectedly."))
                {
                    return 0;
                }
            }
        }
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"playback_worker.startup_failed",
            L"Playback worker startup failed.",
            error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"playback_worker.startup_failed",
            L"Playback worker startup failed.");
    }

    return 1;
}
} // namespace Stereo2Spatial
