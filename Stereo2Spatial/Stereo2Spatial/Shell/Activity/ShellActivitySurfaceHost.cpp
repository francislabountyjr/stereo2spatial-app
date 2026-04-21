#include "pch.h"

#include "Shell/Activity/ShellActivitySurfaceHost.h"
#include "ShellActivitySurfaceHost.g.cpp"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Activity/HistoryListAdapter.h"
#include "Shell/Infrastructure/ShellOwnedHostUtilities.h"
#include "Shell/Activity/ShellHistorySectionHost.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Activity/ShellQueueSectionHost.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
ShellActivitySurfaceHost::~ShellActivitySurfaceHost()
{
}

void ShellActivitySurfaceHost::AttachDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellActivityCommands> const& activityCommands,
    std::shared_ptr<::Stereo2Spatial::ShellHistoryListAdapter> const& historyListAdapter,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentCatalogReadAccess = m_catalogReadAccess.lock();
    auto const currentActivityCommands = m_activityCommands.lock();
    auto const currentHistoryListAdapter = m_historyListAdapter.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentCatalogReadAccess == catalogReadAccess &&
        currentActivityCommands == activityCommands &&
        currentHistoryListAdapter == historyListAdapter &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_catalogReadAccess = catalogReadAccess;
    m_activityCommands = activityCommands;
    m_historyListAdapter = historyListAdapter;
    m_propertyChangeNotifier = propertyChangeNotifier;
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellHistorySectionHost,
        winrt::Stereo2Spatial::implementation::ShellHistorySectionHost>(
        m_historySectionHost,
        [catalogReadAccess, activityCommands, historyListAdapter, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(activityCommands);
            host.AttachControlAdapter(historyListAdapter);
            host.AttachPresentationDependencies(catalogReadAccess, propertyChangeNotifier);
        });
    ::Stereo2Spatial::TryConfigureShellHost<
        winrt::Stereo2Spatial::ShellQueueSectionHost,
        winrt::Stereo2Spatial::implementation::ShellQueueSectionHost>(
        m_queueSectionHost,
        [catalogReadAccess, activityCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(activityCommands);
            host.AttachPresentationDependencies(catalogReadAccess, propertyChangeNotifier);
        });
    RaiseActivitySurfacePropertyChanges();
}

winrt::Stereo2Spatial::ShellHistorySectionHost ShellActivitySurfaceHost::HistorySectionHost()
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const activityCommands = m_activityCommands.lock();
    auto const historyListAdapter = m_historyListAdapter.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellHistorySectionHost,
        winrt::Stereo2Spatial::implementation::ShellHistorySectionHost>(
        m_historySectionHost,
        [catalogReadAccess, activityCommands, historyListAdapter, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(activityCommands);
            host.AttachControlAdapter(historyListAdapter);
            host.AttachPresentationDependencies(catalogReadAccess, propertyChangeNotifier);
        });
}

winrt::Stereo2Spatial::ShellQueueSectionHost ShellActivitySurfaceHost::QueueSectionHost()
{
    auto const catalogReadAccess = m_catalogReadAccess.lock();
    auto const activityCommands = m_activityCommands.lock();
    auto const propertyChangeNotifier = m_propertyChangeNotifier.lock();
    return ::Stereo2Spatial::EnsureConfiguredShellHost<
        winrt::Stereo2Spatial::ShellQueueSectionHost,
        winrt::Stereo2Spatial::implementation::ShellQueueSectionHost>(
        m_queueSectionHost,
        [catalogReadAccess, activityCommands, propertyChangeNotifier](auto& host)
        {
            host.AttachCommands(activityCommands);
            host.AttachPresentationDependencies(catalogReadAccess, propertyChangeNotifier);
        });
}

event_token ShellActivitySurfaceHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return m_propertyChanged.add(handler);
}

void ShellActivitySurfaceHost::PropertyChanged(event_token const& token) noexcept
{
    m_propertyChanged.remove(token);
}

void ShellActivitySurfaceHost::RaiseActivitySurfacePropertyChanges()
{
    for (auto const propertyName : kActivitySurfacePropertyNames)
    {
        RaisePropertyChanged(propertyName);
    }
}

void ShellActivitySurfaceHost::RaisePropertyChanged(std::wstring_view propertyName)
{
    if (!m_propertyChanged)
    {
        return;
    }

    m_propertyChanged(
        *this,
        Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{hstring{propertyName}});
}
} // namespace winrt::Stereo2Spatial::implementation
