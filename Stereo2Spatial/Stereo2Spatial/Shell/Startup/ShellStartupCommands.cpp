#include "pch.h"
#include "Shell/Startup/ShellStartupCommands.h"

#include "Diagnostics/DiagnosticsService.h"
#include "App/Recovery/InterruptedWorkloadRecovery.h"

#include <string>

using namespace winrt;
using namespace Windows::Foundation;

namespace
{
std::wstring BoolToken(bool const value)
{
    return value ? std::wstring{L"true"} : std::wstring{L"false"};
}

void LogStartupCheckpoint(
    ::Stereo2Spatial::ShellDeferredStartupScheduleContext const& context,
    std::wstring_view const checkpoint,
    std::wstring_view const details = {})
{
    if (context.logStartupCheckpoint)
    {
        context.logStartupCheckpoint(checkpoint, details);
    }
}

void LogStartupCheckpoint(
    ::Stereo2Spatial::ShellDeferredStartupCommandContext const& context,
    std::wstring_view const checkpoint,
    std::wstring_view const details = {})
{
    if (context.logStartupCheckpoint)
    {
        context.logStartupCheckpoint(checkpoint, details);
    }
}

void RunLowPriorityOrInline(
    winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher,
    std::function<void()> const& action)
{
    if (!action)
    {
        return;
    }

    if (dispatcher)
    {
        if (dispatcher.TryEnqueue(
                winrt::Microsoft::UI::Dispatching::DispatcherQueuePriority::Low,
                [action]()
                {
                    action();
                }))
        {
            return;
        }
    }

    action();
}

::Stereo2Spatial::InterruptedGenerationRecoverySummary RecoverInterruptedGenerationStateFromContext(
    ::Stereo2Spatial::ShellDeferredStartupCommandContext const& context,
    std::wstring_view const stateRootPath)
{
    if (context.recoverInterruptedGenerationState)
    {
        return context.recoverInterruptedGenerationState(stateRootPath);
    }

    return ::Stereo2Spatial::RecoverInterruptedGenerationState(stateRootPath);
}

::Stereo2Spatial::ShellDefaultHrtfSelectionResult EnsureDefaultHrtfSelectionFromContext(
    ::Stereo2Spatial::ShellDeferredStartupCommandContext const& context,
    std::wstring_view const currentSelectedHrtfPath)
{
    if (context.ensureDefaultHrtfSelection)
    {
        return context.ensureDefaultHrtfSelection(
            currentSelectedHrtfPath,
            context.persistSelectedHrtfPath);
    }

    return ::Stereo2Spatial::EnsureBundledDefaultHrtfSelection(
        currentSelectedHrtfPath,
        context.persistSelectedHrtfPath);
}
} // namespace

