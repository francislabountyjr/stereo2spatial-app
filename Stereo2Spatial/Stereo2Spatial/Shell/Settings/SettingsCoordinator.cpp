#include "Shell/Settings/SettingsCoordinator.h"

#include <algorithm>
#include <cmath>
#include <cwctype>

namespace
{
std::wstring NormalizeToken(std::wstring_view value)
{
    std::wstring normalized;
    normalized.reserve(value.size());
    for (auto const character : value)
    {
        if (!std::iswspace(character))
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
    m_generationSeed = ClampGenerationSeed(persistedState.generationSeed);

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
        .generationSeed = static_cast<double>(m_generationSeed),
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
    if (normalized == L"unipc")
    {
        return 1;
    }

    if (normalized == L"euler")
    {
        return 2;
    }

    return 0;
}

int64_t ShellSettingsCoordinator::GenerationSolverSteps() const noexcept
{
    return m_generationSolverSteps;
}

int64_t ShellSettingsCoordinator::GenerationSeed() const noexcept
{
    return m_generationSeed;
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

std::wstring ShellSettingsCoordinator::BuildLibraryQueueDefaultsSummary(
    std::wstring_view selectedModelTitle,
    bool selectedModelReady,
    bool hasSelectedHrtf) const
{
    if (!selectedModelReady || selectedModelTitle.empty())
    {
        return L"No model selected.";
    }

    std::wstring summary = L"Model: ";
    summary += selectedModelTitle;
    summary += L" | ";
    summary += GenerationSolverDisplayName(m_generationSolverId);
    summary += L" | ";
    summary += std::to_wstring(m_generationSolverSteps);
    summary += L" steps | ";
    summary += L"Seed ";
    summary += std::to_wstring(m_generationSeed);
    summary += L" | ";
    summary += GenerationDevicePreferenceSummary(m_preferGpuEnabled);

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
        return L"heun";
    }

    if (normalized == L"heun" || normalized == L"unipc" || normalized == L"euler")
    {
        return normalized;
    }

    return L"heun";
}

std::wstring_view ShellSettingsCoordinator::GenerationSolverIdForSelectionIndex(int32_t const index) noexcept
{
    switch (index)
    {
    case 1:
        return L"unipc";
    case 2:
        return L"euler";
    default:
        return L"heun";
    }
}

std::wstring ShellSettingsCoordinator::GenerationSolverDisplayName(std::wstring_view value)
{
    auto const normalized = NormalizeGenerationSolverId(value);
    if (normalized == L"unipc")
    {
        return L"UniPC";
    }
    if (normalized == L"euler")
    {
        return L"Euler";
    }

    return L"Heun";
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
} // namespace Stereo2Spatial
