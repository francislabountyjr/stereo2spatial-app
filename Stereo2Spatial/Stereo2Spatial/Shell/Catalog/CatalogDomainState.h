#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>

#include "Shell/Catalog/CatalogCollectionPresenter.h"
#include "Shell/Catalog/CatalogProjectionCommands.h"
#include "Shell/Library/LibraryQueueCommands.h"
#include "Shell/Refresh/RefreshCoordinator.h"
#include "Shell/Snapshot/SnapshotPublicationCommands.h"
#include "Shell/Snapshot/SnapshotState.h"
#include "Shell/Composition/ShellViewportInteractionHandlers.h"

namespace Stereo2Spatial
{
struct ShellCatalogDomainState
{
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryRootItem> libraryRoots{
        winrt::single_threaded_observable_vector<winrt::Stereo2Spatial::LibraryRootItem>()};
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryTrackItem> libraryTracks{
        winrt::single_threaded_observable_vector<winrt::Stereo2Spatial::LibraryTrackItem>()};
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryQueueItem> libraryQueue{
        winrt::single_threaded_observable_vector<winrt::Stereo2Spatial::LibraryQueueItem>()};
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::HistoryJobItem> historyJobs{
        winrt::single_threaded_observable_vector<winrt::Stereo2Spatial::HistoryJobItem>()};
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::ModelInventoryItem> modelInventory{
        winrt::single_threaded_observable_vector<winrt::Stereo2Spatial::ModelInventoryItem>()};
    winrt::Stereo2Spatial::LibraryTrackItem selectedLibraryTrack{nullptr};
    std::wstring searchQuery;
    int64_t selectedLibraryTrackId = 0;
    std::vector<int64_t> selectedLibraryTrackIds;
    ShellSnapshotState snapshotState;
    ShellRefreshCoordinator refreshCoordinator;
    ShellCatalogCollectionPresenterState collectionPresenterState;
    ShellCatalogProjectionOperationState projectionOperationState;
    ShellSnapshotPublicationOperationState snapshotPublicationOperationState;
    ShellCatalogViewportInteractionState viewportInteractionState;
    ShellLibraryQueueOperationState libraryQueueOperationState;
};
} // namespace Stereo2Spatial
