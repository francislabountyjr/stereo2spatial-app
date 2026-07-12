#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>

#include "Shell/Catalog/CatalogDomainState.h"
#include "Shell/Playback/PlaybackDomainState.h"
#include "Shell/Generation/GenerationAssetsDomainState.h"
#include "Shell/Generation/GenerationOverrideProfiles.h"
#include "Shell/Infrastructure/ShellConfigurationDomainState.h"
#include "Shell/Maintenance/ShellMaintenanceOperationState.h"
#include "Shell/Composition/ShellViewLifecycleState.h"
#include "ShellView.g.h"

namespace winrt::Stereo2Spatial
{
struct ShellActionSummaryHost;
struct ShellBehaviorSettingsCardHost;
struct ShellChromeSurfaceHost;
struct ShellDiagnosticsSettingsCardHost;
struct ShellGenerationSettingsCardHost;
struct ShellHistorySectionHost;
struct ShellLibraryRootsPaneHost;
struct ShellLibrarySelectionCardHost;
struct ShellLibraryTracksPaneHost;
struct ShellPlaybackBarHost;
struct ShellQueueSectionHost;
struct ShellSectionPresentationHost;
struct ShellThemeSettingsCardHost;
struct ShellViewSurfaceHost;
} // namespace winrt::Stereo2Spatial

namespace Stereo2Spatial
{
class ShellActivityCommandAdapter;
class ShellBehaviorSettingsCommandAdapter;
enum class ShellFolderPickerPurpose : int;
enum class ShellDiagnosticsFolderTarget : int;
class ShellChromeCommandAdapter;
class ShellDiagnosticsCommandAdapter;
enum class ShellLibraryQueueMutationAction : int;
struct ShellCatalogReadAccess;
struct ShellConfigurationReadAccess;
struct ShellGenerationAssetsReadAccess;
class ShellGenerationSettingsCommandAdapter;
class ShellHistoryListAdapter;
class ShellLibraryActionCommandAdapter;
class ShellLibraryMaintenanceCommandAdapter;
class ShellLibrarySelectionCommandAdapter;
class ShellLibraryTracksListAdapter;
struct ShellMaintenanceReadAccess;
class ShellNavigationAdapter;
class ShellPlaybackCommandAdapter;
struct ShellPlaybackReadAccess;
class ShellPropertyChangeNotifier;
class ShellProgressReadAccess;
struct ShellSectionReadAccess;
class ShellThemeCommandAdapter;
class ShellThemeVisualProbeAdapter;
enum class ShellViewSection : int;
struct ShellLibraryTrackBulkSelectionResult;
struct ShellDataSnapshot;
class ShellSnapshotState;
struct ShellViewProjectedSnapshot;
struct ShellViewProjectionOptions;
enum class ShellSnapshotProjectionUpdateResult : int;
struct LibraryTrackSnapshot;
struct LibraryQueueSnapshot;
struct HistoryJobSnapshot;
struct GenerationJobHistoryEntry;
struct ShellMaintenanceCommandContext;
struct ShellMaintenanceRuntimeServices;
struct ShellLibraryInteractionContext;
struct ShellLibraryQueueCommandContext;
struct ShellSectionInteractionContext;
struct ShellSettingsInteractionContext;
struct ShellThemeInteractionContext;
struct ShellThemeResourceApplicationContext;
struct ShellThemeVisualProbeContext;
struct ShellListViewportInteractionContext;
struct ShellRefreshInteractionContext;
struct ShellSelectionInteractionContext;
struct ShellPlaybackInteractionContext;
struct ShellPlaybackSeekTimerContext;
struct ShellPlaybackPanePresentationContext;
struct ShellPlaybackPresentationContext;
struct ShellPlaybackTrack;
struct ShellProgressInteractionContext;
struct ShellPlaybackSessionCommandContext;
struct ShellPlaybackRuntimeServices;
struct ShellSystemMediaTransportBridgeContext;
struct ShellGenerationAssetRuntimeServices;
struct ShellLibraryInteractionRuntimeServices;
struct ShellLibraryQueueRuntimeServices;
struct ShellLibraryQueueRuntime;
struct ShellDeferredStartupScheduleContext;
struct ShellStartupQueuePumpContext;
struct ShellDeferredStartupCommandContext;
struct ShellCatalogCollectionPresenterContext;
struct ShellCatalogProjectionCommandContext;
struct ShellSelectionRestoreCommandContext;
struct ShellSnapshotPublicationRuntimeServices;
struct ShellSnapshotPublicationCommandContext;
struct ShellSnapshotRefreshRuntimeServices;
struct ShellSnapshotRefreshSchedulerContext;
struct ShellSnapshotRefreshCommandContext;
} // namespace Stereo2Spatial

