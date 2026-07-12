#include "pch.h"

#include "Shell/Generation/ShellGenerationSettingsCardHost.h"

#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Generation/GenerationAssetViewState.h"

using namespace winrt;
using namespace Windows::Foundation::Collections;

namespace winrt::Stereo2Spatial::implementation
{
IObservableVector<winrt::Stereo2Spatial::ModelInventoryItem> ShellGenerationSettingsCardHost::ModelInventory() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        return catalogDomainState->modelInventory;
    }

    return nullptr;
}

winrt::Stereo2Spatial::ModelInventoryItem ShellGenerationSettingsCardHost::SelectedModel() const
{
    if (auto const generationAssetsDomainState = GenerationAssetsDomainState())
    {
        return generationAssetsDomainState->selectedModel;
    }

    return nullptr;
}

bool ShellGenerationSettingsCardHost::HasModelInventory() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const& snapshotState = catalogDomainState->snapshotState;
        return catalogDomainState->modelInventory.Size() > 0 ||
               (snapshotState.HasLoadedSnapshot() && !snapshotState.LatestSnapshot().modelInventoryFullyLoaded);
    }

    return false;
}

bool ShellGenerationSettingsCardHost::IsModelInventoryEmpty() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const& snapshotState = catalogDomainState->snapshotState;
        return snapshotState.HasLoadedSnapshot() &&
               snapshotState.LatestSnapshot().modelInventoryFullyLoaded &&
               catalogDomainState->modelInventory.Size() == 0;
    }

    return true;
}

hstring ShellGenerationSettingsCardHost::SelectedModelSummary() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const generationAssetsDomainState = GenerationAssetsDomainState();
        auto const maintenanceOperationState = MaintenanceOperationState();
        if (generationAssetsDomainState == nullptr || maintenanceOperationState == nullptr)
        {
            return {};
        }

        auto const selectedModel =
            ::Stereo2Spatial::BuildShellSelectedModelDetails(
                generationAssetsDomainState->selectedModel);
        return hstring{::Stereo2Spatial::BuildSelectedModelSummary(
            ::Stereo2Spatial::BuildShellGenerationAssetsUiState(
                generationAssetsDomainState->selectedModelPath,
                generationAssetsDomainState->loadedRuntimeModelPath,
                *maintenanceOperationState,
                generationAssetsDomainState->operationState,
                catalogDomainState->libraryQueueOperationState),
            selectedModel)};
    }

    return {};
}

IObservableVector<winrt::Stereo2Spatial::ApprovedModelCatalogItem> ShellGenerationSettingsCardHost::DownloadModelCatalog() const
{
    return m_downloadModelCatalog;
}

winrt::Stereo2Spatial::ApprovedModelCatalogItem ShellGenerationSettingsCardHost::SelectedDownloadModel() const
{
    return m_selectedDownloadModel;
}

hstring ShellGenerationSettingsCardHost::SelectedDownloadModelAvailabilitySummary() const
{
    if (!m_downloadModelCatalogError.empty())
    {
        return m_downloadModelCatalogError;
    }
    if (!m_selectedDownloadModel)
    {
        return L"No approved download model is selected.";
    }

    std::wstring summary{m_selectedDownloadModel.DisplayName()};
    summary += m_selectedDownloadModel.IsAvailable()
                   ? L" is available from the approved model catalog."
                   : L" is not available for download yet.";
    return hstring{summary};
}

bool ShellGenerationSettingsCardHost::CanDownloadModelFromHuggingFace() const
{
    if (!m_downloadModelCatalogError.empty() ||
        !m_selectedDownloadModel ||
        !m_selectedDownloadModel.IsAvailable())
    {
        return false;
    }

    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const generationAssetsDomainState = GenerationAssetsDomainState();
        auto const maintenanceOperationState = MaintenanceOperationState();
        if (generationAssetsDomainState == nullptr || maintenanceOperationState == nullptr)
        {
            return false;
        }

        return ::Stereo2Spatial::CanDownloadRecommendedModel(
            ::Stereo2Spatial::BuildShellGenerationAssetsUiState(
                generationAssetsDomainState->selectedModelPath,
                generationAssetsDomainState->loadedRuntimeModelPath,
                *maintenanceOperationState,
                generationAssetsDomainState->operationState,
                catalogDomainState->libraryQueueOperationState));
    }

    return false;
}

bool ShellGenerationSettingsCardHost::CanCancelRecommendedModelDownload() const
{
    if (auto const generationAssetsDomainState = GenerationAssetsDomainState())
    {
        return generationAssetsDomainState->operationState.downloadRecommendedModelInFlight;
    }

    return false;
}

