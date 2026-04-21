#include "pch.h"

#include "Shell/Generation/GenerationAssets.Internal.h"

#include "Diagnostics/DiagnosticsService.h"

using namespace ::Stereo2Spatial::Detail::ShellGenerationAssets;

namespace
{
namespace fs = std::filesystem;
}

namespace Stereo2Spatial
{
ShellManagedAssetStagingCleanupSummary CleanupAbandonedManagedAssetStagingRoots(
    fs::path const& managedModelsRoot,
    fs::path const& hrtfAssetsRoot)
{
    ShellManagedAssetStagingCleanupSummary summary;
    summary.removedDownloadRoots = CleanupAbandonedManagedModelDownloadRoots(managedModelsRoot);
    summary.removedStagingRoots = CleanupAbandonedManagedAssetImportStagingRoots(hrtfAssetsRoot);
    return summary;
}

ShellRecommendedModelDownloadResult DownloadRecommendedHuggingFaceBundle(
    fs::path const& modelsRoot,
    ApprovedHuggingFaceBundlePolicy const& recommendedPolicy,
    HuggingFaceDownloadProgressCallback const& progressCallback,
    HuggingFaceCancellationCallback const& cancellationCallback)
{
    std::error_code error;
    fs::create_directories(modelsRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to initialize the packaged models folder.");
    }

    auto const inspectedSnapshot = InspectHuggingFaceRepository(
        recommendedPolicy.repoId,
        recommendedPolicy.requestedRevision,
        {},
        cancellationCallback);
    auto const snapshot = BuildApprovedHuggingFaceDownloadSnapshot(
        inspectedSnapshot,
        recommendedPolicy);
    auto const resolvedRevision =
        snapshot.resolvedRevision.empty() ? snapshot.revision : snapshot.resolvedRevision;

    auto const folderName = MakeManagedModelFolderName(snapshot.repoId);
    auto const finalDestination = MakeUniqueDirectoryDestination(modelsRoot, fs::path(folderName));
    auto const tempDownloadRoot = PrepareManagedModelDownloadStagingRoot(
        modelsRoot,
        finalDestination.filename().native());

    try
    {
        DownloadHuggingFaceRepositorySnapshot(
            snapshot,
            tempDownloadRoot,
            {},
            progressCallback,
            cancellationCallback);

        PrepareDownloadedHuggingFaceBundleForInstall(
            snapshot,
            tempDownloadRoot,
            &recommendedPolicy);

        error.clear();
        fs::rename(tempDownloadRoot, finalDestination, error);
        if (error)
        {
            throw std::runtime_error("Failed to finalize the downloaded model bundle in packaged state.");
        }
    }
    catch (...)
    {
        std::error_code cleanupError;
        fs::remove_all(tempDownloadRoot, cleanupError);
        throw;
    }

    ShellRecommendedModelDownloadResult result;
    result.downloadedFolderPath = finalDestination.lexically_normal().native();
    result.repoId = snapshot.repoId;
    result.resolvedRevision = resolvedRevision;
    result.displayName = ::Stereo2Spatial::HuggingFaceRepositoryDisplayName(snapshot.repoId);
    if (result.displayName.empty())
    {
        result.displayName = finalDestination.filename().native();
    }
    return result;
}

ShellRecommendedModelDownloadExecutionResult ExecuteRecommendedModelDownload(
    fs::path const& modelsRoot,
    HuggingFaceDownloadProgressCallback const& progressCallback,
    HuggingFaceCancellationCallback const& cancellationCallback,
    std::function<ApprovedHuggingFaceBundlePolicy()> const& policyLoader,
    std::function<ShellRecommendedModelDownloadResult(
        fs::path const&,
        ApprovedHuggingFaceBundlePolicy const&,
        HuggingFaceDownloadProgressCallback const&,
        HuggingFaceCancellationCallback const&)> const& downloader)
{
    ShellRecommendedModelDownloadExecutionResult result;
    auto const loadPolicy = policyLoader
                                ? policyLoader
                                : []()
    {
        return GetRecommendedHuggingFaceBundlePolicy();
    };
    auto const downloadModel = downloader
                                   ? downloader
                                   : [](fs::path const& root,
                                        ApprovedHuggingFaceBundlePolicy const& policy,
                                        HuggingFaceDownloadProgressCallback const& callback,
                                        HuggingFaceCancellationCallback const& cancel)
    {
        return DownloadRecommendedHuggingFaceBundle(root, policy, callback, cancel);
    };

    ApprovedHuggingFaceBundlePolicy recommendedPolicy;
    try
    {
        recommendedPolicy = loadPolicy();
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"model.policy_load",
            L"Loading the recommended model policy failed before download.",
            error);
        result.errorSummary = L"Recommended model policy is unavailable.";
        return result;
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"model.policy_load",
            L"Loading the recommended model policy failed before download.");
        result.errorSummary = L"Recommended model policy is unavailable.";
        return result;
    }

    LogDiagnosticsInfo(
        L"model.download_requested",
        L"Recommended model download requested.",
        L"repo=" + recommendedPolicy.repoId +
            L"; revision=" + recommendedPolicy.requestedRevision);

    if (cancellationCallback && cancellationCallback())
    {
        result.errorSummary = L"Recommended model download cancelled.";
        return result;
    }

    (void)CleanupAbandonedManagedModelDownloadRoots(modelsRoot);

    if (auto const reusableModel = FindReusableRecommendedModelBundle(modelsRoot, recommendedPolicy))
    {
        result.downloadedFolderPath = reusableModel->downloadedFolderPath;
        result.repoId = reusableModel->repoId;
        result.resolvedRevision = reusableModel->resolvedRevision;
        result.displayName = reusableModel->displayName;
        result.reusedExistingInstall = true;
        LogDiagnosticsInfo(
            L"model.download_reused",
            L"Reused an existing validated recommended model install.",
            L"repo=" + result.repoId +
                L"; revision=" + result.resolvedRevision +
                L"; path=" + result.downloadedFolderPath);
        return result;
    }

    try
    {
        EnsureManagedModelDownloadDiskHeadroom(modelsRoot, recommendedPolicy);

        auto const downloadedModel = downloadModel(
            modelsRoot,
            recommendedPolicy,
            progressCallback,
            cancellationCallback);
        result.downloadedFolderPath = downloadedModel.downloadedFolderPath;
        result.repoId = downloadedModel.repoId;
        result.resolvedRevision = downloadedModel.resolvedRevision;
        result.displayName = downloadedModel.displayName;
        result.reusedExistingInstall = downloadedModel.reusedExistingInstall;
    }
    catch (HuggingFaceOperationCancelledException const& error)
    {
        LogDiagnosticsInfo(
            L"model.download_cancelled",
            L"Downloading the recommended model was cancelled.",
            L"repo=" + recommendedPolicy.repoId);
        (void)error;
        result.errorSummary = L"Recommended model download cancelled.";
        return result;
    }
    catch (std::exception const& error)
    {
        LogDiagnosticsException(
            L"model.download",
            L"Downloading the recommended model failed.",
            error);
        result.errorSummary = L"Failed to download model bundle: " + ToWideMessage(error);
        return result;
    }
    catch (...)
    {
        LogDiagnosticsUnknownException(
            L"model.download",
            L"Downloading the recommended model failed.");
        result.errorSummary = L"Failed to download model bundle from Hugging Face.";
        return result;
    }

    LogDiagnosticsInfo(
        L"model.downloaded",
        L"Recommended model download completed.",
        L"repo=" + result.repoId +
            L"; path=" + result.downloadedFolderPath);
    return result;
}
} // namespace Stereo2Spatial
