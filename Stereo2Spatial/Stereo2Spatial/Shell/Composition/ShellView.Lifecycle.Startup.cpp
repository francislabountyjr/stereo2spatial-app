#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Startup/ShellStartupCommands.h"
#include "Shell/Composition/ShellViewLifecycleHandlers.h"

#include <string>

using namespace winrt;
using namespace Windows::Foundation;
using namespace Microsoft::UI::Xaml;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::RegisterDeferredStartupLoadedHandler()
{
    m_lifecycleState.loadedToken = Loaded([weak = get_weak()](IInspectable const&, RoutedEventArgs const&)
                                          {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteDeferredStartupLoadedInteraction(
                    self->m_lifecycleState.interactionState,
                    [weak]()
                    {
                        if (auto self = weak.get())
                        {
                            self->UnregisterDeferredStartupLoadedHandler();
                        }
                    },
                    [weak]()
                    {
                        if (auto self = weak.get())
                        {
                            ::Stereo2Spatial::ExecuteScheduleDeferredStartupCommand(
                                self->BuildDeferredStartupScheduleContext());
                        }
                    });
            } });
    ::Stereo2Spatial::MarkDeferredStartupLoadedHandlerRegistered(
        m_lifecycleState.interactionState);
}

void ShellView::LogShellInitialization() const
{
    ::Stereo2Spatial::LogDiagnosticsInfo(
        L"shell.initialized",
        L"Shell view initialized.",
        L"state_root=" + m_configurationDomainState.stateRootPath +
            L"; logs=" + m_configurationDomainState.logsPath +
            L"; queue_worker_disabled=" +
            std::wstring(m_lifecycleState.disableQueueWorkerForAutomation ? L"true" : L"false") +
            L"; simulate_playback=" +
            std::wstring(m_lifecycleState.simulatePlaybackForAutomation ? L"true" : L"false") +
            L"; simulate_generation=" +
            std::wstring(m_lifecycleState.simulateGenerationForAutomation ? L"true" : L"false"));
    LogStartupCheckpoint(
        L"constructor_complete",
        L"section=library; queue_worker_disabled=" +
            std::wstring(m_lifecycleState.disableQueueWorkerForAutomation ? L"true" : L"false") +
            L"; simulate_generation=" +
            std::wstring(m_lifecycleState.simulateGenerationForAutomation ? L"true" : L"false"));
}
} // namespace winrt::Stereo2Spatial::implementation
