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

struct HuggingFaceBundleInstallManifestMetadata
{
    std::wstring provider;
    std::wstring repoId;
    std::wstring resolvedRevision;
    std::wstring displayName;
};

std::filesystem::path NormalizeHuggingFaceRelativePath(std::wstring_view relativePath);
std::filesystem::path HuggingFaceBundleInstallManifestPath(std::filesystem::path const& bundleRoot);
std::wstring HuggingFaceRepositoryDisplayName(std::wstring_view repoId);
std::optional<HuggingFaceBundleInstallManifestMetadata> TryLoadHuggingFaceBundleInstallManifestMetadata(
    std::filesystem::path const& bundleRoot);
std::optional<std::wstring> TryLoadHuggingFaceBundleRequiredFileIdentity(
    std::filesystem::path const& bundleRoot);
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
