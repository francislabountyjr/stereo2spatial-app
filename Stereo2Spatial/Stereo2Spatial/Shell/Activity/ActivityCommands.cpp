#include "pch.h"

#include "Shell/Activity/ActivityCommands.h"

namespace Stereo2Spatial
{
void ShellActivityCommandAdapter::AttachNotifySectionContentLoadedHandler(
    std::function<void(std::wstring_view)> handler)
{
    m_notifySectionContentLoaded = std::move(handler);
}

void ShellActivityCommandAdapter::AttachModifyLibraryQueueJobHandler(
    std::function<void(int64_t, ShellLibraryQueueMutationAction)> handler)
{
    m_modifyLibraryQueueJob = std::move(handler);
}

void ShellActivityCommandAdapter::AttachLoadHistoryViewportHandler(
    std::function<void(winrt::Windows::Foundation::IInspectable const&)> handler)
{
    m_loadHistoryViewport = std::move(handler);
}

void ShellActivityCommandAdapter::AttachUnloadHistoryViewportHandler(
    std::function<void()> handler)
{
    m_unloadHistoryViewport = std::move(handler);
}

void ShellActivityCommandAdapter::AttachRemoveHistoryJobHandler(
    std::function<void(int64_t, std::wstring)> handler)
{
    m_removeHistoryJob = std::move(handler);
}

void ShellActivityCommandAdapter::AttachClearHistoryHandler(
    std::function<void()> handler)
{
    m_clearHistory = std::move(handler);
}

void ShellActivityCommandAdapter::AttachActionSummaryHandler(
    std::function<void(winrt::hstring const&)> handler)
{
    m_updateActionSummary = std::move(handler);
}

void ShellActivityCommandAdapter::NotifySectionContentLoaded(
    std::wstring_view const operation) const
{
    if (m_notifySectionContentLoaded)
    {
        m_notifySectionContentLoaded(operation);
    }
}

void ShellActivityCommandAdapter::ModifyLibraryQueueJob(
    int64_t const queueJobId,
    ShellLibraryQueueMutationAction const action) const
{
    if (m_modifyLibraryQueueJob)
    {
        m_modifyLibraryQueueJob(queueJobId, action);
    }
}

void ShellActivityCommandAdapter::LoadHistoryViewport(
    winrt::Windows::Foundation::IInspectable const& viewport) const
{
    if (m_loadHistoryViewport)
    {
        m_loadHistoryViewport(viewport);
    }
}

void ShellActivityCommandAdapter::UnloadHistoryViewport() const
{
    if (m_unloadHistoryViewport)
    {
        m_unloadHistoryViewport();
    }
}

void ShellActivityCommandAdapter::RemoveHistoryJob(
    int64_t const historyJobId,
    std::wstring title) const
{
    if (m_removeHistoryJob)
    {
        m_removeHistoryJob(historyJobId, std::move(title));
    }
}

void ShellActivityCommandAdapter::ClearHistory() const
{
    if (m_clearHistory)
    {
        m_clearHistory();
    }
}

void ShellActivityCommandAdapter::UpdateActionSummary(
    winrt::hstring const& summary) const
{
    if (m_updateActionSummary)
    {
        m_updateActionSummary(summary);
    }
}
} // namespace Stereo2Spatial
