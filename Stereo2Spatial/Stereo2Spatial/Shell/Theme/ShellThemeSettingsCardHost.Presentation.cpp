#include "pch.h"

#include "Shell/Theme/ShellThemeSettingsCardHost.h"

using namespace winrt;
using namespace Windows::UI;

namespace winrt::Stereo2Spatial::implementation
{
bool ShellThemeSettingsCardHost::CanResetCustomTheme() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator.CanResetCustomTheme();
        }
    }

    return false;
}

int32_t ShellThemeSettingsCardHost::ThemePresetSelectionIndex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator.PresetSelectionIndex();
        }
    }

    return 0;
}

Color ShellThemeSettingsCardHost::ThemeInkColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"ink")
                .value_or(Color{});
        }
    }

    return Color{};
}

Color ShellThemeSettingsCardHost::ThemeSurfaceColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"surface")
                .value_or(Color{});
        }
    }

    return Color{};
}

Color ShellThemeSettingsCardHost::ThemeSurfaceRaisedColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"surface_raised")
                .value_or(Color{});
        }
    }

    return Color{};
}

Color ShellThemeSettingsCardHost::ThemeSurfaceQuietColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"surface_quiet")
                .value_or(Color{});
        }
    }

    return Color{};
}

Color ShellThemeSettingsCardHost::ThemeAccentColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"accent")
                .value_or(Color{});
        }
    }

    return Color{};
}

Color ShellThemeSettingsCardHost::ThemeAccentSoftColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"accent_soft")
                .value_or(Color{});
        }
    }

    return Color{};
}

Color ShellThemeSettingsCardHost::ThemeTextStrongColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"text_strong")
                .value_or(Color{});
        }
    }

    return Color{};
}

Color ShellThemeSettingsCardHost::ThemeTextMutedColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"text_muted")
                .value_or(Color{});
        }
    }

    return Color{};
}

Color ShellThemeSettingsCardHost::ThemeBorderToneColor() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->themeCoordinator
                .TryEditableThemeRoleColor(L"border_tone")
                .value_or(Color{});
        }
    }

    return Color{};
}

hstring ShellThemeSettingsCardHost::ThemeInkHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex =
                configurationDomainState->themeCoordinator.TryEditableThemeRoleHex(L"ink");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}

hstring ShellThemeSettingsCardHost::ThemeSurfaceHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex =
                configurationDomainState->themeCoordinator.TryEditableThemeRoleHex(L"surface");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}

hstring ShellThemeSettingsCardHost::ThemeSurfaceRaisedHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex = configurationDomainState->themeCoordinator
                                          .TryEditableThemeRoleHex(L"surface_raised");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}

hstring ShellThemeSettingsCardHost::ThemeSurfaceQuietHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex = configurationDomainState->themeCoordinator
                                          .TryEditableThemeRoleHex(L"surface_quiet");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}

hstring ShellThemeSettingsCardHost::ThemeAccentHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex =
                configurationDomainState->themeCoordinator.TryEditableThemeRoleHex(L"accent");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}

hstring ShellThemeSettingsCardHost::ThemeAccentSoftHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex = configurationDomainState->themeCoordinator
                                          .TryEditableThemeRoleHex(L"accent_soft");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}

hstring ShellThemeSettingsCardHost::ThemeTextStrongHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex = configurationDomainState->themeCoordinator
                                          .TryEditableThemeRoleHex(L"text_strong");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}

hstring ShellThemeSettingsCardHost::ThemeTextMutedHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex = configurationDomainState->themeCoordinator
                                          .TryEditableThemeRoleHex(L"text_muted");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}

hstring ShellThemeSettingsCardHost::ThemeBorderToneHex() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            auto const themeRoleHex = configurationDomainState->themeCoordinator
                                          .TryEditableThemeRoleHex(L"border_tone");
            return themeRoleHex.has_value()
                       ? hstring{*themeRoleHex}
                       : hstring{};
        }
    }

    return {};
}
} // namespace winrt::Stereo2Spatial::implementation
