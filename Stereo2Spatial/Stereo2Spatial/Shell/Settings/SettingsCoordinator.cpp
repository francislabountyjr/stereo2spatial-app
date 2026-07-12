#include "Shell/Settings/SettingsCoordinator.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <utility>

namespace
{
std::wstring NormalizeToken(std::wstring_view value)
{
    std::wstring normalized;
    normalized.reserve(value.size());
    for (auto const character : value)
    {
        if (!std::iswspace(character) && character != L'-' && character != L'_')
        {
            normalized.push_back(static_cast<wchar_t>(std::towlower(character)));
        }
    }

    return normalized;
}
} // namespace

namespace Stereo2Spatial
{
void ShellSettingsCoordinator::LoadPersistedState(ShellSettingsPersistedState const& persistedState)
{
    m_restoreLastSessionEnabled = persistedState.restoreLastSessionEnabled;
    m_collectStartupTracesEnabled = persistedState.collectStartupTracesEnabled;
    m_collectCrashDumpsEnabled = persistedState.collectCrashDumpsEnabled;
    m_preferGpuEnabled = persistedState.preferGpuEnabled;
    m_autoDeleteSpatialArtifactEnabled = persistedState.autoDeleteSpatialArtifactEnabled;
    m_autoSkipBinauralArtifactEnabled = persistedState.autoSkipBinauralArtifactEnabled;
    m_queueCompletionNotificationsEnabled = persistedState.queueCompletionNotificationsEnabled;
    m_generationSolverId = NormalizeGenerationSolverId(persistedState.generationSolverId);
    m_generationSolverSteps = ClampGenerationSolverSteps(persistedState.generationSolverSteps);
    m_generationSamplingOrderId =
        NormalizeGenerationSamplingOrderId(persistedState.generationSamplingOrderId);
    m_generationSeed = ClampGenerationSeed(persistedState.generationSeed);
    m_generationMixStyleModeId =
        NormalizeGenerationMixStyleModeId(persistedState.generationMixStyleModeId);
    for (size_t index = 0; index < m_generationMixStyleValues.size(); ++index)
    {
        m_generationMixStyleValues[index] =
            ClampMixStyleControlValue(persistedState.generationMixStyleValues[index]);
    }
    if (auto const* preset = FindMixStylePreset(m_generationMixStyleModeId))
    {
        m_generationMixStyleValues = preset->values;
    }

    if (m_autoDeleteSpatialArtifactEnabled && m_autoSkipBinauralArtifactEnabled)
    {
        m_autoDeleteSpatialArtifactEnabled = false;
    }
}

ShellSettingsPersistedState ShellSettingsCoordinator::BuildPersistedState() const
{
    return ShellSettingsPersistedState{
        .restoreLastSessionEnabled = m_restoreLastSessionEnabled,
        .collectStartupTracesEnabled = m_collectStartupTracesEnabled,
        .collectCrashDumpsEnabled = m_collectCrashDumpsEnabled,
        .preferGpuEnabled = m_preferGpuEnabled,
        .autoDeleteSpatialArtifactEnabled = m_autoDeleteSpatialArtifactEnabled,
        .autoSkipBinauralArtifactEnabled = m_autoSkipBinauralArtifactEnabled,
        .queueCompletionNotificationsEnabled = m_queueCompletionNotificationsEnabled,
        .generationSolverId = m_generationSolverId,
        .generationSolverSteps = static_cast<double>(m_generationSolverSteps),
        .generationSamplingOrderId = m_generationSamplingOrderId,
        .generationSeed = static_cast<double>(m_generationSeed),
        .generationMixStyleModeId = m_generationMixStyleModeId,
        .generationMixStyleValues = m_generationMixStyleValues,
    };
}

bool ShellSettingsCoordinator::RestoreLastSessionEnabled() const noexcept
{
    return m_restoreLastSessionEnabled;
}

bool ShellSettingsCoordinator::CollectStartupTracesEnabled() const noexcept
{
    return m_collectStartupTracesEnabled;
}

bool ShellSettingsCoordinator::CollectCrashDumpsEnabled() const noexcept
{
    return m_collectCrashDumpsEnabled;
}

bool ShellSettingsCoordinator::PreferGpuEnabled() const noexcept
{
    return m_preferGpuEnabled;
}

bool ShellSettingsCoordinator::AutoDeleteSpatialArtifactEnabled() const noexcept
{
    return m_autoDeleteSpatialArtifactEnabled;
}

bool ShellSettingsCoordinator::AutoSkipBinauralArtifactEnabled() const noexcept
{
    return m_autoSkipBinauralArtifactEnabled;
}

bool ShellSettingsCoordinator::QueueCompletionNotificationsEnabled() const noexcept
{
    return m_queueCompletionNotificationsEnabled;
}

std::wstring const& ShellSettingsCoordinator::GenerationSolverId() const noexcept
{
    return m_generationSolverId;
}

int32_t ShellSettingsCoordinator::GenerationSolverSelectionIndex() const noexcept
{
    auto const normalized = NormalizeGenerationSolverId(m_generationSolverId);
    if (normalized == L"res6s")
    {
        return 1;
    }

    if (normalized == L"heun")
    {
        return 2;
    }

    if (normalized == L"midpoint_rk2")
    {
        return 3;
    }

    if (normalized == L"unipc")
    {
        return 4;
    }

    if (normalized == L"euler")
    {
        return 5;
    }

    return 0;
}

bool ShellSettingsCoordinator::GenerationSolverStepsEnabled() const noexcept
{
    return m_generationSolverId != L"auto";
}

int64_t ShellSettingsCoordinator::GenerationSolverSteps() const noexcept
{
    return m_generationSolverSteps;
}

std::wstring const& ShellSettingsCoordinator::GenerationSamplingOrderId() const noexcept
{
    return m_generationSamplingOrderId;
}

int32_t ShellSettingsCoordinator::GenerationSamplingOrderSelectionIndex() const noexcept
{
    return m_generationSamplingOrderId == L"window_major" ? 1 : 0;
}

int64_t ShellSettingsCoordinator::GenerationSeed() const noexcept
{
    return m_generationSeed;
}

std::wstring const& ShellSettingsCoordinator::GenerationMixStyleModeId() const noexcept
{
    return m_generationMixStyleModeId;
}

int32_t ShellSettingsCoordinator::GenerationMixStylePresetSelectionIndex() const noexcept
{
    auto const& presets = MixStylePresets();
    for (size_t index = 0; index < presets.size(); ++index)
    {
        if (m_generationMixStyleModeId == presets[index].id)
        {
            return static_cast<int32_t>(index + 1);
        }
    }
    return m_generationMixStyleModeId == L"custom"
               ? static_cast<int32_t>(presets.size() + 1)
               : 0;
}

std::array<double, kCanonicalMixStyleControlCount> const&
ShellSettingsCoordinator::GenerationMixStyleCanonicalValues() const noexcept
{
    return m_generationMixStyleValues;
}

double ShellSettingsCoordinator::GenerationMixStyleControlValue(
    std::wstring_view const controlId) const
{
    auto const index = FindCanonicalMixStyleControlIndex(controlId);
    return index.has_value()
               ? m_generationMixStyleValues[*index]
               : kDefaultMixStyleControlValue;
}

std::wstring ShellSettingsCoordinator::GenerationMixStyleDisplayName() const
{
    if (m_generationMixStyleModeId == L"unconditioned")
    {
        return L"Unconditioned";
    }
    if (m_generationMixStyleModeId == L"custom")
    {
        return L"Custom";
    }
    if (auto const* preset = FindMixStylePreset(m_generationMixStyleModeId))
    {
        return std::wstring{preset->displayName};
    }
    return L"Unconditioned";
}

std::wstring ShellSettingsCoordinator::GenerationMixStyleDescription() const
{
    if (m_generationMixStyleModeId == L"unconditioned")
    {
        return L"No mix-style vector is passed to the model.";
    }
    if (m_generationMixStyleModeId == L"custom")
    {
        return L"Custom normalized values are passed to every generation window.";
    }
    if (auto const* preset = FindMixStylePreset(m_generationMixStyleModeId))
    {
        return std::wstring{preset->description};
    }
    return L"No mix-style vector is passed to the model.";
}

std::optional<std::vector<float>> ShellSettingsCoordinator::GenerationMixStyleValues(
    s2s::model::SpatialModelArchitecture const architecture,
    s2s::model::SpatialOutputMode const outputMode,
    int const targetChannels,
    int const mixStyleDim) const
{
    if (m_generationMixStyleModeId == L"unconditioned")
    {
        return std::nullopt;
    }

    auto const schema = ResolveMixStyleSchema(
        architecture,
        outputMode,
        targetChannels,
        mixStyleDim);
    auto values = ProjectMixStyleValues(schema, m_generationMixStyleValues);
    return values.empty()
               ? std::nullopt
               : std::optional<std::vector<float>>{std::move(values)};
}

bool ShellSettingsCoordinator::SetRestoreLastSessionEnabled(bool value) noexcept
{
    if (m_restoreLastSessionEnabled == value)
    {
        return false;
    }

    m_restoreLastSessionEnabled = value;
    return true;
}

bool ShellSettingsCoordinator::SetCollectStartupTracesEnabled(bool value) noexcept
{
    if (m_collectStartupTracesEnabled == value)
    {
        return false;
    }

    m_collectStartupTracesEnabled = value;
    return true;
}

bool ShellSettingsCoordinator::SetCollectCrashDumpsEnabled(bool value) noexcept
{
    if (m_collectCrashDumpsEnabled == value)
    {
        return false;
    }

    m_collectCrashDumpsEnabled = value;
    return true;
}

bool ShellSettingsCoordinator::SetPreferGpuEnabled(bool value) noexcept
{
    if (m_preferGpuEnabled == value)
    {
        return false;
    }

    m_preferGpuEnabled = value;
    return true;
}

ShellArtifactPolicyChange ShellSettingsCoordinator::SetAutoDeleteSpatialArtifactEnabled(bool value) noexcept
{
    ShellArtifactPolicyChange change;
    if (m_autoDeleteSpatialArtifactEnabled == value)
    {
        return change;
    }

    m_autoDeleteSpatialArtifactEnabled = value;
    change.changed = true;
    change.autoDeleteSpatialArtifactChanged = true;

    if (value && m_autoSkipBinauralArtifactEnabled)
    {
        m_autoSkipBinauralArtifactEnabled = false;
        change.autoSkipBinauralArtifactChanged = true;
    }

    return change;
}

ShellArtifactPolicyChange ShellSettingsCoordinator::SetAutoSkipBinauralArtifactEnabled(bool value) noexcept
{
    ShellArtifactPolicyChange change;
    if (m_autoSkipBinauralArtifactEnabled == value)
    {
        return change;
    }

    m_autoSkipBinauralArtifactEnabled = value;
    change.changed = true;
    change.autoSkipBinauralArtifactChanged = true;

    if (value && m_autoDeleteSpatialArtifactEnabled)
    {
        m_autoDeleteSpatialArtifactEnabled = false;
        change.autoDeleteSpatialArtifactChanged = true;
    }

    return change;
}

bool ShellSettingsCoordinator::SetQueueCompletionNotificationsEnabled(bool value) noexcept
{
    if (m_queueCompletionNotificationsEnabled == value)
    {
        return false;
    }

    m_queueCompletionNotificationsEnabled = value;
    return true;
}

bool ShellSettingsCoordinator::SetGenerationSolverId(std::wstring_view value)
{
    auto const normalized = NormalizeGenerationSolverId(value);
    if (m_generationSolverId == normalized)
    {
        return false;
    }

    m_generationSolverId = normalized;
    return true;
}

bool ShellSettingsCoordinator::SetGenerationSolverSteps(double value) noexcept
{
    auto const clamped = ClampGenerationSolverSteps(value);
    if (m_generationSolverSteps == clamped)
    {
        return false;
    }

    m_generationSolverSteps = clamped;
    return true;
}

bool ShellSettingsCoordinator::SetGenerationSamplingOrderId(std::wstring_view value)
{
    auto const normalized = NormalizeGenerationSamplingOrderId(value);
    if (m_generationSamplingOrderId == normalized)
    {
        return false;
    }

    m_generationSamplingOrderId = normalized;
    return true;
}

bool ShellSettingsCoordinator::SetGenerationSeed(double value) noexcept
{
    auto const clamped = ClampGenerationSeed(value);
    if (m_generationSeed == clamped)
    {
        return false;
    }

    m_generationSeed = clamped;
    return true;
}

bool ShellSettingsCoordinator::SetGenerationMixStyleModeId(std::wstring_view const value)
{
    auto const normalized = NormalizeGenerationMixStyleModeId(value);
    auto changed = m_generationMixStyleModeId != normalized;
    m_generationMixStyleModeId = normalized;

    if (auto const* preset = FindMixStylePreset(normalized))
    {
        if (m_generationMixStyleValues != preset->values)
        {
            m_generationMixStyleValues = preset->values;
            changed = true;
        }
    }
    return changed;
}

bool ShellSettingsCoordinator::SetGenerationMixStyleControlValue(
    std::wstring_view const controlId,
    double const value)
{
    auto const index = FindCanonicalMixStyleControlIndex(controlId);
    if (!index.has_value())
    {
        return false;
    }

    auto const normalized = ClampMixStyleControlValue(value);
    auto const changed = m_generationMixStyleValues[*index] != normalized ||
                         m_generationMixStyleModeId != L"custom";
    m_generationMixStyleValues[*index] = normalized;
    m_generationMixStyleModeId = L"custom";
    return changed;
}

std::wstring ShellSettingsCoordinator::BuildLibraryQueueDefaultsSummary(
    std::wstring_view selectedModelTitle,
    bool selectedModelReady,
    bool hasSelectedHrtf,
    bool directBinauralOutput,
    bool mixStyleSupported) const
{
    if (!selectedModelReady || selectedModelTitle.empty())
    {
        return L"No model selected.";
    }

    std::wstring summary = L"Model: ";
    summary += selectedModelTitle;
    summary += L" | ";
    summary += GenerationSolverDisplayName(m_generationSolverId);
    if (m_generationSolverId == L"auto")
    {
        summary += L" (bundle sampler and steps) | ";
    }
    else
    {
        summary += L" | ";
        summary += std::to_wstring(m_generationSolverSteps);
        summary += L" steps | ";
    }
    summary += GenerationSamplingOrderDisplayName(m_generationSamplingOrderId);
    summary += L" | ";
    summary += L"Seed ";
    summary += std::to_wstring(m_generationSeed);
    summary += L" | ";
    summary += GenerationDevicePreferenceSummary(m_preferGpuEnabled);

    if (mixStyleSupported)
    {
        summary += L" | Mix style: ";
        summary += GenerationMixStyleDisplayName();
    }

    if (directBinauralOutput)
    {
        summary += L" | direct binaural output";
        return summary;
    }

    if (m_autoSkipBinauralArtifactEnabled)
    {
        summary += L" | 7.1.4 only";
    }
    else if (m_autoDeleteSpatialArtifactEnabled)
    {
        summary += L" | remove 7.1.4 after binaural";
    }
    else
    {
        summary += L" | keep 7.1.4";
    }

    if (!hasSelectedHrtf)
    {
        summary += L" | binaural off";
    }

    return summary;
}

std::wstring ShellSettingsCoordinator::NormalizeGenerationSolverId(std::wstring_view value)
{
    auto const normalized = NormalizeToken(value);
    if (normalized.empty() || normalized == L"auto")
    {
        return L"auto";
    }

    if (normalized == L"res6s")
    {
        return L"res6s";
    }
    if (normalized == L"heun")
    {
        return L"heun";
    }
    if (normalized == L"midpointrk2" || normalized == L"midpoint" || normalized == L"rk2")
    {
        return L"midpoint_rk2";
    }
    if (normalized == L"unipc")
    {
        return L"unipc";
    }
    if (normalized == L"euler")
    {
        return L"euler";
    }

    return L"auto";
}

std::wstring_view ShellSettingsCoordinator::GenerationSolverIdForSelectionIndex(int32_t const index) noexcept
{
    switch (index)
    {
    case 1:
        return L"res6s";
    case 2:
        return L"heun";
    case 3:
        return L"midpoint_rk2";
    case 4:
        return L"unipc";
    case 5:
        return L"euler";
    default:
        return L"auto";
    }
}

std::wstring ShellSettingsCoordinator::GenerationSolverDisplayName(std::wstring_view value)
{
    auto const normalized = NormalizeGenerationSolverId(value);
    if (normalized == L"res6s")
    {
        return L"RES6S";
    }
    if (normalized == L"heun")
    {
        return L"Heun";
    }
    if (normalized == L"midpoint_rk2")
    {
        return L"Midpoint RK2";
    }
    if (normalized == L"unipc")
    {
        return L"UniPC";
    }
    if (normalized == L"euler")
    {
        return L"Euler";
    }

    return L"Model default";
}

std::wstring ShellSettingsCoordinator::NormalizeGenerationSamplingOrderId(std::wstring_view value)
{
    return NormalizeToken(value) == L"windowmajor"
               ? L"window_major"
               : L"timestep_major";
}

std::wstring_view ShellSettingsCoordinator::GenerationSamplingOrderIdForSelectionIndex(
    int32_t const index) noexcept
{
    return index == 1 ? L"window_major" : L"timestep_major";
}

std::wstring ShellSettingsCoordinator::GenerationSamplingOrderDisplayName(std::wstring_view value)
{
    return NormalizeGenerationSamplingOrderId(value) == L"window_major"
               ? L"window-major"
               : L"timestep-major";
}

int64_t ShellSettingsCoordinator::ClampGenerationSolverSteps(double value) noexcept
{
    if (!std::isfinite(value))
    {
        return s2s::model::kDefaultInferenceSolverSteps;
    }

    return std::clamp<int64_t>(
        static_cast<int64_t>(std::llround(value)),
        1,
        256);
}

int64_t ShellSettingsCoordinator::ClampGenerationSeed(double value) noexcept
{
    if (!std::isfinite(value))
    {
        return s2s::model::kDefaultInferenceSeed;
    }

    return std::clamp<int64_t>(
        static_cast<int64_t>(std::llround(value)),
        s2s::model::kMinimumInferenceSeed,
        s2s::model::kMaximumInferenceSeed);
}

std::wstring ShellSettingsCoordinator::GenerationDevicePreferenceSummary(bool preferGpu)
{
    return preferGpu ? L"prefer GPU" : L"CPU only";
}

std::wstring ShellSettingsCoordinator::NormalizeGenerationMixStyleModeId(
    std::wstring_view const value)
{
    auto const normalized = NormalizeToken(value);
    if (normalized == L"custom")
    {
        return L"custom";
    }
    for (auto const& preset : MixStylePresets())
    {
        if (NormalizeToken(preset.id) == normalized)
        {
            return std::wstring{preset.id};
        }
    }
    return L"unconditioned";
}

std::wstring_view ShellSettingsCoordinator::GenerationMixStyleModeIdForSelectionIndex(
    int32_t const index) noexcept
{
    auto const& presets = MixStylePresets();
    if (index > 0 && static_cast<size_t>(index) <= presets.size())
    {
        return presets[static_cast<size_t>(index - 1)].id;
    }
    if (index == static_cast<int32_t>(presets.size() + 1))
    {
        return L"custom";
    }
    return L"unconditioned";
}
} // namespace Stereo2Spatial
