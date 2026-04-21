#pragma once

#include "Shell/Settings/SettingsStore.h"
#include "Shell/Theme/ThemeWorkflow.h"

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
struct ShellThemeInteractionState
{
    std::wstring pendingPresetId;
};

struct ShellThemeInteractionContext
{
    ShellThemeCoordinator* themeCoordinator = nullptr;
    ShellSettingsStore const* settingsStore = nullptr;
    ShellThemeLoadSettingsCallback loadThemeSettings;
    ShellThemePersistCallback persistTheme;
    std::function<bool(std::wstring_view operation)> tryApplyThemeResources;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void(std::wstring_view operation)> queueThemeVisualProbe;
    std::function<void(std::wstring_view summary)> updateActionSummary;
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message,
        std::wstring_view details)>
        logDiagnosticsWarning;
};

[[nodiscard]] std::optional<std::wstring> HandleThemePresetSelectionChanged(
    ShellThemeInteractionState& state,
    std::wstring_view presetId,
    bool isDropDownOpen);
[[nodiscard]] std::optional<std::wstring> TakePendingThemePresetSelection(
    ShellThemeInteractionState& state);

void ExecuteLoadPersistedThemeInteraction(
    ShellThemeInteractionContext const& context);
void ExecuteThemePresetSelectionInteraction(
    ShellThemeInteractionContext const& context,
    std::wstring_view presetId,
    bool announceChange);
void ExecuteThemeColorInteraction(
    ShellThemeInteractionContext const& context,
    std::wstring_view roleId,
    winrt::Windows::UI::Color const& color);
void ExecuteResetCustomThemeInteraction(
    ShellThemeInteractionContext const& context);
} // namespace Stereo2Spatial
