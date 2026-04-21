#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Catalog/Models/LibraryTrackItem.h"
#include "Shell/Catalog/Models/ModelInventoryItem.h"
#include "Shell/Library/ShellLibrarySurfaceHost.h"
#include "Shell/Library/LibraryTracksListAdapter.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"

#include <utility>

using namespace winrt;
using namespace Windows::Foundation;

namespace winrt::Stereo2Spatial::implementation
{
::Stereo2Spatial::ShellSelectionRestoreCommandContext ShellView::BuildSelectionRestoreCommandContext()
{
    ::Stereo2Spatial::ShellSelectionRestoreCommandContext context;
    context.visibleLibraryTrackIds =
        [this]()
    {
        std::vector<int64_t> visibleLibraryTrackIds;
        visibleLibraryTrackIds.reserve(m_catalogDomainState.libraryTracks.Size());
        for (auto const& track : m_catalogDomainState.libraryTracks)
        {
            visibleLibraryTrackIds.push_back(track ? track.TrackId() : 0);
        }

        return visibleLibraryTrackIds;
    };
    context.selectedLibraryTrackIds =
        [this]()
    {
        return m_catalogDomainState.selectedLibraryTrackIds;
    };
    context.selectedLibraryTrackId =
        [this]()
    {
        return m_catalogDomainState.selectedLibraryTrackId;
    };
    context.applyLibraryTrackSelection =
        [this](
            std::optional<uint32_t> const primaryLibraryTrackIndex,
            std::vector<uint32_t> selectedLibraryTrackIndices,
            std::vector<int64_t> selectedLibraryTrackIds)
    {
        if (auto const librarySurfaceHost = SurfaceHost().LibrarySurfaceHost())
        {
            if (auto const adapter =
                    winrt::get_self<winrt::Stereo2Spatial::implementation::ShellLibrarySurfaceHost>(
                        librarySurfaceHost)
                        ->LibraryTracksListAdapter())
            {
                adapter->ApplyLibraryTrackSelection(
                    primaryLibraryTrackIndex,
                    std::move(selectedLibraryTrackIndices),
                    std::move(selectedLibraryTrackIds));
            }
        }
    };
    context.visibleModelPaths =
        [this]()
    {
        std::vector<std::wstring> visibleModelPaths;
        visibleModelPaths.reserve(m_catalogDomainState.modelInventory.Size());
        for (auto const& model : m_catalogDomainState.modelInventory)
        {
            visibleModelPaths.push_back(model ? std::wstring(model.PathText()) : std::wstring{});
        }

        return visibleModelPaths;
    };
    context.selectedModelPath =
        [this]()
    {
        return m_generationAssetsDomainState.selectedModelPath;
    };
    context.pathMatches =
        [](std::wstring_view const left, std::wstring_view const right)
    {
        return PathTokensEqual(left, right);
    };
    context.applyModelSelection =
        [this](std::optional<uint32_t> const selectedModelIndex)
    {
        winrt::Stereo2Spatial::ModelInventoryItem selectedModel{nullptr};
        if (selectedModelIndex.has_value() &&
            *selectedModelIndex < m_catalogDomainState.modelInventory.Size())
        {
            selectedModel = m_catalogDomainState.modelInventory.GetAt(*selectedModelIndex);
        }

        ::Stereo2Spatial::ExecuteSelectedModelInteraction(
            BuildSelectionInteractionContext(),
            m_generationAssetsDomainState.selectedModel,
            m_generationAssetsDomainState.selectedModelPath,
            selectedModel,
            false,
            false);
    };
    return context;
}
} // namespace winrt::Stereo2Spatial::implementation
