#include "DiagnosticsService.Internal.h"

namespace Stereo2Spatial
{
void InitializeDiagnostics()
{
    DiagnosticsDetail::EnsureInitialized();
}

bool DiagnosticsStartupTracingEnabled()
{
    return DiagnosticsDetail::StartupTracingEnabled();
}

bool DiagnosticsCrashDumpCollectionSupported()
{
    return DiagnosticsDetail::CrashDumpCollectionSupported();
}

bool DiagnosticsCrashDumpsEnabled()
{
    return DiagnosticsDetail::CrashDumpCollectionEnabled();
}

std::wstring DiagnosticsSettingStorageKey(std::wstring_view key)
{
    return DiagnosticsDetail::SettingStorageKey(key);
}

void LogDiagnosticsInfo(
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details)
{
    DiagnosticsDetail::WriteLogRecord(
        DiagnosticsDetail::DiagnosticsSeverity::Info,
        eventName,
        message,
        details);
}

void LogDiagnosticsWarning(
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details)
{
    DiagnosticsDetail::WriteLogRecord(
        DiagnosticsDetail::DiagnosticsSeverity::Warning,
        eventName,
        message,
        details);
}

void LogDiagnosticsError(
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details)
{
    DiagnosticsDetail::WriteLogRecord(
        DiagnosticsDetail::DiagnosticsSeverity::Error,
        eventName,
        message,
        details);
}

void LogDiagnosticsException(
    std::wstring_view eventName,
    std::wstring_view message,
    winrt::hresult_error const& error)
{
    DiagnosticsDetail::WriteLogRecord(
        DiagnosticsDetail::DiagnosticsSeverity::Error,
        eventName,
        message,
        DiagnosticsDetail::HrResultDetails(error));
}

void LogDiagnosticsException(
    std::wstring_view eventName,
    std::wstring_view message,
    std::exception const& error)
{
    DiagnosticsDetail::WriteLogRecord(
        DiagnosticsDetail::DiagnosticsSeverity::Error,
        eventName,
        message,
        winrt::to_hstring(error.what()).c_str());
}

void LogDiagnosticsUnknownException(
    std::wstring_view eventName,
    std::wstring_view message)
{
    DiagnosticsDetail::WriteLogRecord(
        DiagnosticsDetail::DiagnosticsSeverity::Error,
        eventName,
        message,
        L"Unknown native exception.");
}

std::wstring DiagnosticsEtwProviderName()
{
    return DiagnosticsDetail::kDiagnosticsEtwProviderName;
}

std::wstring DiagnosticsLogsPath()
{
    DiagnosticsDetail::EnsureInitialized();

    auto& runtime = DiagnosticsDetail::Runtime();
    std::lock_guard const lock(runtime.mutex);
    return runtime.logsRoot.native();
}

std::wstring DiagnosticsSessionLogPath()
{
    DiagnosticsDetail::EnsureInitialized();

    auto& runtime = DiagnosticsDetail::Runtime();
    std::lock_guard const lock(runtime.mutex);
    return runtime.activeLogPath.native();
}

std::wstring DiagnosticsDumpPath()
{
    DiagnosticsDetail::EnsureInitialized();

    auto& runtime = DiagnosticsDetail::Runtime();
    std::lock_guard const lock(runtime.mutex);
    return runtime.dumpsRoot.native();
}
} // namespace Stereo2Spatial
