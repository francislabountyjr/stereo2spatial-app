#include "pch.h"

#include "BrokeredGenerationRuntime.h"

#include "Diagnostics/DiagnosticsService.h"
#include "GenerationWorkerProtocol.h"

#include <nlohmann/json.hpp>

#include <atomic>
#include <chrono>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>

namespace
{
constexpr wchar_t kGenerationWorkerFlag[] = L"--generation-worker";
constexpr wchar_t kGenerationWorkerCancelEventOption[] =
    L"--generation-worker-cancel-event";
constexpr auto kGenerationWorkerShutdownTimeout = std::chrono::seconds(2);
constexpr auto kGenerationWorkerAbortWaitTimeout = std::chrono::seconds(2);
constexpr auto kGenerationWorkerHandshakeTimeout = std::chrono::seconds(30);
constexpr auto kGenerationWorkerResidencyTimeout = std::chrono::seconds(15);
constexpr auto kGenerationWorkerUnloadTimeout = std::chrono::seconds(15);
constexpr auto kGenerationWorkerLoadTimeout = std::chrono::minutes(3);
constexpr auto kGenerationWorkerRunIdleTimeout = std::chrono::minutes(5);

std::wstring NarrowToWideLossy(std::string_view text)
{
    std::wstring wide;
    wide.reserve(text.size());
    for (char character : text)
    {
        wide.push_back(static_cast<unsigned char>(character));
    }
    return wide;
}

std::wstring QuoteCommandLineArgument(std::wstring_view argument)
{
    std::wstring quoted;
    quoted.push_back(L'"');
    for (wchar_t character : argument)
    {
        if (character == L'"')
        {
            quoted.append(L"\\\"");
        }
        else
        {
            quoted.push_back(character);
        }
    }
    quoted.push_back(L'"');
    return quoted;
}

std::wstring BuildGenerationWorkerCommandLine(
    std::wstring_view executablePath,
    std::wstring_view cancelEventName)
{
    std::wstring commandLine = QuoteCommandLineArgument(executablePath);
    commandLine.append(L" ");
    commandLine.append(kGenerationWorkerFlag);
    commandLine.append(L" ");
    commandLine.append(kGenerationWorkerCancelEventOption);
    commandLine.append(L"=");
    commandLine.append(QuoteCommandLineArgument(cancelEventName));
    return commandLine;
}

std::wstring CurrentExecutablePath()
{
    std::wstring path(MAX_PATH, L'\0');
    for (;;)
    {
        auto const written = ::GetModuleFileNameW(
            nullptr,
            path.data(),
            static_cast<DWORD>(path.size()));
        if (written == 0)
        {
            throw std::runtime_error(
                "Resolving the current executable path failed.");
        }

        if (written < path.size() - 1)
        {
            path.resize(written);
            return path;
        }

        path.resize(path.size() * 2);
    }
}

std::wstring BuildGenerationWorkerCancelEventName()
{
    static std::atomic<uint64_t> counter{0};
    return L"Local\\Stereo2Spatial.GenerationWorker.Cancel." +
           std::to_wstring(::GetCurrentProcessId()) +
           L"." +
           std::to_wstring(++counter);
}

struct HandleCloser
{
    void operator()(void* handle) const noexcept
    {
        if (handle != nullptr && handle != INVALID_HANDLE_VALUE)
        {
            ::CloseHandle(static_cast<HANDLE>(handle));
        }
    }
};

using UniqueHandle = std::unique_ptr<void, HandleCloser>;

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

class BrokeredGenerationWorkerSession
{
  public:
    ~BrokeredGenerationWorkerSession()
    {
        Shutdown();
    }

    Stereo2Spatial::NativeGenerationModelResidency TryGetResidency()
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        if (!EnsureWorkerRunningLocked(false))
        {
            return {};
        }

