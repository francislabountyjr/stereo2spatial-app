#include "pch.h"

#include "Shell/Library/ShellLibraryRootsPaneHost.h"
#include "ShellLibraryRootsPaneHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Library/LibraryMaintenanceCommands.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellLibraryRootsPaneHost::~ShellLibraryRootsPaneHost()
{
    DetachPropertyChangeNotifier();
}

void ShellLibraryRootsPaneHost::AttachCommands(
    std::shared_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommands> const& commands) noexcept
{
    if (m_commands.lock() == commands)
    {
        return;
    }

    m_commands = commands;
}

void ShellLibraryRootsPaneHost::AttachPresentationDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> const& catalogReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> const& maintenanceReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentCatalogReadAccess = m_catalogReadAccess.lock();
    auto const currentMaintenanceReadAccess = m_maintenanceReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentCatalogReadAccess == catalogReadAccess &&
        currentMaintenanceReadAccess == maintenanceReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_catalogReadAccess = catalogReadAccess;
    m_maintenanceReadAccess = maintenanceReadAccess;
    if (currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
            *this,
            m_propertyChanged,
            kLibraryRootsPropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kLibraryRootsPropertyNames);
}

event_token ShellLibraryRootsPaneHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellLibraryRootsPaneHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellLibraryRootsPaneHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
