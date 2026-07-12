#include "Shell/Generation/MixStyleCatalog.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <string>

namespace
{
using Stereo2Spatial::kCanonicalMixStyleControlCount;

constexpr std::array<Stereo2Spatial::MixStyleControlDefinition, kCanonicalMixStyleControlCount>
    kControls{
        Stereo2Spatial::MixStyleControlDefinition{
            L"center_focus",
            L"Center focus",
            L"How strongly the mix gathers around the center image."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"center_lock",
            L"Center lock",
            L"How firmly lead content stays anchored at the center."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"front_width",
            L"Front width",
            L"The apparent width of the front-stage presentation."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"surround_amount",
            L"Surround amount",
            L"How much content extends away from the front image."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"rear_depth",
            L"Rear depth",
            L"The perceived depth and activity behind the listener."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"height_amount",
            L"Height amount",
            L"How much vertical space is used in the speaker image."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"lfe_amount",
            L"LFE amount",
            L"The relative emphasis assigned to low-frequency effects."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"ambience_amount",
            L"Ambience amount",
            L"How spacious and reverberant the rendered environment feels."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"placement_sharpness",
            L"Placement sharpness",
            L"How precise or diffuse individual source positions feel."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"spatial_contrast",
            L"Spatial contrast",
            L"The contrast between compact and expansive sections."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"chorus_expansion",
            L"Chorus expansion",
            L"How much the image opens up during larger musical sections."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"lead_bloom",
            L"Lead bloom",
            L"How broadly lead elements bloom around their core position."},
        Stereo2Spatial::MixStyleControlDefinition{
            L"motion_amount",
            L"Motion amount",
            L"How animated the spatial presentation is over time."},
    };

constexpr std::array<double, kCanonicalMixStyleControlCount> Values(
    double centerFocus,
    double centerLock,
    double frontWidth,
    double surroundAmount,
    double ambienceAmount,
    double placementSharpness,
    double spatialContrast,
    double chorusExpansion,
    double leadBloom,
    double motionAmount)
{
    return {
        centerFocus,
        centerLock,
        frontWidth,
        surroundAmount,
        0.5,
        0.5,
        0.5,
        ambienceAmount,
        placementSharpness,
        spatialContrast,
        chorusExpansion,
        leadBloom,
        motionAmount,
    };
}

constexpr std::array<Stereo2Spatial::MixStylePresetDefinition, 7> kPresets{
    Stereo2Spatial::MixStylePresetDefinition{
        L"balanced",
        L"Balanced",
        L"Neutral corpus-normalized style with no directional bias.",
        Values(0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50, 0.50)},
    Stereo2Spatial::MixStylePresetDefinition{
        L"front_focus",
        L"Front focus",
        L"Stable lead-focused image with reduced ambience and motion.",
        Values(0.72, 0.75, 0.40, 0.32, 0.30, 0.72, 0.38, 0.35, 0.35, 0.25)},
    Stereo2Spatial::MixStylePresetDefinition{
        L"wide_studio",
        L"Wide studio",
        L"Wider stereo-stage presentation while keeping the center controlled.",
        Values(0.55, 0.58, 0.70, 0.58, 0.55, 0.55, 0.52, 0.55, 0.50, 0.42)},
    Stereo2Spatial::MixStylePresetDefinition{
        L"ambient_wide",
        L"Ambient wide",
        L"Diffuse spacious render with more ambience and less pinpoint placement.",
        Values(0.42, 0.38, 0.68, 0.78, 0.80, 0.28, 0.58, 0.60, 0.55, 0.45)},
    Stereo2Spatial::MixStylePresetDefinition{
        L"cinematic",
        L"Cinematic",
        L"Large contrast and bloom for a bigger section-to-section image.",
        Values(0.55, 0.55, 0.62, 0.65, 0.62, 0.48, 0.78, 0.75, 0.70, 0.55)},
    Stereo2Spatial::MixStylePresetDefinition{
        L"energetic_motion",
        L"Energetic motion",
        L"More animated spatial changes and chorus-style expansion.",
        Values(0.48, 0.42, 0.62, 0.60, 0.55, 0.45, 0.72, 0.72, 0.58, 0.78)},
    Stereo2Spatial::MixStylePresetDefinition{
        L"intimate",
        L"Intimate",
        L"Close, dry, centered render with minimal ambience and motion.",
        Values(0.78, 0.82, 0.30, 0.22, 0.20, 0.78, 0.25, 0.22, 0.25, 0.18)},
};

constexpr std::array<size_t, 10> kDirectBinauralControlIndices{
    0,
    1,
    2,
    3,
    7,
    8,
    9,
    10,
    11,
    12,
};

std::wstring NormalizeId(std::wstring_view value)
{
    std::wstring normalized;
    normalized.reserve(value.size());
    for (auto const character : value)
    {
        if (std::iswspace(character))
        {
            continue;
        }

        normalized.push_back(
            character == L'-'
                ? L'_'
                : static_cast<wchar_t>(std::towlower(character)));
    }
    return normalized;
}
} // namespace

