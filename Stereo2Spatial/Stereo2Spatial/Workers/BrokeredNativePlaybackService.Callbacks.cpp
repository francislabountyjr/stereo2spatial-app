#include "pch.h"

#include "BrokeredNativePlaybackService.Internal.h"

#include "Diagnostics/DiagnosticsService.h"
#include "PlaybackWorkerProtocol.h"
#include "Runtime/NativePlaybackRequestContract.h"

namespace Stereo2Spatial
{
void BrokeredNativePlaybackService::Impl::ReaderLoop()
{
    try
    {
        while (true)
        {
            HANDLE readHandle = nullptr;
            {
                std::lock_guard const lock(mutex);
                readHandle = stdoutRead;
            }

            if (readHandle == nullptr)
            {
                return;
            }

            Stereo2Spatial::GenerationWorkerReadOptions readOptions;
            {
                std::lock_guard const lock(mutex);
                readOptions = BuildReadOptionsLocked(
                    std::chrono::milliseconds::max(),
                    nullptr);
            }

            auto const message = TryReadGenerationWorkerMessage(
                readHandle,
                readOptions);
            if (!message.has_value())
            {
                HandleWorkerDisconnect(L"The playback worker disconnected unexpectedly.");
                return;
            }

            DispatchWorkerMessage(*message);
        }
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"playback_worker.reader_failed",
            L"Reading playback worker messages failed.",
            error);
        HandleWorkerDisconnect(L"The playback worker transport failed.");
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"playback_worker.reader_failed",
            L"Reading playback worker messages failed.");
        HandleWorkerDisconnect(L"The playback worker transport failed.");
    }
}

void BrokeredNativePlaybackService::Impl::DispatchWorkerMessage(nlohmann::json const& message)
{
    auto const messageTypeToken =
        PlaybackBrokerDetail::JsonStringValue(message, "message_type").value_or(std::string{});
    auto const messageType =
        TryParsePlaybackWorkerMessageType(messageTypeToken);
    if (messageType.has_value() &&
        (*messageType == PlaybackWorkerMessageType::Ack ||
         *messageType == PlaybackWorkerMessageType::Error))
    {
        auto const requestId = PlaybackBrokerDetail::JsonUInt64Value(message, "request_id").value_or(0);
        if (requestId == 0)
        {
            return;
        }

        std::lock_guard const lock(mutex);
        if (auto const iterator = pendingResponses.find(requestId);
            iterator != pendingResponses.end())
        {
            iterator->second.ready = true;
            iterator->second.message = message;
            responseCv.notify_all();
        }
        return;
    }

    if (messageType.has_value() &&
        *messageType == PlaybackWorkerMessageType::Progress)
    {
        auto const sessionId = PlaybackBrokerDetail::JsonUInt64Value(message, "session_id").value_or(0);
        auto const progressEntry = message.find("progress");
        if (sessionId == 0 ||
            progressEntry == message.end() ||
            !progressEntry->is_object())
        {
            return;
        }

        auto const progress =
            DeserializeNativePlaybackProgressPayload(*progressEntry);
        NativePlaybackProgressCallback callback;
        {
            std::lock_guard const lock(mutex);
            if (activeSessionId != 0 && sessionId == activeSessionId)
            {
                UpdateStateFromProgressLocked(progress);
            }

            if (auto const iterator = sessionCallbacks.find(sessionId);
                iterator != sessionCallbacks.end())
            {
                callback = iterator->second.progressCallback;
            }

            if (IsFailedNativePlaybackProgress(progress))
            {
                sessionCallbacks.erase(sessionId);
                if (sessionId == activeSessionId)
                {
                    activeSessionId = 0;
                }
            }
        }

        if (callback)
        {
            callback(progress);
        }
        return;
    }

    if (messageType.has_value() &&
        *messageType == PlaybackWorkerMessageType::Result)
    {
        auto const sessionId = PlaybackBrokerDetail::JsonUInt64Value(message, "session_id").value_or(0);
        auto const resultEntry = message.find("result");
        if (sessionId == 0 ||
            resultEntry == message.end() ||
            !resultEntry->is_object())
        {
            return;
        }

        auto const result =
            DeserializeNativePlaybackResultPayload(*resultEntry);
        NativePlaybackCompletionCallback callback;
        {
            std::lock_guard const lock(mutex);
            if (sessionId == activeSessionId)
            {
                isPlaying = false;
                isPaused = false;
                isComparisonPlayback = false;
                activeSessionId = 0;
            }

            if (auto const iterator = sessionCallbacks.find(sessionId);
                iterator != sessionCallbacks.end())
            {
                callback = iterator->second.completionCallback;
                sessionCallbacks.erase(iterator);
            }
        }

        if (callback)
        {
            callback(result);
        }
    }
}

void BrokeredNativePlaybackService::Impl::UpdateStateFromProgressLocked(
    NativePlaybackProgress const& progress)
{
    if (IsFailedNativePlaybackProgress(progress))
    {
        isPlaying = false;
        isPaused = false;
        isComparisonPlayback = false;
        return;
    }

    if (IsComparisonNativePlaybackSessionKind(progress.sessionKind))
    {
        isComparisonPlayback = true;
    }
    else if (!progress.sessionKind.empty())
    {
        isComparisonPlayback = false;
    }

    auto const transportState =
        TryParseNativePlaybackTransportState(progress.transportState);
    if (transportState.has_value() &&
        *transportState == NativePlaybackTransportState::Paused)
    {
        isPlaying = false;
        isPaused = true;
        return;
    }

    if (transportState.has_value() &&
        IsActiveNativePlaybackTransportState(*transportState) &&
        *transportState != NativePlaybackTransportState::Paused)
    {
        isPlaying = true;
        isPaused = false;
        return;
    }

    if (transportState.has_value() &&
        IsTerminalNativePlaybackTransportState(*transportState))
    {
        isPlaying = false;
        isPaused = false;
        isComparisonPlayback = false;
    }
}

void BrokeredNativePlaybackService::Impl::HandleWorkerDisconnect(std::wstring_view errorMessage)
{
    NativePlaybackProgressCallback callback;
    bool shutdown = false;
    {
        std::lock_guard const lock(mutex);
        if (workerDisconnected)
        {
            return;
        }

        workerDisconnected = true;
        if (activeSessionId != 0)
        {
            if (auto const iterator = sessionCallbacks.find(activeSessionId);
                iterator != sessionCallbacks.end())
            {
                callback = iterator->second.progressCallback;
            }
        }

        sessionCallbacks.clear();
        activeSessionId = 0;
        isPlaying = false;
        isPaused = false;
        isComparisonPlayback = false;
        shutdown = shutdownRequested;

        for (auto& [requestId, response] : pendingResponses)
        {
            response.ready = true;
            response.message = {
                {"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Error))},
                {"request_id", requestId},
                {"category", "runtime"},
                {"message", "The playback worker disconnected unexpectedly."},
            };
        }
        responseCv.notify_all();
    }

    if (callback && !shutdown)
    {
        callback({
            .headline = "Playback Failed",
            .detail = winrt::to_string(winrt::hstring(errorMessage)),
            .phase = "playback",
            .severity = "error",
            .transportState = std::string(NativePlaybackTransportStateToken(
                NativePlaybackTransportState::Failed)),
        });
    }
}
} // namespace Stereo2Spatial
