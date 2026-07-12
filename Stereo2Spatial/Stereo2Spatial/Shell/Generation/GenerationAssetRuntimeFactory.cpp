#include "pch.h"

#include "Shell/Generation/GenerationAssetRuntimeFactory.h"

#include "Workers/BrokeredGenerationRuntime.h"
#include "Shell/Generation/GenerationAssetViewState.h"

#include <utility>

namespace
{
void RunOnDispatcherOrInline(
    winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher,
    std::function<void()> const& action)
{
    if (!action)
    {
        return;
    }

    if (dispatcher && dispatcher.TryEnqueue([action]()
                                            { action(); }))
    {
        return;
    }

    action();
}

void PersistSelectionPath(
    Stereo2Spatial::ShellGenerationAssetRuntimeServices const& services,
    std::wstring* const selectedPath,
    std::wstring_view const settingsKey,
    std::wstring value)
{
    if (selectedPath)
    {
        *selectedPath = value;
    }
    if (services.saveString)
    {
        services.saveString(settingsKey, value);
    }
}

Stereo2Spatial::ShellLocalModelImportExecutionResult ExecuteLocalModelImportWithFallback(
    Stereo2Spatial::ShellGenerationAssetRuntimeServices const& services,
    std::filesystem::path const& sourceFolder)
{
    if (services.executeLocalModelImport)
    {
        return services.executeLocalModelImport(sourceFolder);
    }

    return Stereo2Spatial::ExecuteLocalModelImport(sourceFolder);
}

Stereo2Spatial::ShellImportedHrtfExecutionResult ExecuteHrtfImportWithFallback(
    Stereo2Spatial::ShellGenerationAssetRuntimeServices const& services,
    std::filesystem::path const& sourceFolder,
    std::filesystem::path const& targetRoot)
{
    if (services.executeHrtfImport)
    {
        return services.executeHrtfImport(sourceFolder, targetRoot);
    }

    return Stereo2Spatial::ExecuteHrtfImport(sourceFolder, targetRoot);
}

Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult ExecuteRecommendedModelDownloadWithFallback(
    Stereo2Spatial::ShellGenerationAssetRuntimeServices const& services,
    std::filesystem::path const& modelsRoot,
    Stereo2Spatial::HuggingFaceDownloadProgressCallback const& progressCallback,
    Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
{
    if (services.executeRecommendedModelDownload)
    {
        return services.executeRecommendedModelDownload(
            modelsRoot,
            progressCallback,
            cancellationCallback);
    }

    return Stereo2Spatial::ExecuteRecommendedModelDownload(
        modelsRoot,
        progressCallback,
        cancellationCallback);
}

Stereo2Spatial::ShellRecommendedModelDownloadExecutionResult ExecuteCatalogModelDownloadWithFallback(
    Stereo2Spatial::ShellGenerationAssetRuntimeServices const& services,
    std::filesystem::path const& modelsRoot,
    std::wstring_view const modelId,
    Stereo2Spatial::HuggingFaceDownloadProgressCallback const& progressCallback,
    Stereo2Spatial::HuggingFaceCancellationCallback const& cancellationCallback)
{
    if (services.executeCatalogModelDownload)
    {
        return services.executeCatalogModelDownload(
            modelsRoot,
            modelId,
            progressCallback,
            cancellationCallback);
    }

    return Stereo2Spatial::ExecuteCatalogModelDownload(
        modelsRoot,
        modelId,
        progressCallback,
        cancellationCallback);
}

Stereo2Spatial::ShellModelResidencyExecutionResult ExecuteModelResidencyTransitionWithFallback(
    Stereo2Spatial::ShellGenerationAssetRuntimeServices const& services,
    Stereo2Spatial::ShellGenerationAssetsUiState const& state,
    std::optional<Stereo2Spatial::ShellSelectedModelDetails> const& selectedModel,
    bool const preferGpuEnabled)
{
    if (services.executeModelResidencyTransition)
    {
        return services.executeModelResidencyTransition(
            state,
            selectedModel,
            preferGpuEnabled);
    }

    return Stereo2Spatial::ExecuteModelResidencyTransition(
        state,
        selectedModel,
        preferGpuEnabled,
        [](std::filesystem::path const& bundlePath, std::string const& devicePreference)
        {
            (void)Stereo2Spatial::LoadBrokeredNativeGenerationModel(
                bundlePath,
                devicePreference);
        },
        []()
        {
            Stereo2Spatial::UnloadBrokeredNativeGenerationModel();
        });
}
} // namespace

namespace Stereo2Spatial
{
ShellGenerationAssetCommandContext BuildShellGenerationAssetCommandContext(
    ShellGenerationAssetRuntimeServices const& services)
{
    return ShellGenerationAssetCommandContext{
        .managedModelsPath = services.managedModelsPath,
        .hrtfAssetsPath = services.hrtfAssetsPath,
        .pickFolderPathAsync = services.pickFolderPathAsync,
        .selectedModelDetails = services.selectedModelDetails,
        .generationAssetsUiState =
            [services]()
        {
            return BuildShellGenerationAssetsUiState(
                services.selectedModelPath ? *services.selectedModelPath : std::wstring_view{},
                services.loadedRuntimeModelPath ? *services.loadedRuntimeModelPath : std::wstring_view{},
                services.maintenanceOperationState
                    ? *services.maintenanceOperationState
                    : ShellMaintenanceOperationState{},
                services.generationAssetOperationState
                    ? *services.generationAssetOperationState
                    : ShellGenerationAssetOperationState{},
                services.libraryQueueOperationState
                    ? *services.libraryQueueOperationState
                    : ShellLibraryQueueOperationState{});
        },
        .preferGpuEnabled =
            [services]()
        {
            return services.preferGpuEnabled && services.preferGpuEnabled();
        },
        .ensureModelInventoryLoaded = services.ensureModelInventoryLoaded,
        .persistSelectedModelPath =
            [services](std::wstring selectedModelPath)
        {
            PersistSelectionPath(
                services,
                services.selectedModelPath,
                L"selected_model_path",
                std::move(selectedModelPath));
        },
        .persistSelectedHrtfPath =
            [services](std::wstring selectedHrtfPath)
        {
            PersistSelectionPath(
                services,
                services.selectedHrtfPath,
                L"selected_hrtf_path",
                std::move(selectedHrtfPath));
        },
        .reportRecommendedModelDownloadProgress =
            [services](std::wstring summary)
        {
            RunOnDispatcherOrInline(
                services.dispatcher,
                [services, summary = std::move(summary)]()
                {
                    if (services.recommendedModelDownloadSummary)
                    {
                        *services.recommendedModelDownloadSummary = summary;
                    }
                    if (services.raisePropertyChanged)
                    {
                        services.raisePropertyChanged(
                            L"HuggingFaceModelDownloadSummary");
                    }
                });
        },
        .updateActionSummary = services.updateActionSummary,
        .raiseGenerationPropertyChanges = services.raiseGenerationPropertyChanges,
        .raiseLibraryPropertyChanges = services.raiseLibraryPropertyChanges,
        .refreshNativeModelResidencyState = services.refreshNativeModelResidencyState,
        .queueRefresh = services.queueRefresh,
        .reportUnexpectedAsyncFailure = services.reportUnexpectedAsyncFailure,
        .executeLocalModelImport =
            [services](std::filesystem::path const& sourceFolder)
        {
            return ExecuteLocalModelImportWithFallback(
                services,
                sourceFolder);
        },
        .executeHrtfImport =
            [services](
                std::filesystem::path const& sourceFolder,
                std::filesystem::path const& targetRoot)
        {
            return ExecuteHrtfImportWithFallback(
                services,
                sourceFolder,
                targetRoot);
        },
        .executeRecommendedModelDownload =
            [services](
                std::filesystem::path const& modelsRoot,
                HuggingFaceDownloadProgressCallback const& progressCallback,
                HuggingFaceCancellationCallback const& cancellationCallback)
        {
            return ExecuteRecommendedModelDownloadWithFallback(
                services,
                modelsRoot,
                progressCallback,
                cancellationCallback);
        },
        .executeCatalogModelDownload =
            [services](
                std::filesystem::path const& modelsRoot,
                std::wstring_view const modelId,
                HuggingFaceDownloadProgressCallback const& progressCallback,
                HuggingFaceCancellationCallback const& cancellationCallback)
        {
            return ExecuteCatalogModelDownloadWithFallback(
                services,
                modelsRoot,
                modelId,
                progressCallback,
                cancellationCallback);
        },
        .executeModelResidencyTransition =
            [services](
                ShellGenerationAssetsUiState const& state,
                std::optional<ShellSelectedModelDetails> const& selectedModel,
                bool const preferGpuEnabled)
        {
            return ExecuteModelResidencyTransitionWithFallback(
                services,
                state,
                selectedModel,
                preferGpuEnabled);
        },
    };
}
} // namespace Stereo2Spatial
