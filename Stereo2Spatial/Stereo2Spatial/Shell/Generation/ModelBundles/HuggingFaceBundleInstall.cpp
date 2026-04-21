#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.Internal.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace
{
namespace fs = std::filesystem;

constexpr std::wstring_view kInstallManifestFileName = L"bundle-install-manifest.json";
constexpr std::wstring_view kRequiredBundleIdentityPaths[] = {
    L"config.json",
    L"model.safetensors",
    L"vae/ear_vae_v2.json",
    L"vae/ear_vae_v2_48k.pyt",
};
} // namespace

namespace Stereo2Spatial
{
ApprovedHuggingFaceBundlePolicy const& GetRecommendedHuggingFaceBundlePolicy()
{
    static const ApprovedHuggingFaceBundlePolicy kPolicy =
        Detail::HuggingFaceBundleInstall::LoadApprovedBundlePolicyFromFile(
            Detail::HuggingFaceBundleInstall::RecommendedPolicyPath());
    return kPolicy;
}

fs::path NormalizeHuggingFaceRelativePath(std::wstring_view relativePath)
{
    auto const candidate = fs::path(relativePath);
    if (relativePath.empty() ||
        candidate.empty() ||
        candidate.is_absolute() ||
        candidate.has_root_name() ||
        candidate.has_root_directory())
    {
        throw std::runtime_error("Hugging Face repository contained an invalid absolute file path.");
    }

    auto normalized = candidate.lexically_normal();
    if (normalized.empty() || normalized == L"." || normalized.has_root_name() || normalized.has_root_directory())
    {
        throw std::runtime_error("Hugging Face repository contained an invalid relative file path.");
    }

    for (auto const& part : normalized)
    {
        if (part == L".." || part.empty())
        {
            throw std::runtime_error("Hugging Face repository contained a path traversal entry.");
        }
    }

    return normalized;
}

fs::path HuggingFaceBundleInstallManifestPath(fs::path const& bundleRoot)
{
    return bundleRoot / fs::path(kInstallManifestFileName);
}

std::wstring HuggingFaceRepositoryDisplayName(std::wstring_view repoId)
{
    auto const first = repoId.find_first_not_of(L" \t\r\n");
    if (first == std::wstring_view::npos)
    {
        return {};
    }

    auto const last = repoId.find_last_not_of(L" \t\r\n");
    auto const trimmed = repoId.substr(first, last - first + 1);
    auto const separator = trimmed.find_last_of(L"/\\");
    auto const displayName =
        separator == std::wstring_view::npos
            ? trimmed
            : trimmed.substr(separator + 1);
    return std::wstring(displayName);
}

std::optional<HuggingFaceBundleInstallManifestMetadata> TryLoadHuggingFaceBundleInstallManifestMetadata(
    fs::path const& bundleRoot)
{
    auto const document = Detail::HuggingFaceBundleInstall::TryLoadInstallManifestDocument(bundleRoot);
    if (!document.has_value())
    {
        return std::nullopt;
    }

    return HuggingFaceBundleInstallManifestMetadata{
        .provider = Detail::HuggingFaceBundleInstall::JsonStringValue(*document, "provider"),
        .repoId = Detail::HuggingFaceBundleInstall::JsonStringValue(*document, "repo_id"),
        .resolvedRevision = Detail::HuggingFaceBundleInstall::JsonStringValue(*document, "resolved_revision"),
        .displayName = Detail::HuggingFaceBundleInstall::JsonStringValue(*document, "display_name"),
    };
}

std::optional<std::wstring> TryLoadHuggingFaceBundleRequiredFileIdentity(
    fs::path const& bundleRoot)
{
    try
    {
        auto const document = Detail::HuggingFaceBundleInstall::TryLoadInstallManifestDocument(bundleRoot);
        if (!document.has_value())
        {
            return std::nullopt;
        }

        auto const filesIt = document->find("files");
        if (filesIt == document->end() || !filesIt->is_array())
        {
            return std::nullopt;
        }

        std::unordered_map<std::wstring, std::wstring> digestsByRelativePath;
        digestsByRelativePath.reserve(filesIt->size());
        for (auto const& file : *filesIt)
        {
            if (!file.is_object())
            {
                return std::nullopt;
            }

            auto const relativePathValue =
                Detail::HuggingFaceBundleInstall::JsonStringValue(file, "relative_path");
            auto const sha256Value =
                Detail::HuggingFaceBundleInstall::JsonStringValue(file, "sha256");
            if (relativePathValue.empty() || sha256Value.empty())
            {
                return std::nullopt;
            }

            auto const normalizedRelativePath =
                NormalizeHuggingFaceRelativePath(relativePathValue).generic_wstring();
            auto const relativePathKey =
                NormalizeHuggingFaceRelativePathKey(normalizedRelativePath);
            digestsByRelativePath[relativePathKey] =
                Detail::HuggingFaceBundleInstall::NormalizeSha256(sha256Value);
        }

        std::wstring identity;
        for (auto const requiredPathView : kRequiredBundleIdentityPaths)
        {
            auto const normalizedRelativePath =
                NormalizeHuggingFaceRelativePath(requiredPathView).generic_wstring();
            auto const requiredKey =
                NormalizeHuggingFaceRelativePathKey(normalizedRelativePath);
            auto const digestIt = digestsByRelativePath.find(requiredKey);
            if (digestIt == digestsByRelativePath.end())
            {
                return std::nullopt;
            }

            if (!identity.empty())
            {
                identity += L";";
            }

            identity += normalizedRelativePath;
            identity += L"=";
            identity += digestIt->second;
        }

        return identity;
    }
    catch (...)
    {
        return std::nullopt;
    }
}

HuggingFaceRepositorySnapshot BuildApprovedHuggingFaceDownloadSnapshot(
    HuggingFaceRepositorySnapshot const& snapshot,
    ApprovedHuggingFaceBundlePolicy const& approvedPolicy)
{
    auto normalizedSnapshot = NormalizeHuggingFaceRepositorySnapshot(snapshot);
    auto const resolvedRevision =
        normalizedSnapshot.resolvedRevision.empty()
            ? normalizedSnapshot.revision
            : normalizedSnapshot.resolvedRevision;

    if (normalizedSnapshot.repoId != approvedPolicy.repoId)
    {
        throw std::runtime_error("Recommended model repository did not match the approved repository.");
    }
    if (!approvedPolicy.requestedRevision.empty() &&
        normalizedSnapshot.revision != approvedPolicy.requestedRevision)
    {
        throw std::runtime_error("Recommended model repository did not match the approved requested revision.");
    }
    if (resolvedRevision != approvedPolicy.resolvedRevision)
    {
        throw std::runtime_error("Recommended model repository did not match the approved immutable revision.");
    }

    auto const approvedExpectations =
        Detail::HuggingFaceBundleInstall::BuildApprovedBundleExpectationMap(approvedPolicy);
    std::unordered_map<std::wstring, HuggingFaceRepositorySnapshotFile> snapshotFilesByKey;
    snapshotFilesByKey.reserve(normalizedSnapshot.files.size());
    uint64_t approvedTotalSizeBytes = 0;
    for (auto const& approvedFile : approvedPolicy.files)
    {
        approvedTotalSizeBytes = Detail::HuggingFaceBundleInstall::CheckedAddByteCount(
            approvedTotalSizeBytes,
            approvedFile.sizeBytes,
            "Approved recommended model manifest exceeded the supported total size.");
    }

    uint64_t snapshotTotalSizeBytes = 0;
    for (auto const& file : normalizedSnapshot.files)
    {
        auto const relativePath = NormalizeHuggingFaceRelativePath(file.relativePath).generic_wstring();
        auto const relativePathKey = NormalizeHuggingFaceRelativePathKey(relativePath);
        auto const expectation = approvedExpectations.find(relativePathKey);
        if (expectation == approvedExpectations.end())
        {
            throw std::runtime_error(
                "Recommended model repository contained an unexpected file outside the approved manifest.");
        }

        if (file.sizeBytes != expectation->second.sizeBytes)
        {
            throw std::runtime_error(
                "Recommended model repository file size did not match the approved manifest.");
        }

        snapshotTotalSizeBytes = Detail::HuggingFaceBundleInstall::CheckedAddByteCount(
            snapshotTotalSizeBytes,
            file.sizeBytes,
            "Recommended model repository exceeded the supported total size.");
        if (!snapshotFilesByKey.emplace(
                                   relativePathKey,
                                   HuggingFaceRepositorySnapshotFile{
                                       relativePath,
                                       file.sizeBytes,
                                   })
                 .second)
        {
            throw std::runtime_error("Recommended model repository contained duplicate file entries.");
        }
    }

    if (snapshotFilesByKey.size() != approvedExpectations.size())
    {
        throw std::runtime_error("Recommended model repository did not match the approved file manifest.");
    }
    if (snapshotTotalSizeBytes != approvedTotalSizeBytes)
    {
        throw std::runtime_error("Recommended model repository total size did not match the approved manifest.");
    }

    normalizedSnapshot.files.clear();
    normalizedSnapshot.files.reserve(approvedPolicy.files.size());
    for (auto const& approvedFile : approvedPolicy.files)
    {
        auto const relativePath =
            NormalizeHuggingFaceRelativePath(approvedFile.relativePath).generic_wstring();
        auto const relativePathKey = NormalizeHuggingFaceRelativePathKey(relativePath);
        if (snapshotFilesByKey.find(relativePathKey) == snapshotFilesByKey.end())
        {
            throw std::runtime_error("Recommended model repository did not match the approved file manifest.");
        }

        normalizedSnapshot.files.push_back({
            relativePath,
            approvedFile.sizeBytes,
        });
    }

    return normalizedSnapshot;
}

void PrepareDownloadedHuggingFaceBundleForInstall(
    HuggingFaceRepositorySnapshot const& snapshot,
    fs::path const& stagedRoot,
    ApprovedHuggingFaceBundlePolicy const* approvedPolicy)
{
    auto const normalizedSnapshot =
        NormalizeHuggingFaceRepositorySnapshot(snapshot);

    std::error_code error;
    if (!fs::exists(stagedRoot, error) || error || !fs::is_directory(stagedRoot, error))
    {
        throw std::runtime_error("Downloaded model staging folder is unavailable.");
    }

    auto const resolvedRevision =
        normalizedSnapshot.resolvedRevision.empty()
            ? normalizedSnapshot.revision
            : normalizedSnapshot.resolvedRevision;

    std::unordered_map<std::wstring, Detail::HuggingFaceBundleInstall::ApprovedBundleExpectation> approvedExpectations;
    if (approvedPolicy != nullptr)
    {
        if (normalizedSnapshot.repoId != approvedPolicy->repoId)
        {
            throw std::runtime_error("Downloaded model bundle did not match the approved repository.");
        }
        if (!approvedPolicy->requestedRevision.empty() &&
            normalizedSnapshot.revision != approvedPolicy->requestedRevision)
        {
            throw std::runtime_error("Downloaded model bundle did not match the approved requested revision.");
        }
        if (resolvedRevision != approvedPolicy->resolvedRevision)
        {
            throw std::runtime_error("Downloaded model bundle did not match the approved immutable revision.");
        }

        approvedExpectations =
            Detail::HuggingFaceBundleInstall::BuildApprovedBundleExpectationMap(*approvedPolicy);
        if (normalizedSnapshot.files.size() != approvedExpectations.size())
        {
            throw std::runtime_error("Downloaded model bundle did not match the approved file manifest.");
        }
    }

    nlohmann::json manifestFiles = nlohmann::json::array();
    size_t verifiedFileCount = 0;
    for (auto const& file : normalizedSnapshot.files)
    {
        auto const relativePath = NormalizeHuggingFaceRelativePath(file.relativePath);
        auto const absolutePath = stagedRoot / relativePath;

        error.clear();
        if (!fs::exists(absolutePath, error) || error || !fs::is_regular_file(absolutePath, error))
        {
            throw std::runtime_error(
                "Downloaded model bundle is missing expected file: " +
                Detail::HuggingFaceBundleInstall::WideToUtf8(relativePath.generic_wstring()));
        }

        auto const relativePathText = relativePath.generic_wstring();
        auto const actualSize = static_cast<uint64_t>(fs::file_size(absolutePath, error));
        if (error)
        {
            throw std::runtime_error(
                "Downloaded model bundle is missing readable file metadata: " +
                Detail::HuggingFaceBundleInstall::WideToUtf8(relativePathText));
        }
        if (actualSize != file.sizeBytes)
        {
            throw std::runtime_error(
                "Downloaded model bundle file size did not match the inspected repository metadata: " +
                Detail::HuggingFaceBundleInstall::WideToUtf8(relativePathText));
        }

        auto const actualSha256 =
            Detail::HuggingFaceBundleInstall::ComputeFileSha256(absolutePath);
        if (approvedPolicy != nullptr)
        {
            auto const relativePathKey =
                NormalizeHuggingFaceRelativePathKey(relativePathText);
            auto const expectation = approvedExpectations.find(relativePathKey);
            if (expectation == approvedExpectations.end())
            {
                throw std::runtime_error(
                    "Downloaded model bundle contained an unexpected file: " +
                    Detail::HuggingFaceBundleInstall::WideToUtf8(relativePathText));
            }
            if (actualSize != expectation->second.sizeBytes)
            {
                throw std::runtime_error(
                    "Downloaded model bundle file size did not match the approved manifest: " +
                    Detail::HuggingFaceBundleInstall::WideToUtf8(relativePathText));
            }
            if (actualSha256 != expectation->second.sha256)
            {
                throw std::runtime_error(
                    "Downloaded model bundle digest did not match the approved manifest: " +
                    Detail::HuggingFaceBundleInstall::WideToUtf8(relativePathText));
            }

            approvedExpectations.erase(expectation);
            ++verifiedFileCount;
        }

        manifestFiles.push_back({
            {"relative_path", Detail::HuggingFaceBundleInstall::WideToUtf8(relativePathText)},
            {"size_bytes", actualSize},
            {"sha256", Detail::HuggingFaceBundleInstall::WideToUtf8(actualSha256)},
        });
    }

    if (approvedPolicy != nullptr && !approvedExpectations.empty())
    {
        throw std::runtime_error("Downloaded model bundle did not match the approved file manifest.");
    }

    auto const validation = ValidateModelBundle(stagedRoot);
    if (!validation.isValid)
    {
        throw std::runtime_error(
            "Downloaded model bundle failed validation: " +
            Detail::HuggingFaceBundleInstall::WideToUtf8(validation.summary));
    }

    nlohmann::json manifest = {
        {"provider", "huggingface"},
        {"repository_type", Detail::HuggingFaceBundleInstall::RepositoryTypeText(normalizedSnapshot.repositoryType)},
        {"repo_id", Detail::HuggingFaceBundleInstall::WideToUtf8(normalizedSnapshot.repoId)},
        {"display_name", Detail::HuggingFaceBundleInstall::WideToUtf8(HuggingFaceRepositoryDisplayName(normalizedSnapshot.repoId))},
        {"requested_revision", Detail::HuggingFaceBundleInstall::WideToUtf8(normalizedSnapshot.revision)},
        {"resolved_revision", Detail::HuggingFaceBundleInstall::WideToUtf8(resolvedRevision)},
        {"prepared_at_utc", Detail::HuggingFaceBundleInstall::WideToUtf8(Detail::HuggingFaceBundleInstall::CurrentUtcTimestamp())},
        {"integrity_mode", approvedPolicy == nullptr ? "recorded_sha256" : "approved_sha256_allowlist"},
        {"integrity_verified", approvedPolicy != nullptr},
        {"file_count", normalizedSnapshot.files.size()},
        {"verified_file_count", verifiedFileCount},
        {"files", std::move(manifestFiles)},
    };
    if (approvedPolicy != nullptr)
    {
        manifest["approved_policy_revision"] =
            Detail::HuggingFaceBundleInstall::WideToUtf8(approvedPolicy->resolvedRevision);
    }

    Detail::HuggingFaceBundleInstall::WriteManifestAtomically(
        HuggingFaceBundleInstallManifestPath(stagedRoot),
        manifest);
}

void ThrowIfApprovedHuggingFaceBundleInstallInvalid(
    fs::path const& bundleRoot,
    ApprovedHuggingFaceBundlePolicy const& approvedPolicy)
{
    std::error_code error;
    if (!fs::exists(bundleRoot, error) || error || !fs::is_directory(bundleRoot, error))
    {
        throw std::runtime_error("Managed model bundle folder is unavailable.");
    }

    auto const approvedExpectations =
        Detail::HuggingFaceBundleInstall::BuildApprovedBundleExpectationMap(approvedPolicy);
    Detail::HuggingFaceBundleInstall::ThrowIfUnexpectedManagedBundleFilesPresent(
        bundleRoot,
        approvedExpectations);

    for (auto const& approvedFile : approvedPolicy.files)
    {
        auto const relativePath =
            NormalizeHuggingFaceRelativePath(approvedFile.relativePath);
        auto const absolutePath = bundleRoot / relativePath;

        error.clear();
        auto const status = fs::symlink_status(absolutePath, error);
        if (error || !fs::exists(status) || fs::is_symlink(status) || !fs::is_regular_file(status))
        {
            throw std::runtime_error(
                "Managed model bundle is missing an approved file: " +
                Detail::HuggingFaceBundleInstall::WideToUtf8(relativePath.generic_wstring()));
        }

        auto const actualSize = static_cast<uint64_t>(fs::file_size(absolutePath, error));
        if (error)
        {
            throw std::runtime_error(
                "Failed to read managed model bundle file size: " +
                Detail::HuggingFaceBundleInstall::WideToUtf8(relativePath.generic_wstring()));
        }
        if (actualSize != approvedFile.sizeBytes)
        {
            throw std::runtime_error(
                "Managed model bundle file size did not match the approved manifest: " +
                Detail::HuggingFaceBundleInstall::WideToUtf8(relativePath.generic_wstring()));
        }

        auto const actualSha256 =
            Detail::HuggingFaceBundleInstall::ComputeFileSha256(absolutePath);
        if (actualSha256 != Detail::HuggingFaceBundleInstall::NormalizeSha256(approvedFile.sha256))
        {
            throw std::runtime_error(
                "Managed model bundle digest did not match the approved manifest: " +
                Detail::HuggingFaceBundleInstall::WideToUtf8(relativePath.generic_wstring()));
        }
    }

    auto const validation = ValidateModelBundle(bundleRoot);
    if (!validation.isValid)
    {
        throw std::runtime_error(
            "Managed model bundle failed validation: " +
            Detail::HuggingFaceBundleInstall::WideToUtf8(validation.summary));
    }
}
} // namespace Stereo2Spatial
