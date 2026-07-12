#include "Shell/Settings/SettingsWorkflow.h"

#include "Diagnostics/DiagnosticsService.h"
#include <filesystem>

namespace
{
namespace fs = std::filesystem;

std::wstring DefaultRecommendedModelDownloadSummary()
{
    return L"Choose an approved model to download.";
}

bool CrashDumpCollectionSupported(
    std::function<bool()> const& crashDumpCollectionSupportedLoader)
{
    try
    {
        return crashDumpCollectionSupportedLoader
                   ? crashDumpCollectionSupportedLoader()
                   : Stereo2Spatial::DiagnosticsCrashDumpCollectionSupported();
    }
    catch (...)
    {
        return false;
    }
}

bool NormalizeCrashDumpCollectionValue(
    bool const requestedValue,
    std::function<bool()> const& crashDumpCollectionSupportedLoader)
{
    return requestedValue && CrashDumpCollectionSupported(crashDumpCollectionSupportedLoader);
}

bool DefaultDirectoryExists(std::wstring_view const path)
{
    if (path.empty())
    {
        return false;
    }

    std::error_code error;
    auto const normalizedPath = fs::path(path).lexically_normal();
    return fs::exists(normalizedPath, error) &&
           !error &&
           fs::is_directory(normalizedPath, error) &&
           !error;
}

bool IsDirectorySeparator(wchar_t const character) noexcept
{
    return character == L'\\' || character == L'/';
}

std::wstring NormalizeDirectoryPathText(std::wstring_view const path)
{
    auto normalizedPath = fs::path(path).lexically_normal().native();
    auto const rootPath = fs::path(normalizedPath).root_path().native();
    while (normalizedPath.size() > rootPath.size() &&
           IsDirectorySeparator(normalizedPath.back()))
    {
        normalizedPath.pop_back();
    }

    return normalizedPath;
}

std::wstring MixStyleControlStorageKey(
    Stereo2Spatial::MixStyleControlDefinition const& control)
{
    return L"generation_mix_style_" + std::wstring{control.id};
}

void PersistMixStyleValues(
    Stereo2Spatial::ShellSettingsStore const& settingsStore,
    std::array<double, Stereo2Spatial::kCanonicalMixStyleControlCount> const& values)
{
    auto const& controls = Stereo2Spatial::CanonicalMixStyleControls();
    for (size_t index = 0; index < controls.size(); ++index)
    {
        settingsStore.SaveDouble(
            MixStyleControlStorageKey(controls[index]),
            values[index]);
    }
}
} // namespace

