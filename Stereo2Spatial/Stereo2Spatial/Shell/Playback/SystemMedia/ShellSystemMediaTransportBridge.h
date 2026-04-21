#pragma once

#include "Shell/Playback/PlaybackNonFatalDiagnostics.h"
#include "Shell/Playback/SystemMedia/ShellSystemMediaCoordinator.h"

#include <Windows.h>

#include <functional>

#include <winrt/Windows.Media.h>

namespace Stereo2Spatial
{
struct ShellSystemMediaTransportBridgeContext
{
    HWND windowHandle = nullptr;
    std::function<ShellSystemMediaUpdateRequest()> buildUpdateRequest;
    std::function<void(std::function<void()>)> uiDispatcher;
    std::function<void()> handlePauseCommand;
    std::function<void()> handlePlayCommand;
    std::function<void()> handleStopCommand;
    std::function<void(int)> handleAdjacentTrackCommand;
    std::function<void(double)> handleSeekCommand;
};

struct ShellSystemMediaTransportBridgeState
{
    ShellSystemMediaCoordinator coordinator;
    PlaybackNonFatalWarningState warningState;
    winrt::Windows::Media::SystemMediaTransportControls controls{nullptr};
    winrt::Windows::Media::ISystemMediaTransportControls2 controls2{nullptr};
    winrt::event_token buttonPressedToken{};
    winrt::event_token playbackPositionChangeToken{};
    bool buttonPressedRegistered = false;
    bool playbackPositionChangeRegistered = false;
};

void DispatchShellSystemMediaButtonCommand(
    ShellSystemMediaTransportBridgeContext const& context,
    winrt::Windows::Media::SystemMediaTransportControlsButton button);
void DispatchShellSystemMediaSeekRequest(
    ShellSystemMediaTransportBridgeContext const& context,
    double requestedSeconds);
void ReleaseShellSystemMediaTransportBridge(
    ShellSystemMediaTransportBridgeState& state) noexcept;
void EnsureShellSystemMediaTransportBridgeInitialized(
    ShellSystemMediaTransportBridgeContext const& context,
    ShellSystemMediaTransportBridgeState& state) noexcept;
void UpdateShellSystemMediaTransportBridge(
    ShellSystemMediaTransportBridgeContext const& context,
    ShellSystemMediaTransportBridgeState& state) noexcept;
} // namespace Stereo2Spatial
