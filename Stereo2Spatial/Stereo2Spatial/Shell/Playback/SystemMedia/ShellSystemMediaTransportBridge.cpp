#include "pch.h"
#include "Shell/Playback/SystemMedia/ShellSystemMediaTransportBridge.h"

#include <algorithm>
#include <cmath>

namespace
{
winrt::Windows::Foundation::TimeSpan TimeSpanFromPlaybackSeconds(double const seconds)
{
    auto const clampedSeconds = std::max(0.0, seconds);
    return winrt::Windows::Foundation::TimeSpan{
        static_cast<int64_t>(std::llround(clampedSeconds * 10'000'000.0))};
}

double PlaybackSecondsFromTimeSpan(
    winrt::Windows::Foundation::TimeSpan const& value) noexcept
{
    return static_cast<double>(value.count()) / 10'000'000.0;
}

winrt::Windows::Media::MediaPlaybackStatus ResolvePlaybackStatus(
    ::Stereo2Spatial::ShellSystemMediaPlaybackStatus const status) noexcept
{
    switch (status)
    {
    case ::Stereo2Spatial::ShellSystemMediaPlaybackStatus::Playing:
        return winrt::Windows::Media::MediaPlaybackStatus::Playing;
    case ::Stereo2Spatial::ShellSystemMediaPlaybackStatus::Paused:
        return winrt::Windows::Media::MediaPlaybackStatus::Paused;
    case ::Stereo2Spatial::ShellSystemMediaPlaybackStatus::Changing:
        return winrt::Windows::Media::MediaPlaybackStatus::Changing;
    default:
        return winrt::Windows::Media::MediaPlaybackStatus::Stopped;
    }
}

void DispatchOnUiThread(
    ::Stereo2Spatial::ShellSystemMediaTransportBridgeContext const& context,
    std::function<void()> work)
{
    if (!context.uiDispatcher || !work)
    {
        return;
    }

    context.uiDispatcher(std::move(work));
}

void ApplyUpdatePlan(
    ::Stereo2Spatial::ShellSystemMediaTransportBridgeState& state,
    ::Stereo2Spatial::ShellSystemMediaUpdatePlan const& plan)
{
    state.controls.IsEnabled(plan.enabled);
    if (!plan.enabled)
    {
        state.controls.PlaybackStatus(winrt::Windows::Media::MediaPlaybackStatus::Stopped);
        if (plan.clearDisplay)
        {
            auto updater = state.controls.DisplayUpdater();
            updater.ClearAll();
            updater.Update();
        }
        return;
    }

    state.controls.IsPlayEnabled(plan.playEnabled);
    state.controls.IsPauseEnabled(plan.pauseEnabled);
    state.controls.IsStopEnabled(plan.stopEnabled);
    state.controls.IsNextEnabled(plan.nextEnabled);
    state.controls.IsPreviousEnabled(plan.previousEnabled);

    if (plan.updateDisplay)
    {
        auto updater = state.controls.DisplayUpdater();
        updater.Type(winrt::Windows::Media::MediaPlaybackType::Music);
        updater.AppMediaId(L"Stereo2Spatial");
        auto musicProperties = updater.MusicProperties();
        musicProperties.Title(winrt::hstring{plan.title});
        musicProperties.Artist(winrt::hstring{plan.artist});
        musicProperties.AlbumTitle(winrt::hstring{plan.albumTitle});
        updater.Update();
    }

    state.controls.PlaybackStatus(ResolvePlaybackStatus(plan.playbackStatus));

    if (state.controls2 && plan.updateTimeline)
    {
        winrt::Windows::Media::SystemMediaTransportControlsTimelineProperties timeline;
        timeline.StartTime(TimeSpanFromPlaybackSeconds(0.0));
        timeline.EndTime(TimeSpanFromPlaybackSeconds(plan.timelineDurationSeconds));
        timeline.MinSeekTime(TimeSpanFromPlaybackSeconds(0.0));
        timeline.MaxSeekTime(TimeSpanFromPlaybackSeconds(plan.timelineDurationSeconds));
        timeline.Position(TimeSpanFromPlaybackSeconds(plan.timelinePositionSeconds));
        state.controls2.UpdateTimelineProperties(timeline);
    }
}

void ReportSystemMediaWarning(
    ::Stereo2Spatial::ShellSystemMediaTransportBridgeState& state,
    ::Stereo2Spatial::PlaybackNonFatalWarningId const warningId,
    winrt::hresult_error const& error)
{
    ::Stereo2Spatial::ReportPlaybackNonFatalWarningOnce(
        state.warningState,
        warningId,
        error);
}

void ReportSystemMediaWarning(
    ::Stereo2Spatial::ShellSystemMediaTransportBridgeState& state,
    ::Stereo2Spatial::PlaybackNonFatalWarningId const warningId,
    std::exception const& error)
{
    ::Stereo2Spatial::ReportPlaybackNonFatalWarningOnce(
        state.warningState,
        warningId,
        error);
}

void ReportSystemMediaUnknownWarning(
    ::Stereo2Spatial::ShellSystemMediaTransportBridgeState& state,
    ::Stereo2Spatial::PlaybackNonFatalWarningId const warningId)
{
    ::Stereo2Spatial::ReportPlaybackNonFatalUnknownWarningOnce(
        state.warningState,
        warningId);
}
} // namespace

