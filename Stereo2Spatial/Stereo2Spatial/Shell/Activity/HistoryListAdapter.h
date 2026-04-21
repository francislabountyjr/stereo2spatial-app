#pragma once

#include <memory>

#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/base.h>

namespace Stereo2Spatial
{
class ShellActivityCommands;

class ShellHistoryListAdapter final
{
  public:
    void AttachCommands(
        std::shared_ptr<ShellActivityCommands> const& commands) noexcept;

    void OnHistoryListViewLoaded(
        winrt::Windows::Foundation::IInspectable const& sender) noexcept;
    void OnHistoryListViewUnloaded(
        winrt::Windows::Foundation::IInspectable const& sender) noexcept;

  private:
    [[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::ListView CurrentHistoryListView() const noexcept;

    winrt::weak_ref<winrt::Microsoft::UI::Xaml::Controls::ListView> m_historyListView;
    std::weak_ptr<ShellActivityCommands> m_commands;
};
} // namespace Stereo2Spatial