namespace Stereo2Spatial
{
MixStyleSchema ResolveMixStyleSchema(
    s2s::model::SpatialModelArchitecture const architecture,
    s2s::model::SpatialOutputMode const outputMode,
    int const targetChannels,
    int const mixStyleDim) noexcept
{
    if (architecture != s2s::model::SpatialModelArchitecture::Waveform)
    {
        return MixStyleSchema::Unsupported;
    }
    if (outputMode == s2s::model::SpatialOutputMode::DirectBinaural &&
        targetChannels == 2 &&
        mixStyleDim == 10)
    {
        return MixStyleSchema::DirectBinaural10;
    }
    if (outputMode == s2s::model::SpatialOutputMode::SpeakerLayout &&
        targetChannels == 12 &&
        mixStyleDim == 13)
    {
        return MixStyleSchema::SpeakerLayout13;
    }
    return MixStyleSchema::Unsupported;
}

std::vector<MixStyleControlDefinition const*> MixStyleControlsForSchema(
    MixStyleSchema const schema)
{
    std::vector<MixStyleControlDefinition const*> controls;
    if (schema == MixStyleSchema::DirectBinaural10)
    {
        controls.reserve(kDirectBinauralControlIndices.size());
        for (auto const index : kDirectBinauralControlIndices)
        {
            controls.push_back(&kControls[index]);
        }
    }
    else if (schema == MixStyleSchema::SpeakerLayout13)
    {
        controls.reserve(kControls.size());
        for (auto const& control : kControls)
        {
            controls.push_back(&control);
        }
    }
    return controls;
}

std::array<MixStyleControlDefinition, kCanonicalMixStyleControlCount> const&
CanonicalMixStyleControls() noexcept
{
    return kControls;
}

std::array<MixStylePresetDefinition, 7> const& MixStylePresets() noexcept
{
    return kPresets;
}

MixStylePresetDefinition const* FindMixStylePreset(std::wstring_view const presetId)
{
    auto const normalized = NormalizeId(presetId);
    auto const found = std::find_if(
        kPresets.begin(),
        kPresets.end(),
        [&](MixStylePresetDefinition const& preset)
        {
            return preset.id == normalized;
        });
    return found == kPresets.end() ? nullptr : &*found;
}

std::optional<size_t> FindCanonicalMixStyleControlIndex(
    std::wstring_view const controlId)
{
    auto const normalized = NormalizeId(controlId);
    for (size_t index = 0; index < kControls.size(); ++index)
    {
        if (kControls[index].id == normalized)
        {
            return index;
        }
    }
    return std::nullopt;
}

std::vector<float> ProjectMixStyleValues(
    MixStyleSchema const schema,
    std::array<double, kCanonicalMixStyleControlCount> const& canonicalValues)
{
    std::vector<float> projected;
    if (schema == MixStyleSchema::DirectBinaural10)
    {
        projected.reserve(kDirectBinauralControlIndices.size());
        for (auto const index : kDirectBinauralControlIndices)
        {
            projected.push_back(static_cast<float>(ClampMixStyleControlValue(canonicalValues[index])));
        }
    }
    else if (schema == MixStyleSchema::SpeakerLayout13)
    {
        projected.reserve(canonicalValues.size());
        for (auto const value : canonicalValues)
        {
            projected.push_back(static_cast<float>(ClampMixStyleControlValue(value)));
        }
    }
    return projected;
}

double ClampMixStyleControlValue(double const value) noexcept
{
    return std::isfinite(value)
               ? std::clamp(value, 0.0, 1.0)
               : kDefaultMixStyleControlValue;
}
} // namespace Stereo2Spatial
