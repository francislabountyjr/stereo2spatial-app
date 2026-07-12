#pragma once

#include "Backend/Model/InferenceDefaults.h"
#include "Shell/Generation/MixStyleCatalog.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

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
    std::wstring generationSolverId{L"auto"};
    double generationSolverSteps = static_cast<double>(s2s::model::kDefaultInferenceSolverSteps);
    std::wstring generationSamplingOrderId{L"timestep_major"};
    double generationSeed = static_cast<double>(s2s::model::kDefaultInferenceSeed);
    std::wstring generationMixStyleModeId{L"unconditioned"};
    std::array<double, kCanonicalMixStyleControlCount> generationMixStyleValues =
        kDefaultCanonicalMixStyleValues;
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
    [[nodiscard]] bool GenerationSolverStepsEnabled() const noexcept;
    [[nodiscard]] int64_t GenerationSolverSteps() const noexcept;
    [[nodiscard]] std::wstring const& GenerationSamplingOrderId() const noexcept;
    [[nodiscard]] int32_t GenerationSamplingOrderSelectionIndex() const noexcept;
    [[nodiscard]] int64_t GenerationSeed() const noexcept;
    [[nodiscard]] std::wstring const& GenerationMixStyleModeId() const noexcept;
    [[nodiscard]] int32_t GenerationMixStylePresetSelectionIndex() const noexcept;
    [[nodiscard]] std::array<double, kCanonicalMixStyleControlCount> const&
    GenerationMixStyleCanonicalValues() const noexcept;
    [[nodiscard]] double GenerationMixStyleControlValue(
        std::wstring_view controlId) const;
    [[nodiscard]] std::wstring GenerationMixStyleDisplayName() const;
    [[nodiscard]] std::wstring GenerationMixStyleDescription() const;
    [[nodiscard]] std::optional<std::vector<float>> GenerationMixStyleValues(
        s2s::model::SpatialModelArchitecture architecture,
        s2s::model::SpatialOutputMode outputMode,
        int targetChannels,
        int mixStyleDim) const;

    [[nodiscard]] bool SetRestoreLastSessionEnabled(bool value) noexcept;
    [[nodiscard]] bool SetCollectStartupTracesEnabled(bool value) noexcept;
    [[nodiscard]] bool SetCollectCrashDumpsEnabled(bool value) noexcept;
    [[nodiscard]] bool SetPreferGpuEnabled(bool value) noexcept;
    [[nodiscard]] ShellArtifactPolicyChange SetAutoDeleteSpatialArtifactEnabled(bool value) noexcept;
    [[nodiscard]] ShellArtifactPolicyChange SetAutoSkipBinauralArtifactEnabled(bool value) noexcept;
    [[nodiscard]] bool SetQueueCompletionNotificationsEnabled(bool value) noexcept;
    [[nodiscard]] bool SetGenerationSolverId(std::wstring_view value);
    [[nodiscard]] bool SetGenerationSolverSteps(double value) noexcept;
    [[nodiscard]] bool SetGenerationSamplingOrderId(std::wstring_view value);
    [[nodiscard]] bool SetGenerationSeed(double value) noexcept;
    [[nodiscard]] bool SetGenerationMixStyleModeId(std::wstring_view value);
    [[nodiscard]] bool SetGenerationMixStyleControlValue(
        std::wstring_view controlId,
        double value);

    [[nodiscard]] std::wstring BuildLibraryQueueDefaultsSummary(
        std::wstring_view selectedModelTitle,
        bool selectedModelReady,
        bool hasSelectedHrtf,
        bool directBinauralOutput = false,
        bool mixStyleSupported = false) const;

    [[nodiscard]] static std::wstring NormalizeGenerationSolverId(std::wstring_view value);
    [[nodiscard]] static std::wstring_view GenerationSolverIdForSelectionIndex(int32_t index) noexcept;
    [[nodiscard]] static std::wstring GenerationSolverDisplayName(std::wstring_view value);
    [[nodiscard]] static std::wstring NormalizeGenerationSamplingOrderId(std::wstring_view value);
    [[nodiscard]] static std::wstring_view GenerationSamplingOrderIdForSelectionIndex(int32_t index) noexcept;
    [[nodiscard]] static std::wstring GenerationSamplingOrderDisplayName(std::wstring_view value);
    [[nodiscard]] static int64_t ClampGenerationSolverSteps(double value) noexcept;
    [[nodiscard]] static int64_t ClampGenerationSeed(double value) noexcept;
    [[nodiscard]] static std::wstring GenerationDevicePreferenceSummary(bool preferGpu);
    [[nodiscard]] static std::wstring NormalizeGenerationMixStyleModeId(
        std::wstring_view value);
    [[nodiscard]] static std::wstring_view GenerationMixStyleModeIdForSelectionIndex(
        int32_t index) noexcept;

  private:
    bool m_restoreLastSessionEnabled = true;
    bool m_collectStartupTracesEnabled = false;
    bool m_collectCrashDumpsEnabled = false;
    bool m_preferGpuEnabled = true;
    bool m_autoDeleteSpatialArtifactEnabled = false;
    bool m_autoSkipBinauralArtifactEnabled = false;
    bool m_queueCompletionNotificationsEnabled = false;
    std::wstring m_generationSolverId{L"auto"};
    int64_t m_generationSolverSteps = s2s::model::kDefaultInferenceSolverSteps;
    std::wstring m_generationSamplingOrderId{L"timestep_major"};
    int64_t m_generationSeed = s2s::model::kDefaultInferenceSeed;
    std::wstring m_generationMixStyleModeId{L"unconditioned"};
    std::array<double, kCanonicalMixStyleControlCount> m_generationMixStyleValues =
        kDefaultCanonicalMixStyleValues;
};
} // namespace Stereo2Spatial
