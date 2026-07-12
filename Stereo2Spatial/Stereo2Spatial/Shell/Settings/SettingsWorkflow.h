#pragma once

#include "Shell/Settings/SettingsCoordinator.h"
#include "Shell/Settings/SettingsStore.h"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
struct ShellSettingsLoadResult
{
    ShellSettingsPersistedState normalizedSettingsState;
    double playbackVolumePercent = 100.0;
    double comparisonLeftVolumePercent = 100.0;
    double comparisonRightVolumePercent = 100.0;
    std::wstring selectedModelPath;
    std::wstring selectedHrtfPath;
    std::wstring recommendedModelDownloadSummary;
    bool recommendedModelPolicyAvailable = true;
};

struct ShellBooleanSettingMutationResult
{
    bool changed = false;
    bool persistedValue = false;
};

struct ShellArtifactPolicySettingMutationResult
{
    ShellArtifactPolicyChange change;
    bool persistedAutoDeleteSpatialArtifact = false;
    bool persistedAutoSkipBinauralArtifact = false;
};

struct ShellGenerationSolverSelectionMutationResult
{
    bool changed = false;
    std::wstring persistedSolverId;
};

struct ShellGenerationSolverStepMutationResult
{
    bool changed = false;
    int64_t normalizedSteps = 0;
};

struct ShellGenerationSamplingOrderSelectionMutationResult
{
    bool changed = false;
    std::wstring persistedSamplingOrderId;
};

struct ShellGenerationSeedMutationResult
{
    bool changed = false;
    int64_t normalizedSeed = 0;
};

struct ShellGenerationMixStyleMutationResult
{
    bool changed = false;
    std::wstring persistedModeId{L"unconditioned"};
    std::array<double, kCanonicalMixStyleControlCount> persistedValues =
        kDefaultCanonicalMixStyleValues;
};

ShellSettingsLoadResult NormalizeLoadedShellSettings(
    ShellSettingsPersistedState const& persistedState,
    double playbackVolumePercent,
    double comparisonLeftVolumePercent,
    double comparisonRightVolumePercent,
    std::wstring_view selectedModelPath,
    std::wstring_view selectedHrtfPath,
    std::function<std::wstring()> const& recommendedModelSummaryLoader = {},
    std::function<bool()> const& crashDumpCollectionSupportedLoader = {},
    std::function<bool(std::wstring_view)> const& selectedDirectoryExists = {});
[[nodiscard]] std::wstring NormalizeSelectedDirectoryPath(
    std::wstring_view path,
    std::function<bool(std::wstring_view)> const& directoryExists = {});
ShellSettingsLoadResult LoadShellSettings(
    ShellSettingsStore const& settingsStore,
    std::function<std::wstring()> const& recommendedModelSummaryLoader = {},
    std::function<bool()> const& crashDumpCollectionSupportedLoader = {});
void PersistShellSettingsState(
    ShellSettingsStore const& settingsStore,
    ShellSettingsPersistedState const& state,
    std::function<bool()> const& crashDumpCollectionSupportedLoader = {});
void ClearRetiredShellSettings(
    ShellSettingsStore const& settingsStore);

ShellBooleanSettingMutationResult ApplyRestoreLastSessionSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool value);
ShellBooleanSettingMutationResult ApplyRestoreLastSessionSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool value);
ShellBooleanSettingMutationResult ApplyCollectStartupTracesSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool value);
ShellBooleanSettingMutationResult ApplyCollectStartupTracesSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool value);
ShellBooleanSettingMutationResult ApplyCollectCrashDumpsSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool value,
    std::function<bool()> const& crashDumpCollectionSupportedLoader = {});
ShellBooleanSettingMutationResult ApplyCollectCrashDumpsSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool value,
    std::function<bool()> const& crashDumpCollectionSupportedLoader = {});
ShellBooleanSettingMutationResult ApplyPreferGpuSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool value);
ShellBooleanSettingMutationResult ApplyPreferGpuSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool value);
ShellBooleanSettingMutationResult ApplyQueueCompletionNotificationsSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool value);
ShellBooleanSettingMutationResult ApplyQueueCompletionNotificationsSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool value);
ShellArtifactPolicySettingMutationResult ApplyAutoDeleteSpatialArtifactSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool value);
ShellArtifactPolicySettingMutationResult ApplyAutoDeleteSpatialArtifactSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool value);
ShellArtifactPolicySettingMutationResult ApplyAutoSkipBinauralArtifactSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool value);
ShellArtifactPolicySettingMutationResult ApplyAutoSkipBinauralArtifactSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool value);
ShellGenerationSolverSelectionMutationResult ApplyGenerationSolverSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    std::wstring_view solverId);
ShellGenerationSolverSelectionMutationResult ApplyGenerationSolverSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    std::wstring_view solverId);
ShellGenerationSolverStepMutationResult ApplyGenerationSolverSteps(
    ShellSettingsCoordinator& settingsCoordinator,
    double value);
ShellGenerationSolverStepMutationResult ApplyGenerationSolverSteps(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    double value);
ShellGenerationSamplingOrderSelectionMutationResult ApplyGenerationSamplingOrderSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    std::wstring_view samplingOrderId);
ShellGenerationSamplingOrderSelectionMutationResult ApplyGenerationSamplingOrderSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    std::wstring_view samplingOrderId);
ShellGenerationSeedMutationResult ApplyGenerationSeed(
    ShellSettingsCoordinator& settingsCoordinator,
    double value);
ShellGenerationSeedMutationResult ApplyGenerationSeed(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    double value);
ShellGenerationMixStyleMutationResult ApplyGenerationMixStyleModeSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    std::wstring_view modeId);
ShellGenerationMixStyleMutationResult ApplyGenerationMixStyleModeSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    std::wstring_view modeId);
ShellGenerationMixStyleMutationResult ApplyGenerationMixStyleControlValue(
    ShellSettingsCoordinator& settingsCoordinator,
    std::wstring_view controlId,
    double value);
ShellGenerationMixStyleMutationResult ApplyGenerationMixStyleControlValue(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    std::wstring_view controlId,
    double value);
} // namespace Stereo2Spatial
