#include "pch.h"
#include "Shell/Playback/PlaybackPanePresenter.h"

namespace
{
::Stereo2Spatial::ShellPlaybackCoordinator const& ResolvePlaybackCoordinator(
    ::Stereo2Spatial::ShellPlaybackPanePresentationContext const& context) noexcept
{
    static ::Stereo2Spatial::ShellPlaybackCoordinator const emptyCoordinator;
    return context.playbackPresentation.playbackCoordinator
               ? *context.playbackPresentation.playbackCoordinator
               : emptyCoordinator;
}
} // namespace

namespace Stereo2Spatial
{
ShellPlaybackPanePresentationState BuildPlaybackPanePresentationState(
    ShellPlaybackPanePresentationContext const& context)
{
    auto const& playbackCoordinator = ResolvePlaybackCoordinator(context);
    auto const& playbackState = playbackCoordinator.State();

    ShellPlaybackPanePresentationState state;
    state.selectedLibraryTrackTitle =
        ShellLibrarySelectionCoordinator::BuildSelectedTrackTitle(
            context.selectedLibraryTrackDetails);
    state.selectedLibraryTrackSummary =
        ShellLibrarySelectionCoordinator::BuildSelectedTrackSummary(
            context.selectedLibraryTrackDetails);
    state.selectedLibraryTrackTechnicalSummary =
        ShellLibrarySelectionCoordinator::BuildSelectedTrackTechnicalSummary(
            context.selectedLibraryTrackDetails);
    state.selectedLibraryTrackPath =
        ShellLibrarySelectionCoordinator::BuildSelectedTrackPath(
            context.selectedLibraryTrackDetails);
    state.selectedLibraryTrackBadge =
        ShellLibrarySelectionCoordinator::BuildSelectedTrackBadge(
            context.selectedLibraryTrackDetails);
    state.canPlayPreviousTrack =
        CanPlayAdjacentPlaybackTrack(context.playbackPresentation, -1);
    state.canPlayNextTrack =
        CanPlayAdjacentPlaybackTrack(context.playbackPresentation, 1);
    state.canSwapPlaybackComparisonRoute =
        playbackState.CanSwapComparisonRoute();
    state.canPausePlayback = playbackState.CanPause();
    state.canResumePlayback = playbackState.CanResume();
    state.canSeekPlayback = playbackState.CanSeek();
    state.canStopPlayback = playbackState.CanStop();
    state.playbackSessionSummary =
        BuildPlaybackSessionSummary(context.playbackPresentation);
    state.playbackStatusSummary = playbackState.statusSummary;
    state.playbackRouteSummary =
        BuildPlaybackRouteSummary(context.playbackPresentation);
    state.comparisonPlaybackControlsVisible =
        playbackState.IsComparisonControlsVisible();
    state.playbackSeekPositionSeconds = playbackState.SeekPositionSeconds();
    state.playbackSeekMaximumSeconds = playbackState.SeekMaximumSeconds();
    state.playbackTransportSummary =
        playbackCoordinator.PlaybackTransportSummary();
    state.playbackVolumePercent = playbackState.volumePercent;
    state.playbackVolumeSummary =
        ShellPlaybackCoordinator::FormatPlaybackVolumeSummary(
            playbackState.volumePercent);
    state.comparisonLeftVolumePercent =
        playbackState.comparisonLeftVolumePercent;
    state.comparisonLeftVolumeSummary =
        ShellPlaybackCoordinator::FormatPlaybackVolumeSummary(
            playbackState.comparisonLeftVolumePercent);
    state.comparisonRightVolumePercent =
        playbackState.comparisonRightVolumePercent;
    state.comparisonRightVolumeSummary =
        ShellPlaybackCoordinator::FormatPlaybackVolumeSummary(
            playbackState.comparisonRightVolumePercent);
    return state;
}

std::array<std::wstring_view, 25> const& PlaybackPanePropertyNames() noexcept
{
    static constexpr auto kPropertyNames = std::to_array<std::wstring_view>({
        L"SelectedLibraryTrackTitle",
        L"SelectedLibraryTrackSummary",
        L"SelectedLibraryTrackTechnicalSummary",
        L"SelectedLibraryTrackPath",
        L"SelectedLibraryTrackBadge",
        L"CanPlayPreviousTrack",
        L"CanPlayNextTrack",
        L"CanSwapPlaybackComparisonRoute",
        L"CanPausePlayback",
        L"CanResumePlayback",
        L"CanSeekPlayback",
        L"CanStopPlayback",
        L"PlaybackSessionSummary",
        L"PlaybackStatusSummary",
        L"PlaybackRouteSummary",
        L"IsComparisonPlaybackControlsVisible",
        L"PlaybackSeekPositionSeconds",
        L"PlaybackSeekMaximumSeconds",
        L"PlaybackTransportSummary",
        L"PlaybackVolumePercent",
        L"PlaybackVolumeSummary",
        L"ComparisonLeftVolumePercent",
        L"ComparisonLeftVolumeSummary",
        L"ComparisonRightVolumePercent",
        L"ComparisonRightVolumeSummary",
    });
    return kPropertyNames;
}
} // namespace Stereo2Spatial
