#include "Shell/Catalog/ShellViewProjection.Internal.h"

namespace Stereo2Spatial::Detail::ShellViewProjection
{
namespace
{
std::wstring ModelArchitectureSearchText(ModelInventorySnapshot const& model)
{
    if (!model.hasCapabilities)
    {
        return {};
    }
    return model.architecture == s2s::model::SpatialModelArchitecture::LegacyVae
               ? L"V1 EAR-VAE legacy_vae"
               : L"V2 waveform";
}

std::wstring ModelOutputSearchText(ModelInventorySnapshot const& model)
{
    if (!model.hasCapabilities)
    {
        return {};
    }
    if (model.outputMode == s2s::model::SpatialOutputMode::DirectBinaural)
    {
        return L"Direct binaural";
    }
    return model.channelLayout + L" speaker layout";
}
} // namespace

std::vector<LibraryRootSnapshot> BuildProjectedLibraryRootsCore(
    std::vector<LibraryRootSnapshot> const& libraryRoots,
    std::wstring_view const searchQuery)
{
    if (searchQuery.empty())
    {
        return libraryRoots;
    }

    std::vector<LibraryRootSnapshot> projectedRoots;
    projectedRoots.reserve(libraryRoots.size());
    for (auto const& root : libraryRoots)
    {
        if (MatchesProjectedSearch(searchQuery, {root.title, root.summary, root.pathText}))
        {
            projectedRoots.push_back(root);
        }
    }

    return projectedRoots;
}

std::vector<ModelInventorySnapshot> BuildProjectedModelInventoryCore(
    std::vector<ModelInventorySnapshot> const& modelInventory,
    std::wstring_view const searchQuery)
{
    if (searchQuery.empty())
    {
        return modelInventory;
    }

    std::vector<ModelInventorySnapshot> projectedInventory;
    projectedInventory.reserve(modelInventory.size());
    for (auto const& model : modelInventory)
    {
        auto const architecture = ModelArchitectureSearchText(model);
        auto const output = ModelOutputSearchText(model);
        if (MatchesProjectedSearch(
                searchQuery,
                {model.title,
                 model.summary,
                 model.pathText,
                 model.contractSummary,
                 model.status,
                 architecture,
                 output}))
        {
            projectedInventory.push_back(model);
        }
    }

    return projectedInventory;
}
} // namespace Stereo2Spatial::Detail::ShellViewProjection

namespace Stereo2Spatial
{
std::vector<LibraryRootSnapshot> BuildProjectedLibraryRoots(
    std::vector<LibraryRootSnapshot> const& libraryRoots,
    std::wstring_view const searchQuery)
{
    return Detail::ShellViewProjection::BuildProjectedLibraryRootsCore(
        libraryRoots,
        NormalizeShellSearchText(searchQuery));
}

std::vector<ModelInventorySnapshot> BuildProjectedModelInventory(
    std::vector<ModelInventorySnapshot> const& modelInventory,
    std::wstring_view const searchQuery)
{
    return Detail::ShellViewProjection::BuildProjectedModelInventoryCore(
        modelInventory,
        NormalizeShellSearchText(searchQuery));
}
} // namespace Stereo2Spatial