        try
        {
            WriteMessageLocked({{"message_type", "get_residency"}});
            auto const response = ReadMessageLocked(
                kGenerationWorkerResidencyTimeout,
                "Timed out while waiting for the generation worker residency response.");
            if (MessageType(response) != "residency")
            {
                throw std::runtime_error(
                    "The generation worker returned an unexpected residency response.");
            }

            auto const residency = response.find("residency");
            if (residency == response.end() || !residency->is_object())
            {
                throw std::runtime_error(
                    "The generation worker residency response was incomplete.");
            }

            return Stereo2Spatial::DeserializeNativeGenerationResidencyPayload(*residency);
        }
        catch (std::exception const& error)
        {
            Stereo2Spatial::LogDiagnosticsException(
                L"generation_worker.residency_failed",
                L"Querying generation worker model residency failed.",
                error);
            CloseHandlesLocked();
            return {};
        }
    }

    Stereo2Spatial::NativeGenerationModelResidency LoadModel(
        std::filesystem::path const& bundlePath,
        std::string const& devicePreference)
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        EnsureWorkerRunningLocked(true);

        WriteMessageLocked(
            {
                {"message_type", "load_model"},
                {"bundle_path", Stereo2Spatial::PathToUtf8(bundlePath)},
                {"device_preference", devicePreference},
            });

        auto const response = ReadMessageLocked(
            kGenerationWorkerLoadTimeout,
            "Timed out while waiting for the generation worker load response.");
        if (MessageType(response) != "residency")
        {
            throw BuildWorkerResponseError(
                response,
                "Loading the generation worker model failed.");
        }

        auto const residency = response.find("residency");
        if (residency == response.end() || !residency->is_object())
        {
            throw std::runtime_error(
                "The generation worker load response was incomplete.");
        }

