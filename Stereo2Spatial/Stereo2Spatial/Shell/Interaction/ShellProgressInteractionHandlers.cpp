#include "pch.h"
#include "Shell/Interaction/ShellProgressInteractionHandlers.h"

#include <array>

namespace
{
std::array<std::wstring_view, 2> const& ActionSummaryPropertyNames() noexcept
{
    static constexpr std::array<std::wstring_view, 2> propertyNames{
        L"LastActionSummary",
        L"HasActionSummary",
    };
    return propertyNames;
}

bool HasPendingQueueSummaryUpdates(
    Stereo2Spatial::ShellProgressInteractionState const& state)
{
    return !state.pendingQueueSummaries.empty();
}

void RunOnDispatcherOrInlineLowPriority(
    winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher,
    std::function<void()> const& action)
{
    if (!action)
    {
        return;
    }

    if (dispatcher)
    {
        (void)dispatcher.TryEnqueue(
            winrt::Microsoft::UI::Dispatching::DispatcherQueuePriority::Low,
            [action]()
            {
                action();
            });
        return;
    }

    action();
}
} // namespace

namespace Stereo2Spatial
{
void QueueCoalescedQueueSummaryUpdate(
    std::shared_ptr<ShellProgressInteractionState> const& state,
    ShellProgressInteractionContext const& context,
    int64_t const queueJobId,
    std::wstring_view const summary)
{
    if (!state)
    {
        return;
    }

    auto shouldArmFlush = false;
    {
        std::lock_guard const guard(state->mutex);
        state->pendingQueueSummaries[queueJobId] = std::wstring(summary);
        if (!state->flushArmed)
        {
            state->flushArmed = true;
            shouldArmFlush = true;
        }
    }

    if (!shouldArmFlush)
    {
        return;
    }

    RunOnDispatcherOrInlineLowPriority(
        context.dispatcher,
        context.armProgressFlushTimer);
}

void ClearPendingQueueSummaryUpdate(
    std::shared_ptr<ShellProgressInteractionState> const& state,
    int64_t const queueJobId)
{
    if (!state)
    {
        return;
    }

    std::lock_guard const guard(state->mutex);
    state->pendingQueueSummaries.erase(queueJobId);
}

void FlushCoalescedQueueSummaryUpdates(
    std::shared_ptr<ShellProgressInteractionState> const& state,
    ShellProgressInteractionContext const& context)
{
    if (!state)
    {
        return;
    }

    std::unordered_map<int64_t, std::wstring> queueSummaries;
    {
        std::lock_guard const guard(state->mutex);
        queueSummaries.swap(state->pendingQueueSummaries);
        if (queueSummaries.empty())
        {
            state->flushArmed = false;
            return;
        }
    }

    if (context.updateLibraryQueueItemSummary)
    {
        for (auto const& [queueJobId, summary] : queueSummaries)
        {
            context.updateLibraryQueueItemSummary(queueJobId, summary);
        }
    }

    auto restartFlush = false;
    {
        std::lock_guard const guard(state->mutex);
        restartFlush = HasPendingQueueSummaryUpdates(*state);
        if (!restartFlush)
        {
            state->flushArmed = false;
        }
    }

    if (restartFlush)
    {
        RunOnDispatcherOrInlineLowPriority(
            context.dispatcher,
            context.armProgressFlushTimer);
    }
}

void UpdateActionSummaryPresentation(
    std::shared_ptr<ShellProgressInteractionState> const& state,
    ShellProgressInteractionContext const& context,
    std::wstring_view const summary)
{
    if (!state)
    {
        return;
    }

    if (context.stopActionSummaryTimer)
    {
        context.stopActionSummaryTimer();
    }

    {
        std::lock_guard const guard(state->mutex);
        state->currentActionSummary.assign(summary);
    }

    if (context.raisePropertyChanged)
    {
        for (auto const propertyName : ActionSummaryPropertyNames())
        {
            context.raisePropertyChanged(propertyName);
        }
    }

    if (!summary.empty() && context.startActionSummaryTimer)
    {
        context.startActionSummaryTimer();
    }
}

winrt::hstring CurrentActionSummary(
    std::shared_ptr<ShellProgressInteractionState> const& state)
{
    if (!state)
    {
        return {};
    }

    std::lock_guard const guard(state->mutex);
    return winrt::hstring{state->currentActionSummary};
}

bool HasActionSummary(
    std::shared_ptr<ShellProgressInteractionState> const& state)
{
    if (!state)
    {
        return false;
    }

    std::lock_guard const guard(state->mutex);
    return !state->currentActionSummary.empty();
}
} // namespace Stereo2Spatial
