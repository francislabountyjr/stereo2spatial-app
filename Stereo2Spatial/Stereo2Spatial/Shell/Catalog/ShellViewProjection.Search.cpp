#include "Shell/Catalog/ShellViewProjection.h"

#include <algorithm>
#include <cwctype>

namespace Stereo2Spatial
{
std::wstring NormalizeShellSearchText(std::wstring_view value)
{
    std::wstring normalized(value);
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

std::wstring BuildShellSearchIndex(std::initializer_list<std::wstring_view> const fields)
{
    size_t totalLength = 0;
    size_t fieldCount = 0;
    for (auto const field : fields)
    {
        if (field.empty())
        {
            continue;
        }

        totalLength += field.size();
        if (fieldCount > 0)
        {
            ++totalLength;
        }

        ++fieldCount;
    }

    std::wstring combined;
    combined.reserve(totalLength);
    for (auto const field : fields)
    {
        if (field.empty())
        {
            continue;
        }

        if (!combined.empty())
        {
            combined.push_back(L'\n');
        }

        combined.append(field);
    }

    return NormalizeShellSearchText(combined);
}

bool ContainsShellSearchText(std::wstring_view haystack, std::wstring_view needle)
{
    if (needle.empty())
    {
        return true;
    }

    auto const normalizedHaystack = NormalizeShellSearchText(haystack);
    return normalizedHaystack.find(needle) != std::wstring::npos;
}

bool MatchesShellSearchIndex(
    std::wstring_view const searchIndex,
    std::wstring_view const normalizedNeedle)
{
    return normalizedNeedle.empty() ||
           searchIndex.find(normalizedNeedle) != std::wstring::npos;
}
} // namespace Stereo2Spatial
