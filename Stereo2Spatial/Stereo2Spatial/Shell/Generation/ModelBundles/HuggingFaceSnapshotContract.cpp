#include "Shell/Generation/ModelBundles/HuggingFaceSnapshotContract.h"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"

#include <algorithm>
#include <cwctype>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_set>

namespace
{
std::wstring Trimmed(std::wstring_view value)
{
    auto const start = value.find_first_not_of(L" \t\r\n");
    if (start == std::wstring_view::npos)
    {
        return {};
    }

    auto const end = value.find_last_not_of(L" \t\r\n");
    return std::wstring(value.substr(start, end - start + 1));
}

bool IsLowerHexCharacter(wchar_t const character) noexcept
{
    return (character >= L'0' && character <= L'9') ||
           (character >= L'a' && character <= L'f');
}
} // namespace

namespace Stereo2Spatial
{
bool IsHuggingFaceImmutableRevision(std::wstring_view const revision)
{
    auto const trimmedRevision = Trimmed(revision);
    if (trimmedRevision.size() != 40)
    {
        return false;
    }

    return std::all_of(
        trimmedRevision.begin(),
        trimmedRevision.end(),
        [](wchar_t const character) noexcept
        {
            auto const lowered = static_cast<wchar_t>(std::towlower(character));
            return IsLowerHexCharacter(lowered);
        });
}

std::wstring ResolveHuggingFaceResolvedRevision(
    std::wstring_view const requestedRevision,
    std::wstring_view const inspectedResolvedRevision)
{
    auto normalizedRequestedRevision = Trimmed(requestedRevision);
    if (IsHuggingFaceImmutableRevision(normalizedRequestedRevision))
    {
        std::transform(
            normalizedRequestedRevision.begin(),
            normalizedRequestedRevision.end(),
            normalizedRequestedRevision.begin(),
            [](wchar_t const character) noexcept
            {
                return static_cast<wchar_t>(std::towlower(character));
            });
        return normalizedRequestedRevision;
    }

    auto normalizedResolvedRevision = Trimmed(inspectedResolvedRevision);
    if (!normalizedResolvedRevision.empty() &&
        IsHuggingFaceImmutableRevision(normalizedResolvedRevision))
    {
        std::transform(
            normalizedResolvedRevision.begin(),
            normalizedResolvedRevision.end(),
            normalizedResolvedRevision.begin(),
            [](wchar_t const character) noexcept
            {
                return static_cast<wchar_t>(std::towlower(character));
            });
    }

    return normalizedResolvedRevision.empty()
               ? normalizedRequestedRevision
               : normalizedResolvedRevision;
}

std::wstring NormalizeHuggingFaceRelativePathKey(std::wstring_view relativePath)
{
    auto const normalizedPath = NormalizeHuggingFaceRelativePath(relativePath);
    auto normalizedKey = normalizedPath.generic_wstring();
    std::transform(
        normalizedKey.begin(),
        normalizedKey.end(),
        normalizedKey.begin(),
        [](wchar_t character) noexcept
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
    return normalizedKey;
}

HuggingFaceRepositorySnapshot NormalizeHuggingFaceRepositorySnapshot(
    HuggingFaceRepositorySnapshot snapshot)
{
    snapshot.repoId = Trimmed(snapshot.repoId);
    if (snapshot.repoId.empty())
    {
        throw std::runtime_error("Hugging Face repo ID must not be empty.");
    }

    snapshot.revision = Trimmed(snapshot.revision);
    if (snapshot.revision.empty())
    {
        throw std::runtime_error("Hugging Face repository snapshot must define a requested revision.");
    }

    snapshot.resolvedRevision = Trimmed(snapshot.resolvedRevision);
    if (snapshot.resolvedRevision.empty())
    {
        snapshot.resolvedRevision = snapshot.revision;
    }

    if (snapshot.files.empty())
    {
        throw std::runtime_error("Hugging Face repository snapshot did not contain any files.");
    }

    if (snapshot.files.size() > std::numeric_limits<uint32_t>::max())
    {
        throw std::runtime_error("Hugging Face repository snapshot exceeded the supported file count.");
    }

    std::unordered_set<std::wstring> seenRelativePathKeys;
    seenRelativePathKeys.reserve(snapshot.files.size());

    std::vector<HuggingFaceRepositorySnapshotFile> normalizedFiles;
    normalizedFiles.reserve(snapshot.files.size());
    for (auto const& file : snapshot.files)
    {
        auto const normalizedPath = NormalizeHuggingFaceRelativePath(file.relativePath);
        auto const normalizedText = normalizedPath.generic_wstring();
        auto const normalizedKey = NormalizeHuggingFaceRelativePathKey(normalizedText);
        if (!seenRelativePathKeys.insert(normalizedKey).second)
        {
            throw std::runtime_error(
                "Hugging Face repository snapshot contained duplicate or colliding file paths.");
        }

        normalizedFiles.push_back({
            normalizedText,
            file.sizeBytes,
        });
    }

    std::sort(
        normalizedFiles.begin(),
        normalizedFiles.end(),
        [](HuggingFaceRepositorySnapshotFile const& left, HuggingFaceRepositorySnapshotFile const& right)
        {
            return left.relativePath < right.relativePath;
        });
    snapshot.files = std::move(normalizedFiles);
    return snapshot;
}
} // namespace Stereo2Spatial
