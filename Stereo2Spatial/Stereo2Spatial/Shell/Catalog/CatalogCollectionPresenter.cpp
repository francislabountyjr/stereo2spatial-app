#include "pch.h"
#include "Shell/Catalog/CatalogCollectionPresenter.h"

#include "Shell/Catalog/CatalogCollectionPresenter.Internal.h"

using namespace winrt;
using namespace Windows::Foundation;
using namespace ::Stereo2Spatial::Detail::ShellCatalogCollectionPresenter;

namespace
{
bool MatchesLibraryRootSnapshot(
    winrt::Stereo2Spatial::LibraryRootItem const& item,
    ::Stereo2Spatial::LibraryRootSnapshot const& snapshot)
{
    return item &&
           item.Title() == snapshot.title &&
           item.Summary() == snapshot.summary &&
           item.PathText() == snapshot.pathText;
}

winrt::Stereo2Spatial::ModelArchitecture ProjectModelArchitecture(
    ::Stereo2Spatial::ModelInventorySnapshot const& snapshot) noexcept
{
    if (!snapshot.hasCapabilities)
    {
        return winrt::Stereo2Spatial::ModelArchitecture::Unknown;
    }
    return snapshot.architecture == s2s::model::SpatialModelArchitecture::LegacyVae
               ? winrt::Stereo2Spatial::ModelArchitecture::LegacyVae
               : winrt::Stereo2Spatial::ModelArchitecture::Waveform;
}

winrt::Stereo2Spatial::ModelOutputMode ProjectModelOutputMode(
    ::Stereo2Spatial::ModelInventorySnapshot const& snapshot) noexcept
{
    if (!snapshot.hasCapabilities)
    {
        return winrt::Stereo2Spatial::ModelOutputMode::Unknown;
    }
    return snapshot.outputMode == s2s::model::SpatialOutputMode::DirectBinaural
               ? winrt::Stereo2Spatial::ModelOutputMode::DirectBinaural
               : winrt::Stereo2Spatial::ModelOutputMode::SpeakerLayout;
}

bool MatchesModelInventorySnapshot(
    winrt::Stereo2Spatial::ModelInventoryItem const& item,
    ::Stereo2Spatial::ModelInventorySnapshot const& snapshot)
{
    return item &&
           item.Title() == snapshot.title &&
           item.Summary() == snapshot.summary &&
           item.Status() == snapshot.status &&
           item.PathText() == snapshot.pathText &&
           item.ContractSummary() == snapshot.contractSummary &&
           item.HasCapabilities() == snapshot.hasCapabilities &&
           item.Architecture() == ProjectModelArchitecture(snapshot) &&
           item.OutputMode() == ProjectModelOutputMode(snapshot) &&
           item.RequiresVae() == snapshot.requiresVae &&
           item.TargetChannels() == snapshot.targetChannels &&
           item.MixStyleDim() == snapshot.mixStyleDim &&
           item.SampleRate() == snapshot.sampleRate &&
           item.ChannelLayout() == snapshot.channelLayout;
}
} // namespace

namespace Stereo2Spatial
{
void ReconcileLibraryRootsCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<LibraryRootSnapshot> const& libraryRoots)
{
    RequireVector(context.libraryRoots, "libraryRoots");

    auto const makeItem =
        [](LibraryRootSnapshot const& root) -> winrt::Stereo2Spatial::LibraryRootItem
    {
        return make<winrt::Stereo2Spatial::implementation::LibraryRootItem>(
            hstring{root.title},
            hstring{root.summary},
            hstring{root.pathText});
    };

    ReconcileObservableItems<winrt::Stereo2Spatial::LibraryRootItem, std::wstring>(
        context.libraryRoots,
        static_cast<uint32_t>(libraryRoots.size()),
        [&](uint32_t const index) -> auto const&
        {
            return libraryRoots[index];
        },
        [](winrt::Stereo2Spatial::LibraryRootItem const& item, uint32_t const index)
        {
            return item
                       ? std::wstring(item.PathText())
                       : std::wstring(L"__missing_root__") + std::to_wstring(index);
        },
        [&](uint32_t const index)
        {
            return libraryRoots[index].pathText;
        },
        makeItem,
        [&](uint32_t const desiredIndex,
            winrt::Stereo2Spatial::LibraryRootItem const& current,
            LibraryRootSnapshot const& root)
        {
            if (!MatchesLibraryRootSnapshot(current, root))
            {
                context.libraryRoots.SetAt(desiredIndex, makeItem(root));
            }
        });
}

void ReconcileModelInventoryCollection(
    ShellCatalogCollectionPresenterContext const& context,
    std::vector<ModelInventorySnapshot> const& modelInventory)
{
    RequireVector(context.modelInventory, "modelInventory");

    auto const makeItem =
        [](ModelInventorySnapshot const& model) -> winrt::Stereo2Spatial::ModelInventoryItem
    {
        return make<winrt::Stereo2Spatial::implementation::ModelInventoryItem>(
            hstring{model.title},
            hstring{model.summary},
            hstring{model.status},
            hstring{model.pathText},
            hstring{model.contractSummary},
            model.hasCapabilities,
            ProjectModelArchitecture(model),
            ProjectModelOutputMode(model),
            model.requiresVae,
            model.targetChannels,
            model.sampleRate,
            hstring{model.channelLayout},
            model.mixStyleDim);
    };

    ReconcileObservableItems<winrt::Stereo2Spatial::ModelInventoryItem, std::wstring>(
        context.modelInventory,
        static_cast<uint32_t>(modelInventory.size()),
        [&](uint32_t const index) -> auto const&
        {
            return modelInventory[index];
        },
        [](winrt::Stereo2Spatial::ModelInventoryItem const& item, uint32_t const index)
        {
            return item
                       ? std::wstring(item.PathText())
                       : std::wstring(L"__missing_model__") + std::to_wstring(index);
        },
        [&](uint32_t const index)
        {
            return modelInventory[index].pathText;
        },
        makeItem,
        [&](uint32_t const desiredIndex,
            winrt::Stereo2Spatial::ModelInventoryItem const& current,
            ModelInventorySnapshot const& model)
        {
            if (!MatchesModelInventorySnapshot(current, model))
            {
                context.modelInventory.SetAt(desiredIndex, makeItem(model));
            }
        });
}
} // namespace Stereo2Spatial
