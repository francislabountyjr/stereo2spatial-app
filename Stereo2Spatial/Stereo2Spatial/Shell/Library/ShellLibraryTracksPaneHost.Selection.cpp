#include "pch.h"

#include "Shell/Library/ShellLibraryTracksPaneHost.h"

#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryTracksListAdapter.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
void ShellLibraryTracksPaneHost::OnLibraryTrackListViewLoaded(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const controlAdapter = m_controlAdapter.lock())
    {
        controlAdapter->OnLibraryTrackListViewLoaded(sender);
    }
}

void ShellLibraryTracksPaneHost::OnLibraryTrackListViewUnloaded(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const controlAdapter = m_controlAdapter.lock())
    {
        controlAdapter->OnLibraryTrackListViewUnloaded(sender);
    }
}

void ShellLibraryTracksPaneHost::OnLibraryTrackSelectionChanged(
    IInspectable const& sender,
    Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& args)
{
    if (auto const controlAdapter = m_controlAdapter.lock())
    {
        controlAdapter->OnLibraryTrackSelectionChanged(sender, args);
    }
}

void ShellLibraryTracksPaneHost::OnSelectAllLibraryTracksClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const selectionCommands = m_selectionCommands.lock())
    {
        selectionCommands->SelectAllLibraryTracks();
    }
}
} // namespace winrt::Stereo2Spatial::implementation
