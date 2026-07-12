#include "pch.h"
#include "Shell/Settings/SettingsInteractionHandlers.h"

#include <cmath>

namespace
{
constexpr auto kLibraryQueueDefaultsSummaryProperty = L"LibraryQueueDefaultsSummary";
constexpr auto kRestoreLastSessionEnabledProperty = L"RestoreLastSessionEnabled";
constexpr auto kCollectStartupTracesEnabledProperty = L"CollectStartupTracesEnabled";
constexpr auto kCollectCrashDumpsEnabledProperty = L"CollectCrashDumpsEnabled";
constexpr auto kPreferGpuEnabledProperty = L"PreferGpuEnabled";
constexpr auto kAutoDeleteSpatialArtifactEnabledProperty = L"AutoDeleteSpatialArtifactEnabled";
constexpr auto kAutoSkipBinauralArtifactEnabledProperty = L"AutoSkipBinauralArtifactEnabled";
constexpr auto kQueueCompletionNotificationsEnabledProperty = L"QueueCompletionNotificationsEnabled";
constexpr auto kGenerationSolverSelectionIndexProperty = L"GenerationSolverSelectionIndex";
constexpr auto kGenerationSolverStepsEnabledProperty = L"GenerationSolverStepsEnabled";
constexpr auto kGenerationSolverStepsProperty = L"GenerationSolverSteps";
constexpr auto kGenerationSamplingOrderSelectionIndexProperty = L"GenerationSamplingOrderSelectionIndex";
constexpr auto kGenerationSeedProperty = L"GenerationSeed";
constexpr auto kGenerationMixStylePresetSelectionIndexProperty =
    L"GenerationMixStylePresetSelectionIndex";
constexpr auto kGenerationMixStyleControlsProperty = L"GenerationMixStyleControls";
constexpr auto kGenerationMixStyleDescriptionProperty = L"GenerationMixStyleDescription";
constexpr auto kIsGenerationMixStyleConditionedProperty = L"IsGenerationMixStyleConditioned";
constexpr double kGenerationStepsUiSyncTolerance = 0.05;
constexpr double kGenerationSeedUiSyncTolerance = 0.05;

void RaiseProperty(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    std::wstring_view const propertyName)
{
    if (context.raisePropertyChanged)
    {
        context.raisePropertyChanged(propertyName);
    }
}

void UpdateGenerationSolverStepsControlValue(
    std::function<void(double normalizedValue)> const& updateControlValue,
    double const currentControlValue,
    double const normalizedValue)
{
    if (updateControlValue &&
        std::abs(currentControlValue - normalizedValue) > kGenerationStepsUiSyncTolerance)
    {
        updateControlValue(normalizedValue);
    }
}

void UpdateGenerationSeedControlValue(
    std::function<void(double normalizedValue)> const& updateControlValue,
    double const currentControlValue,
    double const normalizedValue)
{
    if (updateControlValue &&
        std::abs(currentControlValue - normalizedValue) > kGenerationSeedUiSyncTolerance)
    {
        updateControlValue(normalizedValue);
    }
}

[[nodiscard]] bool ShouldRaiseNormalizedValueProperty(
    double const requestedValue,
    double const normalizedValue,
    double const tolerance) noexcept
{
    return std::abs(requestedValue - normalizedValue) > tolerance;
}

[[nodiscard]] ::Stereo2Spatial::ShellBooleanSettingMutationResult ApplyRestoreLastSessionMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    bool const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyRestoreLastSessionSetting(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value)
               : ::Stereo2Spatial::ApplyRestoreLastSessionSetting(
                     *context.settingsCoordinator,
                     value);
}

[[nodiscard]] ::Stereo2Spatial::ShellBooleanSettingMutationResult ApplyCollectStartupTracesMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    bool const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyCollectStartupTracesSetting(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value)
               : ::Stereo2Spatial::ApplyCollectStartupTracesSetting(
                     *context.settingsCoordinator,
                     value);
}

[[nodiscard]] ::Stereo2Spatial::ShellBooleanSettingMutationResult ApplyCollectCrashDumpsMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    bool const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyCollectCrashDumpsSetting(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value,
                     context.crashDumpCollectionSupported)
               : ::Stereo2Spatial::ApplyCollectCrashDumpsSetting(
                     *context.settingsCoordinator,
                     value,
                     context.crashDumpCollectionSupported);
}

