#include "pch.h"

#include "Shell/Library/ShellLibraryTracksPaneHost.h"

#include "Shell/Library/LibraryCommands.h"
#include "Shell/Library/LibraryInteractionHandlers.h"
#include "Shell/Playback/PlaybackCoordinator.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
void ShellLibraryTracksPaneHost::OnPlayLibraryTrackSourceClick(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    auto const trackId = ::Stereo2Spatial::TryResolveLibraryTrackActionTrackId(sender);
    if (!trackId)
    {
        return;
    }

    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->StartLibraryTrackPlayback(
            *trackId,
            ::Stereo2Spatial::ShellLibraryPlaybackMode::Source);
    }
}

void ShellLibraryTracksPaneHost::OnPlayLibraryTrackSpatialClick(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    auto const trackId = ::Stereo2Spatial::TryResolveLibraryTrackActionTrackId(sender);
    if (!trackId)
    {
        return;
    }

    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->StartLibraryTrackPlayback(
            *trackId,
            ::Stereo2Spatial::ShellLibraryPlaybackMode::Spatial);
    }
}

void ShellLibraryTracksPaneHost::OnPlayLibraryTrackBinauralClick(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    auto const trackId = ::Stereo2Spatial::TryResolveLibraryTrackActionTrackId(sender);
    if (!trackId)
    {
        return;
    }

    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->StartLibraryTrackPlayback(
            *trackId,
            ::Stereo2Spatial::ShellLibraryPlaybackMode::Binaural);
    }
}

void ShellLibraryTracksPaneHost::OnPlayLibraryTrackComparisonClick(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    auto const trackId = ::Stereo2Spatial::TryResolveLibraryTrackActionTrackId(sender);
    if (!trackId)
    {
        return;
    }

    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->StartLibraryTrackPlayback(
            *trackId,
            ::Stereo2Spatial::ShellLibraryPlaybackMode::Comparison);
    }
}

void ShellLibraryTracksPaneHost::OnQueueLibraryTrackClick(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    auto const trackId = ::Stereo2Spatial::TryResolveLibraryTrackActionTrackId(sender);
    if (!trackId)
    {
        return;
    }

    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->QueueLibraryTrack(*trackId);
    }
}

void ShellLibraryTracksPaneHost::OnQueueLibraryTrackSettingsClick(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    auto const trackId = ::Stereo2Spatial::TryResolveLibraryTrackActionTrackId(sender);
    if (!trackId)
    {
        return;
    }

    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->QueueLibraryTrackWithGenerationSettings(*trackId);
    }
}

void ShellLibraryTracksPaneHost::OnClearLibraryTrackSelectionClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->ClearLibraryTrackSelectionAction();
    }
}

void ShellLibraryTracksPaneHost::OnQueueSelectedLibraryTracksClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->QueueSelectedLibraryTracksAction();
    }
}

void ShellLibraryTracksPaneHost::OnQueueSelectedLibraryTracksSettingsClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->QueueSelectedLibraryTracksWithGenerationSettingsAction();
    }
}

void ShellLibraryTracksPaneHost::OnDeleteSelectedSpatialArtifactsClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->DeleteSelectedSpatialArtifactsAction();
    }
}

void ShellLibraryTracksPaneHost::OnDeleteSelectedBinauralArtifactsClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const actionCommands = m_actionCommands.lock())
    {
        actionCommands->DeleteSelectedBinauralArtifactsAction();
    }
}
} // namespace winrt::Stereo2Spatial::implementation
