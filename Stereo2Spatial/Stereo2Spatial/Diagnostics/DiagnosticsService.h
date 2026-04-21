#pragma once

#include <exception>
#include <filesystem>
#include <string>
#include <string_view>

#include <winrt/base.h>

namespace Stereo2Spatial
{
struct DiagnosticsExportResult
{
    std::filesystem::path packagePath;
    size_t logFileCount = 0;
    size_t dumpFileCount = 0;
};

void InitializeDiagnostics();
void ShutdownDiagnostics() noexcept;
bool DiagnosticsStartupTracingEnabled();
bool DiagnosticsCrashDumpCollectionSupported();
bool DiagnosticsCrashDumpsEnabled();
std::wstring DiagnosticsSettingStorageKey(std::wstring_view key);
void RefreshDiagnosticsLocalDumpPolicy() noexcept;

void LogDiagnosticsInfo(
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details = {});
void LogDiagnosticsWarning(
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details = {});
void LogDiagnosticsError(
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details = {});
void LogDiagnosticsException(
    std::wstring_view eventName,
    std::wstring_view message,
    winrt::hresult_error const& error);
void LogDiagnosticsException(
    std::wstring_view eventName,
    std::wstring_view message,
    std::exception const& error);
void LogDiagnosticsUnknownException(
    std::wstring_view eventName,
    std::wstring_view message);

std::wstring DiagnosticsEtwProviderName();
std::wstring DiagnosticsLogsPath();
std::wstring DiagnosticsSessionLogPath();
std::wstring DiagnosticsDumpPath();
DiagnosticsExportResult ExportDiagnosticsPackage(std::filesystem::path const& exportRoot);
} // namespace Stereo2Spatial