        return Stereo2Spatial::DeserializeNativeGenerationResidencyPayload(*residency);
    }

    void UnloadModel()
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        if (!EnsureWorkerRunningLocked(false))
        {
            return;
        }

        WriteMessageLocked({{"message_type", "unload_model"}});
        auto const response = ReadMessageLocked(
            kGenerationWorkerUnloadTimeout,
            "Timed out while waiting for the generation worker unload acknowledgement.");
        if (MessageType(response) != "ack")
        {
            throw BuildWorkerResponseError(
                response,
                "Unloading the generation worker model failed.");
        }
    }

    void Shutdown() noexcept
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        ShutdownLocked();
    }

    Stereo2Spatial::NativeGenerationResult RunGeneration(
        Stereo2Spatial::NativeGenerationRequest const& request,
        Stereo2Spatial::NativeGenerationProgressCallback const& progressCallback,
        Stereo2Spatial::NativeGenerationCancellationCallback const& cancellationCallback)
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        EnsureWorkerRunningLocked(true);

        if (!::ResetEvent(m_cancelEvent))
        {
            throw std::runtime_error(
                "Resetting the generation worker cancellation event failed.");
        }

        std::atomic<bool> stopCancellationWatcher{false};
        std::thread cancellationWatcher;
        if (cancellationCallback)
        {
            cancellationWatcher = std::thread(
                [cancelEvent = m_cancelEvent, &cancellationCallback, &stopCancellationWatcher]()
                {
                    while (!stopCancellationWatcher.load())
                    {
                        if (cancellationCallback())
                        {
                            ::SetEvent(cancelEvent);
                            return;
                        }

                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    }
                });
        }

        auto stopWatcher =
            [&stopCancellationWatcher, &cancellationWatcher]()
        {
            stopCancellationWatcher.store(true);
            if (cancellationWatcher.joinable())
            {
                cancellationWatcher.join();
            }
        };

        try
        {
            WriteMessageLocked(
                {
                    {"message_type", "run_generation"},
                    {"request", Stereo2Spatial::SerializeNativeGenerationRequestPayload(request)},
                });

            while (true)
            {
                auto const response = ReadMessageLocked(
                    kGenerationWorkerRunIdleTimeout,
                    "Timed out while waiting for the generation worker to report progress or completion.");
                auto const messageType = MessageType(response);
                if (messageType == "progress")
                {
                    if (progressCallback)
                    {
                        auto const progress = response.find("progress");
                        if (progress != response.end() && progress->is_object())
                        {
                            progressCallback(
                                Stereo2Spatial::DeserializeNativeGenerationProgressPayload(
                                    *progress));
                        }
                    }
                    continue;
                }

                if (messageType == "result")
                {
                    auto const result = response.find("result");
                    if (result == response.end() || !result->is_object())
                    {
                        throw std::runtime_error(
                            "The generation worker result response was incomplete.");
                    }

                    stopWatcher();
                    ::ResetEvent(m_cancelEvent);
                    return Stereo2Spatial::DeserializeNativeGenerationResultPayload(*result);
                }

                throw BuildWorkerResponseError(
                    response,
                    "The generation worker run failed.");
            }
        }
        catch (...)
        {
            stopWatcher();
            ::ResetEvent(m_cancelEvent);
            throw;
        }
    }

  private:
    bool EnsureWorkerRunningLocked(bool const launchIfNeeded)
    {
        if (m_process && ::WaitForSingleObject(m_process, 0) == WAIT_OBJECT_0)
        {
            CloseHandlesLocked();
        }

        if (m_process != nullptr)
        {
            return true;
        }

        if (!launchIfNeeded)
        {
            return false;
        }

        LaunchWorkerLocked();
        return true;
    }

    void LaunchWorkerLocked()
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
                "Creating the generation worker stdout pipe failed.");
        }

        UniqueHandle stdoutRead(childStdoutRead);
        UniqueHandle stdoutWrite(childStdoutWrite);

        HANDLE childStdinRead = nullptr;
        HANDLE childStdinWrite = nullptr;
        if (!::CreatePipe(
                &childStdinRead,
                &childStdinWrite,
                &securityAttributes,
                0))
        {
            throw std::runtime_error(
                "Creating the generation worker stdin pipe failed.");
        }

        UniqueHandle stdinRead(childStdinRead);
        UniqueHandle stdinWrite(childStdinWrite);

        if (!::SetHandleInformation(
                static_cast<HANDLE>(stdoutRead.get()),
                HANDLE_FLAG_INHERIT,
                0) ||
            !::SetHandleInformation(
                static_cast<HANDLE>(stdinWrite.get()),
                HANDLE_FLAG_INHERIT,
                0))
        {
            throw std::runtime_error(
                "Hardening the generation worker pipe handles failed.");
        }

        auto const cancelEventName = BuildGenerationWorkerCancelEventName();
        UniqueHandle cancelEvent(::CreateEventW(
            nullptr,
            TRUE,
            FALSE,
            cancelEventName.c_str()));
        if (cancelEvent.get() == nullptr)
        {
            throw std::runtime_error(
                "Creating the generation worker cancellation event failed.");
        }

        auto const executablePath = CurrentExecutablePath();
        auto commandLine = BuildGenerationWorkerCommandLine(
            executablePath,
            cancelEventName);

        STARTUPINFOW startupInfo{};
        startupInfo.cb = sizeof(startupInfo);
        startupInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        startupInfo.wShowWindow = SW_HIDE;
        startupInfo.hStdInput = static_cast<HANDLE>(stdinRead.get());
        startupInfo.hStdOutput = static_cast<HANDLE>(stdoutWrite.get());
        startupInfo.hStdError = static_cast<HANDLE>(stdoutWrite.get());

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
            throw std::runtime_error(
                "Launching the generation worker process failed.");
        }

        UniqueHandle workerThread(processInfo.hThread);
        UniqueHandle workerProcess(processInfo.hProcess);

        stdinRead.reset();
        stdoutWrite.reset();

        m_stdinWrite = static_cast<HANDLE>(stdinWrite.release());
        m_stdoutRead = static_cast<HANDLE>(stdoutRead.release());
        m_process = static_cast<HANDLE>(workerProcess.release());
        m_cancelEvent = static_cast<HANDLE>(cancelEvent.release());
        m_cancelEventName = cancelEventName;

        auto const hello = ReadMessageLocked(
            kGenerationWorkerHandshakeTimeout,
            "Timed out while waiting for the generation worker handshake.");
        if (MessageType(hello) != "hello" ||
            hello.value("protocol_version", 0u) != Stereo2Spatial::kGenerationWorkerProtocolVersion)
        {
            CloseHandlesLocked();
            throw std::runtime_error(
                "The generation worker handshake was invalid.");
        }

        Stereo2Spatial::LogDiagnosticsInfo(
            L"generation_worker.started",
            L"Started the out-of-process generation worker.",
            L"process_id=" + std::to_wstring(processInfo.dwProcessId));
    }

    void WriteMessageLocked(nlohmann::json const& message)
    {
        if (m_stdinWrite == nullptr ||
            !Stereo2Spatial::TryWriteGenerationWorkerMessage(m_stdinWrite, message))
        {
            CloseHandlesLocked();
            throw std::runtime_error(
                "Sending a command to the generation worker failed.");
        }
    }

    Stereo2Spatial::GenerationWorkerReadOptions BuildReadOptionsLocked(
        std::chrono::milliseconds const idleTimeout,
        char const* timeoutMessage) const
    {
        Stereo2Spatial::GenerationWorkerReadOptions options;
        options.idleTimeout = idleTimeout;
        options.processHandle = m_process;
        options.maxPayloadBytes =
            Stereo2Spatial::kDefaultGenerationWorkerMessageMaxPayloadBytes;
        if (timeoutMessage != nullptr)
        {
            options.timeoutMessage = timeoutMessage;
        }
        return options;
    }

    void TerminateWorkerProcessLocked() noexcept
    {
        if (m_process == nullptr ||
            ::WaitForSingleObject(m_process, 0) == WAIT_OBJECT_0)
        {
            return;
        }

        if (::TerminateProcess(m_process, 1))
        {
            (void)::WaitForSingleObject(
                m_process,
                static_cast<DWORD>(kGenerationWorkerAbortWaitTimeout.count() * 1000));
        }
    }

    void AbortWorkerLocked(
        std::wstring_view diagnosticEvent,
        std::wstring_view summary,
        std::wstring_view detail) noexcept
    {
        TerminateWorkerProcessLocked();
        Stereo2Spatial::LogDiagnosticsWarning(
            diagnosticEvent,
            summary,
            detail);
        CloseHandlesLocked();
    }

    nlohmann::json ReadMessageLocked(
        std::chrono::milliseconds const idleTimeout,
        char const* timeoutMessage)
    {
        if (m_stdoutRead == nullptr)
        {
            throw std::runtime_error(
                "The generation worker transport is unavailable.");
        }

        std::optional<nlohmann::json> message;
        try
        {
            message = Stereo2Spatial::TryReadGenerationWorkerMessage(
                m_stdoutRead,
                BuildReadOptionsLocked(idleTimeout, timeoutMessage));
        }
        catch (std::exception const& error)
        {
            AbortWorkerLocked(
                L"generation_worker.transport_failure",
                L"Aborted the generation worker after a transport or protocol failure.",
                NarrowToWideLossy(error.what()));
            throw;
        }

        if (!message.has_value())
        {
            AbortWorkerLocked(
                L"generation_worker.transport_disconnected",
                L"Aborted the generation worker after the transport disconnected unexpectedly.",
                L"");
            throw std::runtime_error(
                "The generation worker process disconnected unexpectedly.");
        }

        return *message;
    }

    std::string MessageType(nlohmann::json const& message) const
    {
        return JsonStringValue(message, "message_type").value_or(std::string{});
    }

    std::runtime_error BuildWorkerResponseError(
        nlohmann::json const& message,
        char const* fallbackMessage)
    {
        auto const messageType = MessageType(message);
        if (messageType == "error")
        {
            auto const category = JsonStringValue(message, "category").value_or(std::string{});
            auto const errorMessage = JsonStringValue(message, "message").value_or(std::string(fallbackMessage));
            if (category == "cancelled")
            {
                throw Stereo2Spatial::GenerationCancelledException(errorMessage);
            }

            CloseHandlesLocked();
            return std::runtime_error(errorMessage);
        }

        CloseHandlesLocked();
        return std::runtime_error(fallbackMessage);
    }

    void ShutdownLocked() noexcept
    {
        if (m_process == nullptr)
        {
            CloseHandlesLocked();
            return;
        }

        bool shutdownAcked = false;
        if (m_stdinWrite != nullptr && m_stdoutRead != nullptr)
        {
            try
            {
                if (Stereo2Spatial::TryWriteGenerationWorkerMessage(
                        m_stdinWrite,
                        {{"message_type", "shutdown"}}))
                {
                    Stereo2Spatial::GenerationWorkerReadOptions options;
                    options.idleTimeout = kGenerationWorkerShutdownTimeout;
                    options.processHandle = m_process;
                    options.timeoutMessage =
                        "Timed out while waiting for the generation worker shutdown acknowledgement.";
                    auto const response =
                        Stereo2Spatial::TryReadGenerationWorkerMessage(
                            m_stdoutRead,
                            options);
                    shutdownAcked =
                        response.has_value() && MessageType(*response) == "ack";
                }
            }
            catch (...)
            {
            }
        }

        if (m_process != nullptr)
        {
            auto const shutdownTimeoutMs =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    kGenerationWorkerShutdownTimeout);
            auto const waitResult = ::WaitForSingleObject(
                m_process,
                static_cast<DWORD>(shutdownTimeoutMs.count()));
            if (waitResult != WAIT_OBJECT_0)
            {
                Stereo2Spatial::LogDiagnosticsWarning(
                    L"generation_worker.shutdown_timeout",
                    shutdownAcked
                        ? L"The generation worker did not exit after acknowledging shutdown."
                        : L"The generation worker did not acknowledge or complete shutdown before the timeout.",
                    L"timeout_ms=" + std::to_wstring(shutdownTimeoutMs.count()));
                TerminateWorkerProcessLocked();
            }
        }

        CloseHandlesLocked();
    }

    void CloseHandlesLocked() noexcept
    {
        auto closeHandle =
            [](HANDLE& handle) noexcept
        {
            if (handle != nullptr && handle != INVALID_HANDLE_VALUE)
            {
                ::CloseHandle(handle);
                handle = nullptr;
            }
        };

        closeHandle(m_stdinWrite);
        closeHandle(m_stdoutRead);
        closeHandle(m_cancelEvent);
        closeHandle(m_process);
        m_cancelEventName.clear();
    }

    std::mutex m_mutex;
    HANDLE m_stdinWrite = nullptr;
    HANDLE m_stdoutRead = nullptr;
    HANDLE m_cancelEvent = nullptr;
    HANDLE m_process = nullptr;
    std::wstring m_cancelEventName;
};

BrokeredGenerationWorkerSession& GenerationWorkerSession()
{
    static BrokeredGenerationWorkerSession session;
    return session;
}
} // namespace

namespace Stereo2Spatial
{
NativeGenerationModelResidency GetBrokeredNativeGenerationModelResidency()
{
    return GenerationWorkerSession().TryGetResidency();
}

NativeGenerationModelResidency LoadBrokeredNativeGenerationModel(
    std::filesystem::path const& bundlePath,
    std::string const& devicePreference)
{
    return GenerationWorkerSession().LoadModel(bundlePath, devicePreference);
}

void UnloadBrokeredNativeGenerationModel()
{
    GenerationWorkerSession().UnloadModel();
}

void ShutdownBrokeredNativeGenerationRuntime()
{
    GenerationWorkerSession().Shutdown();
}

NativeGenerationResult RunBrokeredNativeGeneration(
    NativeGenerationRequest const& request,
    NativeGenerationProgressCallback const& progressCallback,
    NativeGenerationCancellationCallback const& cancellationCallback)
{
    return GenerationWorkerSession().RunGeneration(
        request,
        progressCallback,
        cancellationCallback);
}
} // namespace Stereo2Spatial
