#pragma once

#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Infrastructure/ShellFolderPickerWorkflow.h"

#include <filesystem>
#include <exception>
#include <functional>
#include <optional>
#include <string>

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellGenerationAssetOperationState
{
    std::wstring recommendedModelDownloadSummary{L"Choose an approved model to download."};
    std::wstring downloadModelId;
    bool importModelInFlight = false;
    bool importHrtfInFlight = false;
    bool downloadRecommendedModelInFlight = false;
    bool modelResidencyOperationInFlight = false;
};

enum class ShellGenerationAssetBusyState : uint8_t
{
    ImportModel,
    ImportHrtf,
    DownloadRecommendedModel,
    ModelResidency,
};

struct ShellGenerationAssetOperationAccess
{
    std::function<bool(ShellGenerationAssetBusyState busyState)> isBusy;
    std::function<void(ShellGenerationAssetBusyState busyState, bool value)> setBusy;
    std::function<void(std::wstring summary)> setRecommendedModelDownloadSummary;
    std::function<void(std::wstring modelId)> setDownloadModelId;
};

inline ShellGenerationAssetOperationAccess BindShellGenerationAssetOperationState(
    ShellGenerationAssetOperationState& state)
{
    return ShellGenerationAssetOperationAccess{
        .isBusy =
            [&state](ShellGenerationAssetBusyState const busyState)
        {
            switch (busyState)
            {
            case ShellGenerationAssetBusyState::ImportModel:
                return state.importModelInFlight;
            case ShellGenerationAssetBusyState::ImportHrtf:
                return state.importHrtfInFlight;
            case ShellGenerationAssetBusyState::DownloadRecommendedModel:
                return state.downloadRecommendedModelInFlight;
            case ShellGenerationAssetBusyState::ModelResidency:
                return state.modelResidencyOperationInFlight;
            }

            return false;
        },
        .setBusy =
            [&state](ShellGenerationAssetBusyState const busyState, bool const value)
        {
            switch (busyState)
            {
            case ShellGenerationAssetBusyState::ImportModel:
                state.importModelInFlight = value;
                break;
            case ShellGenerationAssetBusyState::ImportHrtf:
                state.importHrtfInFlight = value;
                break;
            case ShellGenerationAssetBusyState::DownloadRecommendedModel:
                state.downloadRecommendedModelInFlight = value;
                break;
            case ShellGenerationAssetBusyState::ModelResidency:
                state.modelResidencyOperationInFlight = value;
                break;
            }
        },
        .setRecommendedModelDownloadSummary =
            [&state](std::wstring summary)
        {
            state.recommendedModelDownloadSummary = std::move(summary);
        },
        .setDownloadModelId =
            [&state](std::wstring modelId)
        {
            state.downloadModelId = std::move(modelId);
        },
    };
}

struct ShellGenerationAssetCommandContext
{
    std::wstring managedModelsPath;
    std::wstring hrtfAssetsPath;
    std::function<winrt::Windows::Foundation::IAsyncOperation<winrt::hstring>(
        ShellFolderPickerPurpose purpose)>
        pickFolderPathAsync;
    std::function<std::optional<ShellSelectedModelDetails>()> selectedModelDetails;
    std::function<ShellGenerationAssetsUiState()> generationAssetsUiState;
    std::function<bool()> preferGpuEnabled;
    std::function<void()> ensureModelInventoryLoaded;
    std::function<void(std::wstring selectedModelPath)> persistSelectedModelPath;
    std::function<void(std::wstring selectedHrtfPath)> persistSelectedHrtfPath;
    std::function<void(std::wstring summary)> reportRecommendedModelDownloadProgress;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void()> raiseGenerationPropertyChanges;
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void()> refreshNativeModelResidencyState;
    std::function<void(winrt::hstring const& summary)> queueRefresh;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
    std::function<ShellLocalModelImportExecutionResult(
        std::filesystem::path const& sourceFolder)>
        executeLocalModelImport;
    std::function<ShellImportedHrtfExecutionResult(
        std::filesystem::path const& sourceFolder,
        std::filesystem::path const& targetRoot)>
        executeHrtfImport;
    std::function<ShellRecommendedModelDownloadExecutionResult(
        std::filesystem::path const& modelsRoot,
        HuggingFaceDownloadProgressCallback const& progressCallback,
        HuggingFaceCancellationCallback const& cancellationCallback)>
        executeRecommendedModelDownload;
    std::function<ShellRecommendedModelDownloadExecutionResult(
        std::filesystem::path const& modelsRoot,
        std::wstring_view modelId,
        HuggingFaceDownloadProgressCallback const& progressCallback,
        HuggingFaceCancellationCallback const& cancellationCallback)>
        executeCatalogModelDownload;
    std::function<ShellModelResidencyExecutionResult(
        ShellGenerationAssetsUiState const& state,
        std::optional<ShellSelectedModelDetails> const& selectedModel,
        bool preferGpuEnabled)>
        executeModelResidencyTransition;
};

winrt::Windows::Foundation::IAsyncAction ExecuteImportModelCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess);
winrt::Windows::Foundation::IAsyncAction ExecuteImportHrtfCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess);
winrt::Windows::Foundation::IAsyncAction ExecuteDownloadRecommendedModelCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess);
winrt::Windows::Foundation::IAsyncAction ExecuteDownloadCatalogModelCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess,
    std::wstring modelId);
winrt::Windows::Foundation::IAsyncAction ExecuteToggleModelResidencyCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess);
} // namespace Stereo2Spatial
