#include "pch.h"

#include "Shell/Generation/Models/MixStyleControlItem.h"
#include "MixStyleControlItem.g.cpp"

#include "Shell/Generation/MixStyleCatalog.h"

#include <cmath>
#include <utility>

namespace winrt::Stereo2Spatial::implementation
{
MixStyleControlItem::MixStyleControlItem(
    winrt::hstring const& key,
    winrt::hstring const& displayName,
    winrt::hstring const& description,
    double const initialValue)
    : MixStyleControlItem(key, displayName, description, initialValue, {})
{
}

MixStyleControlItem::MixStyleControlItem(
    winrt::hstring const& key,
    winrt::hstring const& displayName,
    winrt::hstring const& description,
    double const initialValue,
    ValueChangedHandler valueChanged)
    : m_key(key),
      m_displayName(displayName),
      m_description(description),
      m_value(::Stereo2Spatial::ClampMixStyleControlValue(initialValue)),
      m_valueChanged(std::move(valueChanged))
{
}

winrt::hstring MixStyleControlItem::Key() const noexcept
{
    return m_key;
}

winrt::hstring MixStyleControlItem::DisplayName() const noexcept
{
    return m_displayName;
}

winrt::hstring MixStyleControlItem::Description() const noexcept
{
    return m_description;
}

winrt::hstring MixStyleControlItem::AutomationId() const
{
    return winrt::hstring{L"GenerationMixStyle_"} + m_key + L"_Slider";
}

double MixStyleControlItem::Value() const noexcept
{
    return m_value;
}

void MixStyleControlItem::Value(double const value)
{
    auto const normalized = ::Stereo2Spatial::ClampMixStyleControlValue(value);
    if (std::abs(m_value - normalized) <= 1.0e-9)
    {
        return;
    }

    m_value = normalized;
    if (m_propertyChanged)
    {
        m_propertyChanged(
            *this,
            Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{L"Value"});
    }
    if (m_valueChanged)
    {
        m_valueChanged(std::wstring{m_key}, m_value);
    }
}

winrt::event_token MixStyleControlItem::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void MixStyleControlItem::PropertyChanged(winrt::event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}
} // namespace winrt::Stereo2Spatial::implementation
