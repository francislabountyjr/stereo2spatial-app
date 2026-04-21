#pragma once

#include "LaunchOverrides.h"
#include "App/State/StateRootIsolation.h"

namespace Stereo2Spatial
{
enum class PrimaryActivationDispatchAction
{
    SetPendingWindowActivation,
    EnqueueActivateMainWindow,
    ActivateMainWindowImmediately,
};

struct AppLaunchPlan
{
    bool shouldRedirectToPrimaryInstance = false;
    bool shouldRegisterPrimaryActivationHandler = false;
    bool shouldAcquireStateRootLease = false;
};

LaunchOverrides MergeLaunchOverrides(
    LaunchOverrides const& launchOverrides,
    LaunchOverrides const& fileOverrides);

AppLaunchPlan BuildAppLaunchPlan(
    LaunchIsolationContract const& launchIsolation,
    bool isCurrentPrimaryInstance);

PrimaryActivationDispatchAction BuildPrimaryActivationDispatchAction(
    bool hasWindow,
    bool dispatcherAvailable);
} // namespace Stereo2Spatial
