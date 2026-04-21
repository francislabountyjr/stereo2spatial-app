#pragma once

#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

namespace Stereo2Spatial
{
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::ScrollViewer FindDescendantScrollViewer(
    winrt::Microsoft::UI::Xaml::DependencyObject const& root);
[[nodiscard]] bool IsNearIncrementalLoadThreshold(
    double scrollableHeight,
    double verticalOffset);
} // namespace Stereo2Spatial
