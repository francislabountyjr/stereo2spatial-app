#include "pch.h"

#include "Shell/Generation/ShellGenerationSettingsCardHost.h"

#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Generation/GenerationAssetViewState.h"
#include "Shell/Settings/SettingsCoordinator.h"
#include "Shell/Settings/SettingsCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
bool ShellGenerationSettingsCardHost::PreferGpuEnabled() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return configurationDomainState->settingsCoordinator.PreferGpuEnabled();
    }

    return false;
}

void ShellGenerationSettingsCardHost::PreferGpuEnabled(bool value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetPreferGpuEnabled(value);
    }
}

int32_t ShellGenerationSettingsCardHost::GenerationSolverSelectionIndex() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return configurationDomainState->settingsCoordinator.GenerationSolverSelectionIndex();
    }

    return 0;
}

void ShellGenerationSettingsCardHost::GenerationSolverSelectionIndex(int32_t value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetGenerationSolverSelectionIndex(value);
    }
}

double ShellGenerationSettingsCardHost::GenerationSolverSteps() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return static_cast<double>(
            configurationDomainState->settingsCoordinator.GenerationSolverSteps());
    }

    return 0.0;
}

void ShellGenerationSettingsCardHost::GenerationSolverSteps(double value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetGenerationSolverSteps(value);
    }
}

double ShellGenerationSettingsCardHost::GenerationSeed() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return static_cast<double>(
            configurationDomainState->settingsCoordinator.GenerationSeed());
    }

    return 0.0;
}

void ShellGenerationSettingsCardHost::GenerationSeed(double value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetGenerationSeed(value);
    }
}

hstring ShellGenerationSettingsCardHost::LibraryQueueDefaultsSummary() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        auto const generationAssetsDomainState = GenerationAssetsDomainState();
        if (generationAssetsDomainState == nullptr)
        {
            return {};
        }

        auto const selectedModel =
            ::Stereo2Spatial::BuildShellSelectedModelDetails(
                generationAssetsDomainState->selectedModel);
        return hstring{configurationDomainState->settingsCoordinator.BuildLibraryQueueDefaultsSummary(
            selectedModel ? std::wstring_view{selectedModel->title} : std::wstring_view{},
            selectedModel && ::Stereo2Spatial::IsValidatedModelBundleStatus(selectedModel->status),
            !generationAssetsDomainState->selectedHrtfPath.empty())};
    }

    return {};
}

} // namespace winrt::Stereo2Spatial::implementation
