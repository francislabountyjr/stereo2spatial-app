#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include <algorithm>
#include <utility>

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellCatalogCollectionPresenterContext ShellView::BuildCatalogCollectionPresenterContext()
{
    return ::Stereo2Spatial::ShellCatalogCollectionPresenterContext{
        .state = m_catalogDomainState.collectionPresenterState,
        .libraryRoots = m_catalogDomainState.libraryRoots,
        .libraryTracks = m_catalogDomainState.libraryTracks,
        .libraryQueue = m_catalogDomainState.libraryQueue,
        .historyJobs = m_catalogDomainState.historyJobs,
        .modelInventory = m_catalogDomainState.modelInventory,
        .selectedLibraryTrackId =
            [this]()
        {
            return m_catalogDomainState.selectedLibraryTrackId;
        },
        .selectedLibraryTrackIds =
            [this]()
        {
            return m_catalogDomainState.selectedLibraryTrackIds;
        },
        .nowPlayingTrackId =
            [this]()
        {
            return m_playbackDomainState.playbackCoordinator.State().nowPlayingTrackId;
        },
        .notifyVisibleLibraryTrackUpdated =
            [this](int64_t const trackId)
        {
            if (trackId == m_catalogDomainState.selectedLibraryTrackId)
            {
                RaisePlaybackPropertyChanges();
            }

            if (std::find(
                    m_catalogDomainState.selectedLibraryTrackIds.begin(),
                    m_catalogDomainState.selectedLibraryTrackIds.end(),
                    trackId) != m_catalogDomainState.selectedLibraryTrackIds.end())
            {
                RaiseLibraryPropertyChanges();
            }
        },
    };
}
} // namespace winrt::Stereo2Spatial::implementation
