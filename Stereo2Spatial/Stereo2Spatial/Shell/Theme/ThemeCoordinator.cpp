#include "Shell/Theme/ThemeCoordinator.h"

#include <algorithm>
#include <cwctype>

namespace Stereo2Spatial
{
namespace
{
std::wstring NormalizeRoleId(std::wstring_view roleId)
{
    std::wstring normalized(roleId);
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
    return normalized;
}

std::wstring FindPersistedColorHex(
    ShellThemePersistedSettings const& settings,
    std::wstring_view roleId)
{
    auto const normalizedRoleId = NormalizeRoleId(roleId);
    auto const found = std::find_if(
        settings.customColors.cbegin(),
        settings.customColors.cend(),
        [&normalizedRoleId](ShellThemePersistedColor const& entry)
        {
            return NormalizeRoleId(entry.roleId) == normalizedRoleId;
        });
    return found == settings.customColors.cend() ? std::wstring{} : found->hexValue;
}

bool IsEditableThemeRoleId(std::wstring_view roleId)
{
    auto const normalizedRoleId = NormalizeRoleId(roleId);
    return std::any_of(
        kEditableAppThemeRoleIds.begin(),
        kEditableAppThemeRoleIds.end(),
        [&normalizedRoleId](std::wstring_view const editableRoleId)
        {
            return NormalizeRoleId(editableRoleId) == normalizedRoleId;
        });
}
} // namespace

bool ShellThemeCoordinator::IsCustomThemeActive() const noexcept
{
    return m_themePresetId == kAppThemePresetCustom;
}

bool ShellThemeCoordinator::CanResetCustomTheme() const noexcept
{
    return IsCustomThemeActive();
}

std::wstring const& ShellThemeCoordinator::PresetId() const noexcept
{
    return m_themePresetId;
}

int32_t ShellThemeCoordinator::PresetSelectionIndex() const noexcept
{
    auto const normalizedPresetId = NormalizeThemePresetId(m_themePresetId);
    if (normalizedPresetId == kAppThemePresetVerdantForge)
    {
        return 1;
    }

    if (normalizedPresetId == kAppThemePresetCarbonBlue)
    {
        return 2;
    }

    if (normalizedPresetId == kAppThemePresetCustom)
    {
        return 3;
    }

    return 0;
}

std::wstring const& ShellThemeCoordinator::CustomBasePresetId() const noexcept
{
    return m_themeCustomBasePresetId;
}

AppThemePalette const& ShellThemeCoordinator::CustomThemePalette() const noexcept
{
    return m_customThemePalette;
}

AppThemePalette ShellThemeCoordinator::ResolvedThemePalette() const
{
    return IsCustomThemeActive()
               ? m_customThemePalette
               : AppThemePaletteForPreset(m_themePresetId);
}

ShellThemeSnapshot ShellThemeCoordinator::Snapshot() const
{
    return ShellThemeSnapshot{
        .presetId = m_themePresetId,
        .customBasePresetId = m_themeCustomBasePresetId,
        .customPalette = m_customThemePalette,
    };
}

void ShellThemeCoordinator::RestoreSnapshot(ShellThemeSnapshot const& snapshot) noexcept
{
    m_themePresetId = snapshot.presetId;
    m_themeCustomBasePresetId = snapshot.customBasePresetId;
    m_customThemePalette = snapshot.customPalette;
}

void ShellThemeCoordinator::LoadPersistedTheme(
    ShellThemePersistedSettings const& settings)
{
    m_themePresetId = NormalizeThemePresetId(settings.presetId);
    if (m_themePresetId.empty())
    {
        m_themePresetId = std::wstring{kAppThemePresetMidnightGold};
    }

    m_themeCustomBasePresetId = NormalizeThemePresetId(settings.customBasePresetId);
    if (m_themeCustomBasePresetId.empty() ||
        m_themeCustomBasePresetId == kAppThemePresetCustom)
    {
        m_themeCustomBasePresetId = std::wstring{kAppThemePresetMidnightGold};
    }

    m_customThemePalette = AppThemePaletteForPreset(m_themeCustomBasePresetId);
    for (auto const roleId : kEditableAppThemeRoleIds)
    {
        auto const fallback = ThemeColorForRole(m_customThemePalette, roleId);
        auto const persistedColor = ThemeColorFromHex(
            FindPersistedColorHex(settings, roleId),
            fallback);
        SetThemeColorForRole(&m_customThemePalette, roleId, persistedColor);
    }
}

ShellThemePersistedSettings ShellThemeCoordinator::BuildPersistedSettings() const
{
    ShellThemePersistedSettings settings;
    settings.presetId = m_themePresetId;
    settings.customBasePresetId = m_themeCustomBasePresetId;
    settings.customColors.reserve(kEditableAppThemeRoleIds.size());
    for (auto const roleId : kEditableAppThemeRoleIds)
    {
        settings.customColors.push_back(ShellThemePersistedColor{
            .roleId = std::wstring{roleId},
            .hexValue = ThemeColorHex(ThemeColorForRole(m_customThemePalette, roleId)),
        });
    }

    return settings;
}

bool ShellThemeCoordinator::ApplyPresetSelection(std::wstring_view presetId)
{
    auto normalizedPresetId = NormalizeThemePresetId(presetId);
    auto const previousPresetId = m_themePresetId;
    auto const previousBasePresetId = m_themeCustomBasePresetId;

    if (normalizedPresetId == kAppThemePresetCustom)
    {
        auto basePresetId = previousPresetId == kAppThemePresetCustom
                                ? previousBasePresetId
                                : NormalizeThemePresetId(previousPresetId);
        if (basePresetId == kAppThemePresetCustom || basePresetId.empty())
        {
            basePresetId = std::wstring{kAppThemePresetMidnightGold};
        }

        m_themeCustomBasePresetId = basePresetId;
        if (previousPresetId != kAppThemePresetCustom)
        {
            m_customThemePalette = ResolvedThemePalette();
        }
    }
    else
    {
        m_themeCustomBasePresetId = normalizedPresetId;
    }

    if (previousPresetId == normalizedPresetId &&
        previousBasePresetId == m_themeCustomBasePresetId)
    {
        return false;
    }

    m_themePresetId = std::move(normalizedPresetId);
    return true;
}

bool ShellThemeCoordinator::ApplyCustomColor(
    std::wstring_view roleId,
    winrt::Windows::UI::Color const& color)
{
    if (!IsEditableThemeRole(roleId))
    {
        return false;
    }

    auto const currentPalette = ResolvedThemePalette();
    auto const currentColor = ThemeColorForRole(currentPalette, roleId);
    auto const normalizedNewColor =
        winrt::Windows::UI::Color{255, color.R, color.G, color.B};
    if (ThemeColorHex(currentColor) == ThemeColorHex(normalizedNewColor))
    {
        return false;
    }

    if (!IsCustomThemeActive())
    {
        m_themeCustomBasePresetId = NormalizeThemePresetId(m_themePresetId);
        if (m_themeCustomBasePresetId == kAppThemePresetCustom ||
            m_themeCustomBasePresetId.empty())
        {
            m_themeCustomBasePresetId = std::wstring{kAppThemePresetMidnightGold};
        }
        m_customThemePalette = currentPalette;
        m_themePresetId = std::wstring{kAppThemePresetCustom};
    }

    return SetThemeColorForRole(&m_customThemePalette, roleId, normalizedNewColor);
}

std::wstring ShellThemeCoordinator::ResetCustomThemeToBasePreset()
{
    auto basePresetId = NormalizeThemePresetId(m_themeCustomBasePresetId);
    if (basePresetId == kAppThemePresetCustom || basePresetId.empty())
    {
        basePresetId = std::wstring{kAppThemePresetMidnightGold};
    }

    m_customThemePalette = AppThemePaletteForPreset(basePresetId);
    (void)ApplyPresetSelection(basePresetId);
    return basePresetId;
}

bool ShellThemeCoordinator::IsEditableThemeRole(std::wstring_view roleId) const noexcept
{
    return IsEditableThemeRoleId(roleId);
}

std::optional<winrt::Windows::UI::Color> ShellThemeCoordinator::TryEditableThemeRoleColor(
    std::wstring_view roleId) const
{
    if (!IsEditableThemeRole(roleId))
    {
        return std::nullopt;
    }

    return ThemeColorForRole(ResolvedThemePalette(), roleId);
}

std::optional<std::wstring> ShellThemeCoordinator::TryEditableThemeRoleHex(
    std::wstring_view roleId) const
{
    auto const color = TryEditableThemeRoleColor(roleId);
    if (!color.has_value())
    {
        return std::nullopt;
    }

    return ThemeColorHex(*color);
}

std::wstring ShellThemeCoordinator::ThemeColorHexForRole(std::wstring_view roleId) const
{
    return ThemeColorHex(ThemeColorForRole(ResolvedThemePalette(), roleId));
}
} // namespace Stereo2Spatial
