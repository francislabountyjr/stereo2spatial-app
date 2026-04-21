#pragma once

#include <filesystem>
#include <string>

namespace Stereo2Spatial
{
inline constexpr std::wstring_view kManagedVerifiedInstallModelIdentityKind =
    L"managed_verified_install";
inline constexpr std::wstring_view kLocalUnverifiedSnapshotModelIdentityKind =
    L"local_unverified_snapshot";

struct ModelBundleValidationResult
{
    bool isValid = false;
    std::wstring status;
    std::wstring summary;
    std::wstring canonicalBundlePath;
};

struct ModelBundleIdentity
{
    std::wstring canonicalBundlePath;
    std::wstring provenanceKind;
    std::wstring provenanceValue;
};

ModelBundleValidationResult ValidateModelBundle(std::filesystem::path const& bundleRoot);
ModelBundleIdentity ResolveModelBundleIdentityForQueueing(std::filesystem::path const& bundleRoot);
ModelBundleIdentity CaptureModelBundleIdentity(std::filesystem::path const& bundleRoot);
bool ModelBundleIdentityMatches(
    ModelBundleIdentity const& left,
    ModelBundleIdentity const& right) noexcept;
void ThrowIfModelBundleInvalid(std::filesystem::path const& bundleRoot);
} // namespace Stereo2Spatial