bool ShellGenerationSettingsCardHost::CanToggleSelectedModelResidency() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const generationAssetsDomainState = GenerationAssetsDomainState();
        auto const maintenanceOperationState = MaintenanceOperationState();
        if (generationAssetsDomainState == nullptr || maintenanceOperationState == nullptr)
        {
            return false;
        }

        return ::Stereo2Spatial::CanToggleSelectedModelResidency(
            ::Stereo2Spatial::BuildShellGenerationAssetsUiState(
                generationAssetsDomainState->selectedModelPath,
                generationAssetsDomainState->loadedRuntimeModelPath,
                *maintenanceOperationState,
                generationAssetsDomainState->operationState,
                catalogDomainState->libraryQueueOperationState),
            ::Stereo2Spatial::BuildShellSelectedModelDetails(
                generationAssetsDomainState->selectedModel));
    }

    return false;
}

hstring ShellGenerationSettingsCardHost::ModelResidencyButtonLabel() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const generationAssetsDomainState = GenerationAssetsDomainState();
        auto const maintenanceOperationState = MaintenanceOperationState();
        if (generationAssetsDomainState == nullptr || maintenanceOperationState == nullptr)
        {
            return {};
        }

        return hstring{
            ::Stereo2Spatial::BuildModelResidencyButtonLabel(
                ::Stereo2Spatial::BuildShellGenerationAssetsUiState(
                    generationAssetsDomainState->selectedModelPath,
                    generationAssetsDomainState->loadedRuntimeModelPath,
                    *maintenanceOperationState,
                    generationAssetsDomainState->operationState,
                    catalogDomainState->libraryQueueOperationState))};
    }

    return {};
}

hstring ShellGenerationSettingsCardHost::SelectedHrtfSummary() const
{
    if (auto const generationAssetsDomainState = GenerationAssetsDomainState())
    {
        return hstring{
            ::Stereo2Spatial::BuildSelectedHrtfSummary(
                generationAssetsDomainState->selectedHrtfPath)};
    }

    return {};
}

bool ShellGenerationSettingsCardHost::IsHrtfAvailableForSelectedModel() const
{
    return !IsDirectBinauralModelSelected();
}

bool ShellGenerationSettingsCardHost::IsDirectBinauralModelSelected() const
{
    auto const generationAssetsDomainState = GenerationAssetsDomainState();
    if (generationAssetsDomainState == nullptr || !generationAssetsDomainState->selectedModel)
    {
        return false;
    }

    auto const selectedModel = generationAssetsDomainState->selectedModel;
    return selectedModel.HasCapabilities() &&
           selectedModel.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural;
}

hstring ShellGenerationSettingsCardHost::DirectBinauralHrtfSummary() const
{
    auto const generationAssetsDomainState = GenerationAssetsDomainState();
    if (generationAssetsDomainState == nullptr || !generationAssetsDomainState->selectedModel)
    {
        return {};
    }

    auto const selectedModel = generationAssetsDomainState->selectedModel;
    if (!selectedModel.HasCapabilities() ||
        selectedModel.OutputMode() != winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural)
    {
        return {};
    }
    if (selectedModel.Architecture() == winrt::Stereo2Spatial::ModelArchitecture::Waveform)
    {
        return L"V2 writes binaural audio directly, so an HRTF is not used.";
    }
    return L"This model writes binaural audio directly, so an HRTF is not used.";
}

hstring ShellGenerationSettingsCardHost::HuggingFaceModelDownloadSummary() const
{
    if (auto const generationAssetsDomainState = GenerationAssetsDomainState())
    {
        auto const& operationState = generationAssetsDomainState->operationState;
        if (operationState.downloadRecommendedModelInFlight)
        {
            return hstring{operationState.recommendedModelDownloadSummary};
        }
        if (m_selectedDownloadModel)
        {
            if (!m_selectedDownloadModel.IsAvailable())
            {
                return {};
            }
            if (!operationState.downloadModelId.empty() &&
                operationState.downloadModelId != std::wstring{m_selectedDownloadModel.ModelId()})
            {
                return {};
            }
        }
        return hstring{operationState.recommendedModelDownloadSummary};
    }

    return {};
}

bool ShellGenerationSettingsCardHost::IsRecommendedModelDownloadInFlight() const
{
    if (auto const generationAssetsDomainState = GenerationAssetsDomainState())
    {
        return generationAssetsDomainState->operationState.downloadRecommendedModelInFlight;
    }

    return false;
}
} // namespace winrt::Stereo2Spatial::implementation
