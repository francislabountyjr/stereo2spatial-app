#pragma once

#include "Shell/Catalog/CatalogCollectionPresenter.h"
#include "Shell/Snapshot/SnapshotPublicationCommands.h"

#include <functional>
#include <string_view>

#include <winrt/Microsoft.UI.Dispatching.h>

namespace Stereo2Spatial
{
struct ShellSnapshotPublicationRuntimeServices
{
    ShellSnapshotPublicationOperationState& operationState;
    ShellSnapshotState& snapshotState;
    uint32_t initialLibraryTrackCount = 0;
    uint32_t initialHistoryJobCount = 0;
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    std::function<ShellCatalogCollectionPresenterContext()> buildCatalogCollectionPresenterContext;
    std::function<void()> restoreSelectionsFromSnapshot;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void()> raiseSnapshotPropertyChanges;
    std::function<void()> raiseProjectionPropertyChanges;
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void()> raisePlaybackPropertyChanges;
    std::function<void()> raiseGenerationPropertyChanges;
    std::function<void()> maybeLoadMoreLibraryTracks;
    std::function<void()> maybeLoadMoreHistoryJobs;
};

ShellSnapshotPublicationCommandContext BuildShellSnapshotPublicationCommandContext(
    ShellSnapshotPublicationRuntimeServices const& services);
} // namespace Stereo2Spatial
