#include "pch.h"

#include "Shell/Generation/ShellGenerationSettingsCardHost.h"

#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Generation/GenerationAssetViewState.h"
#include "Shell/Generation/MixStyleCatalog.h"
#include "Shell/Generation/Models/MixStyleControlItem.h"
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

bool ShellGenerationSettingsCardHost::GenerationSolverStepsEnabled() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return configurationDomainState->settingsCoordinator.GenerationSolverStepsEnabled();
    }

    return false;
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

int32_t ShellGenerationSettingsCardHost::GenerationSamplingOrderSelectionIndex() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return configurationDomainState->settingsCoordinator.GenerationSamplingOrderSelectionIndex();
    }

    return 0;
}

void ShellGenerationSettingsCardHost::GenerationSamplingOrderSelectionIndex(int32_t value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetGenerationSamplingOrderSelectionIndex(value);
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

bool ShellGenerationSettingsCardHost::IsGenerationMixStyleAvailable() const
{
    auto const selectedModel = SelectedModel();
    return selectedModel && selectedModel.SupportsMixStyleConditioning();
}

bool ShellGenerationSettingsCardHost::IsGenerationMixStyleConditioned() const
{
    if (!IsGenerationMixStyleAvailable())
    {
        return false;
    }
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return configurationDomainState->settingsCoordinator.GenerationMixStyleModeId() !=
               L"unconditioned";
    }
    return false;
}

int32_t ShellGenerationSettingsCardHost::GenerationMixStylePresetSelectionIndex() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return configurationDomainState->settingsCoordinator.GenerationMixStylePresetSelectionIndex();
    }
    return 0;
}

void ShellGenerationSettingsCardHost::GenerationMixStylePresetSelectionIndex(
    int32_t const value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetGenerationMixStylePresetSelectionIndex(value);
    }
}

Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::MixStyleControlItem>
ShellGenerationSettingsCardHost::GenerationMixStyleControls() const
{
    auto items = winrt::single_threaded_observable_vector<winrt::Stereo2Spatial::MixStyleControlItem>();
    auto const selectedModel = SelectedModel();
    auto const configurationDomainState = ConfigurationDomainState();
    if (!selectedModel ||
        !selectedModel.SupportsMixStyleConditioning() ||
        configurationDomainState == nullptr)
    {
        return items;
    }

    auto const schema = selectedModel.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural
                            ? ::Stereo2Spatial::MixStyleSchema::DirectBinaural10
                            : ::Stereo2Spatial::MixStyleSchema::SpeakerLayout13;
    auto const controls = ::Stereo2Spatial::MixStyleControlsForSchema(schema);
    auto const commands = m_commands;
    for (auto const* control : controls)
    {
        items.Append(winrt::make<winrt::Stereo2Spatial::implementation::MixStyleControlItem>(
            winrt::hstring{control->id},
            winrt::hstring{control->displayName},
            winrt::hstring{control->description},
            configurationDomainState->settingsCoordinator.GenerationMixStyleControlValue(control->id),
            [commands](std::wstring controlId, double const value)
            {
                if (auto const strongCommands = commands.lock())
                {
                    strongCommands->SetGenerationMixStyleControlValue(
                        std::move(controlId),
                        value);
                }
            }));
    }
    return items;
}

hstring ShellGenerationSettingsCardHost::GenerationMixStyleAvailabilitySummary() const
{
    auto const selectedModel = SelectedModel();
    if (!selectedModel || !selectedModel.HasCapabilities())
    {
        return L"Select a validated model to see its mix-style capabilities.";
    }
    if (selectedModel.SupportsMixStyleConditioning())
    {
        return selectedModel.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural
                   ? L"This direct-binaural model exposes 10 trained mix-style controls."
                   : L"This speaker-layout model exposes 13 trained mix-style controls.";
    }
    if (selectedModel.MixStyleDim() > 0)
    {
        return L"This model reports a mix-style schema the app does not recognize, so generation remains unconditioned.";
    }
    return L"This model was not trained with mix-style conditioning; generation remains unconditioned.";
}

hstring ShellGenerationSettingsCardHost::GenerationMixStyleDescription() const
{
    if (!IsGenerationMixStyleAvailable())
    {
        return {};
    }
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        return hstring{configurationDomainState->settingsCoordinator.GenerationMixStyleDescription()};
    }
    return {};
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
            !generationAssetsDomainState->selectedHrtfPath.empty(),
            selectedModel && selectedModel->directBinaural,
            generationAssetsDomainState->selectedModel &&
                generationAssetsDomainState->selectedModel.SupportsMixStyleConditioning())};
    }

    return {};
}

} // namespace winrt::Stereo2Spatial::implementation
