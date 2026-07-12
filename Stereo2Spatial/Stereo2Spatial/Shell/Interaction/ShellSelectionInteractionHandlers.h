#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>

#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "Shell/Catalog/Models/ModelInventoryItem.h"

namespace Stereo2Spatial
{
struct ShellSelectionInteractionContext
{
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void()> raisePlaybackPropertyChanges;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void(std::wstring_view summary)> updateActionSummary;
    std::function<void(std::wstring_view key, std::wstring_view value)> saveString;
    std::function<void()> queueProjectionRefresh;
    std::function<bool(std::wstring_view left, std::wstring_view right)> pathTokensEqual;
};

bool SyncSelectedLibraryTrackIdsFromItems(
    ShellSelectionInteractionContext const& context,
    std::vector<int64_t>& selectedTrackIds,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems);

bool ExecuteLibraryTrackSelectionChangedInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem& selectedTrack,
    int64_t& selectedTrackId,
    std::vector<int64_t>& selectedTrackIds,
    winrt::Windows::Foundation::IInspectable const& selectedItem,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems,
    bool announceSelection);

bool ExecuteSelectedLibraryTrackInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem& selectedTrack,
    int64_t& selectedTrackId,
    winrt::Windows::Foundation::IInspectable const& value,
    bool announceSelection);

bool ExecuteClearSelectedLibraryTrackInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem& selectedTrack,
    int64_t& selectedTrackId,
    std::vector<int64_t>& selectedTrackIds,
    bool announceSelection);

bool ExecuteRestoreSelectedLibraryTrackInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem& selectedTrack,
    int64_t& selectedTrackId,
    std::vector<int64_t>& selectedTrackIds,
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryTrackItem> const& libraryTracks,
    std::optional<uint32_t> const& primaryLibraryTrackIndex,
    std::vector<int64_t> nextSelectedTrackIds);

bool ExecuteSelectedModelInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::ModelInventoryItem& selectedModel,
    std::wstring& selectedModelPath,
    winrt::Windows::Foundation::IInspectable const& value,
    bool persistSelection,
    bool announceSelection);
} // namespace Stereo2Spatial
