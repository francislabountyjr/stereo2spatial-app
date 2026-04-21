#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Workers/BrokeredGenerationRuntime.h"
#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Settings/SettingsWorkflow.h"

#include <filesystem>

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::LoadPersistedSettings()
{
    auto const persistedSelectedModelPath =
        m_configurationDomainState.settingsStore.LoadText(L"selected_model_path");
    auto const loadedSettings = ::Stereo2Spatial::LoadShellSettings(
        m_configurationDomainState.settingsStore,
        []()
        {
            return L"Recommended model: " +
                   ::Stereo2Spatial::GetRecommendedHuggingFaceBundlePolicy().repoId +
                   L". Click download to add it.";
        });
    m_playbackDomainState.playbackCoordinator.RestorePersistedVolumes(
        loadedSettings.playbackVolumePercent,
        loadedSettings.comparisonLeftVolumePercent,
        loadedSettings.comparisonRightVolumePercent);
    m_configurationDomainState.settingsCoordinator.LoadPersistedState(loadedSettings.normalizedSettingsState);
    ::Stereo2Spatial::PersistShellSettingsState(
        m_configurationDomainState.settingsStore,
        loadedSettings.normalizedSettingsState);
    if (!persistedSelectedModelPath.empty() &&
        loadedSettings.selectedModelPath.empty())
    {
        ::Stereo2Spatial::LogDiagnosticsWarning(
            L"settings.selected_model_missing",
            L"Cleared a missing selected model path during shell initialization.",
            L"path=" + std::wstring(std::filesystem::path(persistedSelectedModelPath).lexically_normal().native()));
        m_configurationDomainState.settingsStore.Clear(L"selected_model_path");
    }

    m_generationAssetsDomainState.selectedModelPath = loadedSettings.selectedModelPath;
    m_generationAssetsDomainState.selectedHrtfPath = loadedSettings.selectedHrtfPath;
    ::Stereo2Spatial::ClearRetiredShellSettings(m_configurationDomainState.settingsStore);
    m_generationAssetsDomainState.operationState.recommendedModelDownloadSummary =
        loadedSettings.recommendedModelDownloadSummary;
    if (!loadedSettings.recommendedModelPolicyAvailable)
    {
        ::Stereo2Spatial::LogDiagnosticsError(
            L"model.policy_load",
            L"Loading the recommended model policy failed during shell initialization.",
            L"unavailable");
    }
}

void ShellView::RefreshNativeModelResidencyState()
{
    auto const residency = ::Stereo2Spatial::GetBrokeredNativeGenerationModelResidency();
    auto const nextLoadedRuntimeModelPath = residency.loaded
                                                ? residency.canonicalBundlePath.lexically_normal().native()
                                                : std::wstring{};
    m_generationAssetsDomainState.loadedRuntimeModelPath = nextLoadedRuntimeModelPath;
    RaisePropertyChanged(L"CanToggleSelectedModelResidency");
    RaisePropertyChanged(L"ModelResidencyButtonLabel");
}
} // namespace winrt::Stereo2Spatial::implementation