namespace winrt::Stereo2Spatial::implementation
{
struct ShellActionSummaryHost;
struct ShellBehaviorSettingsCardHost;
struct ShellChromeSurfaceHost;
struct ShellDiagnosticsSettingsCardHost;
struct ShellGenerationSettingsCardHost;
struct ShellHistorySectionHost;
struct ShellLibraryRootsPaneHost;
struct ShellLibrarySelectionCardHost;
struct ShellLibraryTracksPaneHost;
struct ShellPlaybackBarHost;
struct ShellQueueSectionHost;
struct ShellSectionPresentationHost;
struct ShellThemeSettingsCardHost;
struct ShellViewSurfaceHost;

struct ShellView : ShellViewT<ShellView>
{
    ShellView();
    ~ShellView();
    void ArmProgressFlushTimer();

    void InitializeWindowHandle(HWND windowHandle);

    Microsoft::UI::Xaml::UIElement TitleBarElement();
    winrt::Stereo2Spatial::ShellViewSurfaceHost SurfaceHost();
    winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
    void PropertyChanged(winrt::event_token const& token) noexcept;

  private:
    static constexpr uint32_t kInitialLibraryTrackPageSize = 120;
    static constexpr uint32_t kLibraryTrackPageIncrement = 80;
    static constexpr uint32_t kInitialHistoryJobPageSize = 120;
    static constexpr uint32_t kHistoryJobPageIncrement = 120;

    ::Stereo2Spatial::ShellViewSection m_currentSection;
    winrt::Stereo2Spatial::ShellViewSurfaceHost m_surfaceHost{nullptr};
    ::Stereo2Spatial::ShellViewLifecycleState m_lifecycleState;
    ::Stereo2Spatial::ShellMaintenanceOperationState m_maintenanceOperationState;
    ::Stereo2Spatial::ShellCatalogDomainState m_catalogDomainState;
    ::Stereo2Spatial::ShellGenerationAssetsDomainState m_generationAssetsDomainState;
    ::Stereo2Spatial::ShellPlaybackDomainState m_playbackDomainState;
    ::Stereo2Spatial::ShellConfigurationDomainState m_configurationDomainState;
    bool m_generationOverrideDialogInFlight = false;
    std::shared_ptr<::Stereo2Spatial::ShellCatalogReadAccess> m_shellCatalogReadAccess;
    std::shared_ptr<::Stereo2Spatial::ShellConfigurationReadAccess> m_shellConfigurationReadAccess;
    std::shared_ptr<::Stereo2Spatial::ShellGenerationAssetsReadAccess> m_shellGenerationAssetsReadAccess;
    std::shared_ptr<::Stereo2Spatial::ShellMaintenanceReadAccess> m_shellMaintenanceReadAccess;
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackReadAccess> m_shellPlaybackReadAccess;
    std::shared_ptr<::Stereo2Spatial::ShellSectionReadAccess> m_shellSectionReadAccess;
    std::shared_ptr<::Stereo2Spatial::ShellProgressReadAccess> m_shellProgressReadAccess;
    std::shared_ptr<::Stereo2Spatial::ShellActivityCommandAdapter> m_shellActivityCommands;
    std::shared_ptr<::Stereo2Spatial::ShellHistoryListAdapter> m_shellHistoryListAdapter;
    std::shared_ptr<::Stereo2Spatial::ShellBehaviorSettingsCommandAdapter> m_shellBehaviorSettingsCommands;
    std::shared_ptr<::Stereo2Spatial::ShellChromeCommandAdapter> m_shellChromeCommands;
    std::shared_ptr<::Stereo2Spatial::ShellDiagnosticsCommandAdapter> m_shellDiagnosticsCommands;
    std::shared_ptr<::Stereo2Spatial::ShellGenerationSettingsCommandAdapter> m_shellGenerationSettingsCommands;
    std::shared_ptr<::Stereo2Spatial::ShellLibraryActionCommandAdapter> m_shellLibraryActionCommands;
    std::shared_ptr<::Stereo2Spatial::ShellLibraryMaintenanceCommandAdapter> m_shellLibraryMaintenanceCommands;
    std::shared_ptr<::Stereo2Spatial::ShellLibrarySelectionCommandAdapter> m_shellLibrarySelectionCommands;
    std::shared_ptr<::Stereo2Spatial::ShellLibraryTracksListAdapter> m_shellLibraryTracksListAdapter;
    std::shared_ptr<::Stereo2Spatial::ShellNavigationAdapter> m_shellNavigationAdapter;
    std::shared_ptr<::Stereo2Spatial::ShellPlaybackCommandAdapter> m_shellPlaybackCommands;
    std::shared_ptr<::Stereo2Spatial::ShellPropertyChangeNotifier> m_shellPropertyChangeNotifier;
    std::shared_ptr<::Stereo2Spatial::ShellThemeCommandAdapter> m_shellThemeCommands;
    std::shared_ptr<::Stereo2Spatial::ShellThemeVisualProbeAdapter> m_shellThemeVisualProbeAdapter;

