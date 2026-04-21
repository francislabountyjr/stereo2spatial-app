#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellProgressInteractionState
{
    mutable std::mutex mutex;
    std::unordered_map<int64_t, std::wstring> pendingQueueSummaries;
    bool flushArmed = false;
    std::wstring currentActionSummary;
};

struct ShellProgressInteractionContext
{
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    std::function<void()> armProgressFlushTimer;
    std::function<void(int64_t queueJobId, std::wstring_view summary)> updateLibraryQueueItemSummary;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void()> stopActionSummaryTimer;
    std::function<void()> startActionSummaryTimer;
};

void QueueCoalescedQueueSummaryUpdate(
    std::shared_ptr<ShellProgressInteractionState> const& state,
    ShellProgressInteractionContext const& context,
    int64_t queueJobId,
    std::wstring_view summary);
void ClearPendingQueueSummaryUpdate(
    std::shared_ptr<ShellProgressInteractionState> const& state,
    int64_t queueJobId);
void FlushCoalescedQueueSummaryUpdates(
    std::shared_ptr<ShellProgressInteractionState> const& state,
    ShellProgressInteractionContext const& context);
void UpdateActionSummaryPresentation(
    std::shared_ptr<ShellProgressInteractionState> const& state,
    ShellProgressInteractionContext const& context,
    std::wstring_view summary);
[[nodiscard]] winrt::hstring CurrentActionSummary(
    std::shared_ptr<ShellProgressInteractionState> const& state);
[[nodiscard]] bool HasActionSummary(
    std::shared_ptr<ShellProgressInteractionState> const& state);
} // namespace Stereo2Spatial