namespace Stereo2Spatial
{
void ExecuteScheduleDeferredStartupCommand(
    ShellDeferredStartupScheduleContext const& context)
{
    if (!context.executeDeferredStartupAsync)
    {
        return;
    }

    if (!context.startupCoordinator.ScheduleDeferredStartup())
    {
        return;
    }

    LogStartupCheckpoint(context, L"deferred_startup_scheduled");
    RunLowPriorityOrInline(
        context.dispatcher,
        context.executeDeferredStartupAsync);
}

void ExecuteEnsureStartupQueuePumpCommand(
    ShellStartupQueuePumpContext const& context)
{
    if (!context.pumpLibraryGenerationQueueAsync)
    {
        return;
    }

    if (!context.startupCoordinator.TriggerQueuePump())
    {
        return;
    }

    context.pumpLibraryGenerationQueueAsync();
}

IAsyncAction ExecuteDeferredStartupCommandAsync(
    ShellDeferredStartupCommandContext context)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    auto const stateRootPath = context.stateRootPath;
    auto const previousSelectedHrtfPath = context.selectedHrtfPath;
    InterruptedWorkloadRecoverySummary interruptedWorkloadSummary;
    InterruptedGenerationRecoverySummary recoverySummary;
    ShellManagedAssetStagingCleanupSummary assetCleanupSummary;
    std::wstring recoveryErrorSummary;
    std::wstring interruptedWorkloadUserSummary;
    bool recoveryFailed = false;
    bool interruptedWorkloadRecoveryFailed = false;
    bool selectedHrtfChanged = false;
    try
    {
        LogStartupCheckpoint(
            context,
            L"deferred_startup_started",
            L"selected_hrtf_present=" + BoolToken(!previousSelectedHrtfPath.empty()));

        onUiThread = false;
        co_await winrt::resume_background();
        assetCleanupSummary = CleanupAbandonedManagedAssetStagingRoots(
            std::filesystem::path(context.managedModelsPath),
            std::filesystem::path(context.hrtfAssetsPath));
        LogStartupCheckpoint(
            context,
            L"deferred_startup_asset_cleanup_completed",
            L"removed_download_staging_roots=" +
                std::to_wstring(assetCleanupSummary.removedDownloadRoots) +
                L"; removed_managed_asset_staging_roots=" +
                std::to_wstring(assetCleanupSummary.removedStagingRoots));
        try
        {
            interruptedWorkloadSummary = ConsumeInterruptedWorkloadBreadcrumbs(stateRootPath);
            if (!interruptedWorkloadSummary.empty())
            {
                interruptedWorkloadUserSummary =
                    BuildInterruptedWorkloadRecoveryUserSummary(interruptedWorkloadSummary);
                ::Stereo2Spatial::LogDiagnosticsWarning(
                    L"workload.recovery",
                    L"Startup detected that the previous session ended while a workload was active.",
                    BuildInterruptedWorkloadRecoveryLogDetails(interruptedWorkloadSummary));
            }
        }
        catch (winrt::hresult_error const& error)
        {
            interruptedWorkloadRecoveryFailed = true;
            ::Stereo2Spatial::LogDiagnosticsException(
                L"workload.recovery",
                L"Loading interrupted workload breadcrumbs during deferred shell startup failed.",
                error);
        }
        catch (std::exception const& error)
        {
            interruptedWorkloadRecoveryFailed = true;
            ::Stereo2Spatial::LogDiagnosticsException(
                L"workload.recovery",
                L"Loading interrupted workload breadcrumbs during deferred shell startup failed.",
                error);
        }
        catch (...)
        {
            interruptedWorkloadRecoveryFailed = true;
            ::Stereo2Spatial::LogDiagnosticsUnknownException(
                L"workload.recovery",
                L"Loading interrupted workload breadcrumbs during deferred shell startup failed.");
        }
        LogStartupCheckpoint(
            context,
            L"deferred_startup_interrupted_workload_recovery_completed",
            L"failed=" + BoolToken(interruptedWorkloadRecoveryFailed) +
                L"; interrupted_generation_workloads=" +
                std::to_wstring(interruptedWorkloadSummary.generationCount) +
                L"; interrupted_playback_workloads=" +
                std::to_wstring(interruptedWorkloadSummary.playbackCount));

        try
        {
            recoverySummary = RecoverInterruptedGenerationStateFromContext(context, stateRootPath);
        }
        catch (winrt::hresult_error const& error)
        {
            recoveryFailed = true;
            ::Stereo2Spatial::LogDiagnosticsException(
                L"generation.recovery",
                L"Recovering interrupted generation state during deferred shell startup failed.",
                error);
            recoveryErrorSummary =
                L"Recovered app state incompletely after the previous session ended unexpectedly.";
        }
        catch (std::exception const& error)
        {
            recoveryFailed = true;
            ::Stereo2Spatial::LogDiagnosticsException(
                L"generation.recovery",
                L"Recovering interrupted generation state during deferred shell startup failed.",
                error);
            recoveryErrorSummary =
                L"Recovered app state incompletely after the previous session ended unexpectedly.";
        }
        catch (...)
        {
            recoveryFailed = true;
            ::Stereo2Spatial::LogDiagnosticsUnknownException(
                L"generation.recovery",
                L"Recovering interrupted generation state during deferred shell startup failed.");
            recoveryErrorSummary =
                L"Recovered app state incompletely after the previous session ended unexpectedly.";
        }
        LogStartupCheckpoint(
            context,
            L"deferred_startup_generation_recovery_completed",
            L"failed=" + BoolToken(recoveryFailed) +
                L"; recovered_completed_shell_jobs=" +
                std::to_wstring(recoverySummary.completedShellJobs) +
                L"; recovered_failed_shell_jobs=" +
                std::to_wstring(recoverySummary.failedShellJobs) +
                L"; recovered_failed_library_jobs=" +
                std::to_wstring(recoverySummary.failedLibraryJobs));

        co_await ui;
        onUiThread = true;
        LogStartupCheckpoint(context, L"deferred_startup_ui_resumed");

        auto const selection = EnsureDefaultHrtfSelectionFromContext(context, previousSelectedHrtfPath);
        selectedHrtfChanged = selection.changed;
        LogStartupCheckpoint(
            context,
            L"deferred_startup_default_hrtf_selection_completed",
            L"changed=" + BoolToken(selectedHrtfChanged) +
                L"; selected_hrtf_present=" +
                BoolToken(!selection.selectedHrtfPath.empty()));
        if (selectedHrtfChanged)
        {
            if (context.applySelectedHrtfPath)
            {
                context.applySelectedHrtfPath(selection.selectedHrtfPath);
            }
            if (context.raiseGenerationPropertyChanges)
            {
                context.raiseGenerationPropertyChanges();
            }
            if (context.raiseLibraryPropertyChanges)
            {
                context.raiseLibraryPropertyChanges();
            }
        }

        if (context.refreshNativeModelResidencyState)
        {
            context.refreshNativeModelResidencyState();
        }
        LogStartupCheckpoint(context, L"deferred_startup_model_residency_refreshed");
        if (context.queueRefresh)
        {
            auto refreshSummary = recoveryErrorSummary;
            if (refreshSummary.empty())
            {
                refreshSummary = interruptedWorkloadUserSummary;
            }

            context.queueRefresh(
                refreshSummary.empty()
                    ? hstring{}
                    : hstring{refreshSummary});
        }
        LogStartupCheckpoint(context, L"deferred_startup_refresh_queued");

        LogStartupCheckpoint(
            context,
            L"deferred_startup_completed",
            L"recovery_failed=" + BoolToken(recoveryFailed) +
                L"; interrupted_workload_recovery_failed=" + BoolToken(interruptedWorkloadRecoveryFailed) +
                L"; hrtf_changed=" + BoolToken(selectedHrtfChanged) +
                L"; refresh_queued=true" +
                L"; removed_download_staging_roots=" +
                std::to_wstring(assetCleanupSummary.removedDownloadRoots) +
                L"; removed_managed_asset_staging_roots=" +
                std::to_wstring(assetCleanupSummary.removedStagingRoots) +
                L"; interrupted_generation_workloads=" +
                std::to_wstring(interruptedWorkloadSummary.generationCount) +
                L"; interrupted_playback_workloads=" +
                std::to_wstring(interruptedWorkloadSummary.playbackCount) +
                L"; recovered_completed_shell_jobs=" +
                std::to_wstring(recoverySummary.completedShellJobs) +
                L"; recovered_failed_shell_jobs=" +
                std::to_wstring(recoverySummary.failedShellJobs) +
                L"; recovered_failed_library_jobs=" +
                std::to_wstring(recoverySummary.failedLibraryJobs));
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr && context.reportUnexpectedAsyncFailure)
    {
        if (!onUiThread)
        {
            co_await ui;
        }

        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"shell.deferred_startup",
            L"Deferred shell startup work failed unexpectedly.",
            L"App startup recovered incompletely.");
    }
}
} // namespace Stereo2Spatial
