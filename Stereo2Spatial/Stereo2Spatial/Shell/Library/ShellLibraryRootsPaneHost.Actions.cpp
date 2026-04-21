#include "pch.h"

#include "Shell/Library/ShellLibraryRootsPaneHost.h"

#include "Shell/Library/LibraryMaintenanceCommands.h"
#include "Shell/Library/LibraryInteractionHandlers.h"

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
void ShellLibraryRootsPaneHost::StartImportLibraryRoot()
{
    if (auto const commands = m_commands.lock())
    {
        commands->StartImportLibraryRoot();
    }
}

void ShellLibraryRootsPaneHost::StartRescanLibrary()
{
    if (auto const commands = m_commands.lock())
    {
        commands->StartRescanLibrary();
    }
}

void ShellLibraryRootsPaneHost::RemoveLibraryRoot(std::wstring rootPath, std::wstring displayName)
{
    if (auto const commands = m_commands.lock())
    {
        commands->RemoveLibraryRoot(
            std::move(rootPath),
            std::move(displayName));
    }
}

void ShellLibraryRootsPaneHost::OnAddLibraryFolderClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    StartImportLibraryRoot();
}

void ShellLibraryRootsPaneHost::OnCancelImportLibraryRootClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->CancelImportLibraryRoot();
    }
}

void ShellLibraryRootsPaneHost::OnRescanLibraryClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    StartRescanLibrary();
}

void ShellLibraryRootsPaneHost::OnCancelRescanLibraryClick(
    IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->CancelRescanLibrary();
    }
}

void ShellLibraryRootsPaneHost::OnRemoveLibraryRootClick(
    IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        if (auto const target = ::Stereo2Spatial::TryResolveLibraryRootActionTarget(sender))
        {
            commands->RemoveLibraryRoot(
                target->rootPath,
                target->displayName);
        }
    }
}
} // namespace winrt::Stereo2Spatial::implementation
