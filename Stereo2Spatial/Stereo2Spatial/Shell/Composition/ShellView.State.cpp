#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Diagnostics/DiagnosticsService.h"
#include "Shell/Infrastructure/ShellPropertyChangeNotifier.h"
#include "Shell/Interaction/ShellProgressInteractionHandlers.h"

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::RaiseSnapshotPropertyChanges()
{
    RaiseProjectionPropertyChanges();
    RaisePropertyChanged(L"LogsPath");
    RaisePropertyChanged(L"RestoreLastSessionEnabled");
    RaisePropertyChanged(L"CollectStartupTracesEnabled");
    RaisePropertyChanged(L"CollectCrashDumpsEnabled");
    RaisePropertyChanged(L"QueueCompletionNotificationsEnabled");
}

void ShellView::RaiseProjectionPropertyChanges()
{
    RaisePropertyChanged(L"LibraryRoots");
    RaisePropertyChanged(L"LibraryTracks");
    RaisePropertyChanged(L"LibraryQueue");
    RaisePropertyChanged(L"HistoryJobs");
    RaisePropertyChanged(L"ModelInventory");
    RaisePropertyChanged(L"HasLibraryRoots");
    RaisePropertyChanged(L"IsLibraryRootsEmpty");
    RaisePropertyChanged(L"HasLibraryTracks");
    RaisePropertyChanged(L"IsLibraryEmpty");
    RaisePropertyChanged(L"HasLibraryQueue");
    RaisePropertyChanged(L"IsLibraryQueueEmpty");
    RaisePropertyChanged(L"HasHistoryJobs");
    RaisePropertyChanged(L"IsHistoryEmpty");
    RaisePropertyChanged(L"HasModelInventory");
    RaisePropertyChanged(L"IsModelInventoryEmpty");
    RaisePropertyChanged(L"AutoDeleteSpatialArtifactEnabled");
    RaisePropertyChanged(L"AutoSkipBinauralArtifactEnabled");
    RaiseLibraryPropertyChanges();
    RaisePlaybackPropertyChanges();
    RaiseGenerationPropertyChanges();
}

void ShellView::RaiseGenerationPropertyChanges()
{
    RaisePropertyChanged(L"SelectedModel");
    RaisePropertyChanged(L"SelectedModelSummary");
    RaisePropertyChanged(L"GenerationSolverSelectionIndex");
    RaisePropertyChanged(L"GenerationSolverStepsEnabled");
    RaisePropertyChanged(L"GenerationSolverSteps");
    RaisePropertyChanged(L"GenerationSamplingOrderSelectionIndex");
    RaisePropertyChanged(L"GenerationSeed");
    RaisePropertyChanged(L"IsGenerationMixStyleAvailable");
    RaisePropertyChanged(L"IsGenerationMixStyleConditioned");
    RaisePropertyChanged(L"GenerationMixStylePresetSelectionIndex");
    RaisePropertyChanged(L"GenerationMixStyleControls");
    RaisePropertyChanged(L"GenerationMixStyleAvailabilitySummary");
    RaisePropertyChanged(L"GenerationMixStyleDescription");
    RaisePropertyChanged(L"SelectedHrtfSummary");
    RaisePropertyChanged(L"IsHrtfAvailableForSelectedModel");
    RaisePropertyChanged(L"IsDirectBinauralModelSelected");
    RaisePropertyChanged(L"DirectBinauralHrtfSummary");
    RaisePropertyChanged(L"HuggingFaceModelDownloadSummary");
    RaisePropertyChanged(L"CanToggleSelectedModelResidency");
    RaisePropertyChanged(L"ModelResidencyButtonLabel");
    RaisePropertyChanged(L"CanDownloadModelFromHuggingFace");
    RaisePropertyChanged(L"CanCancelRecommendedModelDownload");
    RaisePropertyChanged(L"IsRecommendedModelDownloadInFlight");
    RaisePropertyChanged(L"AutoDeleteSpatialArtifactEnabled");
    RaisePropertyChanged(L"AutoSkipBinauralArtifactEnabled");
}

void ShellView::RaiseLibraryPropertyChanges()
{
    RaisePropertyChanged(L"LibraryQueueDefaultsSummary");
    RaisePropertyChanged(L"LibrarySelectionSummary");
    RaisePropertyChanged(L"CanClearLibraryTrackSelection");
    RaisePropertyChanged(L"CanQueueSelectedLibraryTracks");
    RaisePropertyChanged(L"CanDeleteSelectedSpatialArtifacts");
    RaisePropertyChanged(L"CanDeleteSelectedBinauralArtifacts");
    RaisePropertyChanged(L"CanCancelLibraryImport");
    RaisePropertyChanged(L"CanCancelLibraryRescan");
}

void ShellView::RaisePlaybackPropertyChanges()
{
    RefreshPlaybackPanePresentationState();
    for (auto const propertyName : ::Stereo2Spatial::PlaybackPanePropertyNames())
    {
        RaisePropertyChanged(propertyName);
    }
    UpdateSystemMediaTransportControls();
}

void ShellView::RaisePropertyChanged(std::wstring_view propertyName)
{
    try
    {
        if (m_propertyChanged)
        {
            m_propertyChanged(
                *this,
                Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{winrt::hstring{propertyName}});
        }
        if (m_shellPropertyChangeNotifier)
        {
            m_shellPropertyChangeNotifier->NotifyPropertyChanged(propertyName);
        }
    }
    catch (winrt::hresult_error const& error)
    {
        ::Stereo2Spatial::LogDiagnosticsException(
            L"shell.raise_property_changed",
            std::wstring(L"Raising shell property changed failed for property: ") +
                std::wstring(propertyName),
            error);
        throw;
    }
    catch (std::exception const& error)
    {
        ::Stereo2Spatial::LogDiagnosticsException(
            L"shell.raise_property_changed",
            std::wstring(L"Raising shell property changed failed for property: ") +
                std::wstring(propertyName),
            error);
        throw;
    }
    catch (...)
    {
        ::Stereo2Spatial::LogDiagnosticsUnknownException(
            L"shell.raise_property_changed",
            std::wstring(L"Raising shell property changed failed for property: ") +
                std::wstring(propertyName));
        throw;
    }
}
} // namespace winrt::Stereo2Spatial::implementation
