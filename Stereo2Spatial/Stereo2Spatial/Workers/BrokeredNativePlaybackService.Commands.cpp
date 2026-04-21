#include "pch.h"

#include "BrokeredNativePlaybackService.Internal.h"

#include "Diagnostics/DiagnosticsService.h"
#include "PlaybackWorkerProtocol.h"

namespace Stereo2Spatial
{
void BrokeredNativePlaybackService::Impl::Play(
    NativePlaybackRequest const& request,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackCompletionCallback const& completionCallback)
{
    for (;;)
    {
        DetachedWorkerTransport transportToClose;
        bool closeDetachedTransport = false;
        {
            std::unique_lock lock(mutex);
            auto ensure = EnsureWorkerRunningLocked(lock, true);
            transportToClose = std::move(ensure.transport);
            if (!ensure.running)
            {
                closeDetachedTransport = transportToClose.HasDetachedResources();
            }
            else
            {
                auto response = SendCommandAndWaitLocked(
                    lock,
                    {
                        {"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Play))},
                        {"request", SerializeNativePlaybackRequestPayload(request)},
                    },
                    "Starting playback through the playback worker failed.");

                auto const sessionId = PlaybackBrokerDetail::JsonUInt64Value(response, "session_id").value_or(0);
                if (sessionId == 0)
                {
                    auto transport = CloseWorkerTransportLocked();
                    {
                        auto releasedLock = MoveHeldLock(lock);
                    }
                    CloseDetachedWorkerTransport(transport);
                    throw std::runtime_error(
                        "The playback worker did not acknowledge a playback session id.");
                }

                if (activeSessionId != 0 && activeSessionId != sessionId)
                {
                    sessionCallbacks.erase(activeSessionId);
                }

                sessionCallbacks[sessionId] = SessionCallbacks{
                    .progressCallback = progressCallback,
                    .completionCallback = completionCallback,
                };
                activeSessionId = sessionId;
                isPlaying = true;
                isPaused = false;
                isComparisonPlayback =
                    !request.comparisonSourceAudioPath.empty() &&
                    !request.comparisonBinauralAudioPath.empty();
                return;
            }
        }

        if (!closeDetachedTransport)
        {
            throw std::runtime_error(
                "Starting playback through the playback worker failed.");
        }

        CloseDetachedWorkerTransport(transportToClose);
    }
}

void BrokeredNativePlaybackService::Impl::Stop()
{
    for (;;)
    {
        DetachedWorkerTransport transportToClose;
        bool closeDetachedTransport = false;
        {
            std::unique_lock lock(mutex);
            auto ensure = EnsureWorkerRunningLocked(lock, false);
            transportToClose = std::move(ensure.transport);
            if (!ensure.running)
            {
                if (!transportToClose.HasDetachedResources())
                {
                    isPlaying = false;
                    isPaused = false;
                    isComparisonPlayback = false;
                    activeSessionId = 0;
                    return;
                }

                closeDetachedTransport = true;
            }
            else
            {
                (void)SendCommandAndWaitLocked(
                    lock,
                    {{"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Stop))}},
                    "Stopping playback through the playback worker failed.");
                isPlaying = false;
                isPaused = false;
                isComparisonPlayback = false;
                activeSessionId = 0;
                return;
            }
        }

        if (closeDetachedTransport)
        {
            CloseDetachedWorkerTransport(transportToClose);
        }
    }
}

void BrokeredNativePlaybackService::Impl::Pause()
{
    for (;;)
    {
        DetachedWorkerTransport transportToClose;
        bool closeDetachedTransport = false;
        {
            std::unique_lock lock(mutex);
            auto ensure = EnsureWorkerRunningLocked(lock, false);
            transportToClose = std::move(ensure.transport);
            if (!ensure.running)
            {
                if (!transportToClose.HasDetachedResources())
                {
                    return;
                }

                closeDetachedTransport = true;
            }
            else
            {
                (void)SendCommandAndWaitLocked(
                    lock,
                    {{"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Pause))}},
                    "Pausing playback through the playback worker failed.");
                isPlaying = false;
                isPaused = true;
                return;
            }
        }

        if (closeDetachedTransport)
        {
            CloseDetachedWorkerTransport(transportToClose);
        }
    }
}

void BrokeredNativePlaybackService::Impl::Resume()
{
    for (;;)
    {
        DetachedWorkerTransport transportToClose;
        bool closeDetachedTransport = false;
        {
            std::unique_lock lock(mutex);
            auto ensure = EnsureWorkerRunningLocked(lock, false);
            transportToClose = std::move(ensure.transport);
            if (!ensure.running)
            {
                if (!transportToClose.HasDetachedResources())
                {
                    return;
                }

                closeDetachedTransport = true;
            }
            else
            {
                (void)SendCommandAndWaitLocked(
                    lock,
                    {{"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Resume))}},
                    "Resuming playback through the playback worker failed.");
                isPlaying = true;
                isPaused = false;
                return;
            }
        }

        if (closeDetachedTransport)
        {
            CloseDetachedWorkerTransport(transportToClose);
        }
    }
}

void BrokeredNativePlaybackService::Impl::SeekToSeconds(double const positionSeconds)
{
    for (;;)
    {
        DetachedWorkerTransport transportToClose;
        bool closeDetachedTransport = false;
        {
            std::unique_lock lock(mutex);
            auto ensure = EnsureWorkerRunningLocked(lock, false);
            transportToClose = std::move(ensure.transport);
            if (!ensure.running)
            {
                if (!transportToClose.HasDetachedResources())
                {
                    return;
                }

                closeDetachedTransport = true;
            }
            else
            {
                (void)SendCommandAndWaitLocked(
                    lock,
                    {
                        {"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Seek))},
                        {"position_seconds", positionSeconds},
                    },
                    "Seeking playback through the playback worker failed.");
                return;
            }
        }

        if (closeDetachedTransport)
        {
            CloseDetachedWorkerTransport(transportToClose);
        }
    }
}

void BrokeredNativePlaybackService::Impl::SwapComparisonSides()
{
    for (;;)
    {
        DetachedWorkerTransport transportToClose;
        bool closeDetachedTransport = false;
        {
            std::unique_lock lock(mutex);
            auto ensure = EnsureWorkerRunningLocked(lock, false);
            transportToClose = std::move(ensure.transport);
            if (!ensure.running)
            {
                if (!transportToClose.HasDetachedResources())
                {
                    return;
                }

                closeDetachedTransport = true;
            }
            else
            {
                (void)SendCommandAndWaitLocked(
                    lock,
                    {{"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::SwapComparisonSides))}},
                    "Swapping playback comparison sides through the playback worker failed.");
                return;
            }
        }

        if (closeDetachedTransport)
        {
            CloseDetachedWorkerTransport(transportToClose);
        }
    }
}

void BrokeredNativePlaybackService::Impl::SetVolume(double const volume)
{
    for (;;)
    {
        DetachedWorkerTransport transportToClose;
        bool closeDetachedTransport = false;
        {
            std::unique_lock lock(mutex);
            outputVolume = volume;
            auto ensure = EnsureWorkerRunningLocked(lock, false);
            transportToClose = std::move(ensure.transport);
            if (!ensure.running)
            {
                if (!transportToClose.HasDetachedResources())
                {
                    return;
                }

                closeDetachedTransport = true;
            }
            else
            {
                (void)SendCommandAndWaitLocked(
                    lock,
                    {
                        {"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::SetVolume))},
                        {"volume", volume},
                    },
                    "Updating playback volume through the playback worker failed.");
                return;
            }
        }

        if (closeDetachedTransport)
        {
            CloseDetachedWorkerTransport(transportToClose);
        }
    }
}

void BrokeredNativePlaybackService::Impl::SetComparisonChannelVolumes(
    double const leftVolume,
    double const rightVolume)
{
    for (;;)
    {
        DetachedWorkerTransport transportToClose;
        bool closeDetachedTransport = false;
        {
            std::unique_lock lock(mutex);
            comparisonLeftVolume = leftVolume;
            comparisonRightVolume = rightVolume;
            auto ensure = EnsureWorkerRunningLocked(lock, false);
            transportToClose = std::move(ensure.transport);
            if (!ensure.running)
            {
                if (!transportToClose.HasDetachedResources())
                {
                    return;
                }

                closeDetachedTransport = true;
            }
            else
            {
                (void)SendCommandAndWaitLocked(
                    lock,
                    {
                        {"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::SetComparisonChannelVolumes))},
                        {"left_volume", leftVolume},
                        {"right_volume", rightVolume},
                    },
                    "Updating comparison channel volumes through the playback worker failed.");
                return;
            }
        }

        if (closeDetachedTransport)
        {
            CloseDetachedWorkerTransport(transportToClose);
        }
    }
}

double BrokeredNativePlaybackService::Impl::Volume() const
{
    std::lock_guard const lock(mutex);
    return outputVolume;
}

bool BrokeredNativePlaybackService::Impl::IsPlaying() const
{
    std::lock_guard const lock(mutex);
    return isPlaying;
}

bool BrokeredNativePlaybackService::Impl::IsPaused() const
{
    std::lock_guard const lock(mutex);
    return isPaused;
}

bool BrokeredNativePlaybackService::Impl::IsComparisonPlaybackActive() const
{
    std::lock_guard const lock(mutex);
    return isComparisonPlayback;
}

nlohmann::json BrokeredNativePlaybackService::Impl::SendCommandAndWaitLocked(
    std::unique_lock<std::mutex>& lock,
    nlohmann::json message,
    char const* const failureMessage)
{
    auto const requestId = nextRequestId++;
    message["request_id"] = requestId;
    pendingResponses[requestId] = PendingResponse{};

    if (stdinWrite == nullptr ||
        !TryWriteGenerationWorkerMessage(stdinWrite, message))
    {
        pendingResponses.erase(requestId);
        auto transport = AbortWorkerLocked(
            L"playback_worker.transport_failure",
            L"Aborted the playback worker after a command transport failure.",
            L"");
        {
            auto releasedLock = MoveHeldLock(lock);
        }
        CloseDetachedWorkerTransport(transport);
        throw std::runtime_error(failureMessage);
    }

    if (!responseCv.wait_for(
            lock,
            PlaybackBrokerDetail::kPlaybackWorkerCommandTimeout,
            [&]()
            {
                auto const iterator = pendingResponses.find(requestId);
                return iterator != pendingResponses.end() && iterator->second.ready;
            }))
    {
        pendingResponses.erase(requestId);
        auto transport = AbortWorkerLocked(
            L"playback_worker.command_timeout",
            L"Aborted the playback worker after a command acknowledgement timeout.",
            L"request_id=" + std::to_wstring(requestId) +
                L"; timeout_ms=" +
                std::to_wstring(
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        PlaybackBrokerDetail::kPlaybackWorkerCommandTimeout)
                        .count()));
        {
            auto releasedLock = MoveHeldLock(lock);
        }
        CloseDetachedWorkerTransport(transport);
        throw std::runtime_error(
            "The playback worker did not acknowledge the command in time.");
    }

    auto response = std::move(pendingResponses.at(requestId).message);
    pendingResponses.erase(requestId);

    auto const messageTypeToken =
        PlaybackBrokerDetail::JsonStringValue(response, "message_type").value_or(std::string{});
    auto const messageType = TryParsePlaybackWorkerMessageType(messageTypeToken);
    if (messageType.has_value() &&
        *messageType == PlaybackWorkerMessageType::Error)
    {
        auto const errorMessage = PlaybackBrokerDetail::JsonStringValue(response, "message").value_or(std::string(failureMessage));
        auto transport = AbortWorkerLocked(
            L"playback_worker.command_failed",
            L"Aborted the playback worker after a command failure response.",
            PlaybackBrokerDetail::NarrowToWideLossy(errorMessage));
        {
            auto releasedLock = MoveHeldLock(lock);
        }
        CloseDetachedWorkerTransport(transport);
        throw std::runtime_error(errorMessage);
    }

    if (!(messageType.has_value() &&
          *messageType == PlaybackWorkerMessageType::Ack))
    {
        auto transport = AbortWorkerLocked(
            L"playback_worker.protocol_failure",
            L"Aborted the playback worker after an invalid command response.",
            L"request_id=" + std::to_wstring(requestId));
        {
            auto releasedLock = MoveHeldLock(lock);
        }
        CloseDetachedWorkerTransport(transport);
        throw std::runtime_error(failureMessage);
    }

    return response;
}
} // namespace Stereo2Spatial
