#pragma once

#include <filesystem>
#include <functional>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
enum class HuggingFaceRepositoryType
{
    Model,
    Dataset,
};

struct HuggingFaceRepositorySnapshotFile
{
    std::wstring relativePath;
    uint64_t sizeBytes = 0;
};

struct HuggingFaceRepositorySnapshot
{
    HuggingFaceRepositoryType repositoryType = HuggingFaceRepositoryType::Model;
    std::wstring repoId;
    std::wstring revision;
    std::wstring resolvedRevision;
    std::vector<HuggingFaceRepositorySnapshotFile> files;
};

struct HuggingFaceDownloadProgress
{
    std::wstring headline;
    std::wstring detail;
    uint32_t completedFileCount = 0;
    uint32_t totalFileCount = 0;
};

using HuggingFaceDownloadProgressCallback =
    std::function<void(HuggingFaceDownloadProgress const&)>;
using HuggingFaceCancellationCallback =
    std::function<bool()>;

class HuggingFaceOperationCancelledException : public std::runtime_error
{
  public:
    using std::runtime_error::runtime_error;
};

namespace Detail
{
struct HuggingFacePartialDownloadPlan
{
    std::filesystem::path temporaryPath;
    uint64_t resumeOffset = 0;
};

[[nodiscard]] std::wstring BuildHuggingFaceUserAgent(
    std::wstring_view packageVersion,
    std::wstring_view packageChannel);
[[nodiscard]] HuggingFacePartialDownloadPlan PrepareHuggingFacePartialDownloadPlan(
    std::filesystem::path const& destinationPath,
    uint64_t expectedSize);
} // namespace Detail

HuggingFaceRepositorySnapshot InspectHuggingFaceRepository(
    std::wstring_view repoId,
    std::wstring_view revision,
    std::wstring_view accessToken = {},
    HuggingFaceCancellationCallback const& cancellationCallback = {});

void DownloadHuggingFaceRepositorySnapshot(
    HuggingFaceRepositorySnapshot const& snapshot,
    std::filesystem::path const& destinationRoot,
    std::wstring_view accessToken = {},
    HuggingFaceDownloadProgressCallback const& progressCallback = {},
    HuggingFaceCancellationCallback const& cancellationCallback = {});
} // namespace Stereo2Spatial
