#pragma once

#include "Backend/Model/SpatialDiTConfig.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
inline constexpr size_t kCanonicalMixStyleControlCount = 13;
inline constexpr double kDefaultMixStyleControlValue = 0.5;
inline constexpr std::array<double, kCanonicalMixStyleControlCount>
    kDefaultCanonicalMixStyleValues{
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
        0.5,
    };

enum class MixStyleSchema
{
    Unsupported,
    DirectBinaural10,
    SpeakerLayout13,
};

struct MixStyleControlDefinition
{
    std::wstring_view id;
    std::wstring_view displayName;
    std::wstring_view description;
};

struct MixStylePresetDefinition
{
    std::wstring_view id;
    std::wstring_view displayName;
    std::wstring_view description;
    std::array<double, kCanonicalMixStyleControlCount> values;
};

[[nodiscard]] MixStyleSchema ResolveMixStyleSchema(
    s2s::model::SpatialModelArchitecture architecture,
    s2s::model::SpatialOutputMode outputMode,
    int targetChannels,
    int mixStyleDim) noexcept;
[[nodiscard]] std::vector<MixStyleControlDefinition const*> MixStyleControlsForSchema(
    MixStyleSchema schema);
[[nodiscard]] std::array<MixStyleControlDefinition, kCanonicalMixStyleControlCount> const&
CanonicalMixStyleControls() noexcept;
[[nodiscard]] std::array<MixStylePresetDefinition, 7> const& MixStylePresets() noexcept;
[[nodiscard]] MixStylePresetDefinition const* FindMixStylePreset(
    std::wstring_view presetId);
[[nodiscard]] std::optional<size_t> FindCanonicalMixStyleControlIndex(
    std::wstring_view controlId);
[[nodiscard]] std::vector<float> ProjectMixStyleValues(
    MixStyleSchema schema,
    std::array<double, kCanonicalMixStyleControlCount> const& canonicalValues);
[[nodiscard]] double ClampMixStyleControlValue(double value) noexcept;
} // namespace Stereo2Spatial
