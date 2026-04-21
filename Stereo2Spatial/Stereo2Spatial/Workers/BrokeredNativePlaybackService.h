#pragma once

#include "Runtime/NativePlaybackService.h"

#include <memory>

namespace Stereo2Spatial
{
class BrokeredNativePlaybackService
{
  public:
    BrokeredNativePlaybackService();
    ~BrokeredNativePlaybackService();

    BrokeredNativePlaybackService(BrokeredNativePlaybackService const&) = delete;
    BrokeredNativePlaybackService& operator=(BrokeredNativePlaybackService const&) = delete;

    void Play(
        NativePlaybackRequest const& request,
        NativePlaybackProgressCallback const& progressCallback = {},
        NativePlaybackCompletionCallback const& completionCallback = {});
    void Stop();
    void Pause();
    void Resume();
    void SeekToSeconds(double positionSeconds);
    void SwapComparisonSides();
    void SetVolume(double volume);
    void SetComparisonChannelVolumes(double leftVolume, double rightVolume);
    double Volume() const;
    bool IsPlaying() const;
    bool IsPaused() const;
    bool IsComparisonPlaybackActive() const;

  private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};
} // namespace Stereo2Spatial
