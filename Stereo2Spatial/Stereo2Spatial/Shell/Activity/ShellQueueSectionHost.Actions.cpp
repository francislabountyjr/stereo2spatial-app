#include "pch.h"

#include "Shell/Activity/ShellQueueSectionHost.h"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Library/LibraryInteractionHandlers.h"

using namespace winrt;
using namespace Windows::Foundation;
using namespace Microsoft::UI::Xaml;

namespace winrt::Stereo2Spatial::implementation
{
void ShellQueueSectionHost::OnLibraryQueueListViewLoaded(
    IInspectable const&,
    RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->NotifySectionContentLoaded(L"section_content_loaded");
    }
}

void ShellQueueSectionHost::OnPrioritizeQueueJobClick(
    IInspectable const& sender,
    RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ModifyLibraryQueueJob(
            ::Stereo2Spatial::TryResolveLibraryQueueJobActionId(sender).value_or(0),
            ::Stereo2Spatial::ShellLibraryQueueMutationAction::Prioritize);
    }
}

void ShellQueueSectionHost::OnCancelQueueJobClick(
    IInspectable const& sender,
    RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ModifyLibraryQueueJob(
            ::Stereo2Spatial::TryResolveLibraryQueueJobActionId(sender).value_or(0),
            ::Stereo2Spatial::ShellLibraryQueueMutationAction::Cancel);
    }
}

void ShellQueueSectionHost::OnRetryQueueJobClick(
    IInspectable const& sender,
    RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ModifyLibraryQueueJob(
            ::Stereo2Spatial::TryResolveLibraryQueueJobActionId(sender).value_or(0),
            ::Stereo2Spatial::ShellLibraryQueueMutationAction::Retry);
    }
}

void ShellQueueSectionHost::OnRemoveQueueJobClick(
    IInspectable const& sender,
    RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        commands->ModifyLibraryQueueJob(
            ::Stereo2Spatial::TryResolveLibraryQueueJobActionId(sender).value_or(0),
            ::Stereo2Spatial::ShellLibraryQueueMutationAction::Remove);
    }
}
} // namespace winrt::Stereo2Spatial::implementation
