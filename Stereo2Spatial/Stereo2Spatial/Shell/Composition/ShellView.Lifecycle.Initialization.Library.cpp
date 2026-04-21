#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryInteractionHandlers.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Playback/PlaybackCommands.h"
#include "Shell/Playback/PlaybackInteractionHandlers.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"
#include "Shell/Composition/ShellViewportInteractionHandlers.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::AttachLibraryCommandHandlers()
{
    auto const weak = get_weak();

    m_shellLibraryActionCommands->AttachLibraryInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildLibraryInteractionContext();
            }

            return ::Stereo2Spatial::ShellLibraryInteractionContext{};
        });
    m_shellLibraryActionCommands->AttachPlaybackInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildPlaybackInteractionContext();
            }

            return ::Stereo2Spatial::ShellPlaybackInteractionContext{};
        });

    m_shellLibrarySelectionCommands->AttachSectionReadAccess(m_shellSectionReadAccess);
    m_shellLibrarySelectionCommands->AttachCatalogReadAccess(m_shellCatalogReadAccess);
    m_shellLibrarySelectionCommands->AttachLibraryInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildLibraryInteractionContext();
            }

            return ::Stereo2Spatial::ShellLibraryInteractionContext{};
        });
    m_shellLibrarySelectionCommands->AttachSelectionInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildSelectionInteractionContext();
            }

            return ::Stereo2Spatial::ShellSelectionInteractionContext{};
        });
    m_shellLibrarySelectionCommands->AttachLibraryTrackViewportInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildLibraryTrackViewportInteractionContext();
            }

            return ::Stereo2Spatial::ShellListViewportInteractionContext{};
        });
    m_shellLibrarySelectionCommands->AttachLoadLibraryTracksViewportHandler(
        [weak](
            ::Stereo2Spatial::ShellListViewportInteractionContext const& context,
            winrt::Windows::Foundation::IInspectable const& viewport)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteListViewportLoadedInteraction(
                    self->m_catalogDomainState.viewportInteractionState.libraryTracks,
                    context,
                    viewport);
            }
        });
    m_shellLibrarySelectionCommands->AttachUnloadLibraryTracksViewportHandler(
        [weak](::Stereo2Spatial::ShellListViewportInteractionContext const& context)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteListViewportUnloadedInteraction(
                    self->m_catalogDomainState.viewportInteractionState.libraryTracks,
                    context);
            }
        });
    m_shellLibrarySelectionCommands->AttachApplyLibraryTrackSelectionChangedHandler(
        [weak](
            ::Stereo2Spatial::ShellSelectionInteractionContext const& context,
            winrt::Windows::Foundation::IInspectable const& selectedItem,
            winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
            winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteLibraryTrackSelectionChangedInteraction(
                    context,
                    self->m_catalogDomainState.selectedLibraryTrack,
                    self->m_catalogDomainState.selectedLibraryTrackId,
                    self->m_catalogDomainState.selectedLibraryTrackIds,
                    selectedItem,
                    addedItems,
                    selectedItems,
                    true);
            }
        });
    m_shellLibrarySelectionCommands->AttachSyncSelectedLibraryTrackIdsHandler(
        [weak](
            ::Stereo2Spatial::ShellSelectionInteractionContext const& context,
            winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::SyncSelectedLibraryTrackIdsFromItems(
                    context,
                    self->m_catalogDomainState.selectedLibraryTrackIds,
                    selectedItems);
            }
        });
    m_shellLibrarySelectionCommands->AttachSetSelectedLibraryTrackHandler(
        [weak](
            ::Stereo2Spatial::ShellSelectionInteractionContext const& context,
            winrt::Windows::Foundation::IInspectable const& value,
            bool announceSelection)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteSelectedLibraryTrackInteraction(
                    context,
                    self->m_catalogDomainState.selectedLibraryTrack,
                    self->m_catalogDomainState.selectedLibraryTrackId,
                    value,
                    announceSelection);
            }
        });
    m_shellLibrarySelectionCommands->AttachClearSelectedLibraryTrackHandler(
        [weak](
            ::Stereo2Spatial::ShellSelectionInteractionContext const& context,
            bool announceSelection)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteClearSelectedLibraryTrackInteraction(
                    context,
                    self->m_catalogDomainState.selectedLibraryTrack,
                    self->m_catalogDomainState.selectedLibraryTrackId,
                    self->m_catalogDomainState.selectedLibraryTrackIds,
                    announceSelection);
            }
        });
    m_shellLibrarySelectionCommands->AttachRestoreLibraryTrackSelectionHandler(
        [weak](
            ::Stereo2Spatial::ShellSelectionInteractionContext const& context,
            std::optional<uint32_t> primaryLibraryTrackIndex,
            std::vector<int64_t> selectedLibraryTrackIds)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteRestoreSelectedLibraryTrackInteraction(
                    context,
                    self->m_catalogDomainState.selectedLibraryTrack,
                    self->m_catalogDomainState.selectedLibraryTrackId,
                    self->m_catalogDomainState.selectedLibraryTrackIds,
                    self->m_catalogDomainState.libraryTracks,
                    primaryLibraryTrackIndex,
                    std::move(selectedLibraryTrackIds));
            }
        });

    m_shellLibraryTracksListAdapter->AttachDependencies(
        m_shellCatalogReadAccess,
        m_shellLibrarySelectionCommands);
    m_shellPlaybackCommands->AttachPlaybackInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildPlaybackInteractionContext();
            }

            return ::Stereo2Spatial::ShellPlaybackInteractionContext{};
        });
}
} // namespace winrt::Stereo2Spatial::implementation
