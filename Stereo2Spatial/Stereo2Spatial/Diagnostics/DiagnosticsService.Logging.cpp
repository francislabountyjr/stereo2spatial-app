#include "DiagnosticsService.Internal.h"

#include <windows.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include <TraceLoggingProvider.h>

namespace
{
using namespace Stereo2Spatial::DiagnosticsDetail;

TRACELOGGING_DEFINE_PROVIDER(
    g_diagnosticsProvider,
    "Stereo2Spatial.Diagnostics",
    (0xa377bb24, 0x4ceb, 0x4d8b, 0x91, 0x38, 0x84, 0xc4, 0x4a, 0x93, 0xce, 0x17));

void DebugTrace(std::wstring_view message)
{
    std::wstring buffer(message);
    buffer.push_back(L'\n');
    ::OutputDebugStringW(buffer.c_str());
}

void CleanupOldSessionLogsLocked(DiagnosticsRuntime const& runtime)
{
    std::vector<std::pair<fs::path, fs::file_time_type>> candidates;
    std::error_code error;

    for (auto const& entry : fs::directory_iterator(runtime.logsRoot, fs::directory_options::skip_permission_denied, error))
    {
        if (error)
        {
            break;
        }

        if (!entry.is_regular_file())
        {
            continue;
        }

        auto const path = entry.path();
        if (path.extension() != L".jsonl")
        {
            continue;
        }

        std::error_code timestampError;
        auto const lastWriteTime = fs::last_write_time(path, timestampError);
        if (timestampError)
        {
            continue;
        }

        candidates.emplace_back(path, lastWriteTime);
    }

    std::sort(
        candidates.begin(),
        candidates.end(),
        [](auto const& left, auto const& right)
        {
            return left.second > right.second;
        });

    static constexpr size_t kMaxSessionLogs = 24;
    for (size_t index = kMaxSessionLogs; index < candidates.size(); ++index)
    {
        std::error_code removeError;
        fs::remove(candidates[index].first, removeError);
    }
}

void RotateSessionLogIfNeededLocked(DiagnosticsRuntime& runtime, size_t nextLineBytes)
{
    static constexpr uintmax_t kMaxLogFileBytes = 2 * 1024 * 1024;

    std::error_code sizeError;
    auto const currentFileSize = fs::exists(runtime.activeLogPath, sizeError) && !sizeError
                                     ? fs::file_size(runtime.activeLogPath, sizeError)
                                     : 0;
    if (!sizeError && currentFileSize + nextLineBytes <= kMaxLogFileBytes)
    {
        return;
    }

    ++runtime.activeLogSegment;
    runtime.activeLogPath = SegmentLogPath(runtime, runtime.activeLogSegment);
    CleanupOldSessionLogsLocked(runtime);
}

std::string BuildLogLine(
    DiagnosticsRuntime const& runtime,
    DiagnosticsSeverity const severity,
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details)
{
    std::ostringstream stream;
    stream << '{'
           << "\"ts_utc\":" << JsonQuoted(UtcTimestamp(false))
           << ",\"session_id\":" << JsonQuoted(runtime.sessionId)
           << ",\"pid\":" << ::GetCurrentProcessId()
           << ",\"level\":\"" << SeverityToken(severity) << '"'
           << ",\"event\":" << JsonQuoted(eventName)
           << ",\"message\":" << JsonQuoted(message);

    if (!details.empty())
    {
        stream << ",\"details\":" << JsonQuoted(details);
    }

    stream << "}\n";
    return stream.str();
}
} // namespace

