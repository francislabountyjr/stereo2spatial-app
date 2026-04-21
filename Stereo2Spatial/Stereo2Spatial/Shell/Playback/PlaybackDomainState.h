#pragma once

#include <memory>

#include "Workers/BrokeredNativePlaybackService.h"
#include "Shell/Playback/PlaybackCoordinator.h"
#include "Shell/Playback/PlaybackPanePresenter.h"
#include "Shell/Playback/PlaybackWorkflow.h"
#include "Shell/Interaction/ShellProgressInteractionHandlers.h"
#include "Shell/Playback/SystemMedia/ShellSystemMediaTransportBridge.h"
#include "Shell/Playback/Backends/WindowsMediaPlaybackService.h"

namespace Stereo2Spatial
{
struct ShellPlaybackDomainState
{
    std::unique_ptr<BrokeredNativePlaybackService> playbackService;
    std::unique_ptr<WindowsMediaPlaybackService> managedPlaybackService;
    ShellSystemMediaTransportBridgeState systemMediaTransportBridgeState;
    std::shared_ptr<ShellProgressInteractionState> progressInteractionState;
    ShellPlaybackCoordinator playbackCoordinator;
    ShellPlaybackWorkflow playbackWorkflow;
    ShellPlaybackPanePresentationState playbackPanePresentationState;
};
} // namespace Stereo2Spatial
