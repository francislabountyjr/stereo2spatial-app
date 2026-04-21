#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"
#include "Shell/Composition/ShellViewLifecycleHandlers.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{

ShellView::~ShellView()
{
    CancelRetainedShellOperations();

    auto const viewportUnregistrationContext =
        ::Stereo2Spatial::BuildShellListViewportInteractionContext(
            {
                .dispatcher = winrt::Microsoft::UI::Dispatching::DispatcherQueue{nullptr},
                .queueThemeProbeOnContentLoaded = false,
                .registerViewChanged = {},
                .unregisterViewChanged = {},
                .maybeLoadMore = {},
                .queueThemeVisualProbe = {},
            });
    ::Stereo2Spatial::ExecuteShellViewLifecycleTeardown(
        m_lifecycleState.interactionState,
        ::Stereo2Spatial::ShellViewLifecycleTeardownContext{
            .unregisterDeferredStartupLoadedHandler =
                [this]()
            {
                UnregisterDeferredStartupLoadedHandler();
            },
            .stopActionSummaryTimer =
                [this]()
            {
                StopAndReleaseTimer(m_lifecycleState.actionSummaryTimer);
            },
            .stopRefreshTimer =
                [this]()
            {
                StopAndReleaseTimer(m_lifecycleState.refreshTimer);
            },
            .stopProgressFlushTimer =
                [this]()
            {
                StopAndReleaseTimer(m_lifecycleState.progressFlushTimer);
            },
            .stopPlaybackSeekTimer =
                [this]()
            {
                StopAndReleaseTimer(m_lifecycleState.playbackSeekTimer);
            },
            .releaseViewportInteractions =
                [this, viewportUnregistrationContext]()
            {
                ::Stereo2Spatial::ExecuteListViewportUnloadedInteraction(
                    m_catalogDomainState.viewportInteractionState.libraryTracks,
                    viewportUnregistrationContext);
                ::Stereo2Spatial::ExecuteListViewportUnloadedInteraction(
                    m_catalogDomainState.viewportInteractionState.historyJobs,
                    viewportUnregistrationContext);
            },
            .releaseSystemMediaTransportBridge =
                [this]()
            {
                ::Stereo2Spatial::ReleaseShellSystemMediaTransportBridge(
                    m_playbackDomainState.systemMediaTransportBridgeState);
            },
        });
}
} // namespace winrt::Stereo2Spatial::implementation
