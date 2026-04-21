#include "pch.h"

#include "Shell/Activity/ShellHistorySectionHost.h"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Activity/HistoryListAdapter.h"
#include "Shell/Library/LibraryInteractionHandlers.h"

using namespace winrt;
using namespace Windows::Foundation;
using namespace Microsoft::UI::Xaml;

namespace winrt::Stereo2Spatial::implementation
{
void ShellHistorySectionHost::OnHistoryListViewLoaded(
    IInspectable const& sender,
    RoutedEventArgs const&)
{
    if (auto const controlAdapter = m_controlAdapter.lock())
    {
        controlAdapter->OnHistoryListViewLoaded(sender);
    }
}

void ShellHistorySectionHost::OnHistoryListViewUnloaded(
    IInspectable const& sender,
    RoutedEventArgs const&)
{
    if (auto const controlAdapter = m_controlAdapter.lock())
    {
        controlAdapter->OnHistoryListViewUnloaded(sender);
    }
}

void ShellHistorySectionHost::OnRemoveHistoryJobClick(
    IInspectable const& sender,
    RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        ::Stereo2Spatial::ExecuteRemoveHistoryJobInteraction(
            ::Stereo2Spatial::ShellLibraryInteractionContext{
                .removeHistoryJob =
                    [commands](int64_t const historyJobId, std::wstring title)
                {
                    commands->RemoveHistoryJob(historyJobId, std::move(title));
                },
                .updateActionSummary =
                    [commands](winrt::hstring const& summary)
                {
                    commands->UpdateActionSummary(summary);
                },
            },
            ::Stereo2Spatial::TryResolveHistoryJobActionTarget(sender));
    }
}

void ShellHistorySectionHost::OnClearHistoryClick(
    IInspectable const&,
    RoutedEventArgs const&)
{
    if (auto const commands = m_commands.lock())
    {
        ::Stereo2Spatial::ExecuteClearHistoryInteraction(
            ::Stereo2Spatial::ShellLibraryInteractionContext{
                .clearHistory =
                    [commands]()
                {
                    commands->ClearHistory();
                },
            });
    }
}
} // namespace winrt::Stereo2Spatial::implementation
