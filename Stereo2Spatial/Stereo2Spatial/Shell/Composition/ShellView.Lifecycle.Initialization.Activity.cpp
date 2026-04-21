#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Library/LibraryInteractionHandlers.h"
#include "Shell/Library/LibraryMaintenanceCommands.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"
#include "Shell/Navigation/ShellChromeCommands.h"
#include "Shell/Maintenance/ShellMaintenanceCommands.h"
#include "Shell/Infrastructure/ShellRetainedAsyncActionUtilities.h"
#include "Shell/Composition/ShellViewportInteractionHandlers.h"

#include <utility>

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::AttachActivityCommandHandlers()
{
    auto const weak = get_weak();

    m_shellActivityCommands->AttachNotifySectionContentLoadedHandler(
        [weak](std::wstring_view operation)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteThemeProbeContentLoadedInteraction(
                    self->DispatcherQueue(),
                    self->m_configurationDomainState.settingsStore.HasNamespacePrefix(),
                    [weak = self->get_weak(), operation = std::wstring{operation}]()
                    {
                        if (auto inner = weak.get())
                        {
                            inner->QueueThemeVisualProbe(operation);
                        }
                    });
            }
        });
    m_shellActivityCommands->AttachModifyLibraryQueueJobHandler(
        [weak](int64_t queueJobId, ::Stereo2Spatial::ShellLibraryQueueMutationAction action)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteModifyLibraryQueueJobInteraction(
                    self->BuildLibraryInteractionContext(),
                    queueJobId,
                    action);
            }
        });
    m_shellActivityCommands->AttachLoadHistoryViewportHandler(
        [weak](winrt::Windows::Foundation::IInspectable const& viewport)
        {
            if (auto self = weak.get())
            {
                if (!viewport)
                {
                    return;
                }

                ::Stereo2Spatial::ExecuteListViewportLoadedInteraction(
                    self->m_catalogDomainState.viewportInteractionState.historyJobs,
                    self->BuildHistoryViewportInteractionContext(),
                    viewport);
            }
        });
    m_shellActivityCommands->AttachUnloadHistoryViewportHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteListViewportUnloadedInteraction(
                    self->m_catalogDomainState.viewportInteractionState.historyJobs,
                    self->BuildHistoryViewportInteractionContext());
            }
        });
    m_shellActivityCommands->AttachRemoveHistoryJobHandler(
        [weak](int64_t historyJobId, std::wstring title)
        {
            if (auto self = weak.get())
            {
                [self, historyJobId, title = std::move(title)]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteRemoveHistoryJobCommandAsync(
                        self->BuildMaintenanceCommandContext(),
                        ::Stereo2Spatial::BindShellMaintenanceOperationState(
                            self->m_maintenanceOperationState),
                        historyJobId,
                        title);
                }();
            }
        });
    m_shellActivityCommands->AttachClearHistoryHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                auto const historyJobTotalCount =
                    self->m_catalogDomainState.snapshotState.LatestSnapshot().historyJobTotalCount;

                [self, historyJobTotalCount]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteClearHistoryCommandAsync(
                        self->BuildMaintenanceCommandContext(),
                        ::Stereo2Spatial::BindShellMaintenanceOperationState(
                            self->m_maintenanceOperationState),
                        historyJobTotalCount);
                }();
            }
        });
    m_shellActivityCommands->AttachActionSummaryHandler(
        [weak](winrt::hstring const& summary)
        {
            if (auto self = weak.get())
            {
                self->UpdateActionSummary(summary);
            }
        });
}

