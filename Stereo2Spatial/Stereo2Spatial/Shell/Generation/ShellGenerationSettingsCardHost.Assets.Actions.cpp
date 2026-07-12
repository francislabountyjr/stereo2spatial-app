#include "pch.h"

#include "Shell/Generation/ShellGenerationSettingsCardHost.h"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Settings/SettingsCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace
{
static constexpr std::array<std::wstring_view, 4> kDownloadModelSelectionPropertyNames{
    L"SelectedDownloadModel",
    L"SelectedDownloadModelAvailabilitySummary",
    L"CanDownloadModelFromHuggingFace",
    L"HuggingFaceModelDownloadSummary",
};
}

namespace winrt::Stereo2Spatial::implementation
{
void ShellGenerationSettingsCardHost::SelectedModel(
    winrt::Stereo2Spatial::ModelInventoryItem const& value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SelectGenerationModel(value);
    }
}

void ShellGenerationSettingsCardHost::SelectedDownloadModel(
    winrt::Stereo2Spatial::ApprovedModelCatalogItem const& value)
{
    if (m_selectedDownloadModel == value)
    {
        return;
    }

    m_selectedDownloadModel = value;
    ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
        *this,
        m_propertyChanged,
        kDownloadModelSelectionPropertyNames);
}

void ShellGenerationSettingsCardHost::OnSettingsModelComboBoxDropDownOpened(
    IInspectable const& sender,
    IInspectable const&)
{
    if (!sender.try_as<Microsoft::UI::Xaml::Controls::ComboBox>())
    {
        return;
    }

    auto const currentSection = CurrentSection();
    auto const catalogDomainState = CatalogDomainState();
    if (currentSection == nullptr || catalogDomainState == nullptr)
    {
        return;
    }

    auto const& snapshotState = catalogDomainState->snapshotState;
    if (*currentSection != ::Stereo2Spatial::ShellViewSection::Settings ||
        catalogDomainState->snapshotPublicationOperationState.applyingSnapshot ||
        !snapshotState.HasLoadedSnapshot() ||
        snapshotState.LatestSnapshot().modelInventoryFullyLoaded)
    {
        return;
    }

    if (auto const commands = m_commands.lock())
    {
        commands->LoadFullModelInventoryInSettings();
    }
}

void ShellGenerationSettingsCardHost::OnDownloadModelFromHuggingFaceClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (!m_downloadModelCatalogError.empty() ||
        !m_selectedDownloadModel ||
        !m_selectedDownloadModel.IsAvailable())
    {
        return;
    }

    if (auto const commands = m_commands.lock())
    {
        commands->DownloadCatalogModel(std::wstring{m_selectedDownloadModel.ModelId()});
    }
}

void ShellGenerationSettingsCardHost::OnImportModelClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ImportModel();
    }
}

void ShellGenerationSettingsCardHost::OnImportHrtfClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ImportHrtf();
    }
}

void ShellGenerationSettingsCardHost::OnCancelRecommendedModelDownloadClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->CancelRecommendedModelDownload();
    }
}

void ShellGenerationSettingsCardHost::OnToggleSelectedModelResidencyClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ToggleSelectedModelResidency();
    }
}
} // namespace winrt::Stereo2Spatial::implementation
