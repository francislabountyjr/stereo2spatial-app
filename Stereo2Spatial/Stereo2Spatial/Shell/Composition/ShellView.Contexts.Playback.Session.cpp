#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/CatalogProjectionCommands.h"
#include "Shell/Library/ShellLibrarySurfaceHost.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Playback/PlaybackSeekTimerHandlers.h"
#include "Shell/Playback/PlaybackSessionCommands.h"
#include "Shell/Composition/ShellViewSurfaceHost.h"

#include <utility>

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellPlaybackSessionCommandContext ShellView::BuildPlaybackSessionCommandContext()
{
    auto const dispatcher = DispatcherQueue();
    auto const weak = get_weak();
    ::Stereo2Spatial::ShellPlaybackSessionCommandContext context{
        .playbackCoordinator = &m_playbackDomainState.playbackCoordinator,
        .playbackWorkflow = &m_playbackDomainState.playbackWorkflow,
        .simulatePlayback = m_lifecycleState.simulatePlaybackForAutomation,
        .playbackRuntime =
            [this]()
        {
            return PlaybackRuntime();
        },
        .uiDispatcher =
            [dispatcher, weak](std::function<void()> work)
        {
            dispatcher.TryEnqueue([weak, work = std::move(work)]() mutable
                                  {
                        if (weak.get() && work)
                        {
                            work();
                        } });
        },
        .resolvePlaybackTrack =
            [this](int64_t const trackId) -> std::optional<::Stereo2Spatial::ShellPlaybackTrack>
        {
            return ResolveProjectedPlaybackTrack(trackId);
        },
        .selectedTrackId =
            [this]()
        {
            return m_catalogDomainState.selectedLibraryTrackId;
        },
        .projectedTrackIndex =
            [this](int64_t const trackId) -> std::optional<size_t>
        {
            return FindProjectedPlaybackTrackIndex(trackId);
        },
        .projectedTrackIdAt =
            [this](size_t const index) -> std::optional<int64_t>
        {
            return ProjectedPlaybackTrackIdAt(index);
        },
        .loadedProjectedTrackCount =
            [this]()
        {
            return m_catalogDomainState.snapshotState.ProjectedSnapshot().libraryTracks.size();
        },
        .totalProjectedTrackCount =
            [this]()
        {
            return m_catalogDomainState.snapshotState.TotalProjectedLibraryTrackCount(
                !m_catalogDomainState.searchQuery.empty());
        },
        .synchronizeSelectedTrack =
            [weak](int64_t const trackId)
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
                        adapter->SynchronizeSelectedPlaybackTrack(trackId);
                    }
                }
            }
        },
        .continueAdjacentTrackPlaybackAsync =
            [weak](int const direction, int64_t const expectedTrackId, uint32_t const desiredCount)
        {
            auto launch =
                [weak, direction, expectedTrackId, desiredCount]() -> fire_and_forget
            {
                if (auto self = weak.get())
                {
                    auto lifetime = self->get_strong();
                    co_await ::Stereo2Spatial::ExecuteContinueAdjacentTrackPlaybackCommandAsync(
                        self->BuildPlaybackSessionCommandContext(),
                        direction,
                        expectedTrackId,
                        desiredCount);
                }
            };
            launch();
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
        .ensureVisibleTrackCount =
            [this](uint32_t const desiredCount)
        {
            EnsureLibraryTrackVisibleCount(desiredCount);
        },
        .stopPlaybackSeekTimer =
            [this]()
        {
            ::Stereo2Spatial::ExecuteStopPlaybackSeekTimerInteraction(
                BuildPlaybackSeekTimerContext());
        },
        .restartPlaybackSeekTimer =
            [this]()
        {
            ::Stereo2Spatial::ExecuteRestartPlaybackSeekTimerInteraction(
                BuildPlaybackSeekTimerContext());
        },
        .raisePlaybackPropertyChanges =
            [this]()
        {
            RaisePlaybackPropertyChanges();
        },
        .raisePropertyChanged =
            [this](std::wstring_view const propertyName)
        {
            RaisePropertyChanged(propertyName);
        },
        .updateActionSummary =
            [this](hstring const& summary)
        {
            UpdateActionSummary(summary);
        },
        .applyPlaybackVolume =
            [this](double const volume)
        {
            if (auto* const service = m_playbackDomainState.playbackService.get())
            {
                service->SetVolume(volume);
            }
            if (auto* const service = m_playbackDomainState.managedPlaybackService.get())
            {
                service->SetVolume(volume);
            }
        },
        .applyComparisonChannelVolumes =
            [this](double const leftVolume, double const rightVolume)
        {
            if (auto* const service = m_playbackDomainState.playbackService.get())
            {
                service->SetComparisonChannelVolumes(
                    leftVolume,
                    rightVolume);
            }
        },
        .persistPlaybackVolumePercent =
            [this](double const volumePercent)
        {
            m_configurationDomainState.settingsStore.SaveDouble(
                L"playback_volume_percent",
                volumePercent);
        },
        .persistComparisonLeftVolumePercent =
            [this](double const volumePercent)
        {
            m_configurationDomainState.settingsStore.SaveDouble(
                L"comparison_left_volume_percent",
                volumePercent);
        },
        .persistComparisonRightVolumePercent =
            [this](double const volumePercent)
        {
            m_configurationDomainState.settingsStore.SaveDouble(
                L"comparison_right_volume_percent",
                volumePercent);
        },
        .onPlaybackProgress =
            [weak](::Stereo2Spatial::NativePlaybackProgress const& progress)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteApplyPlaybackProgressCommand(
                    self->BuildPlaybackSessionCommandContext(),
                    progress);
            }
        },
        .onPlaybackCompletion =
            [weak](::Stereo2Spatial::NativePlaybackResult const& result)
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteApplyPlaybackCompletionCommand(
                    self->BuildPlaybackSessionCommandContext(),
                    result);
            }
        },
        .reportUnexpectedAsyncFailure =
            [this](
                std::exception_ptr const& error,
                std::wstring_view const diagnosticsEventName,
                std::wstring_view const diagnosticsMessage,
                std::wstring_view const userSummary)
        {
            HandleUnexpectedAsyncFailure(
                error,
                diagnosticsEventName,
                diagnosticsMessage,
                userSummary);
        },
    };
    return context;
}
} // namespace winrt::Stereo2Spatial::implementation
