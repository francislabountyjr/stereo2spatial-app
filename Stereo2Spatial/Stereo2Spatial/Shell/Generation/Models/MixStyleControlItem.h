#pragma once

#include "MixStyleControlItem.g.h"

#include <functional>
#include <string>

namespace winrt::Stereo2Spatial::implementation
{
struct MixStyleControlItem : MixStyleControlItemT<MixStyleControlItem>
{
    using ValueChangedHandler = std::function<void(std::wstring, double)>;

    MixStyleControlItem(
        winrt::hstring const& key,
        winrt::hstring const& displayName,
        winrt::hstring const& description,
        double initialValue);
    MixStyleControlItem(
        winrt::hstring const& key,
        winrt::hstring const& displayName,
        winrt::hstring const& description,
        double initialValue,
        ValueChangedHandler valueChanged);

    winrt::hstring Key() const noexcept;
    winrt::hstring DisplayName() const noexcept;
    winrt::hstring Description() const noexcept;
    winrt::hstring AutomationId() const;
    double Value() const noexcept;
    void Value(double value);

    winrt::event_token PropertyChanged(
        Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    winrt::hstring m_key;
    winrt::hstring m_displayName;
    winrt::hstring m_description;
    double m_value = 0.5;
    ValueChangedHandler m_valueChanged;
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct MixStyleControlItem : MixStyleControlItemT<MixStyleControlItem, implementation::MixStyleControlItem>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
