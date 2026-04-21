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

bool ShellGenerationSettingsCardHost::CanDownloadModelFromHuggingFace() const
{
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

hstring ShellGenerationSettingsCardHost::HuggingFaceModelDownloadSummary() const
{
    if (auto const generationAssetsDomainState = GenerationAssetsDomainState())
    {
        return hstring{
            generationAssetsDomainState->operationState.recommendedModelDownloadSummary};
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
