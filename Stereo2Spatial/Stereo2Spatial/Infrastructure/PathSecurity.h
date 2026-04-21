#pragma once

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace Stereo2Spatial
{
inline std::wstring NormalizePathToken(std::wstring_view value)
{
    std::wstring normalized(value);
    std::replace(normalized.begin(), normalized.end(), L'/', L'\\');
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
    return normalized;
}

inline bool PathTokensEqual(std::wstring_view left, std::wstring_view right)
{
    return NormalizePathToken(left) == NormalizePathToken(right);
}

inline bool PathTokenEndsWith(std::wstring_view value, std::wstring_view suffix)
{
    auto const normalizedValue = NormalizePathToken(value);
    auto const normalizedSuffix = NormalizePathToken(suffix);
    if (normalizedValue.size() < normalizedSuffix.size())
    {
        return false;
    }

    return normalizedValue.compare(
               normalizedValue.size() - normalizedSuffix.size(),
               normalizedSuffix.size(),
               normalizedSuffix) == 0;
}

inline std::wstring DisplayNameForPath(
    std::filesystem::path const& path,
    std::wstring_view fallback)
{
    auto displayName = path.filename().native();
    if (displayName.empty())
    {
        displayName = path.parent_path().filename().native();
    }

    if (displayName.empty())
    {
        displayName = std::wstring(fallback);
    }

    return displayName;
}

inline std::filesystem::path CanonicalizePathForComparison(std::filesystem::path const& path)
{
    if (path.empty())
    {
        return {};
    }

    std::error_code error;
    auto normalized = std::filesystem::weakly_canonical(path, error);
    if (error)
    {
        error.clear();
        normalized = std::filesystem::absolute(path, error);
    }
    if (error)
    {
        normalized = path;
    }

    return normalized.lexically_normal();
}

inline bool IsSameOrDescendantPath(
    std::filesystem::path const& candidate,
    std::filesystem::path const& ancestor)
{
    auto const normalizedCandidate = CanonicalizePathForComparison(candidate);
    auto const normalizedAncestor = CanonicalizePathForComparison(ancestor);

    auto candidatePart = normalizedCandidate.begin();
    auto const candidateEnd = normalizedCandidate.end();
    for (auto ancestorPart = normalizedAncestor.begin();
         ancestorPart != normalizedAncestor.end();
         ++ancestorPart, ++candidatePart)
    {
        if (candidatePart == candidateEnd ||
            NormalizePathToken(candidatePart->native()) != NormalizePathToken(ancestorPart->native()))
        {
            return false;
        }
    }

    return true;
}
} // namespace Stereo2Spatial
