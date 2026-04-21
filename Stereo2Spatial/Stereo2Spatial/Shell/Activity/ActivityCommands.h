#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

#include <winrt/Windows.Foundation.h>
#include <winrt/base.h>

namespace Stereo2Spatial
{
enum class ShellLibraryQueueMutationAction : int;

class ShellActivityCommands
{
  public:
    virtual ~ShellActivityCommands() = default;

    virtual void NotifySectionContentLoaded(std::wstring_view operation) const = 0;
    virtual void ModifyLibraryQueueJob(int64_t queueJobId, ShellLibraryQueueMutationAction action) const = 0;
    virtual void LoadHistoryViewport(winrt::Windows::Foundation::IInspectable const& viewport) const = 0;
    virtual void UnloadHistoryViewport() const = 0;
    virtual void RemoveHistoryJob(int64_t historyJobId, std::wstring title) const = 0;
    virtual void ClearHistory() const = 0;
    virtual void UpdateActionSummary(winrt::hstring const& summary) const = 0;
};

class ShellActivityCommandAdapter final : public ShellActivityCommands
{
  public:
    void AttachNotifySectionContentLoadedHandler(std::function<void(std::wstring_view)> handler);
    void AttachModifyLibraryQueueJobHandler(
        std::function<void(int64_t, ShellLibraryQueueMutationAction)> handler);
    void AttachLoadHistoryViewportHandler(
        std::function<void(winrt::Windows::Foundation::IInspectable const&)> handler);
    void AttachUnloadHistoryViewportHandler(std::function<void()> handler);
    void AttachRemoveHistoryJobHandler(std::function<void(int64_t, std::wstring)> handler);
    void AttachClearHistoryHandler(std::function<void()> handler);
    void AttachActionSummaryHandler(std::function<void(winrt::hstring const&)> handler);

    void NotifySectionContentLoaded(std::wstring_view operation) const override;
    void ModifyLibraryQueueJob(int64_t queueJobId, ShellLibraryQueueMutationAction action) const override;
    void LoadHistoryViewport(winrt::Windows::Foundation::IInspectable const& viewport) const override;
    void UnloadHistoryViewport() const override;
    void RemoveHistoryJob(int64_t historyJobId, std::wstring title) const override;
    void ClearHistory() const override;
    void UpdateActionSummary(winrt::hstring const& summary) const override;

  private:
    std::function<void(std::wstring_view)> m_notifySectionContentLoaded;
    std::function<void(int64_t, ShellLibraryQueueMutationAction)> m_modifyLibraryQueueJob;
    std::function<void(winrt::Windows::Foundation::IInspectable const&)> m_loadHistoryViewport;
    std::function<void()> m_unloadHistoryViewport;
    std::function<void(int64_t, std::wstring)> m_removeHistoryJob;
    std::function<void()> m_clearHistory;
    std::function<void(winrt::hstring const&)> m_updateActionSummary;
};
} // namespace Stereo2Spatial
