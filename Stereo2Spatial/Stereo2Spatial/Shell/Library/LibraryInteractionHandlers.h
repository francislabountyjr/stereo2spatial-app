#pragma once

#include "Shell/Library/LibraryQueueCommands.h"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellLibraryRootActionTarget
{
    std::wstring rootPath;
    std::wstring displayName;
};

struct ShellHistoryJobActionTarget
{
    int64_t historyJobId = 0;
    std::wstring title;
};

struct ShellLibraryTrackBulkSelectionResult
{
    bool selectionApplied = false;
    uint32_t selectedCount = 0;
};

struct ShellLibraryInteractionContext
{
    std::function<bool()> hasLibraryTracks;
    std::function<bool()> librarySearchActive;
    std::function<size_t()> latestLibraryTrackTotalCount;
    std::function<size_t()> totalProjectedLibraryTrackCount;
    std::function<winrt::Windows::Foundation::IAsyncAction(uint32_t desiredCount)> ensureLibraryTracksLoadedAsync;
    std::function<void(uint32_t desiredCount)> ensureLibraryTrackVisibleCount;
    std::function<ShellLibraryTrackBulkSelectionResult()> selectAllVisibleLibraryTracks;
    std::function<void()> clearLibraryTrackSelection;
    std::function<void(int64_t trackId)> queueLibraryTrackGeneration;
    std::function<winrt::Windows::Foundation::IAsyncAction(int64_t trackId)>
        queueLibraryTrackGenerationWithOverrides;
    std::function<void(std::wstring rootPath, std::wstring displayName)> removeLibraryRoot;
    std::function<void()> queueSelectedLibraryTracks;
    std::function<winrt::Windows::Foundation::IAsyncAction()>
        queueSelectedLibraryTracksWithOverrides;
    std::function<void(bool deleteSpatialArtifacts, bool deleteBinauralArtifacts)> deleteSelectedLibraryArtifacts;
    std::function<void(int64_t queueJobId, ShellLibraryQueueMutationAction action)> modifyLibraryQueueJob;
    std::function<void(int64_t historyJobId, std::wstring title)> removeHistoryJob;
    std::function<void()> clearHistory;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
};

[[nodiscard]] std::optional<int64_t> TryResolveLibraryTrackActionTrackId(
    winrt::Windows::Foundation::IInspectable const& sender);
[[nodiscard]] std::optional<ShellLibraryRootActionTarget> TryResolveLibraryRootActionTarget(
    winrt::Windows::Foundation::IInspectable const& sender);
[[nodiscard]] std::optional<int64_t> TryResolveLibraryQueueJobActionId(
    winrt::Windows::Foundation::IInspectable const& sender);
[[nodiscard]] std::optional<ShellHistoryJobActionTarget> TryResolveHistoryJobActionTarget(
    winrt::Windows::Foundation::IInspectable const& sender);

winrt::Windows::Foundation::IAsyncAction ExecuteSelectAllLibraryTracksInteractionAsync(
    ShellLibraryInteractionContext context);
void ExecuteClearLibraryTrackSelectionInteraction(
    ShellLibraryInteractionContext const& context);
void ExecuteQueueLibraryTrackInteraction(
    ShellLibraryInteractionContext const& context,
    int64_t trackId);
winrt::Windows::Foundation::IAsyncAction ExecuteQueueLibraryTrackWithGenerationSettingsInteractionAsync(
    ShellLibraryInteractionContext const& context,
    int64_t trackId);
void ExecuteRemoveLibraryRootInteraction(
    ShellLibraryInteractionContext const& context,
    std::optional<ShellLibraryRootActionTarget> const& target);
void ExecuteQueueSelectedLibraryTracksInteraction(
    ShellLibraryInteractionContext const& context);
winrt::Windows::Foundation::IAsyncAction ExecuteQueueSelectedLibraryTracksWithGenerationSettingsInteractionAsync(
    ShellLibraryInteractionContext const& context);
void ExecuteDeleteSelectedSpatialArtifactsInteraction(
    ShellLibraryInteractionContext const& context);
void ExecuteDeleteSelectedBinauralArtifactsInteraction(
    ShellLibraryInteractionContext const& context);
void ExecuteModifyLibraryQueueJobInteraction(
    ShellLibraryInteractionContext const& context,
    int64_t queueJobId,
    ShellLibraryQueueMutationAction action);
void ExecuteRemoveHistoryJobInteraction(
    ShellLibraryInteractionContext const& context,
    std::optional<ShellHistoryJobActionTarget> const& target);
void ExecuteClearHistoryInteraction(
    ShellLibraryInteractionContext const& context);
} // namespace Stereo2Spatial
