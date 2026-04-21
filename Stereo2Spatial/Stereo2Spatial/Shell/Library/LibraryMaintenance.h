#pragma once

#include <functional>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
using LibraryMaintenanceCancellationCallback = std::function<bool()>;

class LibraryMaintenanceOperationCancelledException : public std::runtime_error
{
  public:
    using std::runtime_error::runtime_error;
};

struct ShellLibraryRootImportResult
{
    std::wstring importedRootPath;
    std::wstring displayName;
    size_t scanFailureCount = 0;
};

struct ShellLibraryRescanResult
{
    size_t scanFailureCount = 0;
};

struct ShellLibraryRootRemovalResult
{
    std::wstring removedRootPath;
    std::wstring displayName;
    size_t removedTrackCount = 0;
    size_t removedQueueJobCount = 0;
};

struct ShellLibraryRootImportExecutionResult
{
    std::wstring importedRootPath;
    std::wstring displayName;
    size_t scanFailureCount = 0;
    std::wstring errorSummary;
};

struct ShellLibraryRescanExecutionResult
{
    size_t scanFailureCount = 0;
    std::wstring errorSummary;
};

struct ShellLibraryRootRemovalExecutionResult
{
    std::wstring removedRootPath;
    std::wstring displayName;
    size_t removedTrackCount = 0;
    size_t removedQueueJobCount = 0;
    std::wstring errorSummary;
};

[[nodiscard]] ShellLibraryRootImportResult ImportLibraryRoot(
    std::wstring_view stateRootPath,
    std::filesystem::path const& sourceRoot,
    LibraryMaintenanceCancellationCallback const& cancellationCallback = {});
[[nodiscard]] ShellLibraryRootRemovalResult UntrackLibraryRoot(
    std::wstring_view stateRootPath,
    std::wstring_view rootPath);
[[nodiscard]] ShellLibraryRescanResult RescanIndexedLibrary(
    std::wstring_view stateRootPath,
    LibraryMaintenanceCancellationCallback const& cancellationCallback = {});
[[nodiscard]] ShellLibraryRootImportExecutionResult ExecuteLibraryRootImport(
    std::wstring_view stateRootPath,
    std::filesystem::path const& sourceRoot,
    LibraryMaintenanceCancellationCallback const& cancellationCallback = {});
[[nodiscard]] ShellLibraryRootRemovalExecutionResult ExecuteLibraryRootRemoval(
    std::wstring_view stateRootPath,
    std::wstring_view rootPath);
[[nodiscard]] ShellLibraryRescanExecutionResult ExecuteLibraryRescan(
    std::wstring_view stateRootPath,
    LibraryMaintenanceCancellationCallback const& cancellationCallback = {});
[[nodiscard]] std::wstring BuildLibraryImportSummary(
    std::wstring_view displayName,
    size_t scanFailureCount);
[[nodiscard]] std::wstring BuildLibraryRescanSummary(size_t scanFailureCount);
[[nodiscard]] std::wstring BuildLibraryRootRemovalSummary(
    std::wstring_view displayName,
    size_t removedTrackCount,
    size_t removedQueueJobCount);
} // namespace Stereo2Spatial
