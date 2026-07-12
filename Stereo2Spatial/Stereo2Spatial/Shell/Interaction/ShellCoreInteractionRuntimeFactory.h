#pragma once

#include "Shell/Maintenance/ShellMaintenanceCommands.h"
#include "Shell/Interaction/ShellProgressInteractionHandlers.h"
#include "Shell/Navigation/ShellSectionInteractionHandlers.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"
#include "Shell/Settings/SettingsInteractionHandlers.h"
#include "Shell/Theme/ThemeInteractionHandlers.h"
#include "Shell/Theme/ThemeResourceApplication.h"
#include "Shell/Composition/ShellViewportInteractionHandlers.h"

#include <exception>
#include <functional>
#include <string>
#include <string_view>

namespace Stereo2Spatial
{
struct ShellMaintenanceRuntimeServices
{
    std::wstring stateRootPath;
    std::function<winrt::Windows::Foundation::IAsyncOperation<winrt::hstring>(
        ShellFolderPickerPurpose purpose)>
        pickFolderPathAsync;
    std::function<winrt::Windows::Foundation::IAsyncOperation<bool>(
        std::wstring title,
        std::wstring content,
        std::wstring primaryButtonText)>
        confirmActionAsync;
    std::function<winrt::Windows::Foundation::IAsyncAction(
        std::wstring folderPath,
        ShellDiagnosticsFolderTarget target)>
        openShellFolderAsync;
    std::function<void(winrt::hstring const& summary)> updateActionSummary;
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void()> raiseProjectionPropertyChanges;
    std::function<void(winrt::hstring const& summary)> queueRefresh;
    std::function<void(
        std::exception_ptr const& error,
        std::wstring_view diagnosticsEventName,
        std::wstring_view diagnosticsMessage,
        std::wstring_view userSummary)>
        reportUnexpectedAsyncFailure;
};

struct ShellSectionRuntimeServices
{
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    bool hasSettingsNamespacePrefix = false;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void(std::wstring_view operation)> queueThemeVisualProbe;
};

struct ShellThemeResourceApplicationRuntimeServices
{
    std::function<void()> applyThemeResources;
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message,
        winrt::hresult_error const& error)>
        logHresultError;
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message,
        std::exception const& error)>
        logStdException;
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message)>
        logUnknownException;
};

struct ShellThemeRuntimeServices
{
    ShellThemeCoordinator* themeCoordinator = nullptr;
    ShellSettingsStore const* settingsStore = nullptr;
    ShellThemeLoadSettingsCallback loadThemeSettings;
    ShellThemePersistCallback persistTheme;
    std::function<bool(std::wstring_view operation)> tryApplyThemeResources;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void(std::wstring_view operation)> queueThemeVisualProbe;
    std::function<void(std::wstring_view summary)> updateActionSummary;
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message,
        std::wstring_view details)>
        logDiagnosticsWarning;
};

struct ShellListViewportRuntimeServices
{
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    bool queueThemeProbeOnContentLoaded = false;
    std::function<winrt::event_token(
        winrt::Windows::Foundation::IInspectable const& viewport,
        std::function<void()> const& onViewChanged)>
        registerViewChanged;
    std::function<void(
        winrt::Windows::Foundation::IInspectable const& viewport,
        winrt::event_token const& token)>
        unregisterViewChanged;
    std::function<void()> maybeLoadMore;
    std::function<void()> queueThemeVisualProbe;
};

struct ShellProgressRuntimeServices
{
    winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcher{nullptr};
    std::function<void()> armProgressFlushTimer;
    std::function<void(int64_t queueJobId, std::wstring_view summary)> updateLibraryQueueItemSummary;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void()> stopActionSummaryTimer;
    std::function<void()> startActionSummaryTimer;
};

struct ShellSelectionRuntimeServices
{
    std::function<void()> raiseLibraryPropertyChanges;
    std::function<void()> raisePlaybackPropertyChanges;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void(std::wstring_view summary)> updateActionSummary;
    std::function<void(std::wstring_view key, std::wstring_view value)> saveString;
    std::function<void()> queueProjectionRefresh;
    std::function<bool(std::wstring_view left, std::wstring_view right)> pathTokensEqual;
};

struct ShellSettingsRuntimeServices
{
    ShellSettingsCoordinator* settingsCoordinator = nullptr;
    ShellSettingsStore const* settingsStore = nullptr;
    std::function<void(std::wstring_view propertyName)> raisePropertyChanged;
    std::function<void()> queueProjectionRefresh;
    std::function<void(bool enabled)> applyCrashDumpCollectionSetting;
    std::function<void(std::wstring_view eventName, std::wstring_view message)> logDiagnosticsInfo;
};

ShellMaintenanceCommandContext BuildShellMaintenanceCommandContext(
    ShellMaintenanceRuntimeServices const& services);
ShellSectionInteractionContext BuildShellSectionInteractionContext(
    ShellSectionRuntimeServices const& services);
ShellThemeResourceApplicationContext BuildShellThemeResourceApplicationContext(
    ShellThemeResourceApplicationRuntimeServices const& services);
ShellThemeInteractionContext BuildShellThemeInteractionContext(
    ShellThemeRuntimeServices const& services);
ShellListViewportInteractionContext BuildShellListViewportInteractionContext(
    ShellListViewportRuntimeServices const& services);
ShellProgressInteractionContext BuildShellProgressInteractionContext(
    ShellProgressRuntimeServices const& services);
ShellSelectionInteractionContext BuildShellSelectionInteractionContext(
    ShellSelectionRuntimeServices const& services);
ShellSettingsInteractionContext BuildShellSettingsInteractionContext(
    ShellSettingsRuntimeServices const& services);
} // namespace Stereo2Spatial
