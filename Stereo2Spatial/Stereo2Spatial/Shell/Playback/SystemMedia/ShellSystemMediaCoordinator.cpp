#include "Shell/Playback/SystemMedia/ShellSystemMediaCoordinator.h"

#include "Runtime/NativePlaybackRequestContract.h"

#include <algorithm>

#include <winrt/base.h>

namespace Stereo2Spatial
{
ShellSystemMediaUpdatePlan ShellSystemMediaCoordinator::BuildUpdatePlan(
    ShellSystemMediaUpdateRequest const& request)
{
    ShellSystemMediaUpdatePlan plan;
    auto const& playbackState = request.playbackState;
    auto const hasTrackContext =
        request.selectedTrack.has_value() || !playbackState.nowPlayingTitle.empty();

    plan.enabled = hasTrackContext;
    if (!hasTrackContext)
    {
        plan.clearDisplay = !m_lastPublishedTitle.empty() || !m_lastPublishedKind.empty();
        m_lastPublishedTitle.clear();
        m_lastPublishedKind.clear();
        return plan;
    }

    plan.playEnabled = playbackState.CanResume() || request.hasSelectedTrack;
    plan.pauseEnabled = playbackState.CanPause();
    plan.stopEnabled = playbackState.CanStop();
    plan.nextEnabled = request.canPlayNext;
    plan.previousEnabled = request.canPlayPrevious;

    plan.title = playbackState.nowPlayingTitle;
    if (plan.title.empty() && request.selectedTrack.has_value())
    {
        plan.title = request.selectedTrack->title;
    }

    plan.kind = playbackState.nowPlayingKind.empty()
                    ? std::wstring{L"source"}
                    : playbackState.nowPlayingKind;

    if (request.selectedTrack.has_value())
    {
        plan.artist = request.selectedTrack->artist;
        plan.albumTitle = request.selectedTrack->albumTitle;
    }
    if (plan.artist.empty())
    {
        plan.artist = std::wstring{L"Stereo2Spatial "} +
                      ShellPlaybackCoordinator::PlaybackKindSummary(plan.kind);
    }

    plan.updateDisplay = plan.title != m_lastPublishedTitle || plan.kind != m_lastPublishedKind;
    if (plan.updateDisplay)
    {
        m_lastPublishedTitle = plan.title;
        m_lastPublishedKind = plan.kind;
    }

    auto const transportState = TryParseNativePlaybackTransportState(
        winrt::to_string(winrt::hstring(playbackState.transportState)));
    if (transportState.has_value())
    {
        switch (*transportState)
        {
        case NativePlaybackTransportState::Playing:
            plan.playbackStatus = ShellSystemMediaPlaybackStatus::Playing;
            break;
        case NativePlaybackTransportState::Paused:
            plan.playbackStatus = ShellSystemMediaPlaybackStatus::Paused;
            break;
        case NativePlaybackTransportState::Starting:
        case NativePlaybackTransportState::Seeking:
            plan.playbackStatus = ShellSystemMediaPlaybackStatus::Changing;
            break;
        default:
            break;
        }
    }

    plan.updateTimeline = true;
    plan.timelineDurationSeconds = std::max(playbackState.durationSeconds, playbackState.positionSeconds);
    plan.timelinePositionSeconds = request.seekPositionSeconds;
    return plan;
}
} // namespace Stereo2Spatial
