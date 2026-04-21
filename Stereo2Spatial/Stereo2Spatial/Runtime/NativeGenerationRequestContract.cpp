#include "NativeGenerationRequestContract.h"
#include "Infrastructure/PathSecurity.h"

#include <filesystem>
#include <stdexcept>
#include <string>

namespace
{
namespace fs = std::filesystem;
constexpr std::wstring_view kManagedOutputFolderName = L".stereo2spatial";

fs::path CanonicalExistingPath(fs::path const& path, char const* description)
{
    if (path.empty())
    {
        throw std::runtime_error(std::string(description) + " path must not be empty.");
    }
    if (!fs::exists(path))
    {
        throw std::runtime_error(std::string(description) + " path does not exist: " + path.string());
    }

    return fs::weakly_canonical(path);
}

fs::path CanonicalExistingDirectory(fs::path const& path, char const* description)
{
    auto const canonicalPath = CanonicalExistingPath(path, description);
    if (!fs::is_directory(canonicalPath))
    {
        throw std::runtime_error(std::string(description) + " path must resolve to a directory.");
    }

    return canonicalPath;
}

fs::path CanonicalExistingFile(fs::path const& path, char const* description)
{
    auto const canonicalPath = CanonicalExistingPath(path, description);
    if (!fs::is_regular_file(canonicalPath))
    {
        throw std::runtime_error(std::string(description) + " path must resolve to a file.");
    }

    return canonicalPath;
}

fs::path CanonicalManagedOutputRoot(fs::path const& path)
{
    auto const canonicalPath = ::Stereo2Spatial::CanonicalizePathForComparison(path);
    if (canonicalPath.empty())
    {
        throw std::runtime_error("Output root must not be empty.");
    }
    if (!canonicalPath.is_absolute())
    {
        throw std::runtime_error("Output root must resolve to an absolute path.");
    }

    return canonicalPath;
}

bool PathFilenameMatches(
    fs::path const& path,
    std::wstring_view const expectedName)
{
    return !path.empty() &&
           ::Stereo2Spatial::NormalizePathToken(path.native()) ==
               ::Stereo2Spatial::NormalizePathToken(expectedName);
}
} // namespace

namespace Stereo2Spatial
{
ResolvedNativeGenerationRequestPaths ResolveNativeGenerationRequestPaths(
    NativeGenerationRequest const& request)
{
    ResolvedNativeGenerationRequestPaths resolved;
    resolved.canonicalBundlePath =
        CanonicalExistingDirectory(request.bundlePath, "Bundle");
    resolved.canonicalInputAudioPath =
        CanonicalExistingFile(request.inputAudioPath, "Input audio");
    resolved.canonicalOutputRoot = CanonicalManagedOutputRoot(request.outputRoot);

    std::error_code error;
    auto const outputRootExists = fs::exists(resolved.canonicalOutputRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to inspect output root path: " + resolved.canonicalOutputRoot.string());
    }
    if (outputRootExists && !fs::is_directory(resolved.canonicalOutputRoot, error))
    {
        throw std::runtime_error("Output root must resolve to a directory path.");
    }
    if (error)
    {
        throw std::runtime_error("Failed to inspect output root directory state: " + resolved.canonicalOutputRoot.string());
    }

    auto const sidecarRoot = resolved.canonicalOutputRoot.parent_path();
    if (!PathFilenameMatches(sidecarRoot.filename(), kManagedOutputFolderName) ||
        resolved.canonicalOutputRoot.filename().empty())
    {
        throw std::runtime_error(
            "Output root must resolve under the managed '.stereo2spatial' sidecar directory.");
    }

    auto const libraryRoot = sidecarRoot.parent_path();
    if (libraryRoot.empty())
    {
        throw std::runtime_error(
            "Output root must resolve under a library root before the '.stereo2spatial' sidecar directory.");
    }

    if (::Stereo2Spatial::IsSameOrDescendantPath(
            resolved.canonicalOutputRoot,
            resolved.canonicalBundlePath))
    {
        throw std::runtime_error("Output root must be outside the installed model bundle directory.");
    }

    if (!::Stereo2Spatial::IsSameOrDescendantPath(
            resolved.canonicalInputAudioPath,
            libraryRoot))
    {
        throw std::runtime_error(
            "Input audio must remain inside the library root that owns the managed output root.");
    }

    if (!request.existingSpatialArtifactPath.empty())
    {
        resolved.canonicalExistingSpatialArtifactPath =
            CanonicalExistingFile(request.existingSpatialArtifactPath, "Existing spatial artifact");
        if (::Stereo2Spatial::IsSameOrDescendantPath(
                resolved.canonicalExistingSpatialArtifactPath,
                resolved.canonicalBundlePath))
        {
            throw std::runtime_error("Existing spatial artifact must be outside the installed model bundle directory.");
        }
        if (!::Stereo2Spatial::IsSameOrDescendantPath(
                resolved.canonicalExistingSpatialArtifactPath,
                resolved.canonicalOutputRoot))
        {
            throw std::runtime_error(
                "Existing spatial artifact must remain inside the managed output root.");
        }
    }

    return resolved;
}
} // namespace Stereo2Spatial
