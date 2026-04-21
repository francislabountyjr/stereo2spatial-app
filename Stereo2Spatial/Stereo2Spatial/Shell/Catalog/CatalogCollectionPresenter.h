#pragma once

#include "Shell/Catalog/Models/HistoryJobItem.h"
#include "Shell/Catalog/Models/LibraryQueueItem.h"
#include "Shell/Catalog/Models/LibraryRootItem.h"
#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "Shell/Catalog/Discovery/ShellDataDiscovery.h"

#include <cstdint>
#include <functional>
#include <vector>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>

namespace Stereo2Spatial
{
enum class ShellVisibleLibraryTrackUpdateResult : int
{
    NotVisible = 0,
    UpdatedInPlace = 1,
    RequiresRefresh = 2,
};

struct ShellCatalogCollectionPresenterState
{
    uint32_t visibleLibraryTrackCount = 0;
    uint32_t visibleHistoryJobCount = 0;
};

struct ShellCatalogCollectionPresenterContext
{
    ShellCatalogCollectionPresenterState& state;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryRootItem> libraryRoots;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryTrackItem> libraryTracks;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryQueueItem> libraryQueue;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::HistoryJobItem> historyJobs;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::ModelInventoryItem> modelInventory;
    std::function<int64_t()> selectedLibraryTrackId;
    std::function<std::vector<int64_t>()> selectedLibraryTrackIds;
    std::function<int64_t()> nowPlayingTrackId;
    std::function<void(int64_t trackId)> notifyVisibleLibraryTrackUpdated;
};

void ReconcileLibraryRootsCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<LibraryRootSnapshot> const& libraryRoots);
void ReconcileLibraryTracksCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<LibraryTrackSnapshot> const& libraryTracks,
    uint32_t initialVisibleCount);
void ReconcileLibraryQueueCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<LibraryQueueSnapshot> const& libraryQueue);
void ReconcileHistoryJobsCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<HistoryJobSnapshot> const& historyJobs,
    uint32_t initialVisibleCount);
void ReconcileModelInventoryCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<ModelInventorySnapshot> const& modelInventory);
[[nodiscard]] winrt::Stereo2Spatial::LibraryTrackItem FindVisibleLibraryTrackItem(
    ShellCatalogCollectionPresenterContext const& context,
    int64_t trackId);
[[nodiscard]] ShellVisibleLibraryTrackUpdateResult TryApplyVisibleLibraryTrackSnapshot(
    ShellCatalogCollectionPresenterContext const& context,
    int64_t trackId,
    LibraryTrackSnapshot const& snapshot);
} // namespace Stereo2Spatial
