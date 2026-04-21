#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
enum class ShellDiagnosticsFolderTarget
{
    StateRoot,
    LogsRoot,
};

[[nodiscard]] std::wstring BuildOpenDiagnosticsFolderSummary(
    ShellDiagnosticsFolderTarget target,
    bool launched);
[[nodiscard]] std::wstring BuildOpenDiagnosticsFolderFailureSummary(
    ShellDiagnosticsFolderTarget target);

struct ShellDiagnosticsExportWorkflowResult
{
    std::wstring exportedPackagePath;
    size_t exportedLogCount = 0;
    size_t exportedDumpCount = 0;
};

ShellDiagnosticsExportWorkflowResult ExecuteDiagnosticsExport(std::wstring_view exportRoot);
[[nodiscard]] std::wstring BuildDiagnosticsExportSuccessSummary(
    size_t exportedLogCount,
    size_t exportedDumpCount);

void ApplyCrashDumpCollectionSetting(bool enabled);
} // namespace Stereo2Spatial
