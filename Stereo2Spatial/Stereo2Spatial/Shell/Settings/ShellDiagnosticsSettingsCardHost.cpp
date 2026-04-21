#include "pch.h"

#include "Shell/Settings/ShellDiagnosticsSettingsCardHost.h"
#include "ShellDiagnosticsSettingsCardHost.g.cpp"

#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Settings/SettingsCommands.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
ShellDiagnosticsSettingsCardHost::~ShellDiagnosticsSettingsCardHost()
{
    DetachPropertyChangeNotifier();
}

void ShellDiagnosticsSettingsCardHost::AttachCommands(
    std::shared_ptr<::Stereo2Spatial::ShellDiagnosticsCommands> const& commands) noexcept
{
    if (m_commands.lock() == commands)
    {
        return;
    }

    m_commands = commands;
}

void ShellDiagnosticsSettingsCardHost::AttachPresentationDependencies(
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> const& configurationReadAccess,
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> const& propertyChangeNotifier)
{
    auto const currentConfigurationReadAccess = m_configurationReadAccess.lock();
    auto const currentPropertyChangeNotifier = m_propertyChangeNotifier.lock();
    if (currentConfigurationReadAccess == configurationReadAccess &&
        currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        return;
    }

    m_configurationReadAccess = configurationReadAccess;
    if (currentPropertyChangeNotifier == propertyChangeNotifier)
    {
        ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
            *this,
            m_propertyChanged,
            kDiagnosticsPropertyNames);
        return;
    }

    ::Stereo2Spatial::AttachShellBindablePropertySource(
        *this,
        m_propertyChangeNotifier,
        m_propertyChangeToken,
        m_propertyChanged,
        propertyChangeNotifier,
        kDiagnosticsPropertyNames);
}

hstring ShellDiagnosticsSettingsCardHost::LogsPath() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return hstring{configurationDomainState->logsPath};
        }
    }

    return {};
}

bool ShellDiagnosticsSettingsCardHost::CollectStartupTracesEnabled() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->settingsCoordinator.CollectStartupTracesEnabled();
        }
    }

    return false;
}

void ShellDiagnosticsSettingsCardHost::CollectStartupTracesEnabled(bool value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetCollectStartupTracesEnabled(value);
    }
}

bool ShellDiagnosticsSettingsCardHost::CollectCrashDumpsEnabled() const
{
    if (auto const configurationReadAccess = m_configurationReadAccess.lock())
    {
        if (auto const configurationDomainState = configurationReadAccess->ConfigurationDomainState())
        {
            return configurationDomainState->settingsCoordinator.CollectCrashDumpsEnabled();
        }
    }

    return false;
}

void ShellDiagnosticsSettingsCardHost::CollectCrashDumpsEnabled(bool value)
{
    if (auto const commands = m_commands.lock())
    {
        commands->SetCollectCrashDumpsEnabled(value);
    }
}

void ShellDiagnosticsSettingsCardHost::OnOpenStateFolderClick(
    Windows::Foundation::IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->OpenDiagnosticsStateFolder();
    }
}

void ShellDiagnosticsSettingsCardHost::OnOpenLogsFolderClick(
    Windows::Foundation::IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->OpenDiagnosticsLogsFolder();
    }
}

void ShellDiagnosticsSettingsCardHost::OnExportDiagnosticsPackageClick(
    Windows::Foundation::IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ExportDiagnosticsPackage();
    }
}

event_token ShellDiagnosticsSettingsCardHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellDiagnosticsSettingsCardHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellDiagnosticsSettingsCardHost::DetachPropertyChangeNotifier() noexcept
{
    ::Stereo2Spatial::DetachShellBindablePropertySource(
        m_propertyChangeNotifier,
        m_propertyChangeToken);
}
} // namespace winrt::Stereo2Spatial::implementation
