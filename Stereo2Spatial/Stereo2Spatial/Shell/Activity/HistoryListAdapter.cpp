#include "pch.h"

#include "Shell/Activity/HistoryListAdapter.h"

#include "Shell/Activity/ActivityCommands.h"
#include "Shell/Composition/ShellViewportUtilities.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml::Controls;

namespace Stereo2Spatial
{
void ShellHistoryListAdapter::AttachCommands(
    std::shared_ptr<ShellActivityCommands> const& commands) noexcept
{
    if (m_commands.lock() == commands)
    {
        return;
    }

    m_commands = commands;
}

void ShellHistoryListAdapter::OnHistoryListViewLoaded(
    winrt::Windows::Foundation::IInspectable const& sender) noexcept
{
    auto const listView = sender.try_as<ListView>();
    if (!listView)
    {
        return;
    }

    m_historyListView = winrt::make_weak(listView);

    auto const scrollViewer = ::Stereo2Spatial::FindDescendantScrollViewer(listView);
    if (!scrollViewer)
    {
        return;
    }

    if (auto const commands = m_commands.lock())
    {
        commands->LoadHistoryViewport(scrollViewer);
    }
}

void ShellHistoryListAdapter::OnHistoryListViewUnloaded(
    winrt::Windows::Foundation::IInspectable const& sender) noexcept
{
    auto const unloadedListView = sender.try_as<ListView>();
    if (!unloadedListView ||
        CurrentHistoryListView() == unloadedListView)
    {
        m_historyListView = {};
    }

    if (auto const commands = m_commands.lock())
    {
        commands->UnloadHistoryViewport();
    }
}

ListView ShellHistoryListAdapter::CurrentHistoryListView() const noexcept
{
    return m_historyListView.get();
}
} // namespace Stereo2Spatial
