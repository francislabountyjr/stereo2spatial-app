#pragma once

#include <array>
#include <memory>
#include <string_view>

#include "Shell/Catalog/CatalogReadAccess.h"
#include "ShellActivitySurfaceHost.g.h"

namespace Stereo2Spatial
{
class ShellActivityCommands;
class ShellHistoryListAdapter;
class ShellPropertyChangeNotifier;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellHistorySectionHost;
struct ShellQueueSectionHost;

struct ShellActivitySurfaceHost : ShellActivitySurfaceHostT<ShellActivitySurfaceHost>
{
    ShellActivitySurfaceHost() = default;
    ~ShellActivitySurfaceHost();

    void AttachDependencies(
        std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<::Stereo2Spatial::ShellActivityCommands> const& activityCommands,
        std::shared_ptr<::Stereo2Spatial::ShellHistoryListAdapter> const& historyListAdapter,
        std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier);

    winrt::Stereo2Spatial::ShellHistorySectionHost HistorySectionHost();
    winrt::Stereo2Spatial::ShellQueueSectionHost QueueSectionHost();

    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr std::array<std::wstring_view, 2> kActivitySurfacePropertyNames{
        L"HistorySectionHost",
        L"QueueSectionHost",
    };

    void RaiseActivitySurfacePropertyChanges();
    void RaisePropertyChanged(std::wstring_view propertyName);

    std::weak_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<::Stereo2Spatial::ShellActivityCommands> m_activityCommands;
    std::weak_ptr<::Stereo2Spatial::ShellHistoryListAdapter> m_historyListAdapter;
    std::weak_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_propertyChangeNotifier;
    winrt::Stereo2Spatial::ShellHistorySectionHost m_historySectionHost{nullptr};
    winrt::Stereo2Spatial::ShellQueueSectionHost m_queueSectionHost{nullptr};
    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellActivitySurfaceHost : ShellActivitySurfaceHostT<ShellActivitySurfaceHost, implementation::ShellActivitySurfaceHost>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
