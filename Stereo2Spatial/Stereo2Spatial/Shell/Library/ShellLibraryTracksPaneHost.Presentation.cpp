#include "pch.h"

#include "Shell/Library/ShellLibraryTracksPaneHost.h"

#include "Shell/Generation/GenerationAssets.h"
#include "Shell/Generation/GenerationAssetViewState.h"
#include "Shell/Library/LibrarySelectionCoordinator.h"

using namespace winrt;
using namespace Windows::Foundation;
using namespace Windows::Foundation::Collections;

namespace winrt::Stereo2Spatial::implementation
{
hstring ShellLibraryTracksPaneHost::LibraryQueueDefaultsSummary() const
{
    if (auto const configurationDomainState = ConfigurationDomainState())
    {
        auto const generationAssetsDomainState = GenerationAssetsDomainState();
        if (generationAssetsDomainState == nullptr)
        {
            return {};
        }

        auto const selectedModel =
            ::Stereo2Spatial::BuildShellSelectedModelDetails(
                generationAssetsDomainState->selectedModel);
        auto const summary = configurationDomainState->settingsCoordinator.BuildLibraryQueueDefaultsSummary(
            selectedModel ? std::wstring_view{selectedModel->title} : std::wstring_view{},
            selectedModel && ::Stereo2Spatial::IsValidatedModelBundleStatus(selectedModel->status),
            !generationAssetsDomainState->selectedHrtfPath.empty(),
            selectedModel && selectedModel->directBinaural,
            generationAssetsDomainState->selectedModel &&
                generationAssetsDomainState->selectedModel.SupportsMixStyleConditioning());
        return hstring{L"Settings defaults: " + summary};
    }

    return {};
}

hstring ShellLibraryTracksPaneHost::LibrarySelectionSummary() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const configurationDomainState = ConfigurationDomainState();
        if (configurationDomainState == nullptr)
        {
            return {};
        }
        auto const generationAssetsDomainState = GenerationAssetsDomainState();
        if (generationAssetsDomainState == nullptr)
        {
            return {};
        }

        auto const selectedModel =
            ::Stereo2Spatial::BuildShellSelectedModelDetails(
                generationAssetsDomainState->selectedModel);
        auto const outputMode = selectedModel && selectedModel->directBinaural
                                    ? s2s::model::SpatialOutputMode::DirectBinaural
                                    : s2s::model::SpatialOutputMode::SpeakerLayout;

        auto const& projectedTracks = catalogDomainState->snapshotState.ProjectedSnapshot().libraryTracks;
        return hstring{::Stereo2Spatial::ShellLibrarySelectionCoordinator::BuildSelectionSummary(
            projectedTracks,
            catalogDomainState->selectedLibraryTrackIds,
            configurationDomainState->settingsCoordinator.AutoDeleteSpatialArtifactEnabled(),
            configurationDomainState->settingsCoordinator.AutoSkipBinauralArtifactEnabled(),
            outputMode)};
    }

    return {};
}

bool ShellLibraryTracksPaneHost::HasLibraryTracks() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        return catalogDomainState->snapshotState.TotalProjectedLibraryTrackCount(
                   !catalogDomainState->searchQuery.empty()) > 0;
    }

    return false;
}

bool ShellLibraryTracksPaneHost::IsLibraryEmpty() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        return catalogDomainState->snapshotState.TotalProjectedLibraryTrackCount(
                   !catalogDomainState->searchQuery.empty()) == 0;
    }

    return true;
}

bool ShellLibraryTracksPaneHost::CanClearLibraryTrackSelection() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        return !catalogDomainState->selectedLibraryTrackIds.empty();
    }

    return false;
}

bool ShellLibraryTracksPaneHost::CanQueueSelectedLibraryTracks() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const configurationDomainState = ConfigurationDomainState();
        if (configurationDomainState == nullptr)
        {
            return false;
        }
        auto const generationAssetsDomainState = GenerationAssetsDomainState();
        if (generationAssetsDomainState == nullptr)
        {
            return false;
        }

        auto const selectedModel =
            ::Stereo2Spatial::BuildShellSelectedModelDetails(
                generationAssetsDomainState->selectedModel);
        auto const outputMode = selectedModel && selectedModel->directBinaural
                                    ? s2s::model::SpatialOutputMode::DirectBinaural
                                    : s2s::model::SpatialOutputMode::SpeakerLayout;

        auto const& projectedTracks = catalogDomainState->snapshotState.ProjectedSnapshot().libraryTracks;
        return ::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanQueueSelectedTracks(
            projectedTracks,
            catalogDomainState->selectedLibraryTrackIds,
            configurationDomainState->settingsCoordinator.AutoDeleteSpatialArtifactEnabled(),
            configurationDomainState->settingsCoordinator.AutoSkipBinauralArtifactEnabled(),
            outputMode);
    }

    return false;
}

bool ShellLibraryTracksPaneHost::CanDeleteSelectedSpatialArtifacts() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const& projectedTracks = catalogDomainState->snapshotState.ProjectedSnapshot().libraryTracks;
        return ::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanDeleteSelectedSpatialArtifacts(
            projectedTracks,
            catalogDomainState->selectedLibraryTrackIds);
    }

    return false;
}

bool ShellLibraryTracksPaneHost::CanDeleteSelectedBinauralArtifacts() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        auto const& projectedTracks = catalogDomainState->snapshotState.ProjectedSnapshot().libraryTracks;
        return ::Stereo2Spatial::ShellLibrarySelectionCoordinator::CanDeleteSelectedBinauralArtifacts(
            projectedTracks,
            catalogDomainState->selectedLibraryTrackIds);
    }

    return false;
}

IObservableVector<winrt::Stereo2Spatial::LibraryTrackItem> ShellLibraryTracksPaneHost::LibraryTracks() const
{
    if (auto const catalogDomainState = CatalogDomainState())
    {
        return catalogDomainState->libraryTracks;
    }

    return nullptr;
}
} // namespace winrt::Stereo2Spatial::implementation
