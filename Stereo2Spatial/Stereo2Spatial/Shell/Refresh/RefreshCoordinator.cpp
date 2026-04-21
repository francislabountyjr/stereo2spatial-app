#include "Shell/Refresh/RefreshCoordinator.h"

namespace Stereo2Spatial
{
void ShellRefreshCoordinator::QueueReload() noexcept
{
    m_pendingReload = true;
}

void ShellRefreshCoordinator::QueueProjection(bool const hasLoadedSnapshot) noexcept
{
    if (!hasLoadedSnapshot && !m_inFlight)
    {
        QueueReload();
        return;
    }

    if (!m_pendingReload)
    {
        m_pendingProjection = true;
    }
}

ShellRefreshOperation ShellRefreshCoordinator::BeginNext(bool const hasLoadedSnapshot) noexcept
{
    if (m_inFlight)
    {
        return {};
    }

    auto const shouldReload = m_pendingReload || !hasLoadedSnapshot;
    auto const shouldProject = !shouldReload && m_pendingProjection;
    if (!shouldReload && !shouldProject)
    {
        return {};
    }

    m_pendingReload = false;
    m_pendingProjection = false;
    m_inFlight = true;

    return ShellRefreshOperation{
        shouldReload
            ? ShellRefreshOperationKind::Reload
            : ShellRefreshOperationKind::Reproject};
}

void ShellRefreshCoordinator::CompleteReload() noexcept
{
    m_inFlight = false;
}

void ShellRefreshCoordinator::CompleteProjection(bool const staleProjectionResult) noexcept
{
    if (staleProjectionResult)
    {
        m_pendingProjection = true;
    }

    m_inFlight = false;
}

bool ShellRefreshCoordinator::IsInFlight() const noexcept
{
    return m_inFlight;
}

bool ShellRefreshCoordinator::HasPendingWork() const noexcept
{
    return m_pendingReload || m_pendingProjection;
}

bool ShellRefreshCoordinator::HasPendingReload() const noexcept
{
    return m_pendingReload;
}

bool ShellRefreshCoordinator::HasPendingProjection() const noexcept
{
    return m_pendingProjection;
}
} // namespace Stereo2Spatial