namespace Stereo2Spatial
{
std::wstring NormalizeSelectedDirectoryPath(
    std::wstring_view const path,
    std::function<bool(std::wstring_view)> const& directoryExists)
{
    if (path.empty())
    {
        return {};
    }

    auto const normalizedPath = NormalizeDirectoryPathText(path);
    if (normalizedPath.empty())
    {
        return {};
    }

    auto const existsLoader = directoryExists
                                  ? directoryExists
                                  : std::function<bool(std::wstring_view)>(DefaultDirectoryExists);
    return existsLoader(normalizedPath)
               ? normalizedPath
               : std::wstring{};
}

ShellSettingsLoadResult NormalizeLoadedShellSettings(
    ShellSettingsPersistedState const& persistedState,
    double const playbackVolumePercent,
    double const comparisonLeftVolumePercent,
    double const comparisonRightVolumePercent,
    std::wstring_view const selectedModelPath,
    std::wstring_view const selectedHrtfPath,
    std::function<std::wstring()> const& recommendedModelSummaryLoader,
    std::function<bool()> const& crashDumpCollectionSupportedLoader,
    std::function<bool(std::wstring_view)> const& selectedDirectoryExists)
{
    ShellSettingsCoordinator coordinator;
    auto normalizedPersistedState = persistedState;
    normalizedPersistedState.collectCrashDumpsEnabled = NormalizeCrashDumpCollectionValue(
        persistedState.collectCrashDumpsEnabled,
        crashDumpCollectionSupportedLoader);
    coordinator.LoadPersistedState(normalizedPersistedState);

    ShellSettingsLoadResult result;
    result.normalizedSettingsState = coordinator.BuildPersistedState();
    result.playbackVolumePercent = playbackVolumePercent;
    result.comparisonLeftVolumePercent = comparisonLeftVolumePercent;
    result.comparisonRightVolumePercent = comparisonRightVolumePercent;
    result.selectedModelPath = NormalizeSelectedDirectoryPath(
        selectedModelPath,
        selectedDirectoryExists);
    result.selectedHrtfPath = std::wstring(selectedHrtfPath);

    try
    {
        result.recommendedModelDownloadSummary =
            recommendedModelSummaryLoader
                ? recommendedModelSummaryLoader()
                : DefaultRecommendedModelDownloadSummary();
    }
    catch (...)
    {
        result.recommendedModelPolicyAvailable = false;
        result.recommendedModelDownloadSummary = L"Recommended model policy unavailable.";
    }

    return result;
}

ShellSettingsLoadResult LoadShellSettings(
    ShellSettingsStore const& settingsStore,
    std::function<std::wstring()> const& recommendedModelSummaryLoader,
    std::function<bool()> const& crashDumpCollectionSupportedLoader)
{
    ShellSettingsPersistedState persistedState{};
    persistedState.restoreLastSessionEnabled = settingsStore.LoadBoolean(L"restore_last_session", true);
    persistedState.collectStartupTracesEnabled = settingsStore.LoadBoolean(L"collect_startup_traces", false);
    persistedState.collectCrashDumpsEnabled = settingsStore.LoadBoolean(L"collect_crash_dumps", false);
    persistedState.preferGpuEnabled = settingsStore.LoadBoolean(L"prefer_gpu", true);
    persistedState.autoDeleteSpatialArtifactEnabled =
        settingsStore.LoadBoolean(L"auto_delete_spatial_artifact", false);
    persistedState.autoSkipBinauralArtifactEnabled =
        settingsStore.LoadBoolean(L"auto_skip_binaural_artifact", false);
    persistedState.queueCompletionNotificationsEnabled =
        settingsStore.LoadBoolean(L"queue_completion_notifications", false);
    persistedState.generationSolverId = settingsStore.LoadText(L"generation_solver");
    persistedState.generationSolverSteps = settingsStore.LoadDouble(
        L"generation_solver_steps",
        static_cast<double>(s2s::model::kDefaultInferenceSolverSteps));
    persistedState.generationSamplingOrderId =
        settingsStore.LoadText(L"generation_sampling_order");
    persistedState.generationSeed = settingsStore.LoadDouble(
        L"generation_seed",
        static_cast<double>(s2s::model::kDefaultInferenceSeed));
    persistedState.generationMixStyleModeId =
        settingsStore.LoadText(L"generation_mix_style_mode");
    auto const& mixStyleControls = CanonicalMixStyleControls();
    for (size_t index = 0; index < mixStyleControls.size(); ++index)
    {
        persistedState.generationMixStyleValues[index] = settingsStore.LoadDouble(
            MixStyleControlStorageKey(mixStyleControls[index]),
            kDefaultMixStyleControlValue);
    }
    auto const result = NormalizeLoadedShellSettings(
        persistedState,
        settingsStore.LoadDouble(L"playback_volume_percent", 100.0),
        settingsStore.LoadDouble(L"comparison_left_volume_percent", 100.0),
        settingsStore.LoadDouble(L"comparison_right_volume_percent", 100.0),
        settingsStore.LoadText(L"selected_model_path"),
        settingsStore.LoadText(L"selected_hrtf_path"),
        recommendedModelSummaryLoader,
        crashDumpCollectionSupportedLoader);
    if (result.normalizedSettingsState.collectCrashDumpsEnabled !=
        persistedState.collectCrashDumpsEnabled)
    {
        settingsStore.SaveBoolean(
            L"collect_crash_dumps",
            result.normalizedSettingsState.collectCrashDumpsEnabled);
    }

    return result;
}

void PersistShellSettingsState(
    ShellSettingsStore const& settingsStore,
    ShellSettingsPersistedState const& state,
    std::function<bool()> const& crashDumpCollectionSupportedLoader)
{
    settingsStore.SaveBoolean(L"restore_last_session", state.restoreLastSessionEnabled);
    settingsStore.SaveBoolean(L"collect_startup_traces", state.collectStartupTracesEnabled);
    settingsStore.SaveBoolean(
        L"collect_crash_dumps",
        NormalizeCrashDumpCollectionValue(
            state.collectCrashDumpsEnabled,
            crashDumpCollectionSupportedLoader));
    settingsStore.SaveBoolean(L"prefer_gpu", state.preferGpuEnabled);
    settingsStore.SaveBoolean(L"auto_delete_spatial_artifact", state.autoDeleteSpatialArtifactEnabled);
    settingsStore.SaveBoolean(L"auto_skip_binaural_artifact", state.autoSkipBinauralArtifactEnabled);
    settingsStore.SaveBoolean(
        L"queue_completion_notifications",
        state.queueCompletionNotificationsEnabled);
    settingsStore.SaveText(L"generation_solver", state.generationSolverId);
    settingsStore.SaveDouble(L"generation_solver_steps", state.generationSolverSteps);
    settingsStore.SaveText(
        L"generation_sampling_order",
        state.generationSamplingOrderId);
    settingsStore.SaveDouble(L"generation_seed", state.generationSeed);
    settingsStore.SaveText(
        L"generation_mix_style_mode",
        state.generationMixStyleModeId);
    PersistMixStyleValues(settingsStore, state.generationMixStyleValues);
}

void ClearRetiredShellSettings(
    ShellSettingsStore const& settingsStore)
{
    settingsStore.Clear(L"selected_input_path");
    settingsStore.Clear(L"working_session_name");
    settingsStore.Clear(L"live_preview_monitoring");
}

ShellBooleanSettingMutationResult ApplyRestoreLastSessionSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool const value)
{
    ShellBooleanSettingMutationResult result;
    result.changed = settingsCoordinator.SetRestoreLastSessionEnabled(value);
    result.persistedValue = settingsCoordinator.RestoreLastSessionEnabled();
    return result;
}

