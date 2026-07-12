#pragma once

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>

namespace Stereo2Spatial::Detail::HuggingFaceBundleInstall
{
struct ApprovedBundleExpectation
{
    std::wstring relativePath;
    std::wstring sha256;
    uint64_t sizeBytes = 0;
};

[[nodiscard]] std::string WideToUtf8(std::wstring_view value);
[[nodiscard]] std::wstring JsonStringValue(nlohmann::json const& document, char const* key);
[[nodiscard]] std::optional<nlohmann::json> TryLoadInstallManifestDocument(
    std::filesystem::path const& bundleRoot);
[[nodiscard]] std::wstring CurrentUtcTimestamp();
[[nodiscard]] std::string RepositoryTypeText(HuggingFaceRepositoryType repositoryType);
[[nodiscard]] std::wstring NormalizeSha256(std::wstring_view value);
[[nodiscard]] std::wstring NormalizeImmutableRevision(std::wstring_view value);
[[nodiscard]] std::filesystem::path RecommendedPolicyPath();
[[nodiscard]] std::filesystem::path ModelCatalogPath();
[[nodiscard]] std::wstring ComputeFileSha256(std::filesystem::path const& path);
[[nodiscard]] uint64_t CheckedAddByteCount(
    uint64_t currentTotal,
    uint64_t increment,
    char const* overflowMessage);
[[nodiscard]] std::unordered_map<std::wstring, ApprovedBundleExpectation> BuildApprovedBundleExpectationMap(
    ApprovedHuggingFaceBundlePolicy const& policy);
void ThrowIfUnexpectedManagedBundleFilesPresent(
    std::filesystem::path const& bundleRoot,
    std::unordered_map<std::wstring, ApprovedBundleExpectation> const& approvedExpectations);
[[nodiscard]] ApprovedHuggingFaceBundlePolicy LoadApprovedBundlePolicyFromFile(
    std::filesystem::path const& policyPath);
[[nodiscard]] ApprovedHuggingFaceModelCatalog LoadApprovedModelCatalogFromFile(
    std::filesystem::path const& catalogPath);
void WriteManifestAtomically(
    std::filesystem::path const& manifestPath,
    nlohmann::json const& manifest);
} // namespace Stereo2Spatial::Detail::HuggingFaceBundleInstall
