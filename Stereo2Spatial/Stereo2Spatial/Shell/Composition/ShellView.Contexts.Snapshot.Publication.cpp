#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Snapshot/SnapshotPublicationRuntimeFactory.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellSnapshotPublicationRuntimeServices ShellView::BuildSnapshotPublicationRuntimeServices()
{
    auto const dispatcher = DispatcherQueue();
    auto const weak = get_weak();
    return ::Stereo2Spatial::ShellSnapshotPublicationRuntimeServices{
        .operationState = m_catalogDomainState.snapshotPublicationOperationState,
        .snapshotState = m_catalogDomainState.snapshotState,
        .initialLibraryTrackCount = kInitialLibraryTrackPageSize,
        .initialHistoryJobCount = kInitialHistoryJobPageSize,
        .dispatcher = dispatcher,
        .buildCatalogCollectionPresenterContext =
            [this]()
        {
            return BuildCatalogCollectionPresenterContext();
        },
        .restoreSelectionsFromSnapshot =
            [this]()
        {
            ::Stereo2Spatial::ExecuteRestoreSelectionsFromSnapshot(
                BuildSelectionRestoreCommandContext());
        },
        .raisePropertyChanged =
            [this](std::wstring_view const propertyName)
        {
            RaisePropertyChanged(propertyName);
        },
        .raiseSnapshotPropertyChanges =
            [this]()
        {
            RaiseSnapshotPropertyChanges();
        },
        .raiseProjectionPropertyChanges =
            [this]()
        {
            RaiseProjectionPropertyChanges();
        },
        .raiseLibraryPropertyChanges =
            [this]()
        {
            RaiseLibraryPropertyChanges();
        },
        .raisePlaybackPropertyChanges =
            [this]()
        {
            RaisePlaybackPropertyChanges();
        },
        .raiseGenerationPropertyChanges =
            [this]()
        {
            RaiseGenerationPropertyChanges();
        },
        .maybeLoadMoreLibraryTracks =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->MaybeLoadMoreLibraryTracks();
            }
        },
        .maybeLoadMoreHistoryJobs =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->MaybeLoadMoreHistoryJobs();
            }
        },
    };
}

::Stereo2Spatial::ShellSnapshotPublicationCommandContext ShellView::BuildSnapshotPublicationCommandContext()
{
    return ::Stereo2Spatial::BuildShellSnapshotPublicationCommandContext(
        BuildSnapshotPublicationRuntimeServices());
}
} // namespace winrt::Stereo2Spatial::implementation
