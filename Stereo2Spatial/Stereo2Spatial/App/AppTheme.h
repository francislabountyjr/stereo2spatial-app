#pragma once

#include <array>
#include <string>
#include <string_view>

#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Windows.UI.h>

namespace Stereo2Spatial
{
inline constexpr std::wstring_view kAppThemePresetMidnightGold = L"midnight-gold";
inline constexpr std::wstring_view kAppThemePresetVerdantForge = L"verdant-forge";
inline constexpr std::wstring_view kAppThemePresetCarbonBlue = L"carbon-blue";
inline constexpr std::wstring_view kAppThemePresetCustom = L"custom";

inline constexpr std::array<std::wstring_view, 9> kEditableAppThemeRoleIds{
    L"ink",
    L"surface",
    L"surface_raised",
    L"surface_quiet",
    L"accent",
    L"accent_soft",
    L"text_strong",
    L"text_muted",
    L"border_tone",
};

struct AppThemePalette
{
    winrt::Windows::UI::Color ink;
    winrt::Windows::UI::Color surface;
    winrt::Windows::UI::Color surfaceRaised;
    winrt::Windows::UI::Color surfaceQuiet;
    winrt::Windows::UI::Color accent;
    winrt::Windows::UI::Color accentSoft;
    winrt::Windows::UI::Color textStrong;
    winrt::Windows::UI::Color textMuted;
    winrt::Windows::UI::Color borderTone;
};

struct AppThemePresetDefinition
{
    std::wstring_view id;
    std::wstring_view displayName;
    std::wstring_view description;
    AppThemePalette palette;
};

std::wstring NormalizeThemePresetId(std::wstring_view presetId);
AppThemePalette DefaultAppThemePalette();
AppThemePalette AppThemePaletteForPreset(std::wstring_view presetId);
std::wstring AppThemePresetDisplayName(std::wstring_view presetId);
std::wstring AppThemePresetDescription(std::wstring_view presetId);
winrt::Windows::UI::Color ThemeColorForRole(AppThemePalette const& palette, std::wstring_view roleId);
bool SetThemeColorForRole(
    AppThemePalette* palette,
    std::wstring_view roleId,
    winrt::Windows::UI::Color const& color);
std::wstring ThemeColorHex(winrt::Windows::UI::Color const& color);
winrt::Windows::UI::Color ThemeColorFromHex(
    std::wstring_view hexValue,
    winrt::Windows::UI::Color const& fallback);
void EnsureThemeResources(winrt::Microsoft::UI::Xaml::ResourceDictionary const& resources);
void ApplyThemeResources(
    winrt::Microsoft::UI::Xaml::ResourceDictionary const& resources,
    AppThemePalette const& palette);
} // namespace Stereo2Spatial
