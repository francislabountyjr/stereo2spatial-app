#include "Shell/Startup/ShellStartupCoordinator.h"

namespace Stereo2Spatial
{
ShellStartupCoordinator::ShellStartupCoordinator(Clock::time_point startTime) noexcept
    : m_startTime(startTime)
{
}

bool ShellStartupCoordinator::ScheduleDeferredStartup() noexcept
{
    if (m_deferredStartupScheduled)
    {
        return false;
    }

    m_deferredStartupScheduled = true;
    return true;
}

bool ShellStartupCoordinator::TriggerQueuePump() noexcept
{
    if (m_queuePumpTriggered)
    {
        return false;
    }

    m_queuePumpTriggered = true;
    return true;
}

bool ShellStartupCoordinator::TakeWindowHandleInitializationLog() noexcept
{
    if (m_windowHandleLogged)
    {
        return false;
    }

    m_windowHandleLogged = true;
    return true;
}

bool ShellStartupCoordinator::TakeInitialSnapshotRefreshLog() noexcept
{
    if (m_initialSnapshotRefreshLogged)
    {
        return false;
    }

    m_initialSnapshotRefreshLogged = true;
    return true;
}

bool ShellStartupCoordinator::TakeInitialSnapshotPublishedLog() noexcept
{
    if (m_initialSnapshotPublishedLogged)
    {
        return false;
    }

    m_initialSnapshotPublishedLogged = true;
    return true;
}

std::wstring ShellStartupCoordinator::BuildCheckpointDetails(
    std::wstring_view details,
    Clock::time_point now) const
{
    auto checkpointDetails = std::wstring{
        L"elapsed_ms=" + std::to_wstring(
                             std::chrono::duration_cast<std::chrono::milliseconds>(now - m_startTime).count())};
    if (!details.empty())
    {
        checkpointDetails.append(L"; ");
        checkpointDetails.append(details);
    }

    return checkpointDetails;
}
} // namespace Stereo2Spatial
