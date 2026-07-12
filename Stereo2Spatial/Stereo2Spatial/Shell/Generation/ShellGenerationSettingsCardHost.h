#pragma once

#include <array>
#include <memory>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "Shell/Catalog/CatalogReadAccess.h"
#include "Shell/Generation/Models/ApprovedModelCatalogItem.h"
#include "Shell/Generation/Models/MixStyleControlItem.h"
#include "Shell/Infrastructure/ShellConfigurationReadAccess.h"
#include "Shell/Generation/GenerationAssetsReadAccess.h"
#include "Shell/Maintenance/ShellMaintenanceReadAccess.h"
#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "ShellGenerationSettingsCardHost.g.h"

namespace Stereo2Spatial
{
class ShellGenerationSettingsCommands;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellGenerationSettingsCardHost : ShellGenerationSettingsCardHostT<ShellGenerationSettingsCardHost>
{
    ShellGenerationSettingsCardHost();
    ~ShellGenerationSettingsCardHost();

    void AttachCommands(
        std::shared_ptr<::Stereo2Spatial::ShellGenerationSettingsCommands> const& commands) noexcept;
    void AttachPresentationDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> const& generationAssetsReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::ModelInventoryItem> ModelInventory() const;
    winrt::Stereo2Spatial::ModelInventoryItem SelectedModel() const;
    void SelectedModel(winrt::Stereo2Spatial::ModelInventoryItem const& value);
    bool HasModelInventory() const;
    bool IsModelInventoryEmpty() const;
    winrt::hstring SelectedModelSummary() const;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::ApprovedModelCatalogItem> DownloadModelCatalog() const;
    winrt::Stereo2Spatial::ApprovedModelCatalogItem SelectedDownloadModel() const;
    void SelectedDownloadModel(winrt::Stereo2Spatial::ApprovedModelCatalogItem const& value);
    winrt::hstring SelectedDownloadModelAvailabilitySummary() const;
    bool CanDownloadModelFromHuggingFace() const;
    bool CanCancelRecommendedModelDownload() const;
    bool CanToggleSelectedModelResidency() const;
    winrt::hstring ModelResidencyButtonLabel() const;
    winrt::hstring SelectedHrtfSummary() const;
    bool IsHrtfAvailableForSelectedModel() const;
    bool IsDirectBinauralModelSelected() const;
    winrt::hstring DirectBinauralHrtfSummary() const;
    winrt::hstring HuggingFaceModelDownloadSummary() const;
    bool IsRecommendedModelDownloadInFlight() const;
    bool PreferGpuEnabled() const;
    void PreferGpuEnabled(bool value);
    int32_t GenerationSolverSelectionIndex() const;
    void GenerationSolverSelectionIndex(int32_t value);
    bool GenerationSolverStepsEnabled() const;
    double GenerationSolverSteps() const;
    void GenerationSolverSteps(double value);
    int32_t GenerationSamplingOrderSelectionIndex() const;
    void GenerationSamplingOrderSelectionIndex(int32_t value);
    double GenerationSeed() const;
    void GenerationSeed(double value);
    bool IsGenerationMixStyleAvailable() const;
    bool IsGenerationMixStyleConditioned() const;
    int32_t GenerationMixStylePresetSelectionIndex() const;
    void GenerationMixStylePresetSelectionIndex(int32_t value);
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::MixStyleControlItem>
    GenerationMixStyleControls() const;
    winrt::hstring GenerationMixStyleAvailabilitySummary() const;
    winrt::hstring GenerationMixStyleDescription() const;
    winrt::hstring LibraryQueueDefaultsSummary() const;

    void OnSettingsModelComboBoxDropDownOpened(
        winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Windows::Foundation::IInspectable const& args);
    void OnDownloadModelFromHuggingFaceClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnImportModelClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnImportHrtfClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnCancelRecommendedModelDownloadClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);
    void OnToggleSelectedModelResidencyClick(
        winrt::Windows::Foundation::IInspectable const& sender,
        Microsoft::UI::Xaml::RoutedEventArgs const& args);

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 31> kGenerationPropertyNames{
        L"ModelInventory",
        L"SelectedModel",
        L"HasModelInventory",
        L"IsModelInventoryEmpty",
        L"SelectedModelSummary",
        L"DownloadModelCatalog",
        L"SelectedDownloadModel",
        L"SelectedDownloadModelAvailabilitySummary",
        L"CanDownloadModelFromHuggingFace",
        L"CanCancelRecommendedModelDownload",
        L"CanToggleSelectedModelResidency",
        L"ModelResidencyButtonLabel",
        L"SelectedHrtfSummary",
        L"IsHrtfAvailableForSelectedModel",
        L"IsDirectBinauralModelSelected",
        L"DirectBinauralHrtfSummary",
        L"HuggingFaceModelDownloadSummary",
        L"IsRecommendedModelDownloadInFlight",
        L"PreferGpuEnabled",
        L"GenerationSolverSelectionIndex",
        L"GenerationSolverStepsEnabled",
        L"GenerationSolverSteps",
        L"GenerationSamplingOrderSelectionIndex",
        L"GenerationSeed",
        L"IsGenerationMixStyleAvailable",
        L"IsGenerationMixStyleConditioned",
        L"GenerationMixStylePresetSelectionIndex",
        L"GenerationMixStyleControls",
        L"GenerationMixStyleAvailabilitySummary",
        L"GenerationMixStyleDescription",
        L"LibraryQueueDefaultsSummary",
    };

    [[nodiscard]] ::Stereo2Spatial::ShellViewSection const* CurrentSection() const noexcept;
    [[nodiscard]] ::Stereo2Spatial::ShellConfigurationDomainState const* ConfigurationDomainState() const noexcept;
    [[nodiscard]] ::Stereo2Spatial::ShellCatalogDomainState const* CatalogDomainState() const noexcept;
    [[nodiscard]] ::Stereo2Spatial::ShellGenerationAssetsDomainState const* GenerationAssetsDomainState() const noexcept;
    [[nodiscard]] ::Stereo2Spatial::ShellMaintenanceOperationState const* MaintenanceOperationState() const noexcept;
    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellGenerationSettingsCommands> m_commands;
    std::weak_ptr<::Stereo2Spatial::ShellSectionReadAccess> m_sectionReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_configurationReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> m_generationAssetsReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> m_maintenanceReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::ApprovedModelCatalogItem> m_downloadModelCatalog{nullptr};
    winrt::Stereo2Spatial::ApprovedModelCatalogItem m_selectedDownloadModel{nullptr};
    winrt::hstring m_downloadModelCatalogError;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellGenerationSettingsCardHost : ShellGenerationSettingsCardHostT<ShellGenerationSettingsCardHost, implementation::ShellGenerationSettingsCardHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
