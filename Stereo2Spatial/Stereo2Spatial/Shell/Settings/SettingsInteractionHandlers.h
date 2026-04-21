#pragma once

#include "Shell/Settings/SettingsCoordinator.h"
#include "Shell/Settings/SettingsStore.h"
#include "Shell/Settings/SettingsWorkflow.h"

#include <functional>
#include <string_view>

namespace Stereo2Spatial
{
struct ShellSettingsInteractionContext
{
    ShellSettingsCoordinator* settingsCoordinator = nullptr;
    ShellSettingsStore const* settingsStore = nullptr;
    std::function<bool()> crashDumpCollectionSupported;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void()> queueProjectionRefresh;
    std::function<void(bool enabled)> applyCrashDumpCollectionSetting;
    std::function<void(std::wstring_view eventName, std::wstring_view message)> logDiagnosticsInfo;
};

void ExecuteRestoreLastSessionSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool value);
void ExecuteCollectStartupTracesSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool value);
void ExecuteCollectCrashDumpsSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool value);
void ExecutePreferGpuSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool value);
void ExecuteAutoDeleteSpatialArtifactSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool value);
void ExecuteAutoSkipBinauralArtifactSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool value);
void ExecuteQueueCompletionNotificationsSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool value);
void ExecuteGenerationSolverSelectionInteraction(
    ShellSettingsInteractionContext const& context,
    std::wstring_view solverId);
void ExecuteGenerationSolverStepsInteraction(
    ShellSettingsInteractionContext const& context,
    double requestedValue);
void ExecuteGenerationSolverStepsInteraction(
    ShellSettingsInteractionContext const& context,
    double requestedValue,
    double currentControlValue,
    std::function<void(double normalizedValue)> const& updateControlValue);
void ExecuteGenerationSeedInteraction(
    ShellSettingsInteractionContext const& context,
    double requestedValue);
void ExecuteGenerationSeedInteraction(
    ShellSettingsInteractionContext const& context,
    double requestedValue,
    double currentControlValue,
    std::function<void(double normalizedValue)> const& updateControlValue);
} // namespace Stereo2Spatial
