#pragma once

#include "Shell/Playback/PlaybackPanePresenter.h"

namespace Stereo2Spatial
{
struct ShellPlaybackReadAccess final
{
    void Attach(ShellPlaybackPanePresentationState* playbackPanePresentationState) noexcept
    {
        m_playbackPanePresentationState = playbackPanePresentationState;
    }

    [[nodiscard]] ShellPlaybackPanePresentationState const* PlaybackPanePresentationState() const noexcept
    {
        return m_playbackPanePresentationState;
    }

  private:
    ShellPlaybackPanePresentationState* m_playbackPanePresentationState = nullptr;
};
} // namespace Stereo2Spatial
