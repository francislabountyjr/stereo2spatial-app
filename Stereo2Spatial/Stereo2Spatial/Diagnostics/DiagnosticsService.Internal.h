#pragma once

#include "DiagnosticsService.h"

#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include <winrt/base.h>

namespace Stereo2Spatial::DiagnosticsDetail
{
namespace fs = std::filesystem;

inline constexpr wchar_t kDiagnosticsEtwProviderName[] = L"Stereo2Spatial.Diagnostics";

enum class DiagnosticsSeverity
{
    Info,
    Warning,
    Error,
};

struct DiagnosticsRuntime
{
    std::mutex mutex;
    bool initialized = false;
    std::wstring sessionId;
    std::wstring processImageName;
    std::wstring packageVersion;
    std::wstring packageFullName;
    fs::path processImagePath;
    fs::path logsRoot;
    fs::path dumpsRoot;
    fs::path activeLogPath;
    uint32_t activeLogSegment = 0;
    bool providerRegistered = false;
};

struct LocalDumpsPolicyResult
{
    bool supported = true;
    bool enabled = false;
    std::wstring errorText;
};

DiagnosticsRuntime& Runtime();
std::wstring ResolveDiagnosticsRootPath();
std::wstring ProcessImagePath();
std::wstring PackageVersionString();
std::wstring PackageFullName();
std::wstring SessionToken();
std::wstring ResolveStateRootPath();
std::wstring SettingStorageKey(std::wstring_view key);
bool StartupTracingEnabled();
bool CrashDumpCollectionSupported();
bool CrashDumpCollectionEnabled();
std::wstring UtcTimestamp(bool compact);
std::string ToUtf8(std::wstring_view value);
std::wstring ToWide(std::string_view value);
std::wstring EscapeJson(std::wstring_view value);
std::wstring SanitizeDiagnosticsTextForExport(std::wstring_view value);
std::wstring SanitizeDiagnosticsTextForStorage(std::wstring_view value);
char const* SeverityToken(DiagnosticsSeverity severity);
std::string JsonQuoted(std::wstring_view value);
fs::path SegmentLogPath(DiagnosticsRuntime const& runtime, uint32_t segment);
std::wstring RedactedRootPath(fs::path const& rootPath);
std::wstring RedactedSourcePath(fs::path const& rootPath, fs::path const& sourcePath);
LocalDumpsPolicyResult ApplyLocalDumpsPolicyLocked(DiagnosticsRuntime const& runtime);
void EnsureInitialized();
void WriteLogRecord(
    DiagnosticsSeverity severity,
    std::wstring_view eventName,
    std::wstring_view message,
    std::wstring_view details);
std::wstring HrResultDetails(winrt::hresult_error const& error);

void RedactPathsInJsonValue(
    nlohmann::json& value,
    std::string_view keyHint = {});
void CopySanitizedJsonLogForExport(
    fs::path const& sourcePath,
    fs::path const& destinationPath);
fs::path MakeUniqueExportDirectory(fs::path const& exportRoot);
std::vector<fs::path> CopyMatchingFiles(
    fs::path const& sourceRoot,
    fs::path const& destinationRoot,
    std::wstring_view extension);
std::optional<fs::path> WriteLibraryScanFailuresReport(
    fs::path const& packagePath,
    std::wstring_view stateRootPath);
std::string BuildExportManifest(
    DiagnosticsRuntime const& runtime,
    fs::path const& packagePath,
    std::vector<fs::path> const& copiedLogs,
    std::vector<fs::path> const& copiedDumps,
    std::optional<fs::path> const& libraryScanFailuresReport);
} // namespace Stereo2Spatial::DiagnosticsDetail
