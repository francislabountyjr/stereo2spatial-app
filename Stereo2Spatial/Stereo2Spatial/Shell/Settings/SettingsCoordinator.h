#pragma once

#include "Backend/Model/InferenceDefaults.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
struct ShellSettingsPersistedState
{
    bool restoreLastSessionEnabled = true;
    bool collectStartupTracesEnabled = false;
    bool collectCrashDumpsEnabled = false;
    bool preferGpuEnabled = true;
    bool autoDeleteSpatialArtifactEnabled = false;
    bool autoSkipBinauralArtifactEnabled = false;
    bool queueCompletionNotificationsEnabled = false;
    std::wstring generationSolverId;
    double generationSolverSteps = static_cast<double>(s2s::model::kDefaultInferenceSolverSteps);
    double generationSeed = static_cast<double>(s2s::model::kDefaultInferenceSeed);
};

struct ShellArtifactPolicyChange
{
    bool changed = false;
    bool autoDeleteSpatialArtifactChanged = false;
    bool autoSkipBinauralArtifactChanged = false;
};

class ShellSettingsCoordinator
{
  public:
    ShellSettingsCoordinator() = default;

    void LoadPersistedState(ShellSettingsPersistedState const& persistedState);
    [[nodiscard]] ShellSettingsPersistedState BuildPersistedState() const;

    [[nodiscard]] bool RestoreLastSessionEnabled() const noexcept;
    [[nodiscard]] bool CollectStartupTracesEnabled() const noexcept;
    [[nodiscard]] bool CollectCrashDumpsEnabled() const noexcept;
    [[nodiscard]] bool PreferGpuEnabled() const noexcept;
    [[nodiscard]] bool AutoDeleteSpatialArtifactEnabled() const noexcept;
    [[nodiscard]] bool AutoSkipBinauralArtifactEnabled() const noexcept;
    [[nodiscard]] bool QueueCompletionNotificationsEnabled() const noexcept;
    [[nodiscard]] std::wstring const& GenerationSolverId() const noexcept;
    [[nodiscard]] int32_t GenerationSolverSelectionIndex() const noexcept;
    [[nodiscard]] int64_t GenerationSolverSteps() const noexcept;
    [[nodiscard]] int64_t GenerationSeed() const noexcept;

    [[nodiscard]] bool SetRestoreLastSessionEnabled(bool value) noexcept;
    [[nodiscard]] bool SetCollectStartupTracesEnabled(bool value) noexcept;
    [[nodiscard]] bool SetCollectCrashDumpsEnabled(bool value) noexcept;
    [[nodiscard]] bool SetPreferGpuEnabled(bool value) noexcept;
    [[nodiscard]] ShellArtifactPolicyChange SetAutoDeleteSpatialArtifactEnabled(bool value) noexcept;
    [[nodiscard]] ShellArtifactPolicyChange SetAutoSkipBinauralArtifactEnabled(bool value) noexcept;
    [[nodiscard]] bool SetQueueCompletionNotificationsEnabled(bool value) noexcept;
    [[nodiscard]] bool SetGenerationSolverId(std::wstring_view value);
    [[nodiscard]] bool SetGenerationSolverSteps(double value) noexcept;
    [[nodiscard]] bool SetGenerationSeed(double value) noexcept;

    [[nodiscard]] std::wstring BuildLibraryQueueDefaultsSummary(
        std::wstring_view selectedModelTitle,
        bool selectedModelReady,
        bool hasSelectedHrtf) const;

    [[nodiscard]] static std::wstring NormalizeGenerationSolverId(std::wstring_view value);
    [[nodiscard]] static std::wstring_view GenerationSolverIdForSelectionIndex(int32_t index) noexcept;
    [[nodiscard]] static std::wstring GenerationSolverDisplayName(std::wstring_view value);
    [[nodiscard]] static int64_t ClampGenerationSolverSteps(double value) noexcept;
    [[nodiscard]] static int64_t ClampGenerationSeed(double value) noexcept;
    [[nodiscard]] static std::wstring GenerationDevicePreferenceSummary(bool preferGpu);

  private:
    bool m_restoreLastSessionEnabled = true;
    bool m_collectStartupTracesEnabled = false;
    bool m_collectCrashDumpsEnabled = false;
    bool m_preferGpuEnabled = true;
    bool m_autoDeleteSpatialArtifactEnabled = false;
    bool m_autoSkipBinauralArtifactEnabled = false;
    bool m_queueCompletionNotificationsEnabled = false;
    std::wstring m_generationSolverId{L"heun"};
    int64_t m_generationSolverSteps = s2s::model::kDefaultInferenceSolverSteps;
    int64_t m_generationSeed = s2s::model::kDefaultInferenceSeed;
};
} // namespace Stereo2Spatial
