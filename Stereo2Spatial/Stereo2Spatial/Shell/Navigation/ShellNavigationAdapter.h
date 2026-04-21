#pragma once

#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/base.h>

namespace Stereo2Spatial
{
class ShellNavigationAdapter final
{
  public:
    void Attach(
        winrt::Microsoft::UI::Xaml::Controls::NavigationView const& navigationView,
        winrt::Microsoft::UI::Xaml::Controls::NavigationViewItem const& libraryNavItem) noexcept
    {
        m_navigationView = winrt::make_weak(navigationView);
        m_libraryNavItem = winrt::make_weak(libraryNavItem);
    }

    [[nodiscard]] bool IsAttached() const noexcept
    {
        return m_navigationView.get() != nullptr;
    }

    void TogglePane() const
    {
        if (auto const navigationView = m_navigationView.get())
        {
            navigationView.IsPaneOpen(!navigationView.IsPaneOpen());
        }
    }

    void SelectLibraryItem() const
    {
        if (auto const navigationView = m_navigationView.get())
        {
            if (auto const libraryNavItem = m_libraryNavItem.get())
            {
                navigationView.SelectedItem(libraryNavItem);
            }
        }
    }

  private:
    winrt::weak_ref<winrt::Microsoft::UI::Xaml::Controls::NavigationView> m_navigationView;
    winrt::weak_ref<winrt::Microsoft::UI::Xaml::Controls::NavigationViewItem> m_libraryNavItem;
};
} // namespace Stereo2Spatial
