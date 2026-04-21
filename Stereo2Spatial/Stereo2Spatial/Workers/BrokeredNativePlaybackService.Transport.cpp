#include "pch.h"

#include "BrokeredNativePlaybackService.Internal.h"

#include "Diagnostics/DiagnosticsService.h"
#include "PlaybackWorkerProtocol.h"

namespace Stereo2Spatial
{
void BrokeredNativePlaybackService::Impl::CloseDetachedWorkerTransport(
    DetachedWorkerTransport& transport) noexcept
{
    if (transport.stdinWrite != nullptr)
    {
        ::CloseHandle(transport.stdinWrite);
        transport.stdinWrite = nullptr;
    }
    if (transport.readerThread.joinable())
    {
        transport.readerThread.join();
    }
    if (transport.stdoutRead != nullptr)
    {
        ::CloseHandle(transport.stdoutRead);
        transport.stdoutRead = nullptr;
    }
    if (transport.process != nullptr)
    {
        ::CloseHandle(transport.process);
        transport.process = nullptr;
    }
}

BrokeredNativePlaybackService::Impl::~Impl()
{
    Shutdown();
}

void BrokeredNativePlaybackService::Impl::Shutdown()
{
    std::unique_lock lock(mutex);
    shutdownRequested = true;

    if (process != nullptr && !workerDisconnected)
    {
        bool shutdownAcked = false;
        try
        {
            (void)SendCommandAndWaitLocked(
                lock,
                {{"message_type", std::string(PlaybackWorkerMessageTypeToken(PlaybackWorkerMessageType::Shutdown))}},
                "Shutting down the playback worker failed.");
            shutdownAcked = true;
        }
        catch (std::exception const& error)
        {
            LogDiagnosticsException(
                L"playback_worker.shutdown_failed",
                L"Graceful playback worker shutdown failed before transport teardown.",
                error);
        }
        catch (...)
        {
            LogDiagnosticsUnknownException(
                L"playback_worker.shutdown_failed",
                L"Graceful playback worker shutdown failed before transport teardown.");
        }

        if (process != nullptr)
        {
            auto const shutdownTimeoutMs =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    PlaybackBrokerDetail::kPlaybackWorkerShutdownTimeout);
            auto const waitResult = ::WaitForSingleObject(
                process,
                static_cast<DWORD>(shutdownTimeoutMs.count()));
            if (waitResult != WAIT_OBJECT_0)
            {
                LogDiagnosticsWarning(
                    L"playback_worker.shutdown_timeout",
                    shutdownAcked
                        ? L"The playback worker did not exit after acknowledging shutdown."
                        : L"The playback worker did not acknowledge or complete shutdown before the timeout.",
                    L"timeout_ms=" + std::to_wstring(shutdownTimeoutMs.count()));
                TerminateWorkerProcessLocked();
            }
        }
    }

    auto transport = CloseWorkerTransportLocked();
    {
        auto releasedLock = MoveHeldLock(lock);
    }
    CloseDetachedWorkerTransport(transport);
}

BrokeredNativePlaybackService::Impl::EnsureWorkerRunningResult
BrokeredNativePlaybackService::Impl::EnsureWorkerRunningLocked(
    std::unique_lock<std::mutex>& lock,
    bool const launchIfNeeded)
{
    EnsureWorkerRunningResult result;
    if (workerDisconnected ||
        (process != nullptr && ::WaitForSingleObject(process, 0) == WAIT_OBJECT_0))
    {
        result.transport = CloseWorkerTransportLocked();
        return result;
    }

    if (process != nullptr)
    {
        result.running = true;
        return result;
    }

    if (!launchIfNeeded)
    {
        return result;
    }

    LaunchWorkerLocked(lock);
    result.running = true;
    return result;
}

