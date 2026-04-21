#pragma once

#include "Shell/Generation/GenerationAssets.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace Stereo2Spatial::Detail::ShellGenerationAssets
{
inline constexpr std::wstring_view kBundledHrtfFolderName = L"hrir_l2702_714";
inline constexpr std::wstring_view kHrtfMetadataFileName = L"metadata.json";
inline constexpr std::wstring_view kHrtfBankFileName = L"hrtf_bank.safetensors";
inline constexpr uintmax_t kMaxImportedHrtfMetadataBytes = 1024 * 1024;
inline constexpr uintmax_t kMaxImportedHrtfBankBytes = 512ull * 1024ull * 1024ull;
inline constexpr uint64_t kMiB = 1024ull * 1024ull;
inline constexpr uint64_t kManagedModelDownloadFilesystemHeadroomBytes = 256ull * kMiB;
inline constexpr std::wstring_view kManagedDownloadFolderSuffix = L".download";

[[nodiscard]] std::wstring ToWideMessage(std::exception const& error);
[[nodiscard]] std::wstring ToWideMessage(std::error_code const& error);
[[nodiscard]] std::wstring NormalizePathToken(std::wstring_view value);
[[nodiscard]] bool PathTokensEqual(std::wstring_view left, std::wstring_view right);
[[nodiscard]] bool PathTokenEndsWith(std::wstring_view value, std::wstring_view suffix);
[[nodiscard]] uint64_t SaturatingAdd(uint64_t left, uint64_t right) noexcept;
[[nodiscard]] uint64_t SumApprovedBundleBytes(ApprovedHuggingFaceBundlePolicy const& policy) noexcept;
[[nodiscard]] uint64_t LargestApprovedBundleFileBytes(ApprovedHuggingFaceBundlePolicy const& policy) noexcept;
[[nodiscard]] uint64_t EstimateRequiredManagedDownloadBytes(
    ApprovedHuggingFaceBundlePolicy const& policy) noexcept;
[[nodiscard]] uint64_t RoundUpToMiB(uint64_t bytes) noexcept;
[[nodiscard]] std::optional<uint64_t> TryQueryAvailableDiskBytes(
    std::filesystem::path const& targetPath);
[[nodiscard]] bool IsManagedDownloadStagingName(std::wstring_view candidateName);
[[nodiscard]] uint32_t CleanupAbandonedManagedModelDownloadRoots(
    std::filesystem::path const& modelsRoot);
[[nodiscard]] uint32_t CleanupAbandonedManagedAssetImportStagingRoots(
    std::filesystem::path const& assetRoot);
void EnsureManagedModelDownloadDiskHeadroom(
    std::filesystem::path const& modelsRoot,
    ApprovedHuggingFaceBundlePolicy const& recommendedPolicy);
[[nodiscard]] bool IsSelectedModelLoaded(
    ShellGenerationAssetsUiState const& state,
    ShellSelectedModelDetails const& selectedModel);
[[nodiscard]] bool IsWithinRoot(
    std::filesystem::path const& candidate,
    std::filesystem::path const& root);
[[nodiscard]] std::wstring MakeSafeFolderToken(std::wstring_view value);
[[nodiscard]] std::wstring MakeManagedModelFolderName(std::wstring_view repoId);
[[nodiscard]] std::filesystem::path MakeUniqueDirectoryDestination(
    std::filesystem::path const& root,
    std::filesystem::path const& originalName);
[[nodiscard]] std::filesystem::path PrepareManagedModelDownloadStagingRoot(
    std::filesystem::path const& modelsRoot,
    std::wstring_view finalFolderName);
[[nodiscard]] std::filesystem::path MakeUniqueStagingDirectoryDestination(
    std::filesystem::path const& root,
    std::filesystem::path const& finalDestination);
[[nodiscard]] std::wstring DisplayNameForPath(
    std::filesystem::path const& path,
    std::wstring_view fallback);
void ThrowIfPathIsNotDirectory(
    std::filesystem::path const& path,
    char const* errorMessage);
[[nodiscard]] std::optional<ShellRecommendedModelDownloadResult> FindReusableRecommendedModelBundle(
    std::filesystem::path const& modelsRoot,
    ApprovedHuggingFaceBundlePolicy const& recommendedPolicy);
[[nodiscard]] std::string GenerationDevicePreference(bool preferGpu);
void ThrowIfImportableHrtfFileInvalid(
    std::filesystem::path const& path,
    uintmax_t maxBytes,
    char const* description);
void ValidateImportableHrtfFolder(std::filesystem::path const& assetRoot);
} // namespace Stereo2Spatial::Detail::ShellGenerationAssets
