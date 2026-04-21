#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/base.h>

#include "Shell/Catalog/Models/LibraryTrackItem.h"

namespace Stereo2Spatial
{
struct ShellCatalogDomainState;
struct ShellLibraryTrackBulkSelectionResult;
struct ShellCatalogReadAccess;
class ShellLibrarySelectionCommands;

class ShellLibraryTracksListAdapter final
{
  public:
    void AttachDependencies(
        std::shared_ptr<ShellCatalogReadAccess> const& catalogReadAccess,
        std::shared_ptr<ShellLibrarySelectionCommands> const& selectionCommands) noexcept;

    void OnLibraryTrackListViewLoaded(
        winrt::Windows::Foundation::IInspectable const& sender) noexcept;
    void OnLibraryTrackListViewUnloaded(
        winrt::Windows::Foundation::IInspectable const& sender) noexcept;
    void OnLibraryTrackSelectionChanged(
        winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& args) noexcept;

    [[nodiscard]] ShellLibraryTrackBulkSelectionResult SelectAllVisibleLibraryTracks() const;
    void ClearLibraryTrackSelection() const;
    void ApplyLibraryTrackSelection(
        std::optional<uint32_t> primaryLibraryTrackIndex,
        std::vector<uint32_t> selectedLibraryTrackIndices,
        std::vector<int64_t> selectedLibraryTrackIds) const;
    void SynchronizeSelectedPlaybackTrack(int64_t trackId) const;

  private:
    [[nodiscard]] ShellCatalogDomainState const* CatalogDomainState() const noexcept;
    [[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::ListView CurrentLibraryTrackListView() const noexcept;

    winrt::weak_ref<winrt::Microsoft::UI::Xaml::Controls::ListView> m_libraryTrackListView;
    std::weak_ptr<ShellCatalogReadAccess> m_catalogReadAccess;
    std::weak_ptr<ShellLibrarySelectionCommands> m_selectionCommands;
};
} // namespace Stereo2Spatial
