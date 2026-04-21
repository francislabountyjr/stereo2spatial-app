#include "pch.h"

#include "Shell/Generation/ModelBundles/HuggingFaceBundleInstall.h"
#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.h"

#include "Shell/Generation/ModelBundles/HuggingFaceSnapshotContract.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cwctype>
#include <stdexcept>
#include <string>

#include <winrt/base.h>

namespace
{
std::wstring Trimmed(std::wstring_view value)
{
    auto start = value.find_first_not_of(L" \t\r\n");
    if (start == std::wstring_view::npos)
    {
        return {};
    }

    auto end = value.find_last_not_of(L" \t\r\n");
    return std::wstring(value.substr(start, end - start + 1));
}

std::wstring NormalizeUserAgentToken(
    std::wstring_view value,
    std::wstring_view fallback)
{
    auto normalized = Trimmed(value);
    if (normalized.empty())
    {
        normalized = std::wstring(fallback);
    }

    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t character)
        {
            auto const isAlphaNumeric =
                (character >= L'A' && character <= L'Z') ||
                (character >= L'a' && character <= L'z') ||
                (character >= L'0' && character <= L'9');
            auto const isAllowedPunctuation =
                character == L'.' ||
                character == L'-' ||
                character == L'_';
            return isAlphaNumeric || isAllowedPunctuation ? character : L'-';
        });
    return normalized;
}

std::wstring ToWide(std::string_view value)
{
    return std::wstring(winrt::to_hstring(value));
}

uint64_t ReadRepositoryFileSize(
    nlohmann::json const& sibling,
    std::wstring_view relativePath)
{
    auto const sizeIt = sibling.find("size");
    if (sizeIt == sibling.end())
    {
        throw std::runtime_error(
            "Hugging Face repository response did not include size metadata for file: " +
            winrt::to_string(winrt::hstring(relativePath)));
    }

    if (sizeIt->is_number_unsigned())
    {
        return sizeIt->get<uint64_t>();
    }

    if (sizeIt->is_number_integer())
    {
        auto const signedSize = sizeIt->get<int64_t>();
        if (signedSize < 0)
        {
            throw std::runtime_error(
                "Hugging Face repository response contained a negative file size: " +
                winrt::to_string(winrt::hstring(relativePath)));
        }

        return static_cast<uint64_t>(signedSize);
    }

    throw std::runtime_error(
        "Hugging Face repository response contained invalid size metadata for file: " +
        winrt::to_string(winrt::hstring(relativePath)));
}
} // namespace

namespace Stereo2Spatial
{
std::wstring Detail::BuildHuggingFaceUserAgent(
    std::wstring_view packageVersion,
    std::wstring_view packageChannel)
{
    auto const normalizedVersion = NormalizeUserAgentToken(packageVersion, L"unknown");
    auto normalizedChannel = NormalizeUserAgentToken(packageChannel, L"unknown");
    std::transform(
        normalizedChannel.begin(),
        normalizedChannel.end(),
        normalizedChannel.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(std::towlower(character));
        });

    return L"Stereo2Spatial/" + normalizedVersion +
           L" Stereo2SpatialChannel/" + normalizedChannel;
}

std::vector<HuggingFaceRepositorySnapshotFile> ParseHuggingFaceRepositoryTreeEntries(
    nlohmann::json const& payload)
{
    if (!payload.is_array())
    {
        throw std::runtime_error("Hugging Face repository tree response was not a JSON array.");
    }

    std::vector<HuggingFaceRepositorySnapshotFile> files;
    files.reserve(payload.size());
    for (auto const& entry : payload)
    {
        if (!entry.is_object())
        {
            continue;
        }

        auto const typeIt = entry.find("type");
        auto const entryType =
            typeIt != entry.end() && typeIt->is_string()
                ? typeIt->get<std::string>()
                : std::string{};
        if (entryType == "directory")
        {
            continue;
        }
        if (!entryType.empty() && entryType != "file")
        {
            continue;
        }

        auto const pathIt = entry.find("path");
        if (pathIt == entry.end() || !pathIt->is_string())
        {
            continue;
        }

        auto const relativePath = ToWide(pathIt->get<std::string>());
        if (relativePath.empty())
        {
            continue;
        }

        auto const normalizedPath = NormalizeHuggingFaceRelativePath(relativePath);
        files.push_back({
            normalizedPath.generic_wstring(),
            ReadRepositoryFileSize(entry, normalizedPath.generic_wstring()),
        });
    }

    return files;
}
} // namespace Stereo2Spatial
