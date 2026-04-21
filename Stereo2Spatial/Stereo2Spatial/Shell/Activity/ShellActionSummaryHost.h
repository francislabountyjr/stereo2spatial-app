#pragma once

#include <array>
#include <memory>
#include <string_view>

#include "Shell/Infrastructure/ShellProgressReadAccess.h"
#include "ShellActionSummaryHost.g.h"

namespace Stereo2Spatial
{
class ShellPropertyChangeNotifier;
}

namespace winrt::Stereo2Spatial::implementation
{
struct ShellActionSummaryHost : ShellActionSummaryHostT<ShellActionSummaryHost>
{
    ShellActionSummaryHost() = default;
    ~ShellActionSummaryHost();

    void AttachDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellProgressReadAccess> const& progressReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::hstring LastActionSummary() const;
    bool HasActionSummary() const;

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 2> kActionSummaryPropertyNames{
        L"LastActionSummary",
        L"HasActionSummary",
    };

    void DetachPropertyChangeNotifier() noexcept;

    std::weak_ptr<::Stereo2Spatial::ShellProgressReadAccess> m_progressReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::event_token m_propertyChangeToken{};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellActionSummaryHost : ShellActionSummaryHostT<ShellActionSummaryHost, implementation::ShellActionSummaryHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
