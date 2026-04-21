#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Library/LibraryQueueCommands.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"
#include "Shell/Startup/ShellStartupCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellDeferredStartupScheduleContext ShellView::BuildDeferredStartupScheduleContext()
{
    return ::Stereo2Spatial::ShellDeferredStartupScheduleContext{
        .startupCoordinator = m_configurationDomainState.startupCoordinator,
        .dispatcher = DispatcherQueue(),
        .logStartupCheckpoint =
            [this](std::wstring_view const checkpoint, std::wstring_view const details)
        {
            LogStartupCheckpoint(checkpoint, details);
        },
        .executeDeferredStartupAsync =
            [weak = get_weak()]()
        {
            auto launch =
                [weak]() -> fire_and_forget
            {
                if (auto self = weak.get())
                {
                    auto lifetime = self->get_strong();
                    co_await ::Stereo2Spatial::ExecuteDeferredStartupCommandAsync(
                        self->BuildDeferredStartupCommandContext());
                }
            };
            launch();
        },
    };
}

::Stereo2Spatial::ShellStartupQueuePumpContext ShellView::BuildStartupQueuePumpContext()
{
    return ::Stereo2Spatial::ShellStartupQueuePumpContext{
        .startupCoordinator = m_configurationDomainState.startupCoordinator,
        .pumpLibraryGenerationQueueAsync =
            [weak = get_weak()]()
        {
            auto launch =
                [weak]() -> fire_and_forget
            {
                if (auto self = weak.get())
                {
                    auto lifetime = self->get_strong();
                    co_await ::Stereo2Spatial::ExecutePumpLibraryGenerationQueueCommandAsync(
                        self->BuildLibraryQueueCommandContext(),
                        ::Stereo2Spatial::BindShellLibraryQueueOperationState(
                            self->m_catalogDomainState.libraryQueueOperationState));
                }
            };
            launch();
        },
    };
}

} // namespace winrt::Stereo2Spatial::implementation
