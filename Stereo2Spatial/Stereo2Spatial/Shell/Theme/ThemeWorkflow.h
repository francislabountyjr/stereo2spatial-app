#pragma once

#include "Shell/Settings/SettingsStore.h"
#include "Shell/Theme/ThemeCoordinator.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
using ShellThemeApplyCallback = std::function<bool(std::wstring_view operation)>;
using ShellThemePersistCallback = std::function<void(ShellThemeCoordinator const& themeCoordinator)>;
using ShellThemeLoadSettingsCallback = std::function<ShellThemePersistedSettings()>;

struct ShellThemeStartupLoadResult
{
    bool recoveredWithDefaultTheme = false;
};

struct ShellThemeMutationResult
{
    bool changed = false;
    bool applied = false;
    bool rolledBack = false;
    std::wstring presetId;
    std::wstring basePresetId;
};

struct ShellThemeMutationUiPlan
{
    bool raiseThemePropertyChanges = false;
    std::optional<std::wstring> themeProbeOperation;
    std::wstring actionSummary;
};

struct ShellThemeVisualProbeSnapshot
{
    std::wstring operation;
    std::wstring presetId;
    std::wstring strongColor;
    std::wstring mutedColor;
    std::wstring comboColor;
    std::wstring toggleColor;
    std::wstring toggleOnFillColor;
    std::wstring toggleKnobOnColor;
    std::wstring searchColor;
    std::wstring titleBarColor;
    std::wstring navigationColor;
    std::wstring commandBarColor;
    std::wstring seekSliderValueColor;
    std::wstring seekSliderThumbColor;
    std::wstring volumeSliderValueColor;
    std::wstring volumeSliderThumbColor;
    std::wstring holdouts;
    std::wstring sectionId;
    uint32_t visibleTrackCount = 0;
    uint32_t visibleQueueCount = 0;
    uint32_t visibleHistoryCount = 0;
    std::wstring librarySampleText;
    std::wstring librarySampleColor;
    std::wstring queueSampleText;
    std::wstring queueSampleColor;
    std::wstring historySampleText;
    std::wstring historySampleColor;
    std::wstring paletteStrongColor;
    std::wstring paletteMutedColor;
};

[[nodiscard]] ShellThemePersistedSettings LoadThemePersistedSettings(
    ShellSettingsStore const& settingsStore);
void SaveThemePersistedSettings(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator const& themeCoordinator);

ShellThemeStartupLoadResult LoadPersistedThemeWithRecovery(
    ShellThemeCoordinator& themeCoordinator,
    ShellThemeLoadSettingsCallback const& loadSettings,
    ShellThemePersistCallback const& persistTheme,
    ShellThemeApplyCallback const& applyTheme);
ShellThemeStartupLoadResult LoadPersistedThemeWithRecovery(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator& themeCoordinator,
    ShellThemeApplyCallback const& applyTheme);
ShellThemeMutationResult ApplyThemePresetSelectionWithRollback(
    ShellThemeCoordinator& themeCoordinator,
    std::wstring_view presetId,
    ShellThemePersistCallback const& persistTheme,
    ShellThemeApplyCallback const& applyTheme);
ShellThemeMutationResult ApplyThemePresetSelectionWithRollback(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator& themeCoordinator,
    std::wstring_view presetId,
    ShellThemeApplyCallback const& applyTheme);
ShellThemeMutationResult ApplyCustomThemeColorWithRollback(
    ShellThemeCoordinator& themeCoordinator,
    std::wstring_view roleId,
    winrt::Windows::UI::Color const& color,
    ShellThemePersistCallback const& persistTheme,
    ShellThemeApplyCallback const& applyTheme);
ShellThemeMutationResult ApplyCustomThemeColorWithRollback(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator& themeCoordinator,
    std::wstring_view roleId,
    winrt::Windows::UI::Color const& color,
    ShellThemeApplyCallback const& applyTheme);
ShellThemeMutationResult ResetCustomThemeToBasePresetWithRollback(
    ShellThemeCoordinator& themeCoordinator,
    ShellThemePersistCallback const& persistTheme,
    ShellThemeApplyCallback const& applyTheme);
ShellThemeMutationResult ResetCustomThemeToBasePresetWithRollback(
    ShellSettingsStore const& settingsStore,
    ShellThemeCoordinator& themeCoordinator,
    ShellThemeApplyCallback const& applyTheme);
[[nodiscard]] ShellThemeMutationUiPlan BuildThemePresetMutationUiPlan(
    ShellThemeMutationResult const& result,
    bool announceChange);
[[nodiscard]] ShellThemeMutationUiPlan BuildThemeColorMutationUiPlan(
    ShellThemeMutationResult const& result,
    std::wstring_view roleId);
[[nodiscard]] ShellThemeMutationUiPlan BuildThemeResetMutationUiPlan(
    ShellThemeMutationResult const& result);
[[nodiscard]] std::wstring BuildThemeVisualProbeDetails(
    ShellThemeVisualProbeSnapshot const& snapshot);
} // namespace Stereo2Spatial
