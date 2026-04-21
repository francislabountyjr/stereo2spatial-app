#pragma once

#include "App/AppTheme.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
struct ShellThemePersistedColor
{
    std::wstring roleId;
    std::wstring hexValue;
};

struct ShellThemePersistedSettings
{
    std::wstring presetId;
    std::wstring customBasePresetId;
    std::vector<ShellThemePersistedColor> customColors;
};

struct ShellThemeSnapshot
{
    std::wstring presetId;
    std::wstring customBasePresetId;
    AppThemePalette customPalette;
};

class ShellThemeCoordinator
{
  public:
    ShellThemeCoordinator() = default;

    [[nodiscard]] bool IsCustomThemeActive() const noexcept;
    [[nodiscard]] bool CanResetCustomTheme() const noexcept;
    [[nodiscard]] std::wstring const& PresetId() const noexcept;
    [[nodiscard]] int32_t PresetSelectionIndex() const noexcept;
    [[nodiscard]] std::wstring const& CustomBasePresetId() const noexcept;
    [[nodiscard]] AppThemePalette const& CustomThemePalette() const noexcept;
    [[nodiscard]] AppThemePalette ResolvedThemePalette() const;
    [[nodiscard]] ShellThemeSnapshot Snapshot() const;
    void RestoreSnapshot(ShellThemeSnapshot const& snapshot) noexcept;
    void LoadPersistedTheme(ShellThemePersistedSettings const& settings);
    [[nodiscard]] ShellThemePersistedSettings BuildPersistedSettings() const;
    [[nodiscard]] bool ApplyPresetSelection(std::wstring_view presetId);
    [[nodiscard]] bool ApplyCustomColor(
        std::wstring_view roleId,
        winrt::Windows::UI::Color const& color);
    [[nodiscard]] std::wstring ResetCustomThemeToBasePreset();
    [[nodiscard]] bool IsEditableThemeRole(std::wstring_view roleId) const noexcept;
    [[nodiscard]] std::optional<winrt::Windows::UI::Color> TryEditableThemeRoleColor(
        std::wstring_view roleId) const;
    [[nodiscard]] std::optional<std::wstring> TryEditableThemeRoleHex(
        std::wstring_view roleId) const;
    [[nodiscard]] std::wstring ThemeColorHexForRole(std::wstring_view roleId) const;

  private:
    std::wstring m_themePresetId{std::wstring{kAppThemePresetMidnightGold}};
    std::wstring m_themeCustomBasePresetId{std::wstring{kAppThemePresetMidnightGold}};
    AppThemePalette m_customThemePalette{DefaultAppThemePalette()};
};
} // namespace Stereo2Spatial
