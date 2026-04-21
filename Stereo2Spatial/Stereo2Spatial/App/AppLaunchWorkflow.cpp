#include "pch.h"

#include "AppLaunchWorkflow.h"

namespace Stereo2Spatial
{
LaunchOverrides MergeLaunchOverrides(
    LaunchOverrides const& launchOverrides,
    LaunchOverrides const& fileOverrides)
{
    auto mergedOverrides = launchOverrides;
    if (mergedOverrides.stateRootPath.empty())
    {
        mergedOverrides.stateRootPath = fileOverrides.stateRootPath;
    }
    if (mergedOverrides.settingsNamespace.empty())
    {
        mergedOverrides.settingsNamespace = fileOverrides.settingsNamespace;
    }
    if (mergedOverrides.windowTitleSuffix.empty())
    {
        mergedOverrides.windowTitleSuffix = fileOverrides.windowTitleSuffix;
    }
    if (mergedOverrides.themeTextStrongHex.empty())
    {
        mergedOverrides.themeTextStrongHex = fileOverrides.themeTextStrongHex;
    }
    if (mergedOverrides.themeTextMutedHex.empty())
    {
        mergedOverrides.themeTextMutedHex = fileOverrides.themeTextMutedHex;
    }
    if (!mergedOverrides.disableQueueWorker)
    {
        mergedOverrides.disableQueueWorker = fileOverrides.disableQueueWorker;
    }
    if (!mergedOverrides.simulatePlayback)
    {
        mergedOverrides.simulatePlayback = fileOverrides.simulatePlayback;
    }
    if (!mergedOverrides.simulateGeneration)
    {
        mergedOverrides.simulateGeneration = fileOverrides.simulateGeneration;
    }

    return mergedOverrides;
}

AppLaunchPlan BuildAppLaunchPlan(
    LaunchIsolationContract const&,
    bool const isCurrentPrimaryInstance)
{
    AppLaunchPlan plan;
    plan.shouldRedirectToPrimaryInstance = !isCurrentPrimaryInstance;
    plan.shouldRegisterPrimaryActivationHandler = isCurrentPrimaryInstance;
    plan.shouldAcquireStateRootLease = isCurrentPrimaryInstance;
    return plan;
}

PrimaryActivationDispatchAction BuildPrimaryActivationDispatchAction(
    bool const hasWindow,
    bool const dispatcherAvailable)
{
    if (!hasWindow)
    {
        return PrimaryActivationDispatchAction::SetPendingWindowActivation;
    }

    if (dispatcherAvailable)
    {
        return PrimaryActivationDispatchAction::EnqueueActivateMainWindow;
    }

    return PrimaryActivationDispatchAction::ActivateMainWindowImmediately;
}
} // namespace Stereo2Spatial