namespace Stereo2Spatial::DiagnosticsDetail
{
void EnsureInitialized()
{
    auto& runtime = Runtime();
    LocalDumpsPolicyResult localDumpsPolicy;
    bool didInitialize = false;

    {
        std::lock_guard const lock(runtime.mutex);
        if (runtime.initialized)
        {
            return;
        }

        try
        {
            auto const localFolder = ResolveDiagnosticsRootPath();
            runtime.processImagePath = ProcessImagePath();
            runtime.processImageName = runtime.processImagePath.filename().native();
            runtime.packageVersion = PackageVersionString();
            runtime.packageFullName = PackageFullName();
            runtime.sessionId = SessionToken();
            runtime.logsRoot = fs::path(localFolder) / L"logs";
            runtime.dumpsRoot = runtime.logsRoot / L"dumps";

            std::error_code error;
            fs::create_directories(runtime.logsRoot, error);
            if (error)
            {
                throw std::runtime_error("Failed to create diagnostics logs directory.");
            }

            error.clear();
            fs::create_directories(runtime.dumpsRoot, error);
            if (error)
            {
                throw std::runtime_error("Failed to create diagnostics dump directory.");
            }

            runtime.activeLogSegment = 0;
            runtime.activeLogPath = SegmentLogPath(runtime, runtime.activeLogSegment);

            CleanupOldSessionLogsLocked(runtime);
            if (!runtime.providerRegistered)
            {
                TraceLoggingRegister(g_diagnosticsProvider);
                runtime.providerRegistered = true;
            }
            localDumpsPolicy = ApplyLocalDumpsPolicyLocked(runtime);
            runtime.initialized = true;
            didInitialize = true;
        }
        catch (std::exception const& error)
        {
            DebugTrace(
                std::wstring(L"Stereo2Spatial diagnostics initialization failed: ") +
                winrt::to_hstring(error.what()).c_str());
        }
        catch (...)
        {
            DebugTrace(L"Stereo2Spatial diagnostics initialization failed with an unknown error.");
        }
    }

    if (!didInitialize)
    {
        return;
    }

    auto const sessionLogPath = Stereo2Spatial::DiagnosticsSessionLogPath();
    auto const crashDumpStatus =
        !localDumpsPolicy.supported
            ? std::wstring(L"unsupported")
            : std::wstring(localDumpsPolicy.enabled ? L"enabled" : L"disabled");
    auto const details =
        L"package_version=" + runtime.packageVersion +
        L"; package_identity=" + (runtime.packageFullName.empty() || runtime.packageFullName == L"unavailable" ? L"unavailable" : L"present") +
        L"; process=" + runtime.processImageName +
        L"; logs=redacted" +
        L"; session_log=" + fs::path(sessionLogPath).filename().native() +
        L"; dumps=redacted" +
        L"; crash_dumps=" + crashDumpStatus;
    Stereo2Spatial::LogDiagnosticsInfo(
        L"diagnostics.session_start",
        L"Diagnostics session started.",
        details);

    if (!localDumpsPolicy.supported)
    {
        Stereo2Spatial::LogDiagnosticsInfo(
            L"diagnostics.local_dumps",
            L"WER local dumps are unsupported for this package channel.",
            L"redacted");
    }
    else if (localDumpsPolicy.enabled && localDumpsPolicy.errorText.empty())
    {
        Stereo2Spatial::LogDiagnosticsInfo(
            L"diagnostics.local_dumps",
            L"WER local dumps configured.",
            L"redacted");
    }
    else if (!localDumpsPolicy.enabled && localDumpsPolicy.errorText.empty())
    {
        Stereo2Spatial::LogDiagnosticsInfo(
            L"diagnostics.local_dumps",
            L"WER local dumps disabled.",
            L"redacted");
    }
    else
    {
        Stereo2Spatial::LogDiagnosticsWarning(
            L"diagnostics.local_dumps",
            localDumpsPolicy.enabled
                ? L"WER local dump configuration failed."
                : L"WER local dump cleanup failed.",
            localDumpsPolicy.errorText);
    }
}

void WriteLogRecord(
    DiagnosticsSeverity const severity,
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details)
{
    EnsureInitialized();

    auto& runtime = Runtime();
    std::lock_guard const lock(runtime.mutex);
    if (!runtime.initialized)
    {
        return;
    }

    auto const sanitizedMessage = SanitizeDiagnosticsTextForStorage(message);
    auto const sanitizedDetails = SanitizeDiagnosticsTextForStorage(details);
    auto const line = BuildLogLine(
        runtime,
        severity,
        eventName,
        sanitizedMessage,
        sanitizedDetails);
    RotateSessionLogIfNeededLocked(runtime, line.size());

    auto const timestamp = UtcTimestamp(false);
    auto const eventNameText = std::wstring(eventName);
    auto const messageText = std::wstring(sanitizedMessage);
    auto const detailsText = std::wstring(sanitizedDetails);
    switch (severity)
    {
    case DiagnosticsSeverity::Warning:
        TraceLoggingWrite(
            g_diagnosticsProvider,
            "DiagnosticRecord",
            TraceLoggingLevel(3),
            TraceLoggingWideString(timestamp.c_str(), "TimestampUtc"),
            TraceLoggingWideString(runtime.sessionId.c_str(), "SessionId"),
            TraceLoggingUInt32(::GetCurrentProcessId(), "ProcessId"),
            TraceLoggingString(SeverityToken(severity), "Severity"),
            TraceLoggingWideString(eventNameText.c_str(), "EventName"),
            TraceLoggingWideString(messageText.c_str(), "Message"),
            TraceLoggingWideString(detailsText.c_str(), "Details"));
        break;
    case DiagnosticsSeverity::Error:
        TraceLoggingWrite(
            g_diagnosticsProvider,
            "DiagnosticRecord",
            TraceLoggingLevel(2),
            TraceLoggingWideString(timestamp.c_str(), "TimestampUtc"),
            TraceLoggingWideString(runtime.sessionId.c_str(), "SessionId"),
            TraceLoggingUInt32(::GetCurrentProcessId(), "ProcessId"),
            TraceLoggingString(SeverityToken(severity), "Severity"),
            TraceLoggingWideString(eventNameText.c_str(), "EventName"),
            TraceLoggingWideString(messageText.c_str(), "Message"),
            TraceLoggingWideString(detailsText.c_str(), "Details"));
        break;
    case DiagnosticsSeverity::Info:
    default:
        TraceLoggingWrite(
            g_diagnosticsProvider,
            "DiagnosticRecord",
            TraceLoggingLevel(4),
            TraceLoggingWideString(timestamp.c_str(), "TimestampUtc"),
            TraceLoggingWideString(runtime.sessionId.c_str(), "SessionId"),
            TraceLoggingUInt32(::GetCurrentProcessId(), "ProcessId"),
            TraceLoggingString(SeverityToken(severity), "Severity"),
            TraceLoggingWideString(eventNameText.c_str(), "EventName"),
            TraceLoggingWideString(messageText.c_str(), "Message"),
            TraceLoggingWideString(detailsText.c_str(), "Details"));
        break;
    }

    std::ofstream stream(runtime.activeLogPath, std::ios::binary | std::ios::app);
    if (!stream.is_open())
    {
        DebugTrace(L"Stereo2Spatial diagnostics failed to open the active session log.");
        return;
    }

    stream.write(line.data(), static_cast<std::streamsize>(line.size()));
    if (!stream.good())
    {
        DebugTrace(L"Stereo2Spatial diagnostics failed while writing the active session log.");
    }
}
} // namespace Stereo2Spatial::DiagnosticsDetail

namespace Stereo2Spatial
{
void ShutdownDiagnostics() noexcept
{
    auto& runtime = DiagnosticsDetail::Runtime();
    std::lock_guard const lock(runtime.mutex);
    if (runtime.providerRegistered)
    {
        TraceLoggingUnregister(g_diagnosticsProvider);
        runtime.providerRegistered = false;
    }
    runtime.initialized = false;
}
} // namespace Stereo2Spatial
