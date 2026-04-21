#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"

using namespace winrt;
using namespace Windows::Foundation;
using namespace Microsoft::UI::Xaml::Controls;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellListViewportInteractionContext ShellView::BuildLibraryTrackViewportInteractionContext()
{
    auto const weak = get_weak();
    return ::Stereo2Spatial::BuildShellListViewportInteractionContext({
        .dispatcher = DispatcherQueue(),
        .queueThemeProbeOnContentLoaded = m_configurationDomainState.settingsStore.HasNamespacePrefix(),
        .registerViewChanged =
            [](winrt::Windows::Foundation::IInspectable const& viewport,
               std::function<void()> const& onViewChanged)
        {
            if (auto const scrollViewer = viewport.try_as<ScrollViewer>())
            {
                return scrollViewer.ViewChanged(
                    [onViewChanged](winrt::Windows::Foundation::IInspectable const&, ScrollViewerViewChangedEventArgs const&)
                    {
                        if (onViewChanged)
                        {
                            onViewChanged();
                        }
                    });
            }

            return winrt::event_token{};
        },
        .unregisterViewChanged =
            [](winrt::Windows::Foundation::IInspectable const& viewport,
               winrt::event_token const& token)
        {
            if (auto const scrollViewer = viewport.try_as<ScrollViewer>())
            {
                scrollViewer.ViewChanged(token);
            }
        },
        .maybeLoadMore = [weak]()
        {
                if (auto self = weak.get())
                {
                    self->MaybeLoadMoreLibraryTracks();
                } },
        .queueThemeVisualProbe = [weak]()
        {
                if (auto self = weak.get())
                {
                    self->QueueThemeVisualProbe(L"section_content_loaded");
                } },
    });
}
} // namespace winrt::Stereo2Spatial::implementation