    void ApplySectionSelection(::Stereo2Spatial::ShellViewSection section);
    void InitializeSystemMediaTransportControls();
    void UpdateSystemMediaTransportControls();
    ::Stereo2Spatial::BrokeredNativePlaybackService& PlaybackService();
    ::Stereo2Spatial::WindowsMediaPlaybackService& ManagedPlaybackService();
    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackRuntimeServices BuildPlaybackRuntimeServices();
    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackRuntime PlaybackRuntime();
    void InitializeAutomationSurface();
    void InitializeShellStatePathsAndSettings();
    void InitializeShellStateStorageAndReadAccess();
    void InitializeShellCommandAdapters();
    void AttachActivityCommandHandlers();
    void AttachLibraryMaintenanceCommandHandlers();
    void AttachChromeCommandHandlers();
    void AttachSettingsCommandHandlers();
    void AttachLibraryCommandHandlers();
    void AttachThemeCommandHandlers();
    void AttachShellSurfaceHostDependencies();
    void ApplyAutomationThemeOverrides();
    void InitializeShellTimers();
    void RegisterDeferredStartupLoadedHandler();
    void LogShellInitialization() const;
    void LoadPersistedSettings();
    void UnregisterDeferredStartupLoadedHandler() noexcept;
    void CancelRetainedShellOperations() noexcept;
    static void StopAndReleaseTimer(
        winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer& timer) noexcept;
    [[nodiscard]] static bool PathTokensEqual(std::wstring_view left, std::wstring_view right);
    void ApplyResolvedThemeResources();
    bool TryApplyResolvedThemeResources(std::wstring_view operation);
    void QueueThemeVisualProbe(std::wstring_view operation);
    [[nodiscard]] ::Stereo2Spatial::ShellThemeVisualProbeContext BuildThemeVisualProbeContext(
        std::wstring_view operation);
    winrt::Windows::Foundation::IAsyncOperation<winrt::hstring> PickFolderPathAsync(
        ::Stereo2Spatial::ShellFolderPickerPurpose purpose);
    winrt::Windows::Foundation::IAsyncAction OpenShellFolderAsync(
        std::wstring_view folderPath,
        ::Stereo2Spatial::ShellDiagnosticsFolderTarget target);
    void RefreshNativeModelResidencyState();
    void LogStartupCheckpoint(std::wstring_view checkpoint, std::wstring_view details = {}) const;
    bool QueueWorkerAutomationDisabled() const noexcept;
    [[nodiscard]] ::Stereo2Spatial::ShellMaintenanceRuntimeServices BuildMaintenanceRuntimeServices();
    [[nodiscard]] ::Stereo2Spatial::ShellMaintenanceCommandContext BuildMaintenanceCommandContext();
    [[nodiscard]] ::Stereo2Spatial::ShellGenerationAssetRuntimeServices BuildGenerationAssetRuntimeServices();
    [[nodiscard]] ::Stereo2Spatial::ShellLibraryInteractionContext BuildLibraryInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellLibraryQueueCommandContext BuildLibraryQueueCommandContext(
        std::optional<::Stereo2Spatial::ResolvedGenerationQueueOverrides> generationOverrides = std::nullopt,
        std::optional<::Stereo2Spatial::ShellSelectedModelDetails> selectedModelSnapshot = std::nullopt,
        std::optional<std::vector<int64_t>> selectedTrackIdsSnapshot = std::nullopt);
    winrt::Windows::Foundation::IAsyncAction QueueWithGenerationOverridesAsync(
        std::optional<int64_t> trackId);
    [[nodiscard]] ::Stereo2Spatial::ShellSectionInteractionContext BuildSectionInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellSettingsInteractionContext BuildSettingsInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellThemeInteractionContext BuildThemeInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellThemeResourceApplicationContext BuildThemeResourceApplicationContext();
    [[nodiscard]] ::Stereo2Spatial::ShellListViewportInteractionContext BuildLibraryTrackViewportInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellListViewportInteractionContext BuildHistoryViewportInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellProgressInteractionContext BuildProgressInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellRefreshInteractionContext BuildRefreshInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellSelectionInteractionContext BuildSelectionInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackInteractionContext BuildPlaybackInteractionContext();
    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackSeekTimerContext BuildPlaybackSeekTimerContext();
    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackPanePresentationContext BuildPlaybackPanePresentationContext() const;
    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackPresentationContext BuildPlaybackPresentationContext() const;
    [[nodiscard]] std::optional<::Stereo2Spatial::ShellPlaybackTrack> ResolveProjectedPlaybackTrack(int64_t trackId) const;
    [[nodiscard]] std::optional<size_t> FindProjectedPlaybackTrackIndex(int64_t trackId) const;
    [[nodiscard]] std::optional<int64_t> ProjectedPlaybackTrackIdAt(size_t index) const;
    [[nodiscard]] ::Stereo2Spatial::ShellDeferredStartupScheduleContext BuildDeferredStartupScheduleContext();
    [[nodiscard]] ::Stereo2Spatial::ShellStartupQueuePumpContext BuildStartupQueuePumpContext();
    [[nodiscard]] ::Stereo2Spatial::ShellDeferredStartupCommandContext BuildDeferredStartupCommandContext();
    [[nodiscard]] ::Stereo2Spatial::ShellPlaybackSessionCommandContext BuildPlaybackSessionCommandContext();
    [[nodiscard]] ::Stereo2Spatial::ShellSystemMediaTransportBridgeContext BuildSystemMediaTransportBridgeContext();
    [[nodiscard]] ::Stereo2Spatial::ShellCatalogCollectionPresenterContext BuildCatalogCollectionPresenterContext();
    [[nodiscard]] ::Stereo2Spatial::ShellCatalogProjectionCommandContext BuildCatalogProjectionCommandContext();
    [[nodiscard]] ::Stereo2Spatial::ShellSelectionRestoreCommandContext BuildSelectionRestoreCommandContext();
    [[nodiscard]] ::Stereo2Spatial::ShellSnapshotPublicationRuntimeServices BuildSnapshotPublicationRuntimeServices();
    [[nodiscard]] ::Stereo2Spatial::ShellSnapshotPublicationCommandContext BuildSnapshotPublicationCommandContext();
    [[nodiscard]] ::Stereo2Spatial::ShellSnapshotRefreshRuntimeServices BuildSnapshotRefreshRuntimeServices();
    [[nodiscard]] ::Stereo2Spatial::ShellSnapshotRefreshSchedulerContext BuildSnapshotRefreshSchedulerContext();
    [[nodiscard]] ::Stereo2Spatial::ShellSnapshotRefreshCommandContext BuildSnapshotRefreshCommandContext();
    void HandleUnexpectedAsyncFailure(
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        winrt::hresult_error const& error,
        std::wstring_view userSummary);
    void HandleUnexpectedAsyncFailure(
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::exception const& error,
        std::wstring_view userSummary);
    void HandleUnexpectedAsyncFailure(
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary);
    void HandleUnexpectedAsyncFailure(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary);
    void RefreshPlaybackPanePresentationState();
    void EnsureLibraryTrackVisibleCount(uint32_t desiredCount);
    void EnsureHistoryJobVisibleCount(uint32_t desiredCount);
    void MaybeLoadMoreLibraryTracks();
    void MaybeLoadMoreHistoryJobs();
    void SetLibraryQueueItemState(
        int64_t queueJobId,
        std::wstring_view summary,
        std::wstring_view status,
        bool canPrioritize,
        bool canCancel,
        bool canRetry,
        bool canRemove);
    void UpdateLibraryQueueItemSummary(int64_t queueJobId, std::wstring_view summary);
    void FlushCoalescedProgressUpdates();
    void ClearPendingQueueSummaryProgressUpdate(int64_t queueJobId);
    void RaiseSnapshotPropertyChanges();
    void RaiseProjectionPropertyChanges();
    void RaiseGenerationPropertyChanges();
    void RaiseLibraryPropertyChanges();
    void RaisePlaybackPropertyChanges();
    void UpdateActionSummary(winrt::hstring const& summary);
    void RaisePropertyChanged(std::wstring_view propertyName);

    winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct ShellView : ShellViewT<ShellView, implementation::ShellView>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
