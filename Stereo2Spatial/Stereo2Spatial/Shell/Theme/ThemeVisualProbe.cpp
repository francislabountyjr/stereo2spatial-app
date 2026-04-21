#include "pch.h"
#include "Shell/Theme/ThemeVisualProbe.h"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

#include <winrt/Microsoft.UI.Xaml.Automation.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Microsoft.UI.Xaml.Shapes.h>

using namespace winrt;

namespace
{
using winrt::Microsoft::UI::Xaml::DependencyObject;
using winrt::Microsoft::UI::Xaml::FrameworkElement;
using winrt::Microsoft::UI::Xaml::UIElement;
using winrt::Microsoft::UI::Xaml::Visibility;
using winrt::Microsoft::UI::Xaml::Controls::Border;
using winrt::Microsoft::UI::Xaml::Controls::Control;
using winrt::Microsoft::UI::Xaml::Controls::FontIcon;
using winrt::Microsoft::UI::Xaml::Controls::Panel;
using winrt::Microsoft::UI::Xaml::Controls::SymbolIcon;
using winrt::Microsoft::UI::Xaml::Controls::TextBlock;
using winrt::Microsoft::UI::Xaml::Media::Brush;
using winrt::Microsoft::UI::Xaml::Media::SolidColorBrush;
using winrt::Microsoft::UI::Xaml::Media::VisualTreeHelper;

std::wstring BrushColorHex(Brush const& brush)
{
    auto const solidBrush = brush.try_as<SolidColorBrush>();
    if (!solidBrush)
    {
        return L"none";
    }

    return ::Stereo2Spatial::ThemeColorHex(solidBrush.Color());
}

bool MatchesThemeForegroundColor(
    winrt::Windows::UI::Color const& actual,
    winrt::Windows::UI::Color const& expected)
{
    return actual.R == expected.R &&
           actual.G == expected.G &&
           actual.B == expected.B;
}

bool IsExpectedThemeForegroundColor(
    winrt::Windows::UI::Color const& color,
    ::Stereo2Spatial::AppThemePalette const& palette)
{
    return MatchesThemeForegroundColor(color, palette.textStrong) ||
           MatchesThemeForegroundColor(color, palette.textMuted) ||
           MatchesThemeForegroundColor(color, palette.accent) ||
           MatchesThemeForegroundColor(color, palette.accentSoft) ||
           MatchesThemeForegroundColor(color, palette.ink);
}

std::wstring NormalizeDiagnosticText(std::wstring_view value)
{
    std::wstring normalized;
    normalized.reserve(std::min<size_t>(value.size(), 48));
    for (auto const character : value)
    {
        if (character == L'\r' || character == L'\n' || character == L'\t')
        {
            normalized.push_back(L' ');
        }
        else
        {
            normalized.push_back(character);
        }
    }

    auto const first = normalized.find_first_not_of(L' ');
    if (first == std::wstring::npos)
    {
        return {};
    }

    auto const last = normalized.find_last_not_of(L' ');
    normalized = normalized.substr(first, last - first + 1);
    if (normalized.size() > 48)
    {
        normalized.resize(48);
    }

    return normalized;
}

std::wstring DiagnosticElementName(FrameworkElement const& element)
{
    return NormalizeDiagnosticText(element.Name().c_str());
}

bool IsPrivateUseGlyphOnly(std::wstring_view text)
{
    bool sawGlyph = false;
    for (auto const character : text)
    {
        if (character == L' ')
        {
            continue;
        }

        auto const codePoint = static_cast<char32_t>(character);
        auto const privateUse =
            (codePoint >= 0xE000 && codePoint <= 0xF8FF) ||
            (codePoint >= 0xF0000 && codePoint <= 0xFFFFD) ||
            (codePoint >= 0x100000 && codePoint <= 0x10FFFD);
        if (!privateUse)
        {
            return false;
        }

        sawGlyph = true;
    }

    return sawGlyph;
}

bool ShouldIgnoreThemeHoldoutLabel(std::wstring_view label)
{
    return label == L"Arrow" || IsPrivateUseGlyphOnly(label);
}

void AppendThemeHoldout(
    std::wstring_view type,
    std::wstring_view label,
    winrt::Windows::UI::Color const& color,
    std::vector<std::wstring>& holdouts)
{
    std::wstring entry{type};
    entry += L"[";
    entry += label;
    entry += L"]=";
    entry += ::Stereo2Spatial::ThemeColorHex(color);
    holdouts.push_back(std::move(entry));
}

void CollectThemeTextHoldouts(
    DependencyObject const& root,
    ::Stereo2Spatial::AppThemePalette const& palette,
    std::vector<std::wstring>& holdouts)
{
    if (!root || holdouts.size() >= 8)
    {
        return;
    }

    if (auto const element = root.try_as<UIElement>())
    {
        if (element.Visibility() != Visibility::Visible)
        {
            return;
        }
    }

    if (auto const textBlock = root.try_as<TextBlock>())
    {
        auto const text = NormalizeDiagnosticText(textBlock.Text().c_str());
        auto const brush = textBlock.Foreground().try_as<SolidColorBrush>();
        if (!text.empty() &&
            !IsPrivateUseGlyphOnly(text) &&
            brush &&
            !IsExpectedThemeForegroundColor(brush.Color(), palette))
        {
            auto label = text;
            if (auto const frameworkElement = textBlock.try_as<FrameworkElement>())
            {
                if (auto const name = DiagnosticElementName(frameworkElement); !name.empty())
                {
                    label = name;
                }
            }

            if (!ShouldIgnoreThemeHoldoutLabel(label))
            {
                AppendThemeHoldout(L"TextBlock", label, brush.Color(), holdouts);
            }
        }
    }

    if (auto const fontIcon = root.try_as<FontIcon>())
    {
        auto const brush = fontIcon.Foreground().try_as<SolidColorBrush>();
        if (brush && !IsExpectedThemeForegroundColor(brush.Color(), palette))
        {
            auto label = NormalizeDiagnosticText(fontIcon.Glyph().c_str());
            if (auto const frameworkElement = fontIcon.try_as<FrameworkElement>())
            {
                if (auto const name = DiagnosticElementName(frameworkElement); !name.empty())
                {
                    label = name;
                }
            }

            if (!label.empty() && !ShouldIgnoreThemeHoldoutLabel(label))
            {
                AppendThemeHoldout(L"FontIcon", label, brush.Color(), holdouts);
            }
        }
    }

    if (auto const symbolIcon = root.try_as<SymbolIcon>())
    {
        auto const brush = symbolIcon.Foreground().try_as<SolidColorBrush>();
        if (brush && !IsExpectedThemeForegroundColor(brush.Color(), palette))
        {
            auto label = std::to_wstring(static_cast<int32_t>(symbolIcon.Symbol()));
            if (auto const frameworkElement = symbolIcon.try_as<FrameworkElement>())
            {
                if (auto const name = DiagnosticElementName(frameworkElement); !name.empty())
                {
                    label = name;
                }
            }

            AppendThemeHoldout(L"SymbolIcon", label, brush.Color(), holdouts);
        }
    }

    auto const childCount = VisualTreeHelper::GetChildrenCount(root);
    for (int index = 0; index < childCount && holdouts.size() < 8; ++index)
    {
        CollectThemeTextHoldouts(
            VisualTreeHelper::GetChild(root, index),
            palette,
            holdouts);
    }
}

std::wstring SummarizeThemeTextHoldouts(
    DependencyObject const& root,
    ::Stereo2Spatial::AppThemePalette const& palette)
{
    std::vector<std::wstring> holdouts;
    CollectThemeTextHoldouts(root, palette, holdouts);
    if (holdouts.empty())
    {
        return L"none";
    }

    std::wstring summary;
    for (size_t index = 0; index < holdouts.size(); ++index)
    {
        if (index > 0)
        {
            summary += L"|";
        }

        summary += holdouts[index];
    }

    return summary;
}

std::optional<std::pair<std::wstring, std::wstring>> FindFirstVisibleTextBlockSample(
    DependencyObject const& root)
{
    if (!root)
    {
        return std::nullopt;
    }

    if (auto const element = root.try_as<UIElement>())
    {
        if (element.Visibility() != Visibility::Visible)
        {
            return std::nullopt;
        }
    }

    if (auto const textBlock = root.try_as<TextBlock>())
    {
        auto const text = NormalizeDiagnosticText(textBlock.Text().c_str());
        if (!text.empty())
        {
            return std::make_pair(text, BrushColorHex(textBlock.Foreground()));
        }
    }

    auto const childCount = VisualTreeHelper::GetChildrenCount(root);
    for (int index = 0; index < childCount; ++index)
    {
        if (auto sample = FindFirstVisibleTextBlockSample(VisualTreeHelper::GetChild(root, index)))
        {
            return sample;
        }
    }

    return std::nullopt;
}

DependencyObject FindNamedDescendant(
    DependencyObject const& root,
    std::wstring_view targetName)
{
    if (!root)
    {
        return nullptr;
    }

    if (auto const element = root.try_as<FrameworkElement>())
    {
        if (element.Name() == targetName)
        {
            return root;
        }
    }

    auto const childCount = VisualTreeHelper::GetChildrenCount(root);
    for (int index = 0; index < childCount; ++index)
    {
        auto const child = VisualTreeHelper::GetChild(root, index);
        if (auto const namedChild = FindNamedDescendant(child, targetName))
        {
            return namedChild;
        }
    }

    return nullptr;
}

std::wstring DescribeNamedBrushColor(
    DependencyObject const& root,
    std::wstring_view targetName)
{
    auto const target = FindNamedDescendant(root, targetName);
    if (!target)
    {
        return L"missing";
    }

    if (auto const shape = target.try_as<winrt::Microsoft::UI::Xaml::Shapes::Shape>())
    {
        return BrushColorHex(shape.Fill());
    }

    if (auto const border = target.try_as<Border>())
    {
        return BrushColorHex(border.Background());
    }

    if (auto const control = target.try_as<Control>())
    {
        return BrushColorHex(control.Background());
    }

    if (auto const panel = target.try_as<Panel>())
    {
        return BrushColorHex(panel.Background());
    }

    return L"missing";
}

std::wstring DescribeForegroundColor(DependencyObject const& root)
{
    if (!root)
    {
        return L"missing";
    }

    if (auto const textBlock = root.try_as<TextBlock>())
    {
        return BrushColorHex(textBlock.Foreground());
    }

    if (auto const control = root.try_as<Control>())
    {
        return BrushColorHex(control.Foreground());
    }

    if (auto const fontIcon = root.try_as<FontIcon>())
    {
        return BrushColorHex(fontIcon.Foreground());
    }

    if (auto const symbolIcon = root.try_as<SymbolIcon>())
    {
        return BrushColorHex(symbolIcon.Foreground());
    }

    return L"missing";
}

std::wstring SectionId(::Stereo2Spatial::ShellViewSection const section)
{
    switch (section)
    {
    case ::Stereo2Spatial::ShellViewSection::Library:
        return std::wstring{L"library"};
    case ::Stereo2Spatial::ShellViewSection::Queue:
        return std::wstring{L"queue"};
    case ::Stereo2Spatial::ShellViewSection::History:
        return std::wstring{L"history"};
    case ::Stereo2Spatial::ShellViewSection::About:
        return std::wstring{L"about"};
    case ::Stereo2Spatial::ShellViewSection::Settings:
        return std::wstring{L"settings"};
    }

    return std::wstring{L"unknown"};
}
} // namespace

