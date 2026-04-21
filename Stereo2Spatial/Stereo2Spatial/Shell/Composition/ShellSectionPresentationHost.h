#pragma once

#include <array>
#include <memory>
#include <string_view>

#include "Shell/Infrastructure/ShellSectionReadAccess.h"
#include "ShellSectionPresentationHost.g.h"

namespace Stereo2Spatial
{
class ShellPropertyChangeNotifier;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellSectionPresentationHost : ShellSectionPresentationHostT<ShellSectionPresentationHost>
{
    ShellSectionPresentationHost() = default;
    ~ShellSectionPresentationHost();

    void AttachDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> const& sectionReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::hstring CurrentSectionSubtitle() const;
    winrt::hstring CurrentSectionHeading() const;
    bool IsLibrarySectionVisible() const;
    bool IsQueueSectionVisible() const;
    bool IsHistorySectionVisible() const;
    bool IsAboutSectionVisible() const;
    bool IsSettingsSectionVisible() const;

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 7> kSectionPresentationPropertyNames{
        L"CurrentSectionSubtitle",
        L"CurrentSectionHeading",
        L"IsLibrarySectionVisible",
        L"IsQueueSectionVisible",
        L"IsHistorySectionVisible",
        L"IsAboutSectionVisible",
        L"IsSettingsSectionVisible",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellSectionReadAccess> m_sectionReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellSectionPresentationHost : ShellSectionPresentationHostT<ShellSectionPresentationHost, implementation::ShellSectionPresentationHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