ShellBooleanSettingMutationResult ApplyRestoreLastSessionSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool const value)
{
    auto const result = ApplyRestoreLastSessionSetting(settingsCoordinator, value);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveBoolean(L"restore_last_session", result.persistedValue);
    return result;
}

ShellBooleanSettingMutationResult ApplyCollectStartupTracesSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool const value)
{
    ShellBooleanSettingMutationResult result;
    result.changed = settingsCoordinator.SetCollectStartupTracesEnabled(value);
    result.persistedValue = settingsCoordinator.CollectStartupTracesEnabled();
    return result;
}

ShellBooleanSettingMutationResult ApplyCollectStartupTracesSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool const value)
{
    auto const result = ApplyCollectStartupTracesSetting(settingsCoordinator, value);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveBoolean(L"collect_startup_traces", result.persistedValue);
    return result;
}

ShellBooleanSettingMutationResult ApplyCollectCrashDumpsSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool const value,
    std::function<bool()> const& crashDumpCollectionSupportedLoader)
{
    ShellBooleanSettingMutationResult result;
    result.changed = settingsCoordinator.SetCollectCrashDumpsEnabled(
        NormalizeCrashDumpCollectionValue(
            value,
            crashDumpCollectionSupportedLoader));
    result.persistedValue = settingsCoordinator.CollectCrashDumpsEnabled();
    return result;
}

ShellBooleanSettingMutationResult ApplyCollectCrashDumpsSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool const value,
    std::function<bool()> const& crashDumpCollectionSupportedLoader)
{
    auto const result = ApplyCollectCrashDumpsSetting(
        settingsCoordinator,
        value,
        crashDumpCollectionSupportedLoader);
    if (!result.changed && result.persistedValue == value)
    {
        return result;
    }

    settingsStore.SaveBoolean(L"collect_crash_dumps", result.persistedValue);
    return result;
}

ShellBooleanSettingMutationResult ApplyPreferGpuSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool const value)
{
    ShellBooleanSettingMutationResult result;
    result.changed = settingsCoordinator.SetPreferGpuEnabled(value);
    result.persistedValue = settingsCoordinator.PreferGpuEnabled();
    return result;
}

ShellBooleanSettingMutationResult ApplyPreferGpuSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool const value)
{
    auto const result = ApplyPreferGpuSetting(settingsCoordinator, value);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveBoolean(L"prefer_gpu", result.persistedValue);
    return result;
}