namespace Stereo2Spatial
{
void DispatchShellSystemMediaButtonCommand(
    ShellSystemMediaTransportBridgeContext const& context,
    winrt::Windows::Media::SystemMediaTransportControlsButton const button)
{
    DispatchOnUiThread(context, [context, button]()
                       {
            switch (button)
            {
            case winrt::Windows::Media::SystemMediaTransportControlsButton::Pause:
                if (context.handlePauseCommand)
                {
                    context.handlePauseCommand();
                }
                break;
            case winrt::Windows::Media::SystemMediaTransportControlsButton::Play:
                if (context.handlePlayCommand)
                {
                    context.handlePlayCommand();
                }
                break;
            case winrt::Windows::Media::SystemMediaTransportControlsButton::Stop:
                if (context.handleStopCommand)
                {
                    context.handleStopCommand();
                }
                break;
            case winrt::Windows::Media::SystemMediaTransportControlsButton::Next:
                if (context.handleAdjacentTrackCommand)
                {
                    context.handleAdjacentTrackCommand(1);
                }
                break;
            case winrt::Windows::Media::SystemMediaTransportControlsButton::Previous:
                if (context.handleAdjacentTrackCommand)
                {
                    context.handleAdjacentTrackCommand(-1);
                }
                break;
            default:
                break;
            } });
}

void DispatchShellSystemMediaSeekRequest(
    ShellSystemMediaTransportBridgeContext const& context,
    double const requestedSeconds)
{
    DispatchOnUiThread(context, [context, requestedSeconds]()
                       {
            if (context.handleSeekCommand)
            {
                context.handleSeekCommand(requestedSeconds);
            } });
}

void ReleaseShellSystemMediaTransportBridge(
    ShellSystemMediaTransportBridgeState& state) noexcept
{
    try
    {
        if (state.controls2 && state.playbackPositionChangeRegistered)
        {
            state.controls2.PlaybackPositionChangeRequested(
                state.playbackPositionChangeToken);
        }
    }
    catch (winrt::hresult_error const& error)
    {
        ReportSystemMediaWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaReleaseSeekHandlerFailed,
            error);
    }
    catch (std::exception const& error)
    {
        ReportSystemMediaWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaReleaseSeekHandlerFailed,
            error);
    }
    catch (...)
    {
        ReportSystemMediaUnknownWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaReleaseSeekHandlerFailed);
    }

    try
    {
        if (state.controls && state.buttonPressedRegistered)
        {
            state.controls.ButtonPressed(state.buttonPressedToken);
        }
    }
    catch (winrt::hresult_error const& error)
    {
        ReportSystemMediaWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaReleaseButtonHandlerFailed,
            error);
    }
    catch (std::exception const& error)
    {
        ReportSystemMediaWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaReleaseButtonHandlerFailed,
            error);
    }
    catch (...)
    {
        ReportSystemMediaUnknownWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaReleaseButtonHandlerFailed);
    }

    state.playbackPositionChangeRegistered = false;
    state.buttonPressedRegistered = false;
    state.controls2 = nullptr;
    state.controls = nullptr;
}

