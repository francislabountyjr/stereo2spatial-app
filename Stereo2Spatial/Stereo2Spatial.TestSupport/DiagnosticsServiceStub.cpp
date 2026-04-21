#include "Diagnostics/DiagnosticsService.h"

#include <filesystem>
#include <system_error>

namespace
{
std::filesystem::path StubDiagnosticsRoot()
{
    std::error_code error;
    auto root = std::filesystem::temp_directory_path(error);
    if (error)
    {
        root.clear();
    }

    return root / "Stereo2SpatialPackagedUITests";
}
} // namespace

namespace Stereo2Spatial
{
void InitializeDiagnostics()
{
}

void ShutdownDiagnostics() noexcept
{
}

bool DiagnosticsStartupTracingEnabled()
{
    return true;
}

bool DiagnosticsCrashDumpsEnabled()
{
    return false;
}

std::wstring DiagnosticsSettingStorageKey(std::wstring_view key)
{
    return std::wstring(key);
}

void RefreshDiagnosticsLocalDumpPolicy() noexcept
{
}

void LogDiagnosticsInfo(
    std::wstring_view,
    std::wstring_view,
    std::wstring_view)
{
}

void LogDiagnosticsWarning(
    std::wstring_view,
    std::wstring_view,
    std::wstring_view)
{
}

void LogDiagnosticsError(
    std::wstring_view,
    std::wstring_view,
    std::wstring_view)
{
}

void LogDiagnosticsException(
    std::wstring_view,
    std::wstring_view,
    winrt::hresult_error const&)
{
}

void LogDiagnosticsException(
    std::wstring_view,
    std::wstring_view,
    std::exception const&)
{
}

void LogDiagnosticsUnknownException(
    std::wstring_view,
    std::wstring_view)
{
}

std::wstring DiagnosticsEtwProviderName()
{
    return L"Stereo2Spatial.Diagnostics";
}

std::wstring DiagnosticsLogsPath()
{
    return (StubDiagnosticsRoot() / "logs").native();
}

std::wstring DiagnosticsSessionLogPath()
{
    return (StubDiagnosticsRoot() / "logs" / "session.log").native();
}

std::wstring DiagnosticsDumpPath()
{
    return (StubDiagnosticsRoot() / "dumps").native();
}

DiagnosticsExportResult ExportDiagnosticsPackage(std::filesystem::path const& exportRoot)
{
    return DiagnosticsExportResult{
        .packagePath = exportRoot / "diagnostics-stub.zip",
        .logFileCount = 0,
        .dumpFileCount = 0,
    };
}
} // namespace Stereo2Spatial
