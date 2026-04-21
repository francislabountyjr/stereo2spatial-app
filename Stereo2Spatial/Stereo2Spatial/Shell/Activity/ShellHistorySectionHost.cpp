#include "pch.h"

#include "Shell/Activity/ShellHistorySectionHost.h"
#include "ShellHistorySectionHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Activity/HistoryListAdapter.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellHistorySectionHost::~ShellHistorySectionHost()
{
    DetachPropertyChangeNotifier();
}

void ShellHistorySectionHost::AttachCommands(
    std::shared_ptr<::Stereo2Spatial::ShellActivityCommands> const& commands) noexcept
{
    if (m_commands.lock() == commands)
    {
        return;
    }

    m_commands = commands;
}

void ShellHistorySectionHost::AttachControlAdapter(
    std::shared_ptr<::Stereo2Spatial::ShellHistoryListAdapter> const& controlAdapter) noexcept
{
    if (m_controlAdapter.lock() == controlAdapter)
    {
        return;
    }

    m_controlAdapter = controlAdapter;
}

void ShellHistorySectionHost::AttachPresentationDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentCatalogReadAccess = m_catalogReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentCatalogReadAccess == catalogReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_catalogReadAccess = catalogReadAccess;
    if (currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
            *this,
            m_propertyChanged,
            kHistoryPropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kHistoryPropertyNames);
}

event_token ShellHistorySectionHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellHistorySectionHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellHistorySectionHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
