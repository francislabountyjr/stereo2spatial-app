#include "pch.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"

#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "Shell/Catalog/Models/ModelInventoryItem.h"

#include <algorithm>
#include <array>

namespace
{
std::array<std::wstring_view, 16> const& SelectedModelPropertyNames() noexcept
{
    static constexpr std::array<std::wstring_view, 16> propertyNames{
        L"SelectedModel",
        L"SelectedModelSummary",
        L"IsGenerationMixStyleAvailable",
        L"IsGenerationMixStyleConditioned",
        L"GenerationMixStylePresetSelectionIndex",
        L"GenerationMixStyleControls",
        L"GenerationMixStyleAvailabilitySummary",
        L"GenerationMixStyleDescription",
        L"CanToggleSelectedModelResidency",
        L"ModelResidencyButtonLabel",
        L"LibraryQueueDefaultsSummary",
        L"LibrarySelectionSummary",
        L"CanQueueSelectedLibraryTracks",
        L"IsHrtfAvailableForSelectedModel",
        L"IsDirectBinauralModelSelected",
        L"DirectBinauralHrtfSummary",
    };
    return propertyNames;
}

std::vector<int64_t> CollectSelectedLibraryTrackIds(
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)
{
    std::vector<int64_t> selectedTrackIds;
    for (auto const& item : selectedItems)
    {
        auto const track = item.try_as<winrt::Stereo2Spatial::LibraryTrackItem>();
        if (!track)
        {
            continue;
        }

        auto const trackId = track.TrackId();
        if (std::find(selectedTrackIds.begin(), selectedTrackIds.end(), trackId) == selectedTrackIds.end())
        {
            selectedTrackIds.push_back(trackId);
        }
    }

    return selectedTrackIds;
}

bool ReplaceSelectedLibraryTrackIds(
    Stereo2Spatial::ShellSelectionInteractionContext const& context,
    std::vector<int64_t>& selectedTrackIds,
    std::vector<int64_t> nextSelectedTrackIds,
    bool const raiseLibraryPropertyChanges)
{
    if (nextSelectedTrackIds == selectedTrackIds)
    {
        return false;
    }

    selectedTrackIds = std::move(nextSelectedTrackIds);
    if (raiseLibraryPropertyChanges &&
        context.raiseLibraryPropertyChanges)
    {
        context.raiseLibraryPropertyChanges();
    }

    return true;
}

winrt::Windows::Foundation::IInspectable ResolveSelectedLibraryTrackValue(
    winrt::Windows::Foundation::IInspectable const& selectedItem,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)
{
    if (selectedItem)
    {
        return selectedItem;
    }

    winrt::Windows::Foundation::IInspectable latestAddedItem{nullptr};
    for (auto const& item : addedItems)
    {
        latestAddedItem = item;
    }
    if (latestAddedItem)
    {
        return latestAddedItem;
    }

    winrt::Windows::Foundation::IInspectable resolvedSelection{nullptr};
    for (auto const& item : selectedItems)
    {
        resolvedSelection = item;
    }

    return resolvedSelection;
}

winrt::Stereo2Spatial::LibraryTrackItem ResolveLibraryTrackAtIndex(
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryTrackItem> const& libraryTracks,
    std::optional<uint32_t> const& primaryLibraryTrackIndex)
{
    if (!primaryLibraryTrackIndex.has_value() ||
        !libraryTracks ||
        *primaryLibraryTrackIndex >= libraryTracks.Size())
    {
        return nullptr;
    }

    return libraryTracks.GetAt(*primaryLibraryTrackIndex);
}
} // namespace

namespace Stereo2Spatial
{
bool SyncSelectedLibraryTrackIdsFromItems(
    ShellSelectionInteractionContext const& context,
    std::vector<int64_t>& selectedTrackIds,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems)
{
    return ReplaceSelectedLibraryTrackIds(
        context,
        selectedTrackIds,
        CollectSelectedLibraryTrackIds(selectedItems),
        true);
}

bool ExecuteLibraryTrackSelectionChangedInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem& selectedTrack,
    int64_t& selectedTrackId,
    std::vector<int64_t>& selectedTrackIds,
    winrt::Windows::Foundation::IInspectable const& selectedItem,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& addedItems,
    winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable> const& selectedItems,
    bool const announceSelection)
{
    auto const selectionIdsChanged = ReplaceSelectedLibraryTrackIds(
        context,
        selectedTrackIds,
        CollectSelectedLibraryTrackIds(selectedItems),
        true);
    auto const selectedTrackChanged = ExecuteSelectedLibraryTrackInteraction(
        context,
        selectedTrack,
        selectedTrackId,
        ResolveSelectedLibraryTrackValue(
            selectedItem,
            addedItems,
            selectedItems),
        announceSelection);
    return selectionIdsChanged || selectedTrackChanged;
}

bool ExecuteSelectedLibraryTrackInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem& selectedTrack,
    int64_t& selectedTrackId,
    winrt::Windows::Foundation::IInspectable const& value,
    bool const announceSelection)
{
    auto const track = value.try_as<winrt::Stereo2Spatial::LibraryTrackItem>();
    auto const nextTrackId = track ? track.TrackId() : 0;
    if (selectedTrack == track && selectedTrackId == nextTrackId)
    {
        return false;
    }

    selectedTrack = track;
    selectedTrackId = nextTrackId;
    if (context.raisePlaybackPropertyChanges)
    {
        context.raisePlaybackPropertyChanges();
    }

    if (announceSelection && context.updateActionSummary)
    {
        context.updateActionSummary(
            track
                ? std::wstring{L"Selected library track: "} + std::wstring(track.Title()) + L"."
                : std::wstring{L"Cleared the library track selection."});
    }

    return true;
}

bool ExecuteClearSelectedLibraryTrackInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem& selectedTrack,
    int64_t& selectedTrackId,
    std::vector<int64_t>& selectedTrackIds,
    bool const announceSelection)
{
    auto const selectionIdsChanged = ReplaceSelectedLibraryTrackIds(
        context,
        selectedTrackIds,
        {},
        true);
    auto const selectedTrackChanged = ExecuteSelectedLibraryTrackInteraction(
        context,
        selectedTrack,
        selectedTrackId,
        winrt::Windows::Foundation::IInspectable{nullptr},
        announceSelection);
    return selectionIdsChanged || selectedTrackChanged;
}

bool ExecuteRestoreSelectedLibraryTrackInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::LibraryTrackItem& selectedTrack,
    int64_t& selectedTrackId,
    std::vector<int64_t>& selectedTrackIds,
    winrt::Windows::Foundation::Collections::IObservableVector<winrt::Stereo2Spatial::LibraryTrackItem> const& libraryTracks,
    std::optional<uint32_t> const& primaryLibraryTrackIndex,
    std::vector<int64_t> nextSelectedTrackIds)
{
    auto const selectionIdsChanged = ReplaceSelectedLibraryTrackIds(
        context,
        selectedTrackIds,
        std::move(nextSelectedTrackIds),
        false);
    auto const selectedTrackChanged = ExecuteSelectedLibraryTrackInteraction(
        context,
        selectedTrack,
        selectedTrackId,
        ResolveLibraryTrackAtIndex(
            libraryTracks,
            primaryLibraryTrackIndex),
        false);
    return selectionIdsChanged || selectedTrackChanged;
}

bool ExecuteSelectedModelInteraction(
    ShellSelectionInteractionContext const& context,
    winrt::Stereo2Spatial::ModelInventoryItem& selectedModel,
    std::wstring& selectedModelPath,
    winrt::Windows::Foundation::IInspectable const& value,
    bool const persistSelection,
    bool const announceSelection)
{
    auto const model = value.try_as<winrt::Stereo2Spatial::ModelInventoryItem>();
    auto nextPath = selectedModelPath;
    if (model)
    {
        nextPath = std::wstring(model.PathText());
    }
    else if (persistSelection)
    {
        nextPath.clear();
    }

    auto const pathsEqual = context.pathTokensEqual
                                ? context.pathTokensEqual(selectedModelPath, nextPath)
                                : selectedModelPath == nextPath;
    if (selectedModel == model && pathsEqual)
    {
        return false;
    }

    selectedModel = model;
    selectedModelPath = std::move(nextPath);

    if (persistSelection && context.saveString)
    {
        context.saveString(L"selected_model_path", selectedModelPath);
    }

    if (context.raisePropertyChanged)
    {
        for (auto const propertyName : SelectedModelPropertyNames())
        {
            context.raisePropertyChanged(propertyName);
        }
    }

    if (persistSelection && context.queueProjectionRefresh)
    {
        context.queueProjectionRefresh();
    }

    if (announceSelection && context.updateActionSummary)
    {
        context.updateActionSummary(
            model
                ? std::wstring{L"Selected model: "} + std::wstring(model.Title()) + L"."
                : std::wstring{L"Cleared the model selection."});
    }

    return true;
}
} // namespace Stereo2Spatial