void EnsureShellSystemMediaTransportBridgeInitialized(
    ShellSystemMediaTransportBridgeContext const& context,
    ShellSystemMediaTransportBridgeState& state) noexcept
{
    if (context.windowHandle == nullptr || state.controls)
    {
        return;
    }

    try
    {
        auto interop = winrt::get_activation_factory<
            winrt::Windows::Media::SystemMediaTransportControls,
            ISystemMediaTransportControlsInterop>();

        winrt::check_hresult(interop->GetForWindow(
            context.windowHandle,
            winrt::guid_of<winrt::Windows::Media::SystemMediaTransportControls>(),
            winrt::put_abi(state.controls)));

        state.controls2 =
            state.controls.try_as<winrt::Windows::Media::ISystemMediaTransportControls2>();

        state.buttonPressedToken = state.controls.ButtonPressed(
            [context](
                winrt::Windows::Media::SystemMediaTransportControls const&,
                winrt::Windows::Media::SystemMediaTransportControlsButtonPressedEventArgs const& args)
            {
                DispatchShellSystemMediaButtonCommand(context, args.Button());
            });
        state.buttonPressedRegistered = true;

        if (state.controls2)
        {
            state.playbackPositionChangeToken =
                state.controls2.PlaybackPositionChangeRequested(
                    [context](
                        winrt::Windows::Media::SystemMediaTransportControls const&,
                        winrt::Windows::Media::PlaybackPositionChangeRequestedEventArgs const& args)
                    {
                        DispatchShellSystemMediaSeekRequest(
                            context,
                            PlaybackSecondsFromTimeSpan(args.RequestedPlaybackPosition()));
                    });
            state.playbackPositionChangeRegistered = true;
        }
    }
    catch (winrt::hresult_error const& error)
    {
        ReportSystemMediaWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaInitializeFailed,
            error);
        ReleaseShellSystemMediaTransportBridge(state);
    }
    catch (std::exception const& error)
    {
        ReportSystemMediaWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaInitializeFailed,
            error);
        ReleaseShellSystemMediaTransportBridge(state);
    }
    catch (...)
    {
        ReportSystemMediaUnknownWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaInitializeFailed);
        ReleaseShellSystemMediaTransportBridge(state);
    }
}

void UpdateShellSystemMediaTransportBridge(
    ShellSystemMediaTransportBridgeContext const& context,
    ShellSystemMediaTransportBridgeState& state) noexcept
{
    if (!state.controls || !context.buildUpdateRequest)
    {
        return;
    }

    try
    {
        ApplyUpdatePlan(
            state,
            state.coordinator.BuildUpdatePlan(context.buildUpdateRequest()));
    }
    catch (winrt::hresult_error const& error)
    {
        ReportSystemMediaWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaUpdateFailed,
            error);
        ReleaseShellSystemMediaTransportBridge(state);
    }
    catch (std::exception const& error)
    {
        ReportSystemMediaWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaUpdateFailed,
            error);
        ReleaseShellSystemMediaTransportBridge(state);
    }
    catch (...)
    {
        ReportSystemMediaUnknownWarning(
            state,
            PlaybackNonFatalWarningId::SystemMediaUpdateFailed);
        ReleaseShellSystemMediaTransportBridge(state);
    }
}
} // namespace Stereo2Spatial
