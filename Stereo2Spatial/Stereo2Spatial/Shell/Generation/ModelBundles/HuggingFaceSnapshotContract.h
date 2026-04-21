#pragma once

#include "Shell/Generation/ModelBundles/HuggingFaceHubClient.h"

#include <string>
#include <string_view>

namespace Stereo2Spatial
{
bool IsHuggingFaceImmutableRevision(std::wstring_view revision);
std::wstring ResolveHuggingFaceResolvedRevision(
    std::wstring_view requestedRevision,
    std::wstring_view inspectedResolvedRevision);
std::wstring NormalizeHuggingFaceRelativePathKey(std::wstring_view relativePath);

HuggingFaceRepositorySnapshot NormalizeHuggingFaceRepositorySnapshot(
    HuggingFaceRepositorySnapshot snapshot);
} // namespace Stereo2Spatial
