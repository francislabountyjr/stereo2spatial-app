#include "pch.h"
#include "Shell/Generation/GenerationAssetCommands.h"

#include <chrono>
#include <filesystem>
#include <utility>

using namespace winrt;
using namespace Windows::Foundation;

namespace fs = std::filesystem;

namespace Stereo2Spatial
{
IAsyncAction ExecuteImportModelCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellGenerationAssetBusyState::ImportModel))
        {
            co_return;
        }

        auto const sourcePath = std::wstring(co_await context.pickFolderPathAsync(
            ShellFolderPickerPurpose::ModelImport));
        if (sourcePath.empty())
        {
            co_return;
        }

        operationAccess.setBusy(ShellGenerationAssetBusyState::ImportModel, true);
        context.raiseGenerationPropertyChanges();
        context.updateActionSummary(L"Selecting a local model...");

        ShellLocalModelImportExecutionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        result = context.executeLocalModelImport(fs::path(sourcePath));

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellGenerationAssetBusyState::ImportModel, false);
        context.raiseGenerationPropertyChanges();
        if (!result.errorSummary.empty())
        {
            context.updateActionSummary(hstring{result.errorSummary});
            co_return;
        }

        context.persistSelectedModelPath(std::move(result.selectedModelPath));
        context.queueRefresh(L"Selected model: " + hstring{result.displayName} + L".");
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellGenerationAssetBusyState::ImportModel, false);
        context.raiseGenerationPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"model.import_async",
            L"Selecting a local model failed unexpectedly.",
            L"Couldn't select the local model.");
    }
}

IAsyncAction ExecuteImportHrtfCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellGenerationAssetBusyState::ImportHrtf))
        {
            co_return;
        }

        auto const sourcePath = std::wstring(co_await context.pickFolderPathAsync(
            ShellFolderPickerPurpose::HrtfImport));
        if (sourcePath.empty())
        {
            co_return;
        }

        operationAccess.setBusy(ShellGenerationAssetBusyState::ImportHrtf, true);
        context.raiseGenerationPropertyChanges();
        context.updateActionSummary(L"Adding an HRTF folder...");

        ShellImportedHrtfExecutionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        result = context.executeHrtfImport(
            fs::path(sourcePath),
            fs::path(context.hrtfAssetsPath));

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellGenerationAssetBusyState::ImportHrtf, false);
        if (!result.errorSummary.empty())
        {
            context.raiseGenerationPropertyChanges();
            context.raiseLibraryPropertyChanges();
            context.updateActionSummary(hstring{result.errorSummary});
            co_return;
        }

        context.persistSelectedHrtfPath(std::move(result.importedHrtfPath));
        context.raiseGenerationPropertyChanges();
        context.raiseLibraryPropertyChanges();
        context.queueRefresh(L"Added HRTF folder: " + hstring{result.displayName} + L".");
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellGenerationAssetBusyState::ImportHrtf, false);
        context.raiseGenerationPropertyChanges();
        context.raiseLibraryPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"hrtf.import_async",
            L"Importing an HRTF folder failed unexpectedly.",
            L"Couldn't add the selected HRTF folder.");
    }
}

IAsyncAction ExecuteDownloadCatalogModelCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess,
    std::wstring modelId)
{
    apartment_context ui;
    auto const catalogSelection = !modelId.empty();
    auto const cancellation = co_await winrt::get_cancellation_token();
    auto onUiThread = true;
    auto cancelled = false;
    std::exception_ptr unexpectedError;
    try
    {
        if (operationAccess.isBusy &&
            operationAccess.isBusy(ShellGenerationAssetBusyState::DownloadRecommendedModel))
        {
            co_return;
        }

        operationAccess.setBusy(ShellGenerationAssetBusyState::DownloadRecommendedModel, true);
        if (operationAccess.setDownloadModelId)
        {
            operationAccess.setDownloadModelId(modelId);
        }
        if (operationAccess.setRecommendedModelDownloadSummary)
        {
            operationAccess.setRecommendedModelDownloadSummary(
                catalogSelection
                    ? L"Inspecting the selected model repository..."
                    : L"Inspecting the recommended model repository...");
        }
        context.raiseGenerationPropertyChanges();
        context.updateActionSummary(
            catalogSelection
                ? L"Checking the selected model..."
                : L"Checking the recommended model...");
        auto const shouldAutoSelectDownloadedModel =
            context.generationAssetsUiState().selectedModelPath.empty();

        ShellRecommendedModelDownloadExecutionResult result;

        // Let the UI render the busy state before the download work moves to a background thread.
        co_await winrt::resume_after(std::chrono::milliseconds{1});
        onUiThread = false;
        co_await winrt::resume_background();
        auto const reportProgress =
            [&context](HuggingFaceDownloadProgress const& progress)
        {
            context.reportRecommendedModelDownloadProgress(
                FormatHuggingFaceDownloadProgress(progress));
        };
        auto const isCancelled =
            [cancellation]() noexcept
        {
            return cancellation();
        };
        result = catalogSelection
                     ? context.executeCatalogModelDownload(
                           fs::path(context.managedModelsPath),
                           modelId,
                           reportProgress,
                           isCancelled)
                     : context.executeRecommendedModelDownload(
                           fs::path(context.managedModelsPath),
                           reportProgress,
                           isCancelled);

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellGenerationAssetBusyState::DownloadRecommendedModel, false);

        if (!result.errorSummary.empty())
        {
            if (operationAccess.setRecommendedModelDownloadSummary)
            {
                operationAccess.setRecommendedModelDownloadSummary(result.errorSummary);
            }
            context.raiseGenerationPropertyChanges();
            context.updateActionSummary(hstring{result.errorSummary});
            co_return;
        }

        if (shouldAutoSelectDownloadedModel && context.ensureModelInventoryLoaded)
        {
            context.ensureModelInventoryLoaded();
        }
        context.persistSelectedModelPath(std::move(result.downloadedFolderPath));
        if (operationAccess.setRecommendedModelDownloadSummary)
        {
            operationAccess.setRecommendedModelDownloadSummary(
                result.reusedExistingInstall
                    ? (catalogSelection
                           ? L"Selected model already present and validated."
                           : L"Recommended model already present and validated.")
                    : L"Model downloaded and validated.");
        }
        context.raiseGenerationPropertyChanges();
        context.queueRefresh(
            result.reusedExistingInstall
                ? (catalogSelection
                       ? L"Reused selected model."
                       : L"Reused recommended model.")
                : L"Downloaded model.");
    }
    catch (winrt::hresult_canceled const&)
    {
        cancelled = true;
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (cancelled)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellGenerationAssetBusyState::DownloadRecommendedModel, false);
        if (operationAccess.setRecommendedModelDownloadSummary)
        {
            operationAccess.setRecommendedModelDownloadSummary(
                catalogSelection
                    ? L"Selected model download cancelled."
                    : L"Recommended model download cancelled.");
        }
        context.raiseGenerationPropertyChanges();
        co_return;
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellGenerationAssetBusyState::DownloadRecommendedModel, false);
        if (operationAccess.setRecommendedModelDownloadSummary)
        {
            operationAccess.setRecommendedModelDownloadSummary(
                catalogSelection
                    ? L"Couldn't download the selected model."
                    : L"Couldn't download the recommended model.");
        }
        context.raiseGenerationPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"model.download_async",
            catalogSelection
                ? L"Downloading the selected model failed unexpectedly."
                : L"Downloading the recommended model failed unexpectedly.",
            catalogSelection
                ? L"Couldn't download the selected model."
                : L"Couldn't download the recommended model.");
    }
}

IAsyncAction ExecuteDownloadRecommendedModelCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess)
{
    return ExecuteDownloadCatalogModelCommandAsync(
        std::move(context),
        std::move(operationAccess),
        {});
}

IAsyncAction ExecuteToggleModelResidencyCommandAsync(
    ShellGenerationAssetCommandContext context,
    ShellGenerationAssetOperationAccess operationAccess)
{
    apartment_context ui;
    auto onUiThread = true;
    std::exception_ptr unexpectedError;
    try
    {
        auto const generationAssetsUiState = context.generationAssetsUiState();
        auto const selectedModel = context.selectedModelDetails();
        if (!CanToggleSelectedModelResidency(generationAssetsUiState, selectedModel))
        {
            context.updateActionSummary(L"Select a validated model bundle before loading it.");
            co_return;
        }

        operationAccess.setBusy(ShellGenerationAssetBusyState::ModelResidency, true);
        context.raiseGenerationPropertyChanges();

        ShellModelResidencyExecutionResult result;

        onUiThread = false;
        co_await winrt::resume_background();
        result = context.executeModelResidencyTransition(
            context.generationAssetsUiState(),
            selectedModel,
            context.preferGpuEnabled());

        co_await ui;
        onUiThread = true;

        operationAccess.setBusy(ShellGenerationAssetBusyState::ModelResidency, false);
        context.refreshNativeModelResidencyState();
        context.raiseGenerationPropertyChanges();

        if (!result.errorSummary.empty())
        {
            context.updateActionSummary(hstring{result.errorSummary});
            co_return;
        }

        context.updateActionSummary(hstring{result.successSummary});
    }
    catch (...)
    {
        unexpectedError = std::current_exception();
    }

    if (unexpectedError != nullptr)
    {
        if (!onUiThread)
        {
            co_await ui;
        }
        operationAccess.setBusy(ShellGenerationAssetBusyState::ModelResidency, false);
        context.refreshNativeModelResidencyState();
        context.raiseGenerationPropertyChanges();
        context.reportUnexpectedAsyncFailure(
            unexpectedError,
            L"model.residency_async",
            L"Updating model residency failed unexpectedly.",
            L"Couldn't update model residency.");
    }
}
} // namespace Stereo2Spatial