void ShellView::AttachLibraryMaintenanceCommandHandlers()
{
    auto const weak = get_weak();

    m_shellLibraryMaintenanceCommands->AttachStartImportLibraryRootHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::StartRetainedAsyncAction(
                    *self,
                    self->m_maintenanceOperationState.importLibraryRootOperation,
                    self->m_maintenanceOperationState.importLibraryRootInFlight,
                    [self]()
                    {
                        return ::Stereo2Spatial::ExecuteImportLibraryRootCommandAsync(
                            self->BuildMaintenanceCommandContext(),
                            ::Stereo2Spatial::BindShellMaintenanceOperationState(
                                self->m_maintenanceOperationState));
                    },
                    [](auto& owner)
                    {
                        owner.m_maintenanceOperationState.importLibraryRootOperation = nullptr;
                    });
            }
        });
    m_shellLibraryMaintenanceCommands->AttachStartRescanLibraryHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::StartRetainedAsyncAction(
                    *self,
                    self->m_maintenanceOperationState.rescanLibraryOperation,
                    self->m_maintenanceOperationState.rescanLibraryInFlight,
                    [self]()
                    {
                        return ::Stereo2Spatial::ExecuteRescanLibraryCommandAsync(
                            self->BuildMaintenanceCommandContext(),
                            ::Stereo2Spatial::BindShellMaintenanceOperationState(
                                self->m_maintenanceOperationState));
                    },
                    [](auto& owner)
                    {
                        owner.m_maintenanceOperationState.rescanLibraryOperation = nullptr;
                    });
            }
        });
    m_shellLibraryMaintenanceCommands->AttachRemoveLibraryRootHandler(
        [weak](std::wstring rootPath, std::wstring displayName)
        {
            if (auto self = weak.get())
            {
                [self, rootPath = std::move(rootPath), displayName = std::move(displayName)]() -> winrt::fire_and_forget
                {
                    co_await ::Stereo2Spatial::ExecuteRemoveLibraryRootCommandAsync(
                        self->BuildMaintenanceCommandContext(),
                        ::Stereo2Spatial::BindShellMaintenanceOperationState(
                            self->m_maintenanceOperationState),
                        rootPath,
                        displayName);
                }();
            }
        });
    m_shellLibraryMaintenanceCommands->AttachCancelImportLibraryRootHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::CancelRetainedAsyncAction(
                    self->m_maintenanceOperationState.importLibraryRootOperation,
                    self->m_maintenanceOperationState.importLibraryRootInFlight,
                    L"Cancelling library import...",
                    [self](winrt::hstring const& summary)
                    {
                        self->UpdateActionSummary(summary);
                    });
            }
        });
    m_shellLibraryMaintenanceCommands->AttachCancelRescanLibraryHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::CancelRetainedAsyncAction(
                    self->m_maintenanceOperationState.rescanLibraryOperation,
                    self->m_maintenanceOperationState.rescanLibraryInFlight,
                    L"Cancelling library refresh...",
                    [self](winrt::hstring const& summary)
                    {
                        self->UpdateActionSummary(summary);
                    });
            }
        });
}

void ShellView::AttachChromeCommandHandlers()
{
    auto const weak = get_weak();

    m_shellChromeCommands->AttachNavigationAdapter(m_shellNavigationAdapter);
    m_shellChromeCommands->AttachSearchQueryMutationHandler(
        [weak](std::wstring normalizedQuery)
        {
            if (auto self = weak.get())
            {
                self->m_catalogDomainState.searchQuery = std::move(normalizedQuery);
                self->m_catalogDomainState.collectionPresenterState.visibleLibraryTrackCount = 0;
                self->m_catalogDomainState.collectionPresenterState.visibleHistoryJobCount = 0;
            }
        });
    m_shellChromeCommands->AttachSelectSectionHandler(
        [weak](::Stereo2Spatial::ShellViewSection section)
        {
            if (auto self = weak.get())
            {
                self->ApplySectionSelection(section);
            }
        });
    m_shellChromeCommands->AttachRefreshInteractionContextFactory(
        [weak]()
        {
            if (auto self = weak.get())
            {
                return self->BuildRefreshInteractionContext();
            }

            return ::Stereo2Spatial::ShellRefreshInteractionContext{};
        });
    m_shellChromeCommands->AttachActionSummaryHandler(
        [weak](winrt::hstring const& summary)
        {
            if (auto self = weak.get())
            {
                self->UpdateActionSummary(summary);
            }
        });
    m_shellChromeCommands->AttachImportLibraryRootHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::StartRetainedAsyncAction(
                    *self,
                    self->m_maintenanceOperationState.importLibraryRootOperation,
                    self->m_maintenanceOperationState.importLibraryRootInFlight,
                    [self]()
                    {
                        return ::Stereo2Spatial::ExecuteImportLibraryRootCommandAsync(
                            self->BuildMaintenanceCommandContext(),
                            ::Stereo2Spatial::BindShellMaintenanceOperationState(
                                self->m_maintenanceOperationState));
                    },
                    [](auto& owner)
                    {
                        owner.m_maintenanceOperationState.importLibraryRootOperation = nullptr;
                    });
            }
        });
    m_shellChromeCommands->AttachRescanLibraryHandler(
        [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::StartRetainedAsyncAction(
                    *self,
                    self->m_maintenanceOperationState.rescanLibraryOperation,
                    self->m_maintenanceOperationState.rescanLibraryInFlight,
                    [self]()
                    {
                        return ::Stereo2Spatial::ExecuteRescanLibraryCommandAsync(
                            self->BuildMaintenanceCommandContext(),
                            ::Stereo2Spatial::BindShellMaintenanceOperationState(
                                self->m_maintenanceOperationState));
                    },
                    [](auto& owner)
                    {
                        owner.m_maintenanceOperationState.rescanLibraryOperation = nullptr;
                    });
            }
        });
}
} // namespace winrt::Stereo2Spatial::implementation
