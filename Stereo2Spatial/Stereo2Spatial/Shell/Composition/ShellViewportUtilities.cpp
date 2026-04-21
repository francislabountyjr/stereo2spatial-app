#include "pch.h"
#include "Shell/Composition/ShellViewportUtilities.h"

namespace
{
constexpr double kIncrementalLoadThresholdPixels = 320.0;
}

namespace Stereo2Spatial
{
winrt::Microsoft::UI::Xaml::Controls::ScrollViewer FindDescendantScrollViewer(
    winrt::Microsoft::UI::Xaml::DependencyObject const& root)
{
    using winrt::Microsoft::UI::Xaml::Media::VisualTreeHelper;

    if (!root)
    {
        return nullptr;
    }

    if (auto const scrollViewer = root.try_as<winrt::Microsoft::UI::Xaml::Controls::ScrollViewer>())
    {
        return scrollViewer;
    }

    auto const childCount = VisualTreeHelper::GetChildrenCount(root);
    for (int index = 0; index < childCount; ++index)
    {
        auto const child = VisualTreeHelper::GetChild(root, index);
        if (auto const scrollViewer = FindDescendantScrollViewer(child))
        {
            return scrollViewer;
        }
    }

    return nullptr;
}

bool IsNearIncrementalLoadThreshold(
    double const scrollableHeight,
    double const verticalOffset)
{
    return (scrollableHeight - verticalOffset) <= kIncrementalLoadThresholdPixels;
}
} // namespace Stereo2Spatial
