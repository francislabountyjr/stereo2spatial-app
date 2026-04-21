#pragma once

#include <optional>
#include <string>

#include "Shell/Playback/PlaybackCoordinator.h"

namespace Stereo2Spatial
{
enum class ShellSystemMediaPlaybackStatus
{
    Stopped,
    Playing,
    Paused,
    Changing,
};

struct ShellSystemMediaSelectedTrack
{
    std::wstring title;
    std::wstring artist;
    std::wstring albumTitle;
};

struct ShellSystemMediaUpdateRequest
{
    ShellPlaybackState playbackState;
    std::optional<ShellSystemMediaSelectedTrack> selectedTrack;
    double seekPositionSeconds = 0.0;
    bool hasSelectedTrack = false;
    bool canPlayNext = false;
    bool canPlayPrevious = false;
};

struct ShellSystemMediaUpdatePlan
{
    bool enabled = false;
    bool clearDisplay = false;
    bool updateDisplay = false;
    bool updateTimeline = false;
    bool playEnabled = false;
    bool pauseEnabled = false;
    bool stopEnabled = false;
    bool nextEnabled = false;
    bool previousEnabled = false;
    ShellSystemMediaPlaybackStatus playbackStatus = ShellSystemMediaPlaybackStatus::Stopped;
    double timelineDurationSeconds = 0.0;
    double timelinePositionSeconds = 0.0;
    std::wstring title;
    std::wstring kind;
    std::wstring artist;
    std::wstring albumTitle;
};

class ShellSystemMediaCoordinator
{
  public:
    [[nodiscard]] ShellSystemMediaUpdatePlan BuildUpdatePlan(
        ShellSystemMediaUpdateRequest const& request);

  private:
    std::wstring m_lastPublishedTitle;
    std::wstring m_lastPublishedKind;
};
} // namespace Stereo2Spatial
