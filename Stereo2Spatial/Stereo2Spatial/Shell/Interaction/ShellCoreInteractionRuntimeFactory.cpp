#include "pch.h"

#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"

namespace Stereo2Spatial
{
ShellMaintenanceCommandContext BuildShellMaintenanceCommandContext(
    ShellMaintenanceRuntimeServices const& services)
{
    return ShellMaintenanceCommandContext{
        .stateRootPath = services.stateRootPath,
        .pickFolderPathAsync = services.pickFolderPathAsync,
        .confirmActionAsync = services.confirmActionAsync,
        .openShellFolderAsync = services.openShellFolderAsync,
        .updateActionSummary = services.updateActionSummary,
        .raiseLibraryPropertyChanges = services.raiseLibraryPropertyChanges,
        .raiseProjectionPropertyChanges = services.raiseProjectionPropertyChanges,
        .queueRefresh = services.queueRefresh,
        .reportUnexpectedAsyncFailure = services.reportUnexpectedAsyncFailure,
    };
}

ShellSectionInteractionContext BuildShellSectionInteractionContext(
    ShellSectionRuntimeServices const& services)
{
    return ShellSectionInteractionContext{
        .hasSettingsNamespacePrefix = services.hasSettingsNamespacePrefix,
        .raisePropertyChanged = services.raisePropertyChanged,
        .scheduleActivationFollowups =
            [dispatcher = services.dispatcher,
             queueThemeVisualProbe = services.queueThemeVisualProbe](
                ShellSectionActivationPlan const& activationPlan)
        {
            if (!dispatcher)
            {
                return;
            }

            dispatcher.TryEnqueue(
                [activationPlan,
                 queueThemeVisualProbe]()
                {
                    if (activationPlan.queueThemeVisualProbe &&
                        queueThemeVisualProbe)
                    {
                        queueThemeVisualProbe(L"section_navigation");
                    }
                });
        },
    };
}

ShellThemeResourceApplicationContext BuildShellThemeResourceApplicationContext(
    ShellThemeResourceApplicationRuntimeServices const& services)
{
    return ShellThemeResourceApplicationContext{
        .applyThemeResources = services.applyThemeResources,
        .logHresultError = services.logHresultError,
        .logStdException = services.logStdException,
        .logUnknownException = services.logUnknownException,
    };
}

ShellThemeInteractionContext BuildShellThemeInteractionContext(
    ShellThemeRuntimeServices const& services)
{
    return ShellThemeInteractionContext{
        .themeCoordinator = services.themeCoordinator,
        .settingsStore = services.settingsStore,
        .loadThemeSettings = services.loadThemeSettings,
        .persistTheme = services.persistTheme,
        .tryApplyThemeResources = services.tryApplyThemeResources,
        .raisePropertyChanged = services.raisePropertyChanged,
        .queueThemeVisualProbe = services.queueThemeVisualProbe,
        .updateActionSummary = services.updateActionSummary,
        .logDiagnosticsWarning = services.logDiagnosticsWarning,
    };
}

ShellListViewportInteractionContext BuildShellListViewportInteractionContext(
    ShellListViewportRuntimeServices const& services)
{
    return ShellListViewportInteractionContext{
        .dispatcher = services.dispatcher,
        .queueThemeProbeOnContentLoaded = services.queueThemeProbeOnContentLoaded,
        .registerViewChanged = services.registerViewChanged,
        .unregisterViewChanged = services.unregisterViewChanged,
        .maybeLoadMore = services.maybeLoadMore,
        .queueThemeVisualProbe = services.queueThemeVisualProbe,
    };
}

ShellProgressInteractionContext BuildShellProgressInteractionContext(
    ShellProgressRuntimeServices const& services)
{
    return ShellProgressInteractionContext{
        .dispatcher = services.dispatcher,
        .armProgressFlushTimer = services.armProgressFlushTimer,
        .updateLibraryQueueItemSummary = services.updateLibraryQueueItemSummary,
        .raisePropertyChanged = services.raisePropertyChanged,
        .stopActionSummaryTimer = services.stopActionSummaryTimer,
        .startActionSummaryTimer = services.startActionSummaryTimer,
    };
}

ShellSelectionInteractionContext BuildShellSelectionInteractionContext(
    ShellSelectionRuntimeServices const& services)
{
    return ShellSelectionInteractionContext{
        .raiseLibraryPropertyChanges = services.raiseLibraryPropertyChanges,
        .raisePlaybackPropertyChanges = services.raisePlaybackPropertyChanges,
        .raisePropertyChanged = services.raisePropertyChanged,
        .updateActionSummary = services.updateActionSummary,
        .saveString = services.saveString,
        .queueProjectionRefresh = services.queueProjectionRefresh,
        .pathTokensEqual = services.pathTokensEqual,
    };
}

ShellSettingsInteractionContext BuildShellSettingsInteractionContext(
    ShellSettingsRuntimeServices const& services)
{
    return ShellSettingsInteractionContext{
        .settingsCoordinator = services.settingsCoordinator,
        .settingsStore = services.settingsStore,
        .raisePropertyChanged = services.raisePropertyChanged,
        .queueProjectionRefresh = services.queueProjectionRefresh,
        .applyCrashDumpCollectionSetting = services.applyCrashDumpCollectionSetting,
        .logDiagnosticsInfo = services.logDiagnosticsInfo,
    };
}
} // namespace Stereo2Spatial