ShellBooleanSettingMutationResult ApplyQueueCompletionNotificationsSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool const value)
{
    ShellBooleanSettingMutationResult result;
    result.changed = settingsCoordinator.SetQueueCompletionNotificationsEnabled(value);
    result.persistedValue = settingsCoordinator.QueueCompletionNotificationsEnabled();
    return result;
}

ShellBooleanSettingMutationResult ApplyQueueCompletionNotificationsSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool const value)
{
    auto const result = ApplyQueueCompletionNotificationsSetting(settingsCoordinator, value);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveBoolean(L"queue_completion_notifications", result.persistedValue);
    return result;
}

ShellArtifactPolicySettingMutationResult ApplyAutoDeleteSpatialArtifactSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool const value)
{
    ShellArtifactPolicySettingMutationResult result;
    result.change = settingsCoordinator.SetAutoDeleteSpatialArtifactEnabled(value);
    if (result.change.changed)
    {
        result.persistedAutoDeleteSpatialArtifact =
            settingsCoordinator.AutoDeleteSpatialArtifactEnabled();
        result.persistedAutoSkipBinauralArtifact =
            settingsCoordinator.AutoSkipBinauralArtifactEnabled();
    }
    return result;
}

ShellArtifactPolicySettingMutationResult ApplyAutoDeleteSpatialArtifactSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool const value)
{
    auto const result = ApplyAutoDeleteSpatialArtifactSetting(settingsCoordinator, value);
    if (!result.change.changed)
    {
        return result;
    }

    settingsStore.SaveBoolean(
        L"auto_delete_spatial_artifact",
        result.persistedAutoDeleteSpatialArtifact);
    if (result.change.autoSkipBinauralArtifactChanged)
    {
        settingsStore.SaveBoolean(
            L"auto_skip_binaural_artifact",
            result.persistedAutoSkipBinauralArtifact);
    }

    return result;
}

ShellArtifactPolicySettingMutationResult ApplyAutoSkipBinauralArtifactSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    bool const value)
{
    ShellArtifactPolicySettingMutationResult result;
    result.change = settingsCoordinator.SetAutoSkipBinauralArtifactEnabled(value);
    if (result.change.changed)
    {
        result.persistedAutoDeleteSpatialArtifact =
            settingsCoordinator.AutoDeleteSpatialArtifactEnabled();
        result.persistedAutoSkipBinauralArtifact =
            settingsCoordinator.AutoSkipBinauralArtifactEnabled();
    }
    return result;
}

ShellArtifactPolicySettingMutationResult ApplyAutoSkipBinauralArtifactSetting(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    bool const value)
{
    auto const result = ApplyAutoSkipBinauralArtifactSetting(settingsCoordinator, value);
    if (!result.change.changed)
    {
        return result;
    }

    settingsStore.SaveBoolean(
        L"auto_skip_binaural_artifact",
        result.persistedAutoSkipBinauralArtifact);
    if (result.change.autoDeleteSpatialArtifactChanged)
    {
        settingsStore.SaveBoolean(
            L"auto_delete_spatial_artifact",
            result.persistedAutoDeleteSpatialArtifact);
    }

    return result;
}

ShellGenerationSolverSelectionMutationResult ApplyGenerationSolverSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    std::wstring_view const solverId)
{
    ShellGenerationSolverSelectionMutationResult result;
    result.changed = settingsCoordinator.SetGenerationSolverId(solverId);
    if (result.changed)
    {
        result.persistedSolverId = settingsCoordinator.GenerationSolverId();
    }
    return result;
}

ShellGenerationSolverSelectionMutationResult ApplyGenerationSolverSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    std::wstring_view const solverId)
{
    auto const result = ApplyGenerationSolverSelection(settingsCoordinator, solverId);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveText(L"generation_solver", result.persistedSolverId);
    return result;
}

ShellGenerationSolverStepMutationResult ApplyGenerationSolverSteps(
    ShellSettingsCoordinator& settingsCoordinator,
    double const value)
{
    ShellGenerationSolverStepMutationResult result;
    result.normalizedSteps =
        ShellSettingsCoordinator::ClampGenerationSolverSteps(value);
    result.changed = settingsCoordinator.SetGenerationSolverSteps(value);
    if (result.changed)
    {
        result.normalizedSteps = settingsCoordinator.GenerationSolverSteps();
    }
    return result;
}

