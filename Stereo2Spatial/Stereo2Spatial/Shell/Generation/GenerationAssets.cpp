#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Generation/GenerationAssets.Internal.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"
#include "Infrastructure/PathSecurity.h"
#include "Infrastructure/TextUtilities.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>

#include <winrt/base.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Storage.h>

namespace Stereo2Spatial::Detail::ShellGenerationAssets
{
namespace fs = std::filesystem;

std::wstring NormalizePathToken(std::wstring_view value)
{
    return ::Stereo2Spatial::NormalizePathToken(value);
}

bool PathTokensEqual(std::wstring_view left, std::wstring_view right)
{
    return ::Stereo2Spatial::PathTokensEqual(left, right);
}

bool PathTokenEndsWith(std::wstring_view value, std::wstring_view suffix)
{
    return ::Stereo2Spatial::PathTokenEndsWith(value, suffix);
}

uint64_t SaturatingAdd(uint64_t left, uint64_t right) noexcept
{
    constexpr auto maxValue = std::numeric_limits<uint64_t>::max();
    if (maxValue - left < right)
    {
        return maxValue;
    }

    return left + right;
}

uint64_t SumApprovedBundleBytes(Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& policy) noexcept
{
    uint64_t totalBytes = 0;
    for (auto const& file : policy.files)
    {
        totalBytes = SaturatingAdd(totalBytes, file.sizeBytes);
    }

    return totalBytes;
}

uint64_t LargestApprovedBundleFileBytes(Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& policy) noexcept
{
    uint64_t largestBytes = 0;
    for (auto const& file : policy.files)
    {
        largestBytes = std::max(largestBytes, file.sizeBytes);
    }

    return largestBytes;
}

uint64_t EstimateRequiredManagedDownloadBytes(
    Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& policy) noexcept
{
    auto const payloadBytes = SumApprovedBundleBytes(policy);
    auto const inFlightFileBytes = LargestApprovedBundleFileBytes(policy);
    return SaturatingAdd(
        SaturatingAdd(payloadBytes, inFlightFileBytes),
        kManagedModelDownloadFilesystemHeadroomBytes);
}

uint64_t RoundUpToMiB(uint64_t bytes) noexcept
{
    if (bytes == 0)
    {
        return 0;
    }

    return (bytes + kMiB - 1) / kMiB;
}

std::optional<uint64_t> TryQueryAvailableDiskBytes(fs::path const& targetPath)
{
    std::error_code error;
    auto queryPath = targetPath;
    while (!queryPath.empty())
    {
        if (fs::exists(queryPath, error))
        {
            break;
        }

        if (error)
        {
            error.clear();
        }
        queryPath = queryPath.parent_path();
    }

    if (queryPath.empty())
    {
        queryPath = targetPath.root_path();
    }
    if (queryPath.empty())
    {
        queryPath = fs::current_path(error);
    }

    auto const spaceInfo = fs::space(queryPath, error);
    if (error)
    {
        return std::nullopt;
    }

    return spaceInfo.available;
}

bool IsManagedDownloadStagingName(std::wstring_view const candidateName)
{
    auto const normalizedName = NormalizePathToken(candidateName);
    auto const normalizedSuffix = NormalizePathToken(kManagedDownloadFolderSuffix);
    if (PathTokenEndsWith(normalizedName, normalizedSuffix))
    {
        return true;
    }

    auto const extensionOffset = normalizedName.rfind(L'.');
    if (extensionOffset == std::wstring::npos ||
        extensionOffset <= normalizedSuffix.size())
    {
        return false;
    }

    if (normalizedName.compare(
            extensionOffset - normalizedSuffix.size(),
            normalizedSuffix.size(),
            normalizedSuffix) != 0)
    {
        return false;
    }

    auto const separatorOffset = extensionOffset - normalizedSuffix.size();
    if (separatorOffset == 0 || normalizedName[separatorOffset - 1] == L'.')
    {
        return false;
    }

    auto const ordinalSuffix = normalizedName.substr(extensionOffset + 1);
    if (ordinalSuffix.empty())
    {
        return false;
    }

    for (wchar_t const character : ordinalSuffix)
    {
        if (std::iswdigit(character) == 0)
        {
            return false;
        }
    }

    return true;
}

uint32_t CleanupAbandonedManagedModelDownloadRoots(fs::path const& modelsRoot)
{
    std::error_code error;
    if (!fs::exists(modelsRoot, error) || error || !fs::is_directory(modelsRoot, error))
    {
        return 0;
    }

    auto iterator = fs::directory_iterator(
        modelsRoot,
        fs::directory_options::skip_permission_denied,
        error);
    if (error)
    {
        ::Stereo2Spatial::LogDiagnosticsWarning(
            L"model.download_cleanup_scan_failed",
            L"Failed to inspect managed model download staging entries.",
            L"models_root=" + modelsRoot.native() + L"; error=" + ToWideMessage(error));
        return 0;
    }

    uint32_t removedCount = 0;
    for (auto const end = fs::directory_iterator(); iterator != end; iterator.increment(error))
    {
        if (error)
        {
            ::Stereo2Spatial::LogDiagnosticsWarning(
                L"model.download_cleanup_scan_failed",
                L"Failed while inspecting managed model download staging entries.",
                L"models_root=" + modelsRoot.native() + L"; error=" + ToWideMessage(error));
            break;
        }

        auto const candidateRoot = iterator->path();
        auto const status = iterator->symlink_status(error);
        if (error)
        {
            error.clear();
            continue;
        }
        if (fs::is_symlink(status))
        {
            continue;
        }

        if (!IsManagedDownloadStagingName(candidateRoot.filename().native()))
        {
            continue;
        }

        std::error_code removeError;
        fs::remove_all(candidateRoot, removeError);
        if (removeError)
        {
            ::Stereo2Spatial::LogDiagnosticsWarning(
                L"model.download_cleanup_failed",
                L"Failed to remove an abandoned managed model download staging entry.",
                L"path=" + candidateRoot.native() + L"; error=" + ToWideMessage(removeError));
            continue;
        }

        ++removedCount;
    }

    if (removedCount > 0)
    {
        ::Stereo2Spatial::LogDiagnosticsInfo(
            L"model.download_cleanup",
            L"Removed abandoned managed model download staging entries.",
            L"models_root=" + modelsRoot.native() +
                L"; removed_count=" + std::to_wstring(removedCount));
    }

    return removedCount;
}

uint32_t CleanupAbandonedManagedAssetImportStagingRoots(fs::path const& assetRoot)
{
    std::error_code error;
    if (!fs::exists(assetRoot, error) || error || !fs::is_directory(assetRoot, error))
    {
        return 0;
    }

    auto iterator = fs::directory_iterator(
        assetRoot,
        fs::directory_options::skip_permission_denied,
        error);
    if (error)
    {
        ::Stereo2Spatial::LogDiagnosticsWarning(
            L"asset.staging_cleanup_scan_failed",
            L"Failed to inspect managed asset staging folders.",
            L"asset_root=" + assetRoot.native() + L"; error=" + ToWideMessage(error));
        return 0;
    }

    uint32_t removedCount = 0;
    for (auto const end = fs::directory_iterator(); iterator != end; iterator.increment(error))
    {
        if (error)
        {
            ::Stereo2Spatial::LogDiagnosticsWarning(
                L"asset.staging_cleanup_scan_failed",
                L"Failed while inspecting managed asset staging folders.",
                L"asset_root=" + assetRoot.native() + L"; error=" + ToWideMessage(error));
            break;
        }

        auto const candidateRoot = iterator->path();
        auto const status = iterator->symlink_status(error);
        if (error)
        {
            error.clear();
            continue;
        }
        if (!fs::is_directory(status) || fs::is_symlink(status))
        {
            continue;
        }

        if (!PathTokenEndsWith(candidateRoot.filename().native(), L".staging"))
        {
            continue;
        }

        std::error_code removeError;
        fs::remove_all(candidateRoot, removeError);
        if (removeError)
        {
            ::Stereo2Spatial::LogDiagnosticsWarning(
                L"asset.staging_cleanup_failed",
                L"Failed to remove an abandoned managed asset staging folder.",
                L"path=" + candidateRoot.native() + L"; error=" + ToWideMessage(removeError));
            continue;
        }

        ++removedCount;
    }

    if (removedCount > 0)
    {
        ::Stereo2Spatial::LogDiagnosticsInfo(
            L"asset.staging_cleanup",
            L"Removed abandoned managed asset staging folders.",
            L"asset_root=" + assetRoot.native() +
                L"; removed_count=" + std::to_wstring(removedCount));
    }

    return removedCount;
}

void EnsureManagedModelDownloadDiskHeadroom(
    fs::path const& modelsRoot,
    Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& recommendedPolicy)
{
    auto const availableBytes = TryQueryAvailableDiskBytes(modelsRoot);
    if (!availableBytes.has_value())
    {
        ::Stereo2Spatial::LogDiagnosticsWarning(
            L"model.download_space_probe_failed",
            L"Couldn't determine available disk space before downloading the recommended model.");
        return;
    }

    auto const requiredBytes = EstimateRequiredManagedDownloadBytes(recommendedPolicy);
    if (*availableBytes >= requiredBytes)
    {
        return;
    }

    throw std::runtime_error(
        "Insufficient disk space for the recommended model download. Required free space: " +
        std::to_string(RoundUpToMiB(requiredBytes)) +
        " MiB. Available: " +
        std::to_string(RoundUpToMiB(*availableBytes)) +
        " MiB.");
}

bool IsSelectedModelLoaded(
    Stereo2Spatial::ShellGenerationAssetsUiState const& state,
    Stereo2Spatial::ShellSelectedModelDetails const& selectedModel)
{
    return !selectedModel.pathText.empty() &&
           !state.loadedRuntimeModelPath.empty() &&
           PathTokensEqual(selectedModel.pathText, state.loadedRuntimeModelPath);
}

bool IsWithinRoot(fs::path const& candidate, fs::path const& root)
{
    return ::Stereo2Spatial::IsSameOrDescendantPath(candidate, root);
}

std::wstring MakeSafeFolderToken(std::wstring_view value)
{
    std::wstring safe;
    safe.reserve(value.size());

    for (wchar_t character : value)
    {
        if (std::iswalnum(character) != 0 || character == L'-' || character == L'_')
        {
            safe.push_back(character);
        }
        else
        {
            safe.push_back(L'_');
        }
    }

    while (!safe.empty() && safe.back() == L'_')
    {
        safe.pop_back();
    }

    return safe.empty() ? L"managed-model" : safe;
}

std::wstring MakeManagedModelFolderName(std::wstring_view repoId)
{
    auto const displayName = ::Stereo2Spatial::HuggingFaceRepositoryDisplayName(repoId);
    return MakeSafeFolderToken(displayName.empty() ? repoId : displayName);
}

fs::path MakeUniqueDirectoryDestination(fs::path const& root, fs::path const& originalName)
{
    auto folderName = originalName.filename().native();
    if (folderName.empty())
    {
        folderName = L"model-bundle";
    }

    fs::path destination = root / folderName;
    if (!fs::exists(destination))
    {
        return destination;
    }

    for (int suffix = 2; suffix < 1000; ++suffix)
    {
        fs::path candidate = root / (folderName + L" (" + std::to_wstring(suffix) + L")");
        if (!fs::exists(candidate))
        {
            return candidate;
        }
    }

    throw std::runtime_error("Unable to allocate a unique destination folder.");
}

fs::path PrepareManagedModelDownloadStagingRoot(
    fs::path const& modelsRoot,
    std::wstring_view const finalFolderName)
{
    auto baseName = std::wstring(finalFolderName);
    if (baseName.empty())
    {
        baseName = L"managed-model";
    }

    auto const stagingBaseName = baseName + std::wstring(kManagedDownloadFolderSuffix);
    for (int suffix = 1; suffix < 1000; ++suffix)
    {
        auto candidateName = stagingBaseName;
        if (suffix > 1)
        {
            candidateName += L"." + std::to_wstring(suffix);
        }

        auto const candidate = modelsRoot / candidateName;
        std::error_code statusError;
        auto const status = fs::symlink_status(candidate, statusError);
        if (!statusError)
        {
            if (!fs::exists(status))
            {
                return candidate;
            }

            std::error_code removeError;
            fs::remove_all(candidate, removeError);
            if (!removeError)
            {
                return candidate;
            }

            ::Stereo2Spatial::LogDiagnosticsWarning(
                L"model.download_cleanup_failed",
                L"Failed to clear a managed model download staging entry; trying a new staging path.",
                L"path=" + candidate.native() + L"; error=" + ToWideMessage(removeError));
            continue;
        }

        if (statusError == std::errc::no_such_file_or_directory)
        {
            return candidate;
        }

        ::Stereo2Spatial::LogDiagnosticsWarning(
            L"model.download_cleanup_scan_failed",
            L"Failed to inspect a managed model download staging entry; trying a new staging path.",
            L"path=" + candidate.native() + L"; error=" + ToWideMessage(statusError));
    }

    throw std::runtime_error("Unable to allocate a managed model download staging folder.");
}

fs::path MakeUniqueStagingDirectoryDestination(fs::path const& root, fs::path const& finalDestination)
{
    auto folderName = finalDestination.filename().native();
    if (folderName.empty())
    {
        folderName = L"managed-asset";
    }

    for (int suffix = 1; suffix < 1000; ++suffix)
    {
        auto candidateName = folderName + L".staging";
        if (suffix > 1)
        {
            candidateName += L"." + std::to_wstring(suffix);
        }

        fs::path candidate = root / candidateName;
        if (!fs::exists(candidate))
        {
            return candidate;
        }
    }

    throw std::runtime_error("Unable to allocate a staging folder for the imported asset.");
}

std::wstring DisplayNameForPath(fs::path const& path, std::wstring_view fallback)
{
    return ::Stereo2Spatial::DisplayNameForPath(path, fallback);
}

void ThrowIfPathIsNotDirectory(fs::path const& path, char const* errorMessage)
{
    std::error_code error;
    if (!fs::exists(path, error) || error || !fs::is_directory(path, error))
    {
        throw std::runtime_error(errorMessage);
    }
}

std::wstring ToWideMessage(std::exception const& error)
{
    return ::Stereo2Spatial::ToWideMessage(error);
}

std::wstring ToWideMessage(std::error_code const& error)
{
    return ::Stereo2Spatial::ToWideMessage(error);
}

std::optional<Stereo2Spatial::ShellRecommendedModelDownloadResult> FindReusableRecommendedModelBundle(
    fs::path const& modelsRoot,
    Stereo2Spatial::ApprovedHuggingFaceBundlePolicy const& recommendedPolicy)
{
    std::error_code error;
    if (!fs::exists(modelsRoot, error) || error || !fs::is_directory(modelsRoot, error))
    {
        return std::nullopt;
    }

    auto const expectedRevision = recommendedPolicy.resolvedRevision.empty()
                                      ? recommendedPolicy.requestedRevision
                                      : recommendedPolicy.resolvedRevision;
    auto iterator = fs::directory_iterator(
        modelsRoot,
        fs::directory_options::skip_permission_denied,
        error);
    if (error)
    {
        ::Stereo2Spatial::LogDiagnosticsWarning(
            L"model.download_reuse_scan_failed",
            L"Failed to inspect managed model installs for a reusable recommended bundle.",
            L"models_root=" + modelsRoot.native() + L"; error=" + ToWideMessage(error));
        return std::nullopt;
    }

    for (auto const end = fs::directory_iterator(); iterator != end; iterator.increment(error))
    {
        if (error)
        {
            ::Stereo2Spatial::LogDiagnosticsWarning(
                L"model.download_reuse_scan_failed",
                L"Failed while inspecting managed model installs for a reusable recommended bundle.",
                L"models_root=" + modelsRoot.native() + L"; error=" + ToWideMessage(error));
            break;
        }

        auto const candidateRoot = iterator->path();
        auto const status = iterator->symlink_status(error);
        if (error)
        {
            error.clear();
            continue;
        }
        if (!fs::is_directory(status) || fs::is_symlink(status))
        {
            continue;
        }

        try
        {
            auto const manifest =
                ::Stereo2Spatial::TryLoadHuggingFaceBundleInstallManifestMetadata(candidateRoot);
            if (!manifest ||
                !PathTokensEqual(manifest->provider, L"huggingface") ||
                !PathTokensEqual(manifest->repoId, recommendedPolicy.repoId) ||
                !PathTokensEqual(manifest->resolvedRevision, expectedRevision))
            {
                continue;
            }

            ::Stereo2Spatial::ThrowIfApprovedHuggingFaceBundleInstallInvalid(
                candidateRoot,
                recommendedPolicy);

            Stereo2Spatial::ShellRecommendedModelDownloadResult result;
            result.downloadedFolderPath = candidateRoot.lexically_normal().native();
            result.repoId = manifest->repoId.empty() ? recommendedPolicy.repoId : manifest->repoId;
            result.resolvedRevision = manifest->resolvedRevision.empty()
                                          ? expectedRevision
                                          : manifest->resolvedRevision;
            result.displayName =
                manifest->displayName.empty()
                    ? ::Stereo2Spatial::HuggingFaceRepositoryDisplayName(result.repoId)
                    : manifest->displayName;
            if (result.displayName.empty())
            {
                result.displayName = DisplayNameForPath(candidateRoot, L"managed-model");
            }
            result.reusedExistingInstall = true;
            return result;
        }
        catch (std::exception const& manifestError)
        {
            ::Stereo2Spatial::LogDiagnosticsException(
                L"model.download_reuse_manifest_invalid",
                L"Skipping a managed model install because it no longer satisfies the approved recommended-model contract.",
                manifestError);
        }
    }

    return std::nullopt;
}

std::string GenerationDevicePreference(bool preferGpu)
{
    return preferGpu ? std::string("auto") : std::string("cpu");
}

void ThrowIfImportableHrtfFileInvalid(
    fs::path const& path,
    uintmax_t maxBytes,
    char const* description)
{
    std::error_code error;
    auto const status = fs::symlink_status(path, error);
    if (error || !fs::exists(status) || fs::is_symlink(status) || !fs::is_regular_file(status))
    {
        throw std::runtime_error(std::string("The selected HRTF folder contains an invalid ") + description + " asset.");
    }

    auto const fileSize = fs::file_size(path, error);
    if (error || fileSize == 0 || fileSize > maxBytes)
    {
        throw std::runtime_error(std::string("The selected HRTF folder contains an unsupported ") + description + " asset size.");
    }
}

void ValidateImportableHrtfFolder(fs::path const& assetRoot)
{
    std::error_code error;
    if (!fs::exists(assetRoot / fs::path{kHrtfMetadataFileName}, error) ||
        error ||
        !fs::exists(assetRoot / fs::path{kHrtfBankFileName}, error) ||
        error)
    {
        throw std::runtime_error("The selected HRTF folder is missing required assets.");
    }

    ThrowIfImportableHrtfFileInvalid(
        assetRoot / fs::path{kHrtfMetadataFileName},
        kMaxImportedHrtfMetadataBytes,
        "metadata");
    ThrowIfImportableHrtfFileInvalid(
        assetRoot / fs::path{kHrtfBankFileName},
        kMaxImportedHrtfBankBytes,
        "HRTF bank");
}
} // namespace Stereo2Spatial::Detail::ShellGenerationAssets
