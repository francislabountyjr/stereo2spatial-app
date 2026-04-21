#include "Shell/Library/LibraryMaintenance.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Data/LibraryStateDatabase.h"
#include "Infrastructure/PathSecurity.h"
#include "Infrastructure/TextUtilities.h"

#include <stdexcept>

namespace
{
namespace fs = std::filesystem;

std::wstring DisplayNameForPath(fs::path const& path, std::wstring_view fallback)
{
    return ::Stereo2Spatial::DisplayNameForPath(path, fallback);
}

void ThrowIfPathIsNotDirectory(fs::path const& path, char const* errorMessage)
{
    std::error_code error;
    if (!fs::exists(path, error) || error || !fs::is_directory(path, error))
    {
        throw std::runtime_error(errorMessage);
    }
}

std::wstring ToWideMessage(std::exception const& error)
{
    return ::Stereo2Spatial::ToWideMessage(error);
}

void ThrowIfLibraryMaintenanceCancelled(
    Stereo2Spatial::LibraryMaintenanceCancellationCallback const& cancellationCallback,
    char const* detail = "Library maintenance was cancelled.")
{
    if (cancellationCallback && cancellationCallback())
    {
        throw Stereo2Spatial::LibraryMaintenanceOperationCancelledException(detail);
    }
}
} // namespace

namespace Stereo2Spatial
{
ShellLibraryRootImportResult ImportLibraryRoot(
    std::wstring_view stateRootPath,
    fs::path const& sourceRoot,
    LibraryMaintenanceCancellationCallback const& cancellationCallback)
{
    ThrowIfLibraryMaintenanceCancelled(
        cancellationCallback,
        "Library import was cancelled before scanning started.");
    auto const normalizedSourceRoot = sourceRoot.lexically_normal();
    ThrowIfPathIsNotDirectory(normalizedSourceRoot, "The selected library folder is no longer available.");

    AddLibraryRoot(stateRootPath, normalizedSourceRoot.native(), cancellationCallback);

    ShellLibraryRootImportResult result;
    result.importedRootPath = normalizedSourceRoot.native();
    result.displayName = DisplayNameForPath(normalizedSourceRoot, L"library");
    result.scanFailureCount = CountLibraryScanFailuresForRoot(
        stateRootPath,
        normalizedSourceRoot.native());
    return result;
}

ShellLibraryRootRemovalResult UntrackLibraryRoot(
    std::wstring_view stateRootPath,
    std::wstring_view rootPath)
{
    auto const removed = RemoveLibraryRoot(stateRootPath, rootPath);

    ShellLibraryRootRemovalResult result;
    result.removedRootPath = removed.removedRootPath;
    result.displayName = removed.displayName;
    result.removedTrackCount = removed.removedTrackCount;
    result.removedQueueJobCount = removed.removedQueueJobCount;
    return result;
}

ShellLibraryRescanResult RescanIndexedLibrary(
    std::wstring_view stateRootPath,
    LibraryMaintenanceCancellationCallback const& cancellationCallback)
{
    ThrowIfLibraryMaintenanceCancelled(
        cancellationCallback,
        "Library refresh was cancelled before scanning started.");
    RescanLibraryRoots(stateRootPath, cancellationCallback);

    ShellLibraryRescanResult result;
    result.scanFailureCount = CountLibraryScanFailures(stateRootPath);
    return result;
}

ShellLibraryRootImportExecutionResult ExecuteLibraryRootImport(
    std::wstring_view const stateRootPath,
    fs::path const& sourceRoot,
    LibraryMaintenanceCancellationCallback const& cancellationCallback)
{
    ShellLibraryRootImportExecutionResult result;
    try
    {
        auto const imported = ImportLibraryRoot(
            stateRootPath,
            sourceRoot,
            cancellationCallback);
        result.importedRootPath = imported.importedRootPath;
        result.displayName = imported.displayName;
        result.scanFailureCount = imported.scanFailureCount;
    }
    catch (LibraryMaintenanceOperationCancelledException const&)
    {
        LogDiagnosticsInfo(
            L"library.import_cancelled",
            L"Importing a library root was cancelled.");
        result.errorSummary = L"Library import cancelled.";
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"library.import",
            L"Importing a library root failed.",
            error);
        result.errorSummary = L"Failed to add library root: " + ToWideMessage(error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"library.import",
            L"Importing a library root failed.");
        result.errorSummary = L"Failed to add library root.";
    }

    return result;
}

ShellLibraryRootRemovalExecutionResult ExecuteLibraryRootRemoval(
    std::wstring_view const stateRootPath,
    std::wstring_view const rootPath)
{
    ShellLibraryRootRemovalExecutionResult result;
    try
    {
        auto const removed = UntrackLibraryRoot(stateRootPath, rootPath);
        result.removedRootPath = removed.removedRootPath;
        result.displayName = removed.displayName;
        result.removedTrackCount = removed.removedTrackCount;
        result.removedQueueJobCount = removed.removedQueueJobCount;
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"library.remove_root",
            L"Removing a library root failed.",
            error);
        result.errorSummary = L"Failed to remove library root: " + ToWideMessage(error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"library.remove_root",
            L"Removing a library root failed.");
        result.errorSummary = L"Failed to remove library root.";
    }

    return result;
}

ShellLibraryRescanExecutionResult ExecuteLibraryRescan(
    std::wstring_view const stateRootPath,
    LibraryMaintenanceCancellationCallback const& cancellationCallback)
{
    ShellLibraryRescanExecutionResult result;
    try
    {
        auto const rescan = RescanIndexedLibrary(stateRootPath, cancellationCallback);
        result.scanFailureCount = rescan.scanFailureCount;
    }
    catch (LibraryMaintenanceOperationCancelledException const&)
    {
        LogDiagnosticsInfo(
            L"library.rescan_cancelled",
            L"Library refresh was cancelled.");
        result.errorSummary = L"Library refresh cancelled. Completed updates were kept.";
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"library.rescan",
            L"Rescanning library roots failed.",
            error);
        result.errorSummary = L"Failed to rescan library roots: " + ToWideMessage(error);
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"library.rescan",
            L"Rescanning library roots failed.");
        result.errorSummary = L"Failed to rescan library roots.";
    }

    return result;
}

std::wstring BuildLibraryImportSummary(
    std::wstring_view displayName,
    size_t scanFailureCount)
{
    auto summary = std::wstring(L"Added library root: ");
    summary += displayName;
    summary += L".";
    if (scanFailureCount > 0)
    {
        summary += L" " + std::to_wstring(scanFailureCount) +
                   L" source file(s) need repair before they can be indexed.";
    }

    return summary;
}

std::wstring BuildLibraryRescanSummary(size_t scanFailureCount)
{
    auto summary = std::wstring(L"Rescanned the library roots and refreshed track status.");
    if (scanFailureCount > 0)
    {
        summary += L" " + std::to_wstring(scanFailureCount) +
                   L" source file(s) still need repair before they can be indexed.";
    }

    return summary;
}

std::wstring BuildLibraryRootRemovalSummary(
    std::wstring_view const displayName,
    size_t const removedTrackCount,
    size_t const removedQueueJobCount)
{
    auto summary = std::wstring(L"Stopped tracking library root: ");
    summary += displayName;
    summary += L". Removed ";
    summary += std::to_wstring(removedTrackCount);
    summary += L" track(s)";
    if (removedQueueJobCount > 0)
    {
        summary += L" and ";
        summary += std::to_wstring(removedQueueJobCount);
        summary += L" queued job(s)";
    }
    summary += L" from the app. Files and activity history were left untouched.";
    return summary;
}
} // namespace Stereo2Spatial
