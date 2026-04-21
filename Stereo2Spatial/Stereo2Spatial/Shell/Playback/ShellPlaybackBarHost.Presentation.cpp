#include "pch.h"

#include "Shell/Playback/ShellPlaybackBarHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
hstring ShellPlaybackBarHost::PlaybackSessionSummary() const
{
    return ReadPlaybackText(&::Stereo2Spatial::ShellPlaybackPanePresentationState::playbackSessionSummary);
}

hstring ShellPlaybackBarHost::PlaybackStatusSummary() const
{
    return ReadPlaybackText(&::Stereo2Spatial::ShellPlaybackPanePresentationState::playbackStatusSummary);
}

bool ShellPlaybackBarHost::CanPlayPreviousTrack() const
{
    return ReadPlaybackFlag(&::Stereo2Spatial::ShellPlaybackPanePresentationState::canPlayPreviousTrack);
}

bool ShellPlaybackBarHost::CanPausePlayback() const
{
    return ReadPlaybackFlag(&::Stereo2Spatial::ShellPlaybackPanePresentationState::canPausePlayback);
}

bool ShellPlaybackBarHost::CanResumePlayback() const
{
    return ReadPlaybackFlag(&::Stereo2Spatial::ShellPlaybackPanePresentationState::canResumePlayback);
}

bool ShellPlaybackBarHost::CanStopPlayback() const
{
    return ReadPlaybackFlag(&::Stereo2Spatial::ShellPlaybackPanePresentationState::canStopPlayback);
}

bool ShellPlaybackBarHost::CanPlayNextTrack() const
{
    return ReadPlaybackFlag(&::Stereo2Spatial::ShellPlaybackPanePresentationState::canPlayNextTrack);
}

bool ShellPlaybackBarHost::CanSwapPlaybackComparisonRoute() const
{
    return ReadPlaybackFlag(&::Stereo2Spatial::ShellPlaybackPanePresentationState::canSwapPlaybackComparisonRoute);
}

bool ShellPlaybackBarHost::CanSeekPlayback() const
{
    return ReadPlaybackFlag(&::Stereo2Spatial::ShellPlaybackPanePresentationState::canSeekPlayback);
}

double ShellPlaybackBarHost::PlaybackSeekPositionSeconds() const
{
    return ReadPlaybackValue(&::Stereo2Spatial::ShellPlaybackPanePresentationState::playbackSeekPositionSeconds);
}

double ShellPlaybackBarHost::PlaybackSeekMaximumSeconds() const
{
    return ReadPlaybackValue(&::Stereo2Spatial::ShellPlaybackPanePresentationState::playbackSeekMaximumSeconds);
}

hstring ShellPlaybackBarHost::PlaybackTransportSummary() const
{
    return ReadPlaybackText(&::Stereo2Spatial::ShellPlaybackPanePresentationState::playbackTransportSummary);
}

hstring ShellPlaybackBarHost::PlaybackRouteSummary() const
{
    return ReadPlaybackText(&::Stereo2Spatial::ShellPlaybackPanePresentationState::playbackRouteSummary);
}

bool ShellPlaybackBarHost::IsComparisonPlaybackControlsVisible() const
{
    return ReadPlaybackFlag(&::Stereo2Spatial::ShellPlaybackPanePresentationState::comparisonPlaybackControlsVisible);
}

double ShellPlaybackBarHost::ComparisonLeftVolumePercent() const
{
    return ReadPlaybackValue(&::Stereo2Spatial::ShellPlaybackPanePresentationState::comparisonLeftVolumePercent);
}

hstring ShellPlaybackBarHost::ComparisonLeftVolumeSummary() const
{
    return ReadPlaybackText(&::Stereo2Spatial::ShellPlaybackPanePresentationState::comparisonLeftVolumeSummary);
}

double ShellPlaybackBarHost::ComparisonRightVolumePercent() const
{
    return ReadPlaybackValue(&::Stereo2Spatial::ShellPlaybackPanePresentationState::comparisonRightVolumePercent);
}

hstring ShellPlaybackBarHost::ComparisonRightVolumeSummary() const
{
    return ReadPlaybackText(&::Stereo2Spatial::ShellPlaybackPanePresentationState::comparisonRightVolumeSummary);
}

double ShellPlaybackBarHost::PlaybackVolumePercent() const
{
    return ReadPlaybackValue(&::Stereo2Spatial::ShellPlaybackPanePresentationState::playbackVolumePercent);
}

hstring ShellPlaybackBarHost::PlaybackVolumeSummary() const
{
    return ReadPlaybackText(&::Stereo2Spatial::ShellPlaybackPanePresentationState::playbackVolumeSummary);
}

bool ShellPlaybackBarHost::ReadPlaybackFlag(
    bool(::Stereo2Spatial::ShellPlaybackPanePresentationState::* member)) const
{
    if (auto const playbackReadAccess = m_playbackReadAccess.lock())
    {
        if (auto const playbackPanePresentationState = playbackReadAccess->PlaybackPanePresentationState())
        {
            return playbackPanePresentationState->*member;
        }
    }

    return false;
}

double ShellPlaybackBarHost::ReadPlaybackValue(
    double(::Stereo2Spatial::ShellPlaybackPanePresentationState::* member)) const
{
    if (auto const playbackReadAccess = m_playbackReadAccess.lock())
    {
        if (auto const playbackPanePresentationState = playbackReadAccess->PlaybackPanePresentationState())
        {
            return playbackPanePresentationState->*member;
        }
    }

    return 0.0;
}

hstring ShellPlaybackBarHost::ReadPlaybackText(
    std::wstring(::Stereo2Spatial::ShellPlaybackPanePresentationState::* member)) const
{
    if (auto const playbackReadAccess = m_playbackReadAccess.lock())
    {
        if (auto const playbackPanePresentationState = playbackReadAccess->PlaybackPanePresentationState())
        {
            return hstring{playbackPanePresentationState->*member};
        }
    }

    return {};
}
} // namespace winrt::Stereo2Spatial::implementation
