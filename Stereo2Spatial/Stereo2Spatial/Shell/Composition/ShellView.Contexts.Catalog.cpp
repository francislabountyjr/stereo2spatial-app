#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Library/LibraryInteractionRuntimeFactory.h"
#include "Shell/Library/LibraryQueueCommands.h"
#include "Shell/Library/ShellLibraryRootsPaneHost.h"
#include "Shell/Library/ShellLibrarySurfaceHost.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Composition/ShellViewSurfaceHost.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace
{
[[nodiscard]] winrt::Stereo2Spatial::implementation::ShellLibraryRootsPaneHost* TryGetLibraryRootsPaneHost(
    winrt::Stereo2Spatial::implementation::ShellView& owner)
{
    auto const rootsHost = owner.SurfaceHost().LibrarySurfaceHost().LibraryRootsPaneHost();
    if (!rootsHost)
    {
        return nullptr;
    }

    return winrt::get_self<winrt::Stereo2Spatial::implementation::ShellLibraryRootsPaneHost>(rootsHost);
}
} // namespace

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellLibraryInteractionContext ShellView::BuildLibraryInteractionContext()
{
    auto const weak = get_weak();
    return ::Stereo2Spatial::BuildShellLibraryInteractionContext(
        ::Stereo2Spatial::ShellLibraryInteractionRuntimeServices{
            .hasLibraryTracks =
                [weak]()
            {
                if (auto self = weak.get())
                {
                    return self->m_catalogDomainState.snapshotState.TotalProjectedLibraryTrackCount(
                               !self->m_catalogDomainState.searchQuery.empty()) > 0;
                }

                return false;
            },
            .librarySearchActive =
                [weak]()
            {
                if (auto self = weak.get())
                {
                    return !self->m_catalogDomainState.searchQuery.empty();
                }

                return false;
            },
            .latestLibraryTrackTotalCount =
                [weak]()
            {
                if (auto self = weak.get())
                {
                    return self->m_catalogDomainState.snapshotState.LatestSnapshot().libraryTrackTotalCount;
                }

                return size_t{0};
            },
            .totalProjectedLibraryTrackCount =
                [weak]()
            {
                if (auto self = weak.get())
                {
                    return self->m_catalogDomainState.snapshotState.TotalProjectedLibraryTrackCount(
                        !self->m_catalogDomainState.searchQuery.empty());
                }

                return size_t{0};
            },
            .ensureLibraryTracksLoadedAsync =
                [weak](uint32_t const desiredCount) -> IAsyncAction
            {
                if (auto self = weak.get())
                {
                    auto lifetime = self->get_strong();
                    co_await ::Stereo2Spatial::ExecuteEnsureLibraryTracksLoadedCommandAsync(
                        self->BuildCatalogProjectionCommandContext(),
                        ::Stereo2Spatial::BindShellCatalogProjectionOperationState(
                            self->m_catalogDomainState.projectionOperationState),
                        desiredCount,
                        self->kLibraryTrackPageIncrement);
                }
            },
            .ensureLibraryTrackVisibleCount =
                [weak](uint32_t const desiredCount)
            {
                if (auto self = weak.get())
                {
                    self->EnsureLibraryTrackVisibleCount(desiredCount);
                }
            },
            .selectAllVisibleLibraryTracks =
                [weak]()
            {
                if (auto self = weak.get())
                {
                    if (auto const librarySurfaceHost = self->SurfaceHost().LibrarySurfaceHost())
                    {
                        if (auto const adapter =
                                winrt::get_self<winrt::Stereo2Spatial::implementation::ShellLibrarySurfaceHost>(
                                    librarySurfaceHost)
                                    ->LibraryTracksListAdapter())
                        {
                            return adapter->SelectAllVisibleLibraryTracks();
                        }
                    }
                }

                return ::Stereo2Spatial::ShellLibraryTrackBulkSelectionResult{};
            },
            .clearLibraryTrackSelection =
                [weak]()
            {
                if (auto self = weak.get())
                {
                    if (auto const librarySurfaceHost = self->SurfaceHost().LibrarySurfaceHost())
                    {
                        if (auto const adapter =
                                winrt::get_self<winrt::Stereo2Spatial::implementation::ShellLibrarySurfaceHost>(
                                    librarySurfaceHost)
                                    ->LibraryTracksListAdapter())
                        {
                            adapter->ClearLibraryTrackSelection();
                        }
                    }
                }
            },
            .queueLibraryTrackGeneration =
                [weak](int64_t const trackId)
            {
                auto launch =
                    [weak, trackId]() -> fire_and_forget
                {
                    if (auto self = weak.get())
                    {
                        auto lifetime = self->get_strong();
                        co_await ::Stereo2Spatial::ExecuteQueueLibraryTrackGenerationCommandAsync(
                            self->BuildLibraryQueueCommandContext(),
                            trackId);
                    }
                };
                launch();
            },
            .queueLibraryTrackGenerationWithOverrides =
                [weak](int64_t const trackId) -> IAsyncAction
            {
                if (auto self = weak.get())
                {
                    auto lifetime = self->get_strong();
                    co_await self->QueueWithGenerationOverridesAsync(trackId);
                }
            },
            .removeLibraryRoot =
                [weak](std::wstring rootPath, std::wstring displayName)
            {
                if (auto self = weak.get())
                {
                    if (auto const rootsHost = TryGetLibraryRootsPaneHost(*self))
                    {
                        rootsHost->RemoveLibraryRoot(std::move(rootPath), std::move(displayName));
                    }
                }
            },
            .queueSelectedLibraryTracks =
                [weak]()
            {
                auto launch =
                    [weak]() -> fire_and_forget
                {
                    if (auto self = weak.get())
                    {
                        auto lifetime = self->get_strong();
                        co_await ::Stereo2Spatial::ExecuteQueueSelectedLibraryTrackGenerationCommandAsync(
                            self->BuildLibraryQueueCommandContext(),
                            false);
                    }
                };
                launch();
            },
            .queueSelectedLibraryTracksWithOverrides =
                [weak]() -> IAsyncAction
            {
                if (auto self = weak.get())
                {
                    auto lifetime = self->get_strong();
                    co_await self->QueueWithGenerationOverridesAsync(std::nullopt);
                }
            },
            .deleteSelectedLibraryArtifacts =
                [weak](bool const deleteSpatialArtifacts, bool const deleteBinauralArtifacts)
            {
                auto launch =
                    [weak, deleteSpatialArtifacts, deleteBinauralArtifacts]() -> fire_and_forget
                {
                    if (auto self = weak.get())
                    {
                        auto lifetime = self->get_strong();
                        co_await ::Stereo2Spatial::ExecuteDeleteSelectedLibraryArtifactsCommandAsync(
                            self->BuildLibraryQueueCommandContext(),
                            deleteSpatialArtifacts,
                            deleteBinauralArtifacts);
                    }
                };
                launch();
            },
            .modifyLibraryQueueJob =
                [weak](
                    int64_t const queueJobId,
                    ::Stereo2Spatial::ShellLibraryQueueMutationAction const action)
            {
                auto launch =
                    [weak, queueJobId, action]() -> fire_and_forget
                {
                    if (auto self = weak.get())
                    {
                        auto lifetime = self->get_strong();
                        co_await ::Stereo2Spatial::ExecuteModifyLibraryQueueJobCommandAsync(
                            self->BuildLibraryQueueCommandContext(),
                            queueJobId,
                            action);
                    }
                };
                launch();
            },
            .removeHistoryJob =
                [weak](int64_t const historyJobId, std::wstring title)
            {
                if (auto self = weak.get())
                {
                    if (self->m_shellActivityCommands)
                    {
                        self->m_shellActivityCommands->RemoveHistoryJob(
                            historyJobId,
                            std::move(title));
                    }
                }
            },
            .clearHistory =
                [weak]()
            {
                if (auto self = weak.get())
                {
                    if (self->m_shellActivityCommands)
                    {
                        self->m_shellActivityCommands->ClearHistory();
                    }
                }
            },
            .updateActionSummary =
                [weak](hstring const& summary)
            {
                if (auto self = weak.get())
                {
                    self->UpdateActionSummary(summary);
                }
            },
            .reportUnexpectedAsyncFailure =
                [weak](
                    std::exception_ptr const& error,
                    std::wstring_view const diagnosticsEventName,
                    std::wstring_view const diagnosticsMessage,
                    std::wstring_view const userSummary)
            {
                if (auto self = weak.get())
                {
                    self->HandleUnexpectedAsyncFailure(
                        error,
                        diagnosticsEventName,
                        diagnosticsMessage,
                        userSummary);
                }
            },
        });
}
} // namespace winrt::Stereo2Spatial::implementation
