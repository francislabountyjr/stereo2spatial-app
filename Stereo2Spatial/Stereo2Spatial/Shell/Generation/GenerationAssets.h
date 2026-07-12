#pragma once

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
inline constexpr std::wstring_view kValidatedModelBundleStatus = L"Validated";

struct ShellSelectedModelDetails
{
    std::wstring title;
    std::wstring status;
    std::wstring pathText;
    std::wstring contractSummary;
    std::wstring capabilitySummary;
    bool directBinaural = false;
};

struct ShellGenerationAssetsUiState
{
    std::wstring selectedModelPath;
    std::wstring loadedRuntimeModelPath;
    bool importLibraryRootInFlight = false;
    bool importModelInFlight = false;
    bool importHrtfInFlight = false;
    bool downloadRecommendedModelInFlight = false;
    bool rescanLibraryInFlight = false;
    bool modelResidencyOperationInFlight = false;
    bool libraryQueueWorkerInFlight = false;
};

struct ShellLocalModelImportResult
{
    std::wstring selectedModelPath;
    std::wstring displayName;
};

struct ShellImportedHrtfResult
{
    std::wstring importedHrtfPath;
    std::wstring displayName;
    bool copiedIntoManagedRoot = false;
};

struct ShellDefaultHrtfSelectionResult
{
    bool changed = false;
    std::wstring selectedHrtfPath;
};

struct ShellRecommendedModelDownloadResult
{
    std::wstring downloadedFolderPath;
    std::wstring repoId;
    std::wstring resolvedRevision;
    std::wstring displayName;
    bool reusedExistingInstall = false;
};

struct ShellLocalModelImportExecutionResult
{
    std::wstring selectedModelPath;
    std::wstring displayName;
    std::wstring errorSummary;
};

struct ShellImportedHrtfExecutionResult
{
    std::wstring importedHrtfPath;
    std::wstring displayName;
    std::wstring errorSummary;
};

struct ShellRecommendedModelDownloadExecutionResult
{
    std::wstring downloadedFolderPath;
    std::wstring repoId;
    std::wstring resolvedRevision;
    std::wstring displayName;
    std::wstring errorSummary;
    bool reusedExistingInstall = false;
};

struct ShellManagedAssetStagingCleanupSummary
{
    uint32_t removedDownloadRoots = 0;
    uint32_t removedStagingRoots = 0;
};

struct ShellModelResidencyExecutionResult
{
    std::wstring successSummary;
    std::wstring errorSummary;
};

[[nodiscard]] bool IsValidatedModelBundleStatus(std::wstring_view status) noexcept;
[[nodiscard]] std::wstring BuildSelectedModelSummary(
    ShellGenerationAssetsUiState const& state,
    std::optional<ShellSelectedModelDetails> const& selectedModel);
[[nodiscard]] bool IsStageOperationInFlight(ShellGenerationAssetsUiState const& state) noexcept;
[[nodiscard]] bool CanDownloadRecommendedModel(ShellGenerationAssetsUiState const& state) noexcept;
[[nodiscard]] bool CanToggleSelectedModelResidency(
    ShellGenerationAssetsUiState const& state,
    std::optional<ShellSelectedModelDetails> const& selectedModel);
[[nodiscard]] std::wstring BuildModelResidencyButtonLabel(
    ShellGenerationAssetsUiState const& state);
[[nodiscard]] std::filesystem::path BundledHrtfAssetRoot(
    std::filesystem::path const& installedRoot);
[[nodiscard]] bool IsValidHrtfAssetRoot(
    std::filesystem::path const& assetRoot);
[[nodiscard]] std::wstring BuildSelectedHrtfSummary(std::wstring_view selectedHrtfPath);
[[nodiscard]] std::wstring FormatHuggingFaceDownloadProgress(
    HuggingFaceDownloadProgress const& progress);
[[nodiscard]] ShellManagedAssetStagingCleanupSummary CleanupAbandonedManagedAssetStagingRoots(
    std::filesystem::path const& managedModelsRoot,
    std::filesystem::path const& hrtfAssetsRoot);
[[nodiscard]] ShellDefaultHrtfSelectionResult EnsureBundledDefaultHrtfSelection(
    std::wstring_view currentSelectedHrtfPath,
    std::filesystem::path const& installedRoot,
    std::function<void(std::wstring_view)> const& persistSelection = {});
[[nodiscard]] ShellDefaultHrtfSelectionResult EnsureBundledDefaultHrtfSelection(
    std::wstring_view currentSelectedHrtfPath,
    std::function<void(std::wstring_view)> const& persistSelection = {});
[[nodiscard]] ShellLocalModelImportResult ImportLocalModelBundle(
    std::filesystem::path const& sourceFolder);
[[nodiscard]] ShellImportedHrtfResult ImportHrtfFolder(
    std::filesystem::path const& sourceFolder,
    std::filesystem::path const& targetRoot);
[[nodiscard]] ShellRecommendedModelDownloadResult DownloadRecommendedHuggingFaceBundle(
    std::filesystem::path const& modelsRoot,
    ApprovedHuggingFaceBundlePolicy const& recommendedPolicy,
    HuggingFaceDownloadProgressCallback const& progressCallback = {},
    HuggingFaceCancellationCallback const& cancellationCallback = {});
[[nodiscard]] ShellLocalModelImportExecutionResult ExecuteLocalModelImport(
    std::filesystem::path const& sourceFolder);
[[nodiscard]] ShellImportedHrtfExecutionResult ExecuteHrtfImport(
    std::filesystem::path const& sourceFolder,
    std::filesystem::path const& targetRoot);
[[nodiscard]] ShellRecommendedModelDownloadExecutionResult ExecuteRecommendedModelDownload(
    std::filesystem::path const& modelsRoot,
    HuggingFaceDownloadProgressCallback const& progressCallback = {},
    HuggingFaceCancellationCallback const& cancellationCallback = {},
    std::function<ApprovedHuggingFaceBundlePolicy()> const& policyLoader = {},
    std::function<ShellRecommendedModelDownloadResult(
        std::filesystem::path const&,
        ApprovedHuggingFaceBundlePolicy const&,
        HuggingFaceDownloadProgressCallback const&,
        HuggingFaceCancellationCallback const&)> const& downloader = {},
    bool recommendedPolicy = true);
[[nodiscard]] ShellRecommendedModelDownloadExecutionResult ExecuteCatalogModelDownload(
    std::filesystem::path const& modelsRoot,
    std::wstring_view modelId,
    HuggingFaceDownloadProgressCallback const& progressCallback = {},
    HuggingFaceCancellationCallback const& cancellationCallback = {},
    std::function<ApprovedHuggingFaceModelCatalog()> const& catalogLoader = {},
    std::function<ShellRecommendedModelDownloadResult(
        std::filesystem::path const&,
        ApprovedHuggingFaceBundlePolicy const&,
        HuggingFaceDownloadProgressCallback const&,
        HuggingFaceCancellationCallback const&)> const& downloader = {});
[[nodiscard]] ShellModelResidencyExecutionResult ExecuteModelResidencyTransition(
    ShellGenerationAssetsUiState const& state,
    std::optional<ShellSelectedModelDetails> const& selectedModel,
    bool preferGpuEnabled,
    std::function<void(std::filesystem::path const&, std::string const&)> const& loadExecutor,
    std::function<void()> const& unloadExecutor);
} // namespace Stereo2Spatial
