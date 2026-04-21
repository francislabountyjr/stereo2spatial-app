#include "Shell/Settings/DiagnosticsWorkflow.h"

#include "Diagnostics/DiagnosticsService.h"

#include <filesystem>

namespace
{
namespace fs = std::filesystem;
}

namespace Stereo2Spatial
{
std::wstring BuildOpenDiagnosticsFolderSummary(
    ShellDiagnosticsFolderTarget const target,
    bool const launched)
{
    switch (target)
    {
    case ShellDiagnosticsFolderTarget::LogsRoot:
        return launched
                   ? std::wstring{L"Opened the diagnostics logs folder."}
                   : std::wstring{L"Windows did not open the diagnostics logs folder."};
    case ShellDiagnosticsFolderTarget::StateRoot:
    default:
        return launched
                   ? std::wstring{L"Opened the app storage folder."}
                   : std::wstring{L"Windows did not open the app storage folder."};
    }
}

std::wstring BuildOpenDiagnosticsFolderFailureSummary(
    ShellDiagnosticsFolderTarget const target)
{
    switch (target)
    {
    case ShellDiagnosticsFolderTarget::LogsRoot:
        return L"Couldn't open the diagnostics logs folder.";
    case ShellDiagnosticsFolderTarget::StateRoot:
    default:
        return L"Couldn't open the app storage folder.";
    }
}

ShellDiagnosticsExportWorkflowResult ExecuteDiagnosticsExport(std::wstring_view const exportRoot)
{
    LogDiagnosticsInfo(
        L"diagnostics.export_requested",
        L"Diagnostics package export requested.",
        L"destination=" + std::wstring(exportRoot));

    auto const result = ExportDiagnosticsPackage(fs::path(exportRoot));
    LogDiagnosticsInfo(
        L"diagnostics.exported",
        L"Diagnostics package export completed.",
        L"path=" + result.packagePath.native() +
            L"; logs=" + std::to_wstring(result.logFileCount) +
            L"; dumps=" + std::to_wstring(result.dumpFileCount));

    return ShellDiagnosticsExportWorkflowResult{
        .exportedPackagePath = result.packagePath.native(),
        .exportedLogCount = result.logFileCount,
        .exportedDumpCount = result.dumpFileCount,
    };
}

std::wstring BuildDiagnosticsExportSuccessSummary(
    size_t const exportedLogCount,
    size_t const exportedDumpCount)
{
    return L"Exported diagnostics package with " +
           std::to_wstring(exportedLogCount) +
           L" log file(s) and " +
           std::to_wstring(exportedDumpCount) +
           L" dump file(s).";
}

void ApplyCrashDumpCollectionSetting(bool const enabled)
{
    RefreshDiagnosticsLocalDumpPolicy();
    LogDiagnosticsInfo(
        L"diagnostics.crash_dump_setting",
        enabled
            ? L"Crash dump collection enabled."
            : L"Crash dump collection disabled.");
}
} // namespace Stereo2Spatial
