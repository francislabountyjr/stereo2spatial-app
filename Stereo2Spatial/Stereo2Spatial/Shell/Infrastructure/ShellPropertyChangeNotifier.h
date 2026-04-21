#pragma once

#include <string_view>

#include <winrt/Microsoft.UI.Xaml.Data.h>
#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
class ShellPropertyChangeNotifier final
{
  public:
    [[nodiscard]] winrt::event_token PropertyChanged(
        winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
    {
        return m_propertyChanged.add(handler);
    }

    void PropertyChanged(winrt::event_token const& token) noexcept
    {
        m_propertyChanged.remove(token);
    }

    void NotifyPropertyChanged(std::wstring_view propertyName)
    {
        if (!m_propertyChanged)
        {
            return;
        }

        m_propertyChanged(
            nullptr,
            winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{
                winrt::hstring{propertyName}});
    }

  private:
    winrt::event<winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace Stereo2Spatial