namespace Stereo2Spatial
{
ShellThemeVisualProbeSnapshot BuildShellThemeVisualProbeSnapshot(
    ShellThemeVisualProbeContext const& context)
{
    auto const strongForegroundColor = DescribeForegroundColor(context.strongTextSample);
    auto const mutedForegroundColor = DescribeForegroundColor(context.mutedTextSample);
    auto const librarySample = FindFirstVisibleTextBlockSample(context.libraryList);
    auto const queueSample = FindFirstVisibleTextBlockSample(context.queueList);
    auto const historySample = FindFirstVisibleTextBlockSample(context.historyList);

    return ShellThemeVisualProbeSnapshot{
        .operation = context.operation,
        .presetId = context.presetId,
        .strongColor = strongForegroundColor != L"missing"
                           ? strongForegroundColor
                           : ThemeColorHex(context.palette.textStrong),
        .mutedColor = mutedForegroundColor != L"missing"
                          ? mutedForegroundColor
                          : ThemeColorHex(context.palette.textMuted),
        .comboColor = DescribeForegroundColor(context.themePresetSelector),
        .toggleColor = DescribeForegroundColor(context.startupTraceToggle),
        .toggleOnFillColor = DescribeNamedBrushColor(context.startupTraceToggle, L"SwitchKnobBounds"),
        .toggleKnobOnColor = DescribeNamedBrushColor(context.startupTraceToggle, L"SwitchKnobOn"),
        .searchColor = DescribeForegroundColor(context.searchBox),
        .titleBarColor = DescribeForegroundColor(context.titleBar),
        .navigationColor = DescribeForegroundColor(context.navigationView),
        .commandBarColor = DescribeForegroundColor(context.commandBar),
        .seekSliderValueColor = DescribeNamedBrushColor(context.playbackSeekSlider, L"HorizontalDecreaseRect"),
        .seekSliderThumbColor = DescribeNamedBrushColor(context.playbackSeekSlider, L"SliderInnerThumb"),
        .volumeSliderValueColor = DescribeNamedBrushColor(context.playbackVolumeSlider, L"HorizontalDecreaseRect"),
        .volumeSliderThumbColor = DescribeNamedBrushColor(context.playbackVolumeSlider, L"SliderInnerThumb"),
        .holdouts = SummarizeThemeTextHoldouts(context.visualRoot, context.palette),
        .sectionId = SectionId(context.section),
        .visibleTrackCount = context.visibleTrackCount,
        .visibleQueueCount = context.visibleQueueCount,
        .visibleHistoryCount = context.visibleHistoryCount,
        .librarySampleText = librarySample ? librarySample->first : std::wstring{L"missing"},
        .librarySampleColor = librarySample ? librarySample->second : std::wstring{L"missing"},
        .queueSampleText = queueSample ? queueSample->first : std::wstring{L"missing"},
        .queueSampleColor = queueSample ? queueSample->second : std::wstring{L"missing"},
        .historySampleText = historySample ? historySample->first : std::wstring{L"missing"},
        .historySampleColor = historySample ? historySample->second : std::wstring{L"missing"},
        .paletteStrongColor = ThemeColorHex(context.palette.textStrong),
        .paletteMutedColor = ThemeColorHex(context.palette.textMuted),
    };
}
} // namespace Stereo2Spatial
