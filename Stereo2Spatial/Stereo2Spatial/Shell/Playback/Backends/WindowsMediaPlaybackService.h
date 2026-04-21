#pragma once

#include <filesystem>
#include <memory>

#include <winrt/Microsoft.UI.Dispatching.h>

#include "Runtime/NativePlaybackService.h"

namespace Stereo2Spatial
{
class WindowsMediaPlaybackService
{
  public:
    explicit WindowsMediaPlaybackService(
        winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcherQueue);
    ~WindowsMediaPlaybackService();

    WindowsMediaPlaybackService(WindowsMediaPlaybackService const&) = delete;
    WindowsMediaPlaybackService& operator=(WindowsMediaPlaybackService const&) = delete;

    void Play(
        NativePlaybackRequest const& request,
        NativePlaybackProgressCallback const& progressCallback = {},
        NativePlaybackCompletionCallback const& completionCallback = {});
    void Stop();
    void Pause();
    void Resume();
    void SeekToSeconds(double positionSeconds);
    void SetVolume(double volume);
    double Volume() const;
    bool IsPlaying() const;
    bool IsPaused() const;

  private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};
} // namespace Stereo2Spatial
