#include "pch.h"
#include "AppTheme.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <iomanip>
#include <sstream>
#include <unordered_map>

#include <winrt/Microsoft.UI.Xaml.Media.h>

using namespace winrt;

namespace Stereo2Spatial
{
namespace
{
using winrt::Microsoft::UI::Xaml::Media::GradientStop;
using winrt::Microsoft::UI::Xaml::Media::GradientStopCollection;
using winrt::Microsoft::UI::Xaml::Media::LinearGradientBrush;
using winrt::Microsoft::UI::Xaml::Media::SolidColorBrush;
using winrt::Windows::UI::Color;

std::unordered_map<std::wstring, SolidColorBrush> g_ownedSolidBrushes;
std::unordered_map<std::wstring, LinearGradientBrush> g_ownedLinearBrushes;

Color MakeColor(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255)
{
    return Color{alpha, red, green, blue};
}

Color WithAlpha(Color const& color, uint8_t alpha)
{
    return Color{alpha, color.R, color.G, color.B};
}

uint8_t BlendChannel(uint8_t from, uint8_t to, double amount)
{
    auto const clamped = std::clamp(amount, 0.0, 1.0);
    auto const blended = static_cast<int>(std::lround(
        static_cast<double>(from) +
        (static_cast<double>(to) - static_cast<double>(from)) * clamped));
    return static_cast<uint8_t>(std::clamp(blended, 0, 255));
}

Color BlendColors(Color const& base, Color const& overlay, double amount)
{
    return MakeColor(
        BlendChannel(base.R, overlay.R, amount),
        BlendChannel(base.G, overlay.G, amount),
        BlendChannel(base.B, overlay.B, amount),
        BlendChannel(base.A, overlay.A, amount));
}

AppThemePalette MidnightGoldPalette()
{
    return AppThemePalette{
        MakeColor(0x09, 0x09, 0x09),
        MakeColor(0x15, 0x15, 0x15),
        MakeColor(0x1d, 0x1b, 0x18),
        MakeColor(0x10, 0x10, 0x10),
        MakeColor(0xd2, 0xa4, 0x4a),
        MakeColor(0xe8, 0xc7, 0x89),
        MakeColor(0xf5, 0xef, 0xe3),
        MakeColor(0xab, 0x9f, 0x8d),
        MakeColor(0x40, 0x34, 0x27),
    };
}

AppThemePalette VerdantForgePalette()
{
    return AppThemePalette{
        MakeColor(0x08, 0x11, 0x0e),
        MakeColor(0x11, 0x21, 0x1c),
        MakeColor(0x17, 0x31, 0x26),
        MakeColor(0x0c, 0x19, 0x15),
        MakeColor(0xd8, 0xb2, 0x6e),
        MakeColor(0xe7, 0xd6, 0xaf),
        MakeColor(0xf5, 0xef, 0xe0),
        MakeColor(0x8f, 0xa7, 0x9e),
        MakeColor(0x29, 0x44, 0x3b),
    };
}

AppThemePalette CarbonBluePalette()
{
    return AppThemePalette{
        MakeColor(0x09, 0x0b, 0x10),
        MakeColor(0x14, 0x19, 0x25),
        MakeColor(0x1a, 0x22, 0x31),
        MakeColor(0x0f, 0x13, 0x1d),
        MakeColor(0x7e, 0xa7, 0xe5),
        MakeColor(0xb9, 0xd3, 0xf4),
        MakeColor(0xf3, 0xf6, 0xfb),
        MakeColor(0x93, 0xa1, 0xb8),
        MakeColor(0x33, 0x40, 0x55),
    };
}

std::array<AppThemePresetDefinition, 3> const& BuiltInPresets()
{
    static const std::array<AppThemePresetDefinition, 3> kBuiltInPresets{
        AppThemePresetDefinition{
            kAppThemePresetMidnightGold,
            L"Midnight Gold",
            L"Black and gold with warm contrast for the main production theme.",
            MidnightGoldPalette()},
        AppThemePresetDefinition{
            kAppThemePresetVerdantForge,
            L"Verdant Forge",
            L"The earlier forest-studio palette retained as an optional preset.",
            VerdantForgePalette()},
        AppThemePresetDefinition{
            kAppThemePresetCarbonBlue,
            L"Carbon Blue",
            L"A cooler graphite palette for users who prefer lower warmth.",
            CarbonBluePalette()},
    };
    return kBuiltInPresets;
}

std::wstring NormalizeToken(std::wstring_view value)
{
    std::wstring normalized(value);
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

AppThemePresetDefinition const* FindPresetDefinition(std::wstring_view presetId)
{
    auto const normalized = NormalizeToken(presetId);
    auto const found = std::find_if(
        BuiltInPresets().cbegin(),
        BuiltInPresets().cend(),
        [&normalized](AppThemePresetDefinition const& preset)
        {
            return NormalizeToken(preset.id) == normalized;
        });
    return found == BuiltInPresets().cend() ? nullptr : &(*found);
}

uint8_t ParseHexByte(std::wstring_view value, size_t offset, uint8_t fallback)
{
    if (offset + 2 > value.size())
    {
        return fallback;
    }

    auto parseDigit = [](wchar_t character) -> int
    {
        if (character >= L'0' && character <= L'9')
        {
            return character - L'0';
        }
        if (character >= L'a' && character <= L'f')
        {
            return character - L'a' + 10;
        }
        if (character >= L'A' && character <= L'F')
        {
            return character - L'A' + 10;
        }
        return -1;
    };

    auto const high = parseDigit(value[offset]);
    auto const low = parseDigit(value[offset + 1]);
    if (high < 0 || low < 0)
    {
        return fallback;
    }

    return static_cast<uint8_t>((high << 4) | low);
}

SolidColorBrush EnsureOwnedSolidBrush(
    winrt::Microsoft::UI::Xaml::ResourceDictionary const& resources,
    std::wstring_view key,
    Color const& color)
{
    auto const keyString = std::wstring{key};
    auto const boxedKey = box_value(hstring{key});
    auto found = g_ownedSolidBrushes.find(keyString);
    if (found == g_ownedSolidBrushes.end() || !found->second)
    {
        auto const brush = SolidColorBrush{color};
        resources.Insert(boxedKey, brush);
        g_ownedSolidBrushes.insert_or_assign(keyString, brush);
        return brush;
    }

    auto brush = found->second;
    if (brush.Color() != color)
    {
        brush.Color(color);
    }

    return brush;
}

SolidColorBrush SetSolidBrush(
    winrt::Microsoft::UI::Xaml::ResourceDictionary const& resources,
    std::wstring_view key,
    Color const& color)
{
    auto const boxedKey = box_value(hstring{key});
    auto const brush = SolidColorBrush{color};
    resources.Insert(boxedKey, brush);
    return brush;
}

LinearGradientBrush EnsureOwnedLinearBrush(
    winrt::Microsoft::UI::Xaml::ResourceDictionary const& resources,
    std::wstring_view key,
    winrt::Windows::Foundation::Point const& startPoint,
    winrt::Windows::Foundation::Point const& endPoint,
    std::array<Color, 3> const& colors,
    std::array<double, 3> const& offsets)
{
    auto const keyString = std::wstring{key};
    auto const boxedKey = box_value(hstring{key});
    auto found = g_ownedLinearBrushes.find(keyString);
    if (found == g_ownedLinearBrushes.end() || !found->second)
    {
        auto const brush = LinearGradientBrush{};
        resources.Insert(boxedKey, brush);
        g_ownedLinearBrushes.insert_or_assign(keyString, brush);
        found = g_ownedLinearBrushes.find(keyString);
    }

    auto brush = found->second;
    brush.StartPoint(startPoint);
    brush.EndPoint(endPoint);
    auto stops = GradientStopCollection{};
    for (size_t index = 0; index < colors.size(); ++index)
    {
        GradientStop stop;
        stop.Color(colors[index]);
        stop.Offset(offsets[index]);
        stops.Append(stop);
    }
    brush.GradientStops(stops);
    return brush;
}
} // namespace

std::wstring NormalizeThemePresetId(std::wstring_view presetId)
{
    auto const normalized = NormalizeToken(presetId);
    if (normalized == NormalizeToken(kAppThemePresetCustom))
    {
        return std::wstring{kAppThemePresetCustom};
    }

    auto const definition = FindPresetDefinition(normalized);
    return definition != nullptr
               ? std::wstring{definition->id}
               : std::wstring{kAppThemePresetMidnightGold};
}

AppThemePalette DefaultAppThemePalette()
{
    return MidnightGoldPalette();
}

AppThemePalette AppThemePaletteForPreset(std::wstring_view presetId)
{
    auto const definition = FindPresetDefinition(NormalizeThemePresetId(presetId));
    return definition != nullptr ? definition->palette : DefaultAppThemePalette();
}

std::wstring AppThemePresetDisplayName(std::wstring_view presetId)
{
    if (NormalizeThemePresetId(presetId) == kAppThemePresetCustom)
    {
        return L"Custom";
    }

    auto const definition = FindPresetDefinition(NormalizeThemePresetId(presetId));
    return definition != nullptr
               ? std::wstring{definition->displayName}
               : std::wstring{L"Midnight Gold"};
}

std::wstring AppThemePresetDescription(std::wstring_view presetId)
{
    if (NormalizeThemePresetId(presetId) == kAppThemePresetCustom)
    {
        return L"A user-edited palette derived from one of the built-in themes.";
    }

    auto const definition = FindPresetDefinition(NormalizeThemePresetId(presetId));
    return definition != nullptr
               ? std::wstring{definition->description}
               : std::wstring{L"Black and gold with warm contrast for the main production theme."};
}

Color ThemeColorForRole(AppThemePalette const& palette, std::wstring_view roleId)
{
    auto const normalized = NormalizeToken(roleId);
    if (normalized == L"ink")
    {
        return palette.ink;
    }
    if (normalized == L"surface")
    {
        return palette.surface;
    }
    if (normalized == L"surface_raised")
    {
        return palette.surfaceRaised;
    }
    if (normalized == L"surface_quiet")
    {
        return palette.surfaceQuiet;
    }
    if (normalized == L"accent")
    {
        return palette.accent;
    }
    if (normalized == L"accent_soft")
    {
        return palette.accentSoft;
    }
    if (normalized == L"text_strong")
    {
        return palette.textStrong;
    }
    if (normalized == L"text_muted")
    {
        return palette.textMuted;
    }
    if (normalized == L"border_tone")
    {
        return palette.borderTone;
    }

    return palette.accent;
}

bool SetThemeColorForRole(
    AppThemePalette* palette,
    std::wstring_view roleId,
    Color const& color)
{
    if (palette == nullptr)
    {
        return false;
    }

    auto const normalized = NormalizeToken(roleId);
    if (normalized == L"ink")
    {
        palette->ink = WithAlpha(color, 255);
        return true;
    }
    if (normalized == L"surface")
    {
        palette->surface = WithAlpha(color, 255);
        return true;
    }
    if (normalized == L"surface_raised")
    {
        palette->surfaceRaised = WithAlpha(color, 255);
        return true;
    }
    if (normalized == L"surface_quiet")
    {
        palette->surfaceQuiet = WithAlpha(color, 255);
        return true;
    }
    if (normalized == L"accent")
    {
        palette->accent = WithAlpha(color, 255);
        return true;
    }
    if (normalized == L"accent_soft")
    {
        palette->accentSoft = WithAlpha(color, 255);
        return true;
    }
    if (normalized == L"text_strong")
    {
        palette->textStrong = WithAlpha(color, 255);
        return true;
    }
    if (normalized == L"text_muted")
    {
        palette->textMuted = WithAlpha(color, 255);
        return true;
    }
    if (normalized == L"border_tone")
    {
        palette->borderTone = WithAlpha(color, 255);
        return true;
    }

    return false;
}

std::wstring ThemeColorHex(Color const& color)
{
    std::wstringstream stream;
    stream << L'#'
           << std::uppercase
           << std::setfill(L'0')
           << std::hex
           << std::setw(2) << static_cast<int>(color.R)
           << std::setw(2) << static_cast<int>(color.G)
           << std::setw(2) << static_cast<int>(color.B);
    return stream.str();
}

Color ThemeColorFromHex(std::wstring_view hexValue, Color const& fallback)
{
    auto normalized = std::wstring(hexValue);
    normalized.erase(
        std::remove_if(
            normalized.begin(),
            normalized.end(),
            [](wchar_t character)
            {
                return std::iswspace(character) != 0;
            }),
        normalized.end());

    if (!normalized.empty() && normalized.front() == L'#')
    {
        normalized.erase(normalized.begin());
    }

    if (normalized.size() == 6)
    {
        return MakeColor(
            ParseHexByte(normalized, 0, fallback.R),
            ParseHexByte(normalized, 2, fallback.G),
            ParseHexByte(normalized, 4, fallback.B));
    }

    if (normalized.size() == 8)
    {
        return Color{
            ParseHexByte(normalized, 0, fallback.A),
            ParseHexByte(normalized, 2, fallback.R),
            ParseHexByte(normalized, 4, fallback.G),
            ParseHexByte(normalized, 6, fallback.B)};
    }

    return fallback;
}

void EnsureThemeResources(winrt::Microsoft::UI::Xaml::ResourceDictionary const& resources)
{
    ApplyThemeResources(resources, DefaultAppThemePalette());
}

void ApplyThemeResources(
    winrt::Microsoft::UI::Xaml::ResourceDictionary const& resources,
    AppThemePalette const& palette)
{
    auto const accentSubtle = WithAlpha(palette.accent, 0x28);
    auto const accentBand = WithAlpha(palette.accent, 0x34);
    auto const accentSoftBand = WithAlpha(palette.accentSoft, 0x22);
    auto const pageBackground = WithAlpha(BlendColors(palette.ink, palette.surfaceQuiet, 0.18), 0xF6);
    auto const quietSurface = BlendColors(palette.surfaceQuiet, palette.surfaceRaised, 0.18);
    auto const heroSurface = BlendColors(palette.surfaceRaised, palette.surface, 0.32);
    auto const panelStroke = BlendColors(palette.borderTone, palette.accent, 0.18);
    auto const controlFillSecondary = BlendColors(palette.surfaceQuiet, palette.surfaceRaised, 0.35);
    auto const controlStrokeSecondary = BlendColors(palette.borderTone, palette.surfaceRaised, 0.28);
    auto const accentPressed = BlendColors(palette.accent, palette.ink, 0.22);
    auto const accentDisabled = WithAlpha(BlendColors(palette.accent, palette.surfaceRaised, 0.58), 0x72);
    auto const onAccentDisabled = WithAlpha(BlendColors(palette.ink, palette.textStrong, 0.3), 0x72);
    auto const controlTrackFill = BlendColors(quietSurface, panelStroke, 0.55);
    auto const controlTrackFillPointerOver = BlendColors(controlTrackFill, palette.textMuted, 0.16);
    auto const controlTrackFillPressed = BlendColors(controlTrackFill, palette.textMuted, 0.24);
    auto const controlTrackFillDisabled = WithAlpha(controlTrackFill, 0x88);
    auto const toggleOffFill = BlendColors(quietSurface, panelStroke, 0.42);
    auto const toggleOffFillPointerOver = BlendColors(toggleOffFill, palette.textMuted, 0.18);
    auto const toggleOffFillPressed = BlendColors(toggleOffFill, palette.textMuted, 0.28);
    auto const toggleOffFillDisabled = WithAlpha(toggleOffFill, 0x78);

    EnsureOwnedSolidBrush(resources, L"AppThemeInkBrush", palette.ink);
    EnsureOwnedSolidBrush(resources, L"AppThemeSurfaceBrush", palette.surface);
    EnsureOwnedSolidBrush(resources, L"AppThemeSurfaceRaisedBrush", palette.surfaceRaised);
    EnsureOwnedSolidBrush(resources, L"AppThemeSurfaceQuietBrush", quietSurface);
    EnsureOwnedSolidBrush(resources, L"AppThemeAccentBrush", palette.accent);
    EnsureOwnedSolidBrush(resources, L"AppThemeAccentSoftBrush", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"AppThemeTextStrongBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"AppThemeTextMutedBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"AppThemeBorderBrush", panelStroke);
    EnsureOwnedSolidBrush(resources, L"AppThemeAccentSubtleBrush", accentSubtle);
    EnsureOwnedSolidBrush(resources, L"AppThemeAccentBorderBrush", BlendColors(panelStroke, palette.accent, 0.42));
    EnsureOwnedSolidBrush(resources, L"AppThemeHeroSurfaceBrush", heroSurface);
    EnsureOwnedSolidBrush(resources, L"AppThemeQuietSurfaceBrush", quietSurface);

    EnsureOwnedLinearBrush(
        resources,
        L"AppThemeShellBackgroundBrush",
        {0.0f, 0.0f},
        {1.0f, 1.0f},
        {
            pageBackground,
            BlendColors(pageBackground, palette.surfaceQuiet, 0.45),
            WithAlpha(palette.ink, 0xFB),
        },
        {0.0, 0.42, 1.0});
    EnsureOwnedLinearBrush(
        resources,
        L"AppThemeAmbientBandBrush",
        {0.0f, 0.5f},
        {1.0f, 0.5f},
        {
            accentBand,
            WithAlpha(BlendColors(palette.accent, palette.accentSoft, 0.35), 0x18),
            MakeColor(palette.accent.R, palette.accent.G, palette.accent.B, 0x00),
        },
        {0.0, 0.4, 1.0});
    EnsureOwnedLinearBrush(
        resources,
        L"AppThemeAmbientBandSoftBrush",
        {0.0f, 0.0f},
        {1.0f, 1.0f},
        {
            accentSoftBand,
            WithAlpha(palette.accentSoft, 0x10),
            MakeColor(palette.accentSoft.R, palette.accentSoft.G, palette.accentSoft.B, 0x00),
        },
        {0.0, 0.55, 1.0});
    EnsureOwnedLinearBrush(
        resources,
        L"AppThemeHeroPanelBrush",
        {0.0f, 0.0f},
        {1.0f, 1.0f},
        {
            heroSurface,
            BlendColors(heroSurface, palette.surface, 0.55),
            palette.surface,
        },
        {0.0, 0.5, 1.0});

    SetSolidBrush(resources, L"ApplicationPageBackgroundThemeBrush", pageBackground);
    SetSolidBrush(resources, L"LayerFillColorDefaultBrush", palette.surface);
    SetSolidBrush(resources, L"LayerFillColorAltBrush", quietSurface);
    SetSolidBrush(resources, L"CardBackgroundFillColorDefaultBrush", palette.surface);
    SetSolidBrush(resources, L"CardBackgroundFillColorSecondaryBrush", heroSurface);
    SetSolidBrush(resources, L"ControlFillColorDefaultBrush", quietSurface);
    SetSolidBrush(resources, L"ControlFillColorSecondaryBrush", controlFillSecondary);
    SetSolidBrush(resources, L"ControlFillColorInputActiveBrush", heroSurface);
    SetSolidBrush(resources, L"ControlStrongFillColorDefaultBrush", palette.accent);
    SetSolidBrush(resources, L"ControlStrongFillColorDisabledBrush", WithAlpha(palette.textMuted, 0x55));
    SetSolidBrush(resources, L"ControlStrokeColorDefaultBrush", panelStroke);
    SetSolidBrush(resources, L"ControlStrokeColorSecondaryBrush", controlStrokeSecondary);
    SetSolidBrush(resources, L"SurfaceStrokeColorDefaultBrush", panelStroke);
    SetSolidBrush(resources, L"SurfaceStrokeColorFlyoutBrush", panelStroke);
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundBaseHighBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundAltHighBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundBaseMediumBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundBaseMediumHighBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundBaseMediumLowBrush", WithAlpha(palette.textMuted, 0xD9));
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundChromeHighBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundChromeMediumBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundChromeDisabledLowBrush", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundChromeWhiteBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SystemControlForegroundChromeGrayBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"SystemControlHighlightAltBaseHighBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SystemControlHighlightBaseHighBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SystemControlHighlightAccentBrush", palette.accent);
    EnsureOwnedSolidBrush(resources, L"SystemControlHyperlinkBaseHighBrush", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"SystemControlPageTextBaseHighBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SystemControlPageTextBaseMediumBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"SystemControlPageTextChromeBlackMediumLowBrush", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"SystemControlDisabledBaseMediumLowBrush", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"TextFillColorPrimaryBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TextFillColorSecondaryBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TextFillColorTertiaryBrush", WithAlpha(palette.textMuted, 0xD9));
    EnsureOwnedSolidBrush(resources, L"TextFillColorDisabledBrush", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"TextControlPlaceholderForeground", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TextControlPlaceholderForegroundPointerOver", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TextControlPlaceholderForegroundFocused", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TextControlPlaceholderForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"TextControlHeaderForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TextControlHeaderForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"TextControlButtonForeground", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TextControlButtonForegroundPointerOver", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TextControlButtonForegroundPressed", WithAlpha(palette.textMuted, 0xD9));
    EnsureOwnedSolidBrush(resources, L"SystemControlDescriptionTextForegroundBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ButtonForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ButtonForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ButtonForegroundPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ButtonForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"SubtleButtonForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SubtleButtonForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"SubtleButtonForegroundPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"SubtleButtonForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchContentForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchContentForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchHeaderForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchHeaderForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchFillOff", toggleOffFill);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchFillOffPointerOver", toggleOffFillPointerOver);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchFillOffPressed", toggleOffFillPressed);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchFillOffDisabled", toggleOffFillDisabled);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchStrokeOff", panelStroke);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchStrokeOffPointerOver", panelStroke);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchStrokeOffPressed", BlendColors(panelStroke, palette.textMuted, 0.18));
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchStrokeOffDisabled", WithAlpha(panelStroke, 0x78));
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchFillOn", palette.accent);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchFillOnPointerOver", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchFillOnPressed", accentPressed);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchFillOnDisabled", accentDisabled);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchStrokeOn", palette.accent);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchStrokeOnPointerOver", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchStrokeOnPressed", accentPressed);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchStrokeOnDisabled", accentDisabled);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobFillOff", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobFillOffPointerOver", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobFillOffPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobFillOffDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobFillOn", palette.ink);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobFillOnPointerOver", palette.ink);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobFillOnPressed", palette.ink);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobFillOnDisabled", onAccentDisabled);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchKnobStrokeOn", panelStroke);
    EnsureOwnedSolidBrush(resources, L"SliderThumbBackground", palette.accent);
    EnsureOwnedSolidBrush(resources, L"SliderThumbBackgroundPointerOver", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"SliderThumbBackgroundPressed", accentPressed);
    EnsureOwnedSolidBrush(resources, L"SliderThumbBackgroundDisabled", accentDisabled);
    EnsureOwnedSolidBrush(resources, L"SliderTrackFill", controlTrackFill);
    EnsureOwnedSolidBrush(resources, L"SliderTrackFillPointerOver", controlTrackFillPointerOver);
    EnsureOwnedSolidBrush(resources, L"SliderTrackFillPressed", controlTrackFillPressed);
    EnsureOwnedSolidBrush(resources, L"SliderTrackFillDisabled", controlTrackFillDisabled);
    EnsureOwnedSolidBrush(resources, L"SliderTrackValueFill", palette.accent);
    EnsureOwnedSolidBrush(resources, L"SliderTrackValueFillPointerOver", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"SliderTrackValueFillPressed", accentPressed);
    EnsureOwnedSolidBrush(resources, L"SliderTrackValueFillDisabled", accentDisabled);
    EnsureOwnedSolidBrush(resources, L"SliderTickBarFill", controlTrackFill);
    EnsureOwnedSolidBrush(resources, L"SliderTickBarFillDisabled", controlTrackFillDisabled);
    EnsureOwnedSolidBrush(resources, L"SliderInlineTickBarFill", BlendColors(controlTrackFill, palette.accent, 0.4));
    EnsureOwnedSolidBrush(resources, L"SliderThumbBorderBrush", panelStroke);
    EnsureOwnedSolidBrush(resources, L"SliderOuterThumbBackground", heroSurface);
    EnsureOwnedSolidBrush(resources, L"SliderThumbBackgroundThemeBrush", palette.accent);
    EnsureOwnedSolidBrush(resources, L"SliderThumbPointerOverBackgroundThemeBrush", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"SliderThumbPressedBackgroundThemeBrush", accentPressed);
    EnsureOwnedSolidBrush(resources, L"SliderThumbDisabledBackgroundThemeBrush", accentDisabled);
    EnsureOwnedSolidBrush(resources, L"SliderThumbBorderThemeBrush", panelStroke);
    EnsureOwnedSolidBrush(resources, L"SliderThumbPointerOverBorderThemeBrush", panelStroke);
    EnsureOwnedSolidBrush(resources, L"SliderThumbPressedBorderThemeBrush", panelStroke);
    EnsureOwnedSolidBrush(resources, L"SliderTrackBackgroundThemeBrush", controlTrackFill);
    EnsureOwnedSolidBrush(resources, L"SliderTrackPointerOverBackgroundThemeBrush", controlTrackFillPointerOver);
    EnsureOwnedSolidBrush(resources, L"SliderTrackPressedBackgroundThemeBrush", controlTrackFillPressed);
    EnsureOwnedSolidBrush(resources, L"SliderTrackDisabledBackgroundThemeBrush", controlTrackFillDisabled);
    EnsureOwnedSolidBrush(resources, L"SliderTrackDecreaseBackgroundThemeBrush", palette.accent);
    EnsureOwnedSolidBrush(resources, L"SliderTrackDecreasePointerOverBackgroundThemeBrush", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"SliderTrackDecreasePressedBackgroundThemeBrush", accentPressed);
    EnsureOwnedSolidBrush(resources, L"SliderTrackDecreaseDisabledBackgroundThemeBrush", accentDisabled);
    EnsureOwnedSolidBrush(resources, L"ProgressBarForeground", palette.accent);
    EnsureOwnedSolidBrush(resources, L"ProgressBarBackground", controlTrackFill);
    EnsureOwnedSolidBrush(resources, L"ProgressBarForegroundThemeBrush", palette.accent);
    EnsureOwnedSolidBrush(resources, L"ProgressBarIndeterminateForegroundThemeBrush", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"ProgressBarBackgroundThemeBrush", controlTrackFill);
    EnsureOwnedSolidBrush(resources, L"ProgressRingForegroundThemeBrush", palette.accent);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundChecked", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundCheckedPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundCheckedPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundCheckedDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundSelected", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundSelectedPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundSelectedPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemForegroundSelectedDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"TopNavigationViewItemForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TopNavigationViewItemForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TopNavigationViewItemForegroundPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TopNavigationViewItemForegroundSelected", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TopNavigationViewItemForegroundSelectedPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TopNavigationViewItemForegroundSelectedPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TopNavigationViewItemForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"NavigationViewButtonForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"NavigationViewButtonForegroundPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"NavigationViewButtonForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"NavigationViewSelectionIndicatorForeground", palette.accent);
    EnsureOwnedSolidBrush(resources, L"ListViewItemForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ListViewItemForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ListViewItemForegroundPressed", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ListViewItemForegroundSelected", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ListViewItemForegroundSelectedPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ListViewItemForegroundSelectedPressed", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ListViewItemDragForeground", palette.ink);
    EnsureOwnedSolidBrush(resources, L"ListViewItemDragForegroundThemeBrush", palette.ink);
    EnsureOwnedSolidBrush(resources, L"ListViewItemOverlayForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ListViewItemOverlaySecondaryForegroundThemeBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ListViewItemSelectedForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"GridViewItemForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"GridViewItemForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"GridViewItemForegroundSelected", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"GridViewItemDragForeground", palette.ink);
    EnsureOwnedSolidBrush(resources, L"TextBoxPlaceholderTextThemeBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TextBoxForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ButtonForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"BackButtonForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"RepeatButtonForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ToggleButtonForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ToggleSwitchHeaderForegroundThemeBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxPlaceholderTextForegroundThemeBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ComboBoxForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxForegroundPressed", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"ComboBoxForegroundFocused", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxForegroundFocusedPressed", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxHeaderForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxHeaderForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"ComboBoxPlaceHolderForeground", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ComboBoxPlaceHolderForegroundPointerOver", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ComboBoxPlaceHolderForegroundPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ComboBoxPlaceHolderForegroundFocused", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ComboBoxPlaceHolderForegroundFocusedPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ComboBoxDropDownForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxDropDownGlyphForeground", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ComboBoxEditableDropDownGlyphForeground", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"ComboBoxDropDownGlyphForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"ComboBoxDropDownGlyphForegroundFocused", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"ComboBoxDropDownGlyphForegroundFocusedPressed", palette.textStrong);
    SetSolidBrush(resources, L"AppBarForeground", palette.textStrong);
    SetSolidBrush(resources, L"AppBarEllipsisButtonForeground", palette.textStrong);
    SetSolidBrush(resources, L"AppBarEllipsisButtonForegroundPressed", palette.textStrong);
    SetSolidBrush(resources, L"CommandBarForeground", palette.textStrong);
    SetSolidBrush(resources, L"CommandBarFlyoutForeground", palette.textStrong);
    SetSolidBrush(resources, L"CommandBarFlyoutAppBarButtonForeground", palette.textStrong);
    SetSolidBrush(resources, L"CommandBarFlyoutAppBarButtonForegroundPointerOver", palette.textStrong);
    SetSolidBrush(resources, L"CommandBarFlyoutAppBarButtonForegroundPressed", palette.textMuted);
    SetSolidBrush(resources, L"CommandBarFlyoutAppBarButtonForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    SetSolidBrush(resources, L"CommandBarFlyoutAppBarButtonKeyboardTextLabelForeground", palette.textMuted);
    SetSolidBrush(resources, L"CommandBarFlyoutAppBarButtonKeyboardTextLabelForegroundPointerOver", palette.textMuted);
    SetSolidBrush(resources, L"CommandBarFlyoutAppBarButtonKeyboardTextLabelForegroundPressed", WithAlpha(palette.textMuted, 0xD9));
    EnsureOwnedSolidBrush(resources, L"NavigationViewItemHeaderForeground", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TitleBarForegroundBrush", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TitleBarDeactivatedForegroundBrush", WithAlpha(palette.textMuted, 0xD9));
    EnsureOwnedSolidBrush(resources, L"TitleBarSubtitleForegroundBrush", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TitleBarSubtitleDeactivatedForegroundBrush", WithAlpha(palette.textMuted, 0xD9));
    EnsureOwnedSolidBrush(resources, L"TitleBarBackButtonForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TitleBarBackButtonForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TitleBarBackButtonForegroundPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TitleBarBackButtonForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"TitleBarPaneToggleButtonForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TitleBarPaneToggleButtonForegroundPointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"TitleBarPaneToggleButtonForegroundPressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"TitleBarPaneToggleButtonForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"TitleBarPaneToggleForegroundDisabled", WithAlpha(palette.textMuted, 0x88));
    EnsureOwnedSolidBrush(resources, L"WindowCaptionForeground", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"WindowCaptionButtonStroke", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"WindowCaptionButtonStrokePointerOver", palette.textStrong);
    EnsureOwnedSolidBrush(resources, L"WindowCaptionButtonStrokePressed", palette.textMuted);
    EnsureOwnedSolidBrush(resources, L"AccentFillColorDefaultBrush", palette.accent);
    EnsureOwnedSolidBrush(resources, L"AccentFillColorSecondaryBrush", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"AccentFillColorTertiaryBrush", accentPressed);
    EnsureOwnedSolidBrush(resources, L"AccentFillColorDisabledBrush", accentDisabled);
    EnsureOwnedSolidBrush(resources, L"AccentTextFillColorPrimaryBrush", palette.accentSoft);
    EnsureOwnedSolidBrush(resources, L"TextOnAccentFillColorPrimaryBrush", palette.ink);
    EnsureOwnedSolidBrush(resources, L"TextOnAccentFillColorSecondaryBrush", BlendColors(palette.ink, palette.textStrong, 0.25));
    EnsureOwnedSolidBrush(resources, L"TextOnAccentFillColorDisabledBrush", onAccentDisabled);
    SetSolidBrush(resources, L"SubtleFillColorSecondaryBrush", WithAlpha(palette.accentSoft, 0x18));
}
} // namespace Stereo2Spatial