void BrokeredNativePlaybackService::Impl::LaunchWorkerLocked(std::unique_lock<std::mutex>& lock)
{
    SECURITY_ATTRIBUTES securityAttributes{};
    securityAttributes.nLength = sizeof(securityAttributes);
    securityAttributes.bInheritHandle = TRUE;

    HANDLE childStdoutRead = nullptr;
    HANDLE childStdoutWrite = nullptr;
    if (!::CreatePipe(
            &childStdoutRead,
            &childStdoutWrite,
            &securityAttributes,
            0))
    {
        throw std::runtime_error(
            "Creating the playback worker stdout pipe failed.");
    }

    HANDLE childStdinRead = nullptr;
    HANDLE childStdinWrite = nullptr;
    if (!::CreatePipe(
            &childStdinRead,
            &childStdinWrite,
            &securityAttributes,
            0))
    {
        ::CloseHandle(childStdoutRead);
        ::CloseHandle(childStdoutWrite);
        throw std::runtime_error(
            "Creating the playback worker stdin pipe failed.");
    }

    if (!::SetHandleInformation(
            childStdoutRead,
            HANDLE_FLAG_INHERIT,
            0) ||
        !::SetHandleInformation(
            childStdinWrite,
            HANDLE_FLAG_INHERIT,
            0))
    {
        ::CloseHandle(childStdoutRead);
        ::CloseHandle(childStdoutWrite);
        ::CloseHandle(childStdinRead);
        ::CloseHandle(childStdinWrite);
        throw std::runtime_error(
            "Hardening the playback worker pipe handles failed.");
    }

    auto const executablePath = PlaybackBrokerDetail::ResolvePlaybackWorkerExecutablePath();
    auto commandLine = PlaybackBrokerDetail::BuildPlaybackWorkerCommandLine(executablePath);

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);
    startupInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startupInfo.wShowWindow = SW_HIDE;
    startupInfo.hStdInput = childStdinRead;
    startupInfo.hStdOutput = childStdoutWrite;
    startupInfo.hStdError = childStdoutWrite;

    PROCESS_INFORMATION processInfo{};
    if (!::CreateProcessW(
            executablePath.c_str(),
            commandLine.data(),
            nullptr,
            nullptr,
            TRUE,
            0,
            nullptr,
            nullptr,
            &startupInfo,
            &processInfo))
    {
        ::CloseHandle(childStdoutRead);
        ::CloseHandle(childStdoutWrite);
        ::CloseHandle(childStdinRead);
        ::CloseHandle(childStdinWrite);
        throw std::runtime_error(
            "Launching the playback worker process failed.");
    }

    ::CloseHandle(childStdinRead);
    ::CloseHandle(childStdoutWrite);
    ::CloseHandle(processInfo.hThread);

    stdinWrite = childStdinWrite;
    stdoutRead = childStdoutRead;
    process = processInfo.hProcess;
    workerDisconnected = false;
    shutdownRequested = false;

    auto const hello = ReadMessageLocked(
        lock,
        PlaybackBrokerDetail::kPlaybackWorkerHandshakeTimeout,
        "Timed out while waiting for the playback worker handshake.");
    auto const helloMessageType = TryParsePlaybackWorkerMessageType(
        PlaybackBrokerDetail::JsonStringValue(hello, "message_type").value_or(std::string{}));
    if (!(helloMessageType.has_value() &&
          *helloMessageType == PlaybackWorkerMessageType::Hello) ||
        hello.value("protocol_version", 0u) != kPlaybackWorkerProtocolVersion)
    {
        auto transport = AbortWorkerLocked(
            L"playback_worker.invalid_handshake",
            L"Aborted the playback worker after an invalid handshake.",
            L"");
        {
            auto releasedLock = MoveHeldLock(lock);
        }
        CloseDetachedWorkerTransport(transport);
        throw std::runtime_error(
            "The playback worker handshake was invalid.");
    }

    readerThread = std::thread(
        [this]()
        {
            ReaderLoop();
        });

    LogDiagnosticsInfo(
        L"playback_worker.started",
        L"Started the out-of-process playback worker.",
        L"process_id=" + std::to_wstring(processInfo.dwProcessId));
}

