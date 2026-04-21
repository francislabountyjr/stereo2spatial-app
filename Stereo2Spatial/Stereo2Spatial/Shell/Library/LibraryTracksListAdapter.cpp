#include "pch.h"

#include "Shell/Library/LibraryTracksListAdapter.h"

#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryInteractionHandlers.h"
#include "Shell/Composition/ShellViewportUtilities.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml::Controls;

namespace Stereo2Spatial
{
void ShellLibraryTracksListAdapter::AttachDependencies(
    std::shared_ptr<ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<ShellLibrarySelectionCommands> const& selectionCommands) noexcept
{
    if (m_catalogReadAccess.lock() == catalogReadAccess &&
        m_selectionCommands.lock() == selectionCommands)
    {
        return;
    }

    m_catalogReadAccess = catalogReadAccess;
    m_selectionCommands = selectionCommands;
}

void ShellLibraryTracksListAdapter::OnLibraryTrackListViewLoaded(
    winrt::Windows::Foundation::IInspectable const& sender) noexcept
{
    auto const listView = sender.try_as<ListView>();
    if (!listView)
    {
        return;
    }

    m_libraryTrackListView = winrt::make_weak(listView);

    auto const scrollViewer = ::Stereo2Spatial::FindDescendantScrollViewer(listView);
    if (!scrollViewer)
    {
        return;
    }

    if (auto const selectionCommands = m_selectionCommands.lock())
    {
        selectionCommands->LoadLibraryTracksViewport(scrollViewer);
    }
}

void ShellLibraryTracksListAdapter::OnLibraryTrackListViewUnloaded(
    winrt::Windows::Foundation::IInspectable const& sender) noexcept
{
    auto const unloadedListView = sender.try_as<ListView>();
    if (!unloadedListView ||
        CurrentLibraryTrackListView() == unloadedListView)
    {
        m_libraryTrackListView = {};
    }

    if (auto const selectionCommands = m_selectionCommands.lock())
    {
        selectionCommands->UnloadLibraryTracksViewport();
    }
}

void ShellLibraryTracksListAdapter::OnLibraryTrackSelectionChanged(
    winrt::Windows::Foundation::IInspectable const& sender,
    winrt::Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& args) noexcept
{
    auto const listView = sender.try_as<ListView>();
    if (!listView)
    {
        return;
    }

    if (auto const selectionCommands = m_selectionCommands.lock())
    {
        selectionCommands->ApplyLibraryTrackSelectionChanged(
            listView.SelectedItem(),
            args.AddedItems(),
            listView.SelectedItems());
    }
}

ShellLibraryTrackBulkSelectionResult ShellLibraryTracksListAdapter::SelectAllVisibleLibraryTracks() const
{
    auto result = ShellLibraryTrackBulkSelectionResult{};
    auto const selectionCommands = m_selectionCommands.lock();
    if (!selectionCommands)
    {
        return result;
    }

    auto const listView = CurrentLibraryTrackListView();
    if (!listView)
    {
        return result;
    }

    listView.SelectAll();
    selectionCommands->SyncSelectedLibraryTrackIds(listView.SelectedItems());
    result.selectionApplied = true;
    result.selectedCount = listView.SelectedItems().Size();
    if (result.selectedCount > 0)
    {
        selectionCommands->SetSelectedLibraryTrack(
            listView.SelectedItems().GetAt(0),
            false);
    }

    return result;
}

void ShellLibraryTracksListAdapter::ClearLibraryTrackSelection() const
{
    auto const selectionCommands = m_selectionCommands.lock();
    if (!selectionCommands)
    {
        return;
    }

    auto const listView = CurrentLibraryTrackListView();
    if (listView)
    {
        listView.SelectedItems().Clear();
    }

    selectionCommands->ClearSelectedLibraryTrack(false);
}

void ShellLibraryTracksListAdapter::ApplyLibraryTrackSelection(
    std::optional<uint32_t> const primaryLibraryTrackIndex,
    std::vector<uint32_t> selectedLibraryTrackIndices,
    std::vector<int64_t> selectedLibraryTrackIds) const
{
    auto const catalogDomainState = CatalogDomainState();
    auto const selectionCommands = m_selectionCommands.lock();
    if (catalogDomainState == nullptr || !selectionCommands)
    {
        return;
    }

    selectionCommands->RestoreLibraryTrackSelection(
        primaryLibraryTrackIndex,
        std::move(selectedLibraryTrackIds));

    auto const selectedLibraryTrack = catalogDomainState->selectedLibraryTrack;
    auto const listView = CurrentLibraryTrackListView();
    if (listView)
    {
        listView.SelectedItems().Clear();
        for (auto const index : selectedLibraryTrackIndices)
        {
            if (index >= catalogDomainState->libraryTracks.Size())
            {
                continue;
            }

            listView.SelectedItems().Append(catalogDomainState->libraryTracks.GetAt(index));
        }

        if (selectedLibraryTrack)
        {
            listView.SelectedItem(selectedLibraryTrack);
        }
    }
}

void ShellLibraryTracksListAdapter::SynchronizeSelectedPlaybackTrack(int64_t const trackId) const
{
    auto const catalogDomainState = CatalogDomainState();
    auto const selectionCommands = m_selectionCommands.lock();
    if (catalogDomainState == nullptr || !selectionCommands)
    {
        return;
    }

    winrt::Stereo2Spatial::LibraryTrackItem track{nullptr};
    for (auto const& candidate : catalogDomainState->libraryTracks)
    {
        if (candidate && candidate.TrackId() == trackId)
        {
            track = candidate;
            break;
        }
    }
    if (!track)
    {
        return;
    }

    auto const listView = CurrentLibraryTrackListView();
    if (listView)
    {
        listView.SelectedItem(track);
    }

    selectionCommands->SetSelectedLibraryTrack(track, false);
}

ShellCatalogDomainState const* ShellLibraryTracksListAdapter::CatalogDomainState() const noexcept
{
    if (auto const catalogReadAccess = m_catalogReadAccess.lock())
    {
        return catalogReadAccess->CatalogDomainState();
    }

    return nullptr;
}

ListView ShellLibraryTracksListAdapter::CurrentLibraryTrackListView() const noexcept
{
    return m_libraryTrackListView.get();
}
} // namespace Stereo2Spatial
