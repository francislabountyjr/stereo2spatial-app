#pragma once

#include <functional>

namespace Stereo2Spatial
{
struct ShellPlaybackInteractionContext;

class ShellPlaybackCommands
{
  public:
    virtual ~ShellPlaybackCommands() = default;

    virtual void PlayPreviousTrack() const = 0;
    virtual void PausePlayback() const = 0;
    virtual void ResumePlayback() const = 0;
    virtual void StopPlayback() const = 0;
    virtual void PlayNextTrack() const = 0;
    virtual void SwapPlaybackComparisonRoute() const = 0;
    virtual void SeekPlayback(double positionSeconds) const = 0;
    virtual void SetComparisonLeftVolume(double volumePercent) const = 0;
    virtual void SetComparisonRightVolume(double volumePercent) const = 0;
    virtual void SetPlaybackVolume(double volumePercent) const = 0;
};

class ShellPlaybackCommandAdapter final : public ShellPlaybackCommands
{
  public:
    void AttachPlaybackInteractionContextFactory(
        std::function<ShellPlaybackInteractionContext()> factory);

    void PlayPreviousTrack() const override;
    void PausePlayback() const override;
    void ResumePlayback() const override;
    void StopPlayback() const override;
    void PlayNextTrack() const override;
    void SwapPlaybackComparisonRoute() const override;
    void SeekPlayback(double positionSeconds) const override;
    void SetComparisonLeftVolume(double volumePercent) const override;
    void SetComparisonRightVolume(double volumePercent) const override;
    void SetPlaybackVolume(double volumePercent) const override;

  private:
    [[nodiscard]] bool TryBuildPlaybackInteractionContext(
        ShellPlaybackInteractionContext& context) const;

    std::function<ShellPlaybackInteractionContext()> m_buildPlaybackInteractionContext;
};
} // namespace Stereo2Spatial