Stereo2Spatial::GenerationWorkerReadOptions BrokeredNativePlaybackService::Impl::BuildReadOptionsLocked(
    std::chrono::milliseconds const idleTimeout,
    char const* const timeoutMessage) const
{
    Stereo2Spatial::GenerationWorkerReadOptions options;
    options.idleTimeout = idleTimeout;
    options.processHandle = process;
    options.maxPayloadBytes =
        Stereo2Spatial::kDefaultGenerationWorkerMessageMaxPayloadBytes;
    if (timeoutMessage != nullptr)
    {
        options.timeoutMessage = timeoutMessage;
    }
    return options;
}

void BrokeredNativePlaybackService::Impl::TerminateWorkerProcessLocked() noexcept
{
    if (process == nullptr ||
        ::WaitForSingleObject(process, 0) == WAIT_OBJECT_0)
    {
        return;
    }

    if (::TerminateProcess(process, 1))
    {
        (void)::WaitForSingleObject(
            process,
            static_cast<DWORD>(PlaybackBrokerDetail::kPlaybackWorkerAbortWaitTimeout.count() * 1000));
    }
}

BrokeredNativePlaybackService::Impl::DetachedWorkerTransport
BrokeredNativePlaybackService::Impl::AbortWorkerLocked(
    std::wstring_view const diagnosticEvent,
    std::wstring_view const summary,
    std::wstring_view const detail) noexcept
{
    TerminateWorkerProcessLocked();
    LogDiagnosticsWarning(
        diagnosticEvent,
        summary,
        detail);
    return CloseWorkerTransportLocked();
}

nlohmann::json BrokeredNativePlaybackService::Impl::ReadMessageLocked(
    std::unique_lock<std::mutex>& lock,
    std::chrono::milliseconds const idleTimeout,
    char const* const timeoutMessage)
{
    if (stdoutRead == nullptr)
    {
        throw std::runtime_error(
            "The playback worker transport is unavailable.");
    }

    std::optional<nlohmann::json> message;
    try
    {
        message = TryReadGenerationWorkerMessage(
            stdoutRead,
            BuildReadOptionsLocked(idleTimeout, timeoutMessage));
    }
    catch (std::exception const& error)
    {
        auto transport = AbortWorkerLocked(
            L"playback_worker.transport_failure",
            L"Aborted the playback worker after a transport or protocol failure.",
            PlaybackBrokerDetail::NarrowToWideLossy(error.what()));
        {
            auto releasedLock = MoveHeldLock(lock);
        }
        CloseDetachedWorkerTransport(transport);
        throw;
    }

    if (!message.has_value())
    {
        auto transport = AbortWorkerLocked(
            L"playback_worker.transport_disconnected",
            L"Aborted the playback worker after the transport disconnected unexpectedly.",
            L"");
        {
            auto releasedLock = MoveHeldLock(lock);
        }
        CloseDetachedWorkerTransport(transport);
        throw std::runtime_error(
            "The playback worker process disconnected unexpectedly.");
    }

    return *message;
}

BrokeredNativePlaybackService::Impl::DetachedWorkerTransport
BrokeredNativePlaybackService::Impl::CloseWorkerTransportLocked()
{
    DetachedWorkerTransport transport{
        .stdinWrite = std::exchange(stdinWrite, nullptr),
        .stdoutRead = std::exchange(stdoutRead, nullptr),
        .process = std::exchange(process, nullptr),
        .readerThread = std::move(readerThread),
    };
    workerDisconnected = false;
    shutdownRequested = false;
    isPlaying = false;
    isPaused = false;
    isComparisonPlayback = false;
    activeSessionId = 0;
    sessionCallbacks.clear();
    pendingResponses.clear();
    responseCv.notify_all();
    return transport;
}
} // namespace Stereo2Spatial
