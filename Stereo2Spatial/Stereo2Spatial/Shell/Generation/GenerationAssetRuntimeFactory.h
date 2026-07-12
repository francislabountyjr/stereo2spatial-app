#pragma once

#include "Shell/Generation/GenerationAssetCommands.h"
#include "Shell/Library/LibraryQueueCommands.h"
#include "Shell/Maintenance/ShellMaintenanceCommands.h"
#include "Shell/Settings/SettingsCoordinator.h"

#include <exception>
#include <functional>
#include <string>
#include <string_view>

#include <winrt/Microsoft.UI.Dispatching.h>

namespace Stereo2Spatial
{
struct ShellGenerationAssetRuntimeServices
{
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    std::wstring managedModelsPath;
    std::wstring hrtfAssetsPath;
    std::wstring* selectedModelPath = nullptr;
    std::wstring* selectedHrtfPath = nullptr;
    std::wstring* loadedRuntimeModelPath = nullptr;
    std::wstring* recommendedModelDownloadSummary = nullptr;
    ShellMaintenanceOperationState const* maintenanceOperationState = nullptr;
    ShellGenerationAssetOperationState const* generationAssetOperationState = nullptr;
    ShellLibraryQueueOperationState const* libraryQueueOperationState = nullptr;
    std::function<winrt::Windows::Foundation::IAsyncOperation<winrt::hstring>(
        ShellFolderPickerPurpose purpose)>
        pickFolderPathAsync;
    std::function<std::optional<ShellSelectedModelDetails>()> selectedModelDetails;
    std::function<bool()> preferGpuEnabled;
    std::function<void()> ensureModelInventoryLoaded;
    std::function<void(std::wstring_view key, std::wstring_view value)> saveString;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void()> raiseGenerationPropertyChanges;
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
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

ShellGenerationAssetCommandContext BuildShellGenerationAssetCommandContext(
    ShellGenerationAssetRuntimeServices const& services);
} // namespace Stereo2Spatial
