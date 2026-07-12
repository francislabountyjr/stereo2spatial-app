#pragma once

#include "Backend/Model/SpatialDiTConfig.h"

#include <filesystem>
#include <optional>
#include <string>

namespace Stereo2Spatial
{
inline constexpr std::wstring_view kManagedVerifiedInstallModelIdentityKind =
    L"managed_verified_install";
inline constexpr std::wstring_view kLocalUnverifiedSnapshotModelIdentityKind =
    L"local_unverified_snapshot";

struct ModelBundleCapabilities
{
    s2s::model::SpatialModelArchitecture architecture =
        s2s::model::SpatialModelArchitecture::Waveform;
    s2s::model::SpatialOutputMode outputMode =
        s2s::model::SpatialOutputMode::SpeakerLayout;
    bool requiresVae = false;
    int targetChannels = 0;
    int mixStyleDim = 0;
    int sampleRate = 0;
    std::wstring channelLayout;
    std::wstring samplingOrder;
};

struct ModelBundleValidationResult
{
    bool isValid = false;
    std::wstring status;
    std::wstring summary;
    std::wstring canonicalBundlePath;
    std::optional<ModelBundleCapabilities> capabilities;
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
