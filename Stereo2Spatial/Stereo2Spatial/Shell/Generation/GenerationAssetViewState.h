#pragma once

#include <optional>
#include <string_view>

#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "Shell/Generation/GenerationAssetCommands.h"
#include "Shell/Library/LibraryQueueCommands.h"
#include "Shell/Maintenance/ShellMaintenanceOperationState.h"

namespace Stereo2Spatial
{
[[nodiscard]] inline std::optional<ShellSelectedModelDetails> BuildShellSelectedModelDetails(
    winrt::Stereo2Spatial::ModelInventoryItem const& item)
{
    if (!item)
    {
        return std::nullopt;
    }

    return ShellSelectedModelDetails{
        .title = std::wstring(item.Title()),
        .status = std::wstring(item.Status()),
        .pathText = std::wstring(item.PathText()),
        .contractSummary = std::wstring(item.ContractSummary()),
        .capabilitySummary = std::wstring(item.CapabilitySummary()),
        .directBinaural =
            item.HasCapabilities() &&
            item.OutputMode() == winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural,
    };
}

[[nodiscard]] inline ShellGenerationAssetsUiState BuildShellGenerationAssetsUiState(
    std::wstring_view selectedModelPath,
    std::wstring_view loadedRuntimeModelPath,
    ShellMaintenanceOperationState const& maintenanceOperationState,
    ShellGenerationAssetOperationState const& generationAssetOperationState,
    ShellLibraryQueueOperationState const& libraryQueueOperationState)
{
    return ShellGenerationAssetsUiState{
        .selectedModelPath = std::wstring(selectedModelPath),
        .loadedRuntimeModelPath = std::wstring(loadedRuntimeModelPath),
        .importLibraryRootInFlight = maintenanceOperationState.importLibraryRootInFlight,
        .importModelInFlight = generationAssetOperationState.importModelInFlight,
        .importHrtfInFlight = generationAssetOperationState.importHrtfInFlight,
        .downloadRecommendedModelInFlight =
            generationAssetOperationState.downloadRecommendedModelInFlight,
        .rescanLibraryInFlight = maintenanceOperationState.rescanLibraryInFlight,
        .modelResidencyOperationInFlight =
            generationAssetOperationState.modelResidencyOperationInFlight,
        .libraryQueueWorkerInFlight = libraryQueueOperationState.workerInFlight,
    };
}
} // namespace Stereo2Spatial
