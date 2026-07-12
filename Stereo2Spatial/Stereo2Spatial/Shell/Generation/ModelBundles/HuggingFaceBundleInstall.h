#pragma once

#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.h"
#include "Shell/Generation/ModelBundles/HuggingFaceSnapshotContract.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
struct ApprovedHuggingFaceBundleFile
{
    std::wstring relativePath;
    std::wstring sha256;
    uint64_t sizeBytes = 0;
};

struct ApprovedHuggingFaceBundlePolicy
{
    std::wstring repoId;
    std::wstring requestedRevision;
    std::wstring resolvedRevision;
    std::vector<ApprovedHuggingFaceBundleFile> files;
};

struct ApprovedHuggingFaceModelCatalogEntry
{
    std::wstring modelId;
    std::wstring displayName;
    std::wstring architecture;
    std::wstring outputKind;
    bool available = false;
    ApprovedHuggingFaceBundlePolicy bundlePolicy;
};

struct ApprovedHuggingFaceModelCatalog
{
    std::wstring recommendedModelId;
    std::vector<ApprovedHuggingFaceModelCatalogEntry> models;
};

struct HuggingFaceBundleInstallManifestMetadata
{
    std::wstring provider;
    std::wstring repoId;
    std::wstring resolvedRevision;
    std::wstring displayName;
};

std::filesystem::path NormalizeHuggingFaceRelativePath(std::wstring_view relativePath);
std::wstring NormalizeHuggingFaceRepositoryId(std::wstring_view repositoryIdOrUrl);
std::filesystem::path HuggingFaceBundleInstallManifestPath(std::filesystem::path const& bundleRoot);
std::wstring HuggingFaceRepositoryDisplayName(std::wstring_view repoId);
std::optional<HuggingFaceBundleInstallManifestMetadata> TryLoadHuggingFaceBundleInstallManifestMetadata(
    std::filesystem::path const& bundleRoot);
std::optional<std::wstring> TryLoadHuggingFaceBundleRequiredFileIdentity(
    std::filesystem::path const& bundleRoot);
ApprovedHuggingFaceModelCatalog LoadApprovedHuggingFaceModelCatalog(
    std::filesystem::path const& catalogPath);
ApprovedHuggingFaceModelCatalog const& GetApprovedHuggingFaceModelCatalog();
ApprovedHuggingFaceModelCatalogEntry const* FindApprovedHuggingFaceModelCatalogEntry(
    ApprovedHuggingFaceModelCatalog const& catalog,
    std::wstring_view modelId);
ApprovedHuggingFaceModelCatalogEntry const& SelectAvailableHuggingFaceModelCatalogEntry(
    ApprovedHuggingFaceModelCatalog const& catalog,
    std::wstring_view modelId);
ApprovedHuggingFaceBundlePolicy const& GetRecommendedHuggingFaceBundlePolicy();
HuggingFaceRepositorySnapshot BuildApprovedHuggingFaceDownloadSnapshot(
    HuggingFaceRepositorySnapshot const& snapshot,
    ApprovedHuggingFaceBundlePolicy const& approvedPolicy);

void PrepareDownloadedHuggingFaceBundleForInstall(
    HuggingFaceRepositorySnapshot const& snapshot,
    std::filesystem::path const& stagedRoot,
    ApprovedHuggingFaceBundlePolicy const* approvedPolicy = nullptr);
void ThrowIfApprovedHuggingFaceBundleInstallInvalid(
    std::filesystem::path const& bundleRoot,
    ApprovedHuggingFaceBundlePolicy const& approvedPolicy);
} // namespace Stereo2Spatial