ShellGenerationSolverStepMutationResult ApplyGenerationSolverSteps(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    double const value)
{
    auto const result = ApplyGenerationSolverSteps(settingsCoordinator, value);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveDouble(
        L"generation_solver_steps",
        static_cast<double>(result.normalizedSteps));
    return result;
}

ShellGenerationSamplingOrderSelectionMutationResult ApplyGenerationSamplingOrderSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    std::wstring_view const samplingOrderId)
{
    ShellGenerationSamplingOrderSelectionMutationResult result;
    result.changed = settingsCoordinator.SetGenerationSamplingOrderId(samplingOrderId);
    if (result.changed)
    {
        result.persistedSamplingOrderId = settingsCoordinator.GenerationSamplingOrderId();
    }
    return result;
}

ShellGenerationSamplingOrderSelectionMutationResult ApplyGenerationSamplingOrderSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    std::wstring_view const samplingOrderId)
{
    auto const result = ApplyGenerationSamplingOrderSelection(
        settingsCoordinator,
        samplingOrderId);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveText(
        L"generation_sampling_order",
        result.persistedSamplingOrderId);
    return result;
}

ShellGenerationSeedMutationResult ApplyGenerationSeed(
    ShellSettingsCoordinator& settingsCoordinator,
    double const value)
{
    ShellGenerationSeedMutationResult result;
    result.normalizedSeed =
        ShellSettingsCoordinator::ClampGenerationSeed(value);
    result.changed = settingsCoordinator.SetGenerationSeed(value);
    if (result.changed)
    {
        result.normalizedSeed = settingsCoordinator.GenerationSeed();
    }
    return result;
}

ShellGenerationSeedMutationResult ApplyGenerationSeed(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    double const value)
{
    auto const result = ApplyGenerationSeed(settingsCoordinator, value);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveDouble(
        L"generation_seed",
        static_cast<double>(result.normalizedSeed));
    return result;
}

ShellGenerationMixStyleMutationResult ApplyGenerationMixStyleModeSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    std::wstring_view const modeId)
{
    ShellGenerationMixStyleMutationResult result;
    result.changed = settingsCoordinator.SetGenerationMixStyleModeId(modeId);
    result.persistedModeId = settingsCoordinator.GenerationMixStyleModeId();
    result.persistedValues = settingsCoordinator.GenerationMixStyleCanonicalValues();
    return result;
}

ShellGenerationMixStyleMutationResult ApplyGenerationMixStyleModeSelection(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    std::wstring_view const modeId)
{
    auto const result = ApplyGenerationMixStyleModeSelection(
        settingsCoordinator,
        modeId);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveText(
        L"generation_mix_style_mode",
        result.persistedModeId);
    PersistMixStyleValues(settingsStore, result.persistedValues);
    return result;
}

ShellGenerationMixStyleMutationResult ApplyGenerationMixStyleControlValue(
    ShellSettingsCoordinator& settingsCoordinator,
    std::wstring_view const controlId,
    double const value)
{
    ShellGenerationMixStyleMutationResult result;
    result.changed = settingsCoordinator.SetGenerationMixStyleControlValue(
        controlId,
        value);
    result.persistedModeId = settingsCoordinator.GenerationMixStyleModeId();
    result.persistedValues = settingsCoordinator.GenerationMixStyleCanonicalValues();
    return result;
}

ShellGenerationMixStyleMutationResult ApplyGenerationMixStyleControlValue(
    ShellSettingsCoordinator& settingsCoordinator,
    ShellSettingsStore const& settingsStore,
    std::wstring_view const controlId,
    double const value)
{
    auto const result = ApplyGenerationMixStyleControlValue(
        settingsCoordinator,
        controlId,
        value);
    if (!result.changed)
    {
        return result;
    }

    settingsStore.SaveText(
        L"generation_mix_style_mode",
        result.persistedModeId);
    auto const index = FindCanonicalMixStyleControlIndex(controlId);
    if (index.has_value())
    {
        settingsStore.SaveDouble(
            MixStyleControlStorageKey(CanonicalMixStyleControls()[*index]),
            result.persistedValues[*index]);
    }
    return result;
}
} // namespace Stereo2Spatial
