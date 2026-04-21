#pragma once

#include <chrono>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
class ShellStartupCoordinator
{
  public:
    using Clock = std::chrono::steady_clock;

    explicit ShellStartupCoordinator(Clock::time_point startTime = Clock::now()) noexcept;

    [[nodiscard]] bool ScheduleDeferredStartup() noexcept;
    [[nodiscard]] bool TriggerQueuePump() noexcept;
    [[nodiscard]] bool TakeWindowHandleInitializationLog() noexcept;
    [[nodiscard]] bool TakeInitialSnapshotRefreshLog() noexcept;
    [[nodiscard]] bool TakeInitialSnapshotPublishedLog() noexcept;
    [[nodiscard]] std::wstring BuildCheckpointDetails(
        std::wstring_view details,
        Clock::time_point now = Clock::now()) const;

  private:
    Clock::time_point m_startTime;
    bool m_deferredStartupScheduled = false;
    bool m_queuePumpTriggered = false;
    bool m_windowHandleLogged = false;
    bool m_initialSnapshotRefreshLogged = false;
    bool m_initialSnapshotPublishedLogged = false;
};
} // namespace Stereo2Spatial
