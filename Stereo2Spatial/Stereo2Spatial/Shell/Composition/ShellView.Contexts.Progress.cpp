#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellProgressInteractionContext ShellView::BuildProgressInteractionContext()
{
    auto const weak = get_weak();
    return ::Stereo2Spatial::BuildShellProgressInteractionContext({
        .dispatcher = DispatcherQueue(),
        .armProgressFlushTimer =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->ArmProgressFlushTimer();
            }
        },
        .updateLibraryQueueItemSummary =
            [weak](int64_t const queueJobId, std::wstring_view const summary)
        {
            if (auto self = weak.get())
            {
                self->UpdateLibraryQueueItemSummary(queueJobId, summary);
            }
        },
        .raisePropertyChanged =
            [weak](std::wstring_view const propertyName)
        {
            if (auto self = weak.get())
            {
                self->RaisePropertyChanged(propertyName);
            }
        },
        .stopActionSummaryTimer =
            [weak]()
        {
            if (auto self = weak.get();
                self && self->m_lifecycleState.actionSummaryTimer)
            {
                self->m_lifecycleState.actionSummaryTimer.Stop();
            }
        },
        .startActionSummaryTimer =
            [weak]()
        {
            if (auto self = weak.get();
                self && self->m_lifecycleState.actionSummaryTimer)
            {
                self->m_lifecycleState.actionSummaryTimer.Start();
            }
        },
    });
}
} // namespace winrt::Stereo2Spatial::implementation