[[nodiscard]] ::Stereo2Spatial::ShellBooleanSettingMutationResult ApplyPreferGpuMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    bool const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyPreferGpuSetting(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value)
               : ::Stereo2Spatial::ApplyPreferGpuSetting(
                     *context.settingsCoordinator,
                     value);
}

[[nodiscard]] ::Stereo2Spatial::ShellArtifactPolicySettingMutationResult ApplyAutoDeleteSpatialArtifactMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    bool const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyAutoDeleteSpatialArtifactSetting(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value)
               : ::Stereo2Spatial::ApplyAutoDeleteSpatialArtifactSetting(
                     *context.settingsCoordinator,
                     value);
}

[[nodiscard]] ::Stereo2Spatial::ShellArtifactPolicySettingMutationResult ApplyAutoSkipBinauralArtifactMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    bool const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyAutoSkipBinauralArtifactSetting(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value)
               : ::Stereo2Spatial::ApplyAutoSkipBinauralArtifactSetting(
                     *context.settingsCoordinator,
                     value);
}

[[nodiscard]] ::Stereo2Spatial::ShellBooleanSettingMutationResult ApplyQueueCompletionNotificationsMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    bool const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyQueueCompletionNotificationsSetting(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value)
               : ::Stereo2Spatial::ApplyQueueCompletionNotificationsSetting(
                     *context.settingsCoordinator,
                     value);
}

[[nodiscard]] ::Stereo2Spatial::ShellGenerationSolverSelectionMutationResult ApplyGenerationSolverSelectionMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    std::wstring_view const solverId)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyGenerationSolverSelection(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     solverId)
               : ::Stereo2Spatial::ApplyGenerationSolverSelection(
                     *context.settingsCoordinator,
                     solverId);
}

[[nodiscard]] ::Stereo2Spatial::ShellGenerationSolverStepMutationResult ApplyGenerationSolverStepsMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    double const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyGenerationSolverSteps(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value)
               : ::Stereo2Spatial::ApplyGenerationSolverSteps(
                     *context.settingsCoordinator,
                     value);
}

[[nodiscard]] ::Stereo2Spatial::ShellGenerationSamplingOrderSelectionMutationResult
ApplyGenerationSamplingOrderSelectionMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    std::wstring_view const samplingOrderId)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyGenerationSamplingOrderSelection(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     samplingOrderId)
               : ::Stereo2Spatial::ApplyGenerationSamplingOrderSelection(
                     *context.settingsCoordinator,
                     samplingOrderId);
}

[[nodiscard]] ::Stereo2Spatial::ShellGenerationSeedMutationResult ApplyGenerationSeedMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    double const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyGenerationSeed(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     value)
               : ::Stereo2Spatial::ApplyGenerationSeed(
                     *context.settingsCoordinator,
                     value);
}

[[nodiscard]] ::Stereo2Spatial::ShellGenerationMixStyleMutationResult
ApplyGenerationMixStyleModeMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    std::wstring_view const modeId)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyGenerationMixStyleModeSelection(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     modeId)
               : ::Stereo2Spatial::ApplyGenerationMixStyleModeSelection(
                     *context.settingsCoordinator,
                     modeId);
}

[[nodiscard]] ::Stereo2Spatial::ShellGenerationMixStyleMutationResult
ApplyGenerationMixStyleControlMutation(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    std::wstring_view const controlId,
    double const value)
{
    if (context.settingsCoordinator == nullptr)
    {
        return {};
    }

    return context.settingsStore != nullptr
               ? ::Stereo2Spatial::ApplyGenerationMixStyleControlValue(
                     *context.settingsCoordinator,
                     *context.settingsStore,
                     controlId,
                     value)
               : ::Stereo2Spatial::ApplyGenerationMixStyleControlValue(
                     *context.settingsCoordinator,
                     controlId,
                     value);
}

void CompleteGenerationSolverSelectionInteraction(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    ::Stereo2Spatial::ShellGenerationSolverSelectionMutationResult const& mutation)
{
    if (!mutation.changed)
    {
        return;
    }

    RaiseProperty(context, kGenerationSolverSelectionIndexProperty);
    RaiseProperty(context, kGenerationSolverStepsEnabledProperty);
    RaiseProperty(context, kLibraryQueueDefaultsSummaryProperty);
}

