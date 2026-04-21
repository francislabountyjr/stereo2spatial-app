#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Playback/PlaybackSeekTimerHandlers.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"

#include <chrono>

using namespace winrt;

namespace
{
constexpr auto kActionSummaryDisplayDuration = std::chrono::seconds{6};
}

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::InitializeShellTimers()
{
    m_lifecycleState.actionSummaryTimer = DispatcherQueue().CreateTimer();
    m_lifecycleState.actionSummaryTimer.Interval(kActionSummaryDisplayDuration);
    m_lifecycleState.actionSummaryTimer.IsRepeating(false);
    m_lifecycleState.actionSummaryTimer.Tick([weak = get_weak()](auto&&, auto&&)
                                             {
            if (auto self = weak.get())
            {
                self->UpdateActionSummary(L"");
            } });

    m_lifecycleState.refreshTimer = DispatcherQueue().CreateTimer();
    m_lifecycleState.refreshTimer.Interval(std::chrono::milliseconds{200});
    m_lifecycleState.refreshTimer.IsRepeating(false);
    m_lifecycleState.refreshTimer.Tick([weak = get_weak()](auto&&, auto&&)
                                       {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteStartQueuedRefreshInteraction(
                    self->BuildRefreshInteractionContext());
            } });

    m_lifecycleState.progressFlushTimer = DispatcherQueue().CreateTimer();
    m_lifecycleState.progressFlushTimer.Interval(std::chrono::milliseconds{120});
    m_lifecycleState.progressFlushTimer.IsRepeating(false);
    m_lifecycleState.progressFlushTimer.Tick([weak = get_weak()](auto&&, auto&&)
                                             {
            if (auto self = weak.get())
            {
                self->FlushCoalescedProgressUpdates();
            } });

    m_lifecycleState.playbackSeekTimer = DispatcherQueue().CreateTimer();
    m_lifecycleState.playbackSeekTimer.Interval(std::chrono::milliseconds{180});
    m_lifecycleState.playbackSeekTimer.IsRepeating(false);
    m_lifecycleState.playbackSeekTimer.Tick([weak = get_weak()](auto&&, auto&&)
                                            {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteSubmitPendingPlaybackSeekTimerInteraction(
                    self->BuildPlaybackSeekTimerContext());
            } });
}
} // namespace winrt::Stereo2Spatial::implementation
