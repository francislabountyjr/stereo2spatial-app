#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Generation/GenerationAssets.Internal.h"

#include <optional>
#include <string>

using namespace ::Stereo2Spatial::Detail::ShellGenerationAssets;

namespace Stereo2Spatial
{
bool IsValidatedModelBundleStatus(std::wstring_view status) noexcept
{
    return status == kValidatedModelBundleStatus;
}

std::wstring BuildSelectedModelSummary(
    ShellGenerationAssetsUiState const& state,
    std::optional<ShellSelectedModelDetails> const& selectedModel)
{
    if (!selectedModel)
    {
        return L"No model selected.";
    }

    auto summary = selectedModel->title;
    if (IsSelectedModelLoaded(state, *selectedModel))
    {
        summary += L" - Loaded";
    }
    else if (IsValidatedModelBundleStatus(selectedModel->status))
    {
        summary += L" - Ready";
    }
    else
    {
        summary += L" - ";
        summary += selectedModel->status;
    }
    if (!selectedModel->capabilitySummary.empty())
    {
        summary += L"\n" + selectedModel->capabilitySummary;
    }
    return summary;
}

bool IsStageOperationInFlight(ShellGenerationAssetsUiState const& state) noexcept
{
    return state.importLibraryRootInFlight ||
           state.importModelInFlight ||
           state.importHrtfInFlight ||
           state.downloadRecommendedModelInFlight ||
           state.rescanLibraryInFlight;
}

bool CanDownloadRecommendedModel(ShellGenerationAssetsUiState const& state) noexcept
{
    return !IsStageOperationInFlight(state);
}

bool CanToggleSelectedModelResidency(
    ShellGenerationAssetsUiState const& state,
    std::optional<ShellSelectedModelDetails> const& selectedModel)
{
    if (state.modelResidencyOperationInFlight || state.libraryQueueWorkerInFlight)
    {
        return false;
    }

    auto const selectedModelLoaded = !state.selectedModelPath.empty() &&
                                     PathTokensEqual(state.selectedModelPath, state.loadedRuntimeModelPath);
    if (selectedModelLoaded)
    {
        return true;
    }

    return selectedModel.has_value() && IsValidatedModelBundleStatus(selectedModel->status);
}

std::wstring BuildModelResidencyButtonLabel(ShellGenerationAssetsUiState const& state)
{
    auto const selectedModelLoaded = !state.selectedModelPath.empty() &&
                                     PathTokensEqual(state.selectedModelPath, state.loadedRuntimeModelPath);
    if (state.modelResidencyOperationInFlight)
    {
        return selectedModelLoaded ? L"Unloading..." : L"Loading...";
    }

    return selectedModelLoaded ? L"Unload model" : L"Load model";
}

std::wstring FormatHuggingFaceDownloadProgress(HuggingFaceDownloadProgress const& progress)
{
    auto summary = progress.detail.empty() ? progress.headline : progress.detail;
    if (progress.totalFileCount > 0)
    {
        summary += L" (" +
                   std::to_wstring(progress.completedFileCount) +
                   L" of " +
                   std::to_wstring(progress.totalFileCount) +
                   L")";
    }

    return summary;
}
} // namespace Stereo2Spatial