void CompleteGenerationSamplingOrderSelectionInteraction(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    ::Stereo2Spatial::ShellGenerationSamplingOrderSelectionMutationResult const& mutation)
{
    if (!mutation.changed)
    {
        return;
    }

    RaiseProperty(context, kGenerationSamplingOrderSelectionIndexProperty);
    RaiseProperty(context, kLibraryQueueDefaultsSummaryProperty);
}

void CompleteGenerationSolverStepsInteraction(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    double const requestedValue,
    ::Stereo2Spatial::ShellGenerationSolverStepMutationResult const& mutation)
{
    if (mutation.changed ||
        ShouldRaiseNormalizedValueProperty(
            requestedValue,
            static_cast<double>(mutation.normalizedSteps),
            kGenerationStepsUiSyncTolerance))
    {
        RaiseProperty(context, kGenerationSolverStepsProperty);
    }

    if (mutation.changed)
    {
        RaiseProperty(context, kLibraryQueueDefaultsSummaryProperty);
    }
}

void CompleteGenerationSeedInteraction(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    double const requestedValue,
    ::Stereo2Spatial::ShellGenerationSeedMutationResult const& mutation)
{
    if (mutation.changed ||
        ShouldRaiseNormalizedValueProperty(
            requestedValue,
            static_cast<double>(mutation.normalizedSeed),
            kGenerationSeedUiSyncTolerance))
    {
        RaiseProperty(context, kGenerationSeedProperty);
    }

    if (mutation.changed)
    {
        RaiseProperty(context, kLibraryQueueDefaultsSummaryProperty);
    }
}

void CompleteGenerationMixStyleInteraction(
    ::Stereo2Spatial::ShellSettingsInteractionContext const& context,
    ::Stereo2Spatial::ShellGenerationMixStyleMutationResult const& mutation)
{
    if (!mutation.changed)
    {
        return;
    }

    RaiseProperty(context, kGenerationMixStylePresetSelectionIndexProperty);
    RaiseProperty(context, kGenerationMixStyleControlsProperty);
    RaiseProperty(context, kGenerationMixStyleDescriptionProperty);
    RaiseProperty(context, kIsGenerationMixStyleConditionedProperty);
    RaiseProperty(context, kLibraryQueueDefaultsSummaryProperty);
}
} // namespace

namespace Stereo2Spatial
{
void ExecuteRestoreLastSessionSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool const value)
{
    auto const mutation = ApplyRestoreLastSessionMutation(context, value);
    if (!mutation.changed)
    {
        return;
    }

    RaiseProperty(context, kRestoreLastSessionEnabledProperty);
}

void ExecuteCollectStartupTracesSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool const value)
{
    auto const mutation = ApplyCollectStartupTracesMutation(context, value);
    if (!mutation.changed)
    {
        return;
    }

    if (context.logDiagnosticsInfo)
    {
        context.logDiagnosticsInfo(
            L"diagnostics.startup_traces_setting",
            mutation.persistedValue
                ? L"Startup trace collection enabled."
                : L"Startup trace collection disabled.");
    }

    RaiseProperty(context, kCollectStartupTracesEnabledProperty);
}

void ExecuteCollectCrashDumpsSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool const value)
{
    auto const mutation = ApplyCollectCrashDumpsMutation(context, value);
    if (!mutation.changed && mutation.persistedValue == value)
    {
        return;
    }

    if (context.applyCrashDumpCollectionSetting)
    {
        context.applyCrashDumpCollectionSetting(mutation.persistedValue);
    }

    RaiseProperty(context, kCollectCrashDumpsEnabledProperty);
}

void ExecutePreferGpuSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool const value)
{
    auto const mutation = ApplyPreferGpuMutation(context, value);
    if (!mutation.changed)
    {
        return;
    }

    RaiseProperty(context, kPreferGpuEnabledProperty);
    RaiseProperty(context, kLibraryQueueDefaultsSummaryProperty);
}

void ExecuteAutoDeleteSpatialArtifactSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool const value)
{
    auto const mutation = ApplyAutoDeleteSpatialArtifactMutation(context, value);
    if (!mutation.change.changed)
    {
        return;
    }

    if (mutation.change.autoSkipBinauralArtifactChanged)
    {
        RaiseProperty(context, kAutoSkipBinauralArtifactEnabledProperty);
    }

    RaiseProperty(context, kAutoDeleteSpatialArtifactEnabledProperty);
    RaiseProperty(context, kLibraryQueueDefaultsSummaryProperty);
    if (context.queueProjectionRefresh)
    {
        context.queueProjectionRefresh();
    }
}

void ExecuteAutoSkipBinauralArtifactSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool const value)
{
    auto const mutation = ApplyAutoSkipBinauralArtifactMutation(context, value);
    if (!mutation.change.changed)
    {
        return;
    }

    if (mutation.change.autoDeleteSpatialArtifactChanged)
    {
        RaiseProperty(context, kAutoDeleteSpatialArtifactEnabledProperty);
    }

    RaiseProperty(context, kAutoSkipBinauralArtifactEnabledProperty);
    RaiseProperty(context, kLibraryQueueDefaultsSummaryProperty);
    if (context.queueProjectionRefresh)
    {
        context.queueProjectionRefresh();
    }
}

void ExecuteQueueCompletionNotificationsSettingInteraction(
    ShellSettingsInteractionContext const& context,
    bool const value)
{
    auto const mutation = ApplyQueueCompletionNotificationsMutation(context, value);
    if (!mutation.changed)
    {
        return;
    }

    RaiseProperty(context, kQueueCompletionNotificationsEnabledProperty);
}

void ExecuteGenerationSolverSelectionInteraction(
    ShellSettingsInteractionContext const& context,
    std::wstring_view const solverId)
{
    auto const mutation = ApplyGenerationSolverSelectionMutation(context, solverId);
    CompleteGenerationSolverSelectionInteraction(context, mutation);
}

void ExecuteGenerationSolverStepsInteraction(
    ShellSettingsInteractionContext const& context,
    double const requestedValue)
{
    auto const mutation = ApplyGenerationSolverStepsMutation(context, requestedValue);
    CompleteGenerationSolverStepsInteraction(context, requestedValue, mutation);
}

void ExecuteGenerationSolverStepsInteraction(
    ShellSettingsInteractionContext const& context,
    double const requestedValue,
    double const currentControlValue,
    std::function<void(double normalizedValue)> const& updateControlValue)
{
    auto const mutation = ApplyGenerationSolverStepsMutation(context, requestedValue);
    auto const normalizedValue = static_cast<double>(mutation.normalizedSteps);

    UpdateGenerationSolverStepsControlValue(
        updateControlValue,
        currentControlValue,
        normalizedValue);
    CompleteGenerationSolverStepsInteraction(context, requestedValue, mutation);
}

void ExecuteGenerationSamplingOrderSelectionInteraction(
    ShellSettingsInteractionContext const& context,
    std::wstring_view const samplingOrderId)
{
    auto const mutation =
        ApplyGenerationSamplingOrderSelectionMutation(context, samplingOrderId);
    CompleteGenerationSamplingOrderSelectionInteraction(context, mutation);
}

void ExecuteGenerationSeedInteraction(
    ShellSettingsInteractionContext const& context,
    double const requestedValue)
{
    auto const mutation = ApplyGenerationSeedMutation(context, requestedValue);
    CompleteGenerationSeedInteraction(context, requestedValue, mutation);
}

void ExecuteGenerationSeedInteraction(
    ShellSettingsInteractionContext const& context,
    double const requestedValue,
    double const currentControlValue,
    std::function<void(double normalizedValue)> const& updateControlValue)
{
    auto const mutation = ApplyGenerationSeedMutation(context, requestedValue);
    auto const normalizedValue = static_cast<double>(mutation.normalizedSeed);

    UpdateGenerationSeedControlValue(
        updateControlValue,
        currentControlValue,
        normalizedValue);
    CompleteGenerationSeedInteraction(context, requestedValue, mutation);
}

void ExecuteGenerationMixStyleModeSelectionInteraction(
    ShellSettingsInteractionContext const& context,
    std::wstring_view const modeId)
{
    CompleteGenerationMixStyleInteraction(
        context,
        ApplyGenerationMixStyleModeMutation(context, modeId));
}

void ExecuteGenerationMixStyleControlValueInteraction(
    ShellSettingsInteractionContext const& context,
    std::wstring_view const controlId,
    double const value)
{
    CompleteGenerationMixStyleInteraction(
        context,
        ApplyGenerationMixStyleControlMutation(context, controlId, value));
}
} // namespace Stereo2Spatial
