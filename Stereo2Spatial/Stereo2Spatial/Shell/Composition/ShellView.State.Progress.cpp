#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Interaction/ShellProgressInteractionHandlers.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::ArmProgressFlushTimer()
{
    if (!m_lifecycleState.progressFlushTimer)
    {
        return;
    }

    m_lifecycleState.progressFlushTimer.Stop();
    m_lifecycleState.progressFlushTimer.Start();
}

void ShellView::FlushCoalescedProgressUpdates()
{
    ::Stereo2Spatial::FlushCoalescedQueueSummaryUpdates(
        m_playbackDomainState.progressInteractionState,
        BuildProgressInteractionContext());
}

void ShellView::ClearPendingQueueSummaryProgressUpdate(int64_t const queueJobId)
{
    ::Stereo2Spatial::ClearPendingQueueSummaryUpdate(
        m_playbackDomainState.progressInteractionState,
        queueJobId);
}

void ShellView::UpdateActionSummary(hstring const& summary)
{
    ::Stereo2Spatial::UpdateActionSummaryPresentation(
        m_playbackDomainState.progressInteractionState,
        BuildProgressInteractionContext(),
        summary.c_str());
}
} // namespace winrt::Stereo2Spatial::implementation
