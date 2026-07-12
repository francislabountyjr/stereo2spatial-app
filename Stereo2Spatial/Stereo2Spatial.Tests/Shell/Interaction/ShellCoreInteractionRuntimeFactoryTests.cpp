#include <Windows.h>
#undef GetCurrentTime

#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"

#include <CppUnitTest.h>

#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <winrt/Windows.Foundation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace winrt;
using namespace Windows::Foundation;

namespace
{
template <typename TValue>
IAsyncOperation<TValue> ImmediateValueAsync(TValue value)
{
    co_return value;
}

IAsyncAction ImmediateAsync(std::function<void()> work)
{
    work();
    co_return;
}

template <typename TFactory>
void RunAsyncAction(TFactory&& factory)
{
    std::exception_ptr failure;
    std::thread worker(
        [&failure, factory = std::forward<TFactory>(factory)]() mutable
        {
            try
            {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                factory().get();
            }
            catch (...)
            {
                failure = std::current_exception();
            }
        });
    worker.join();
    if (failure != nullptr)
    {
        std::rethrow_exception(failure);
    }
}

template <typename TValue, typename TFactory>
TValue RunAsyncOperation(TFactory&& factory)
{
    std::exception_ptr failure;
    auto result = std::make_shared<std::optional<TValue>>();
    std::thread worker(
        [&failure, result, factory = std::forward<TFactory>(factory)]() mutable
        {
            try
            {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                *result = factory().get();
            }
            catch (...)
            {
                failure = std::current_exception();
            }
        });
    worker.join();
    if (failure != nullptr)
    {
        std::rethrow_exception(failure);
    }

    Assert::IsTrue(result->has_value());
    return std::move(*result).value();
}

struct CoreInteractionRuntimeHarness
{
    std::wstring actionSummary;
    std::wstring raisedPropertyName;
    int libraryPropertyChanges = 0;
    int projectionPropertyChanges = 0;
    int playbackPropertyChanges = 0;
    int queueRefreshCount = 0;
    int armProgressFlushTimerCount = 0;
    int stopActionSummaryTimerCount = 0;
    int startActionSummaryTimerCount = 0;
    int maybeLoadMoreCount = 0;
    int queueThemeVisualProbeCount = 0;
    bool crashDumpEnabled = false;
    std::wstring diagnosticsEventName;
    std::wstring diagnosticsMessage;
    std::wstring diagnosticsDetails;
    std::wstring savedKey;
    std::wstring savedValue;
    int64_t queueSummaryJobId = -1;
    std::wstring queueSummary;
    std::wstring openedFolderPath;
    std::optional<::Stereo2Spatial::ShellDiagnosticsFolderTarget> openedFolderTarget;
    std::wstring unexpectedFailureEventName;
    std::wstring unexpectedFailureMessage;
    std::wstring unexpectedFailureUserSummary;
    std::exception_ptr unexpectedFailure;
    bool applyThemeResourcesCalled = false;
    bool logUnknownCalled = false;
    winrt::event_token registeredToken{42};
    winrt::event_token unregisteredToken{};

    [[nodiscard]] ::Stereo2Spatial::ShellMaintenanceRuntimeServices BuildMaintenanceServices()
    {
        return ::Stereo2Spatial::ShellMaintenanceRuntimeServices{
            .stateRootPath = LR"(E:\state)",
            .pickFolderPathAsync =
                [](::Stereo2Spatial::ShellFolderPickerPurpose)
            {
                return ImmediateValueAsync(hstring{LR"(E:\picked)"});
            },
            .confirmActionAsync =
                [](std::wstring, std::wstring, std::wstring)
            {
                return ImmediateValueAsync(true);
            },
            .openShellFolderAsync =
                [this](std::wstring folderPath, ::Stereo2Spatial::ShellDiagnosticsFolderTarget target)
            {
                return ImmediateAsync(
                    [this, folderPath = std::move(folderPath), target]()
                    {
                        openedFolderPath = folderPath;
                        openedFolderTarget = target;
                    });
            },
            .updateActionSummary =
                [this](hstring const& summary)
            {
                actionSummary = summary.c_str();
            },
            .raiseLibraryPropertyChanges =
                [this]()
            {
                ++libraryPropertyChanges;
            },
            .raiseProjectionPropertyChanges =
                [this]()
            {
                ++projectionPropertyChanges;
            },
            .queueRefresh =
                [this](hstring const&)
            {
                ++queueRefreshCount;
            },
            .reportUnexpectedAsyncFailure =
                [this](
                    std::exception_ptr const& error,
                    std::wstring_view const diagnosticsEventNameValue,
                    std::wstring_view const diagnosticsMessageValue,
                    std::wstring_view const userSummary)
            {
                unexpectedFailure = error;
                unexpectedFailureEventName = diagnosticsEventNameValue;
                unexpectedFailureMessage = diagnosticsMessageValue;
                unexpectedFailureUserSummary = userSummary;
            },
        };
    }

    [[nodiscard]] ::Stereo2Spatial::ShellSectionRuntimeServices BuildSectionServices()
    {
        return ::Stereo2Spatial::ShellSectionRuntimeServices{
            .dispatcher = nullptr,
            .hasSettingsNamespacePrefix = true,
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedPropertyName = propertyName;
            },
            .queueThemeVisualProbe = {},
        };
    }

    [[nodiscard]] ::Stereo2Spatial::ShellThemeResourceApplicationRuntimeServices BuildThemeResourceServices()
    {
        return ::Stereo2Spatial::ShellThemeResourceApplicationRuntimeServices{
            .applyThemeResources =
                [this]()
            {
                applyThemeResourcesCalled = true;
            },
            .logHresultError = {},
            .logStdException = {},
            .logUnknownException =
                [this](std::wstring_view, std::wstring_view)
            {
                logUnknownCalled = true;
            },
        };
    }

    [[nodiscard]] ::Stereo2Spatial::ShellThemeRuntimeServices BuildThemeServices()
    {
        return ::Stereo2Spatial::ShellThemeRuntimeServices{
            .themeCoordinator = nullptr,
            .settingsStore = nullptr,
            .loadThemeSettings = {},
            .persistTheme = {},
            .tryApplyThemeResources =
                [](std::wstring_view)
            {
                return true;
            },
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedPropertyName = propertyName;
            },
            .queueThemeVisualProbe =
                [this](std::wstring_view const operation)
            {
                diagnosticsDetails = operation;
            },
            .updateActionSummary =
                [this](std::wstring_view const summary)
            {
                actionSummary = summary;
            },
            .logDiagnosticsWarning =
                [this](
                    std::wstring_view const eventName,
                    std::wstring_view const message,
                    std::wstring_view const details)
            {
                diagnosticsEventName = eventName;
                diagnosticsMessage = message;
                diagnosticsDetails = details;
            },
        };
    }

    [[nodiscard]] ::Stereo2Spatial::ShellListViewportRuntimeServices BuildViewportServices()
    {
        return ::Stereo2Spatial::ShellListViewportRuntimeServices{
            .dispatcher = nullptr,
            .queueThemeProbeOnContentLoaded = true,
            .registerViewChanged =
                [this](
                    winrt::Windows::Foundation::IInspectable const&,
                    std::function<void()> const&)
            {
                return registeredToken;
            },
            .unregisterViewChanged =
                [this](
                    winrt::Windows::Foundation::IInspectable const&,
                    winrt::event_token const& token)
            {
                unregisteredToken = token;
            },
            .maybeLoadMore =
                [this]()
            {
                ++maybeLoadMoreCount;
            },
            .queueThemeVisualProbe =
                [this]()
            {
                ++queueThemeVisualProbeCount;
            },
        };
    }

    [[nodiscard]] ::Stereo2Spatial::ShellProgressRuntimeServices BuildProgressServices()
    {
        return ::Stereo2Spatial::ShellProgressRuntimeServices{
            .dispatcher = nullptr,
            .armProgressFlushTimer =
                [this]()
            {
                ++armProgressFlushTimerCount;
            },
            .updateLibraryQueueItemSummary =
                [this](int64_t const queueJobId, std::wstring_view const summary)
            {
                queueSummaryJobId = queueJobId;
                queueSummary = summary;
            },
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedPropertyName = propertyName;
            },
            .stopActionSummaryTimer =
                [this]()
            {
                ++stopActionSummaryTimerCount;
            },
            .startActionSummaryTimer =
                [this]()
            {
                ++startActionSummaryTimerCount;
            },
        };
    }

    [[nodiscard]] ::Stereo2Spatial::ShellSelectionRuntimeServices BuildSelectionServices()
    {
        return ::Stereo2Spatial::ShellSelectionRuntimeServices{
            .raiseLibraryPropertyChanges =
                [this]()
            {
                ++libraryPropertyChanges;
            },
            .raisePlaybackPropertyChanges =
                [this]()
            {
                ++playbackPropertyChanges;
            },
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedPropertyName = propertyName;
            },
            .updateActionSummary =
                [this](std::wstring_view const summary)
            {
                actionSummary = summary;
            },
            .saveString =
                [this](std::wstring_view const key, std::wstring_view const value)
            {
                savedKey = key;
                savedValue = value;
            },
            .queueProjectionRefresh =
                [this]()
            {
                ++queueRefreshCount;
            },
            .pathTokensEqual =
                [](std::wstring_view const left, std::wstring_view const right)
            {
                return left == right;
            },
        };
    }

    [[nodiscard]] ::Stereo2Spatial::ShellSettingsRuntimeServices BuildSettingsServices()
    {
        return ::Stereo2Spatial::ShellSettingsRuntimeServices{
            .settingsCoordinator = nullptr,
            .settingsStore = nullptr,
            .raisePropertyChanged =
                [this](std::wstring_view const propertyName)
            {
                raisedPropertyName = propertyName;
            },
            .queueProjectionRefresh =
                [this]()
            {
                ++queueRefreshCount;
            },
            .applyCrashDumpCollectionSetting =
                [this](bool const enabled)
            {
                crashDumpEnabled = enabled;
            },
            .logDiagnosticsInfo =
                [this](std::wstring_view const eventName, std::wstring_view const message)
            {
                diagnosticsEventName = eventName;
                diagnosticsMessage = message;
            },
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellCoreInteractionRuntimeFactoryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellMaintenanceCommandContextForwardsAsyncAndSyncCallbacks)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellSectionAndThemeContextsForwardCallbacks)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellViewportAndProgressContextsForwardCallbacks)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellSelectionAndSettingsContextsForwardCallbacks)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(BuildShellMaintenanceCommandContextForwardsAsyncAndSyncCallbacks){
                                                            CoreInteractionRuntimeHarness harness;
auto const context = ::Stereo2Spatial::BuildShellMaintenanceCommandContext(
    harness.BuildMaintenanceServices());

Assert::AreEqual(LR"(E:\state)", context.stateRootPath.c_str());
auto const pickedFolder = RunAsyncOperation<hstring>(
    [&]()
    {
        return context.pickFolderPathAsync(
            ::Stereo2Spatial::ShellFolderPickerPurpose::LibraryImport);
    });
Assert::AreEqual(LR"(E:\picked)", pickedFolder.c_str());
Assert::IsTrue(RunAsyncOperation<bool>(
    [&]()
    {
        return context.confirmActionAsync(L"title", L"content", L"confirm");
    }));

RunAsyncAction(
    [&]()
    {
        return context.openShellFolderAsync(
            LR"(E:\logs)",
            ::Stereo2Spatial::ShellDiagnosticsFolderTarget::LogsRoot);
    });
context.updateActionSummary(L"Updated");
context.raiseLibraryPropertyChanges();
context.raiseProjectionPropertyChanges();
context.queueRefresh(L"Refresh");
context.reportUnexpectedAsyncFailure(
    std::make_exception_ptr(std::runtime_error("unexpected")),
    L"maintenance",
    L"maintenance failed",
    L"maintenance summary");

Assert::AreEqual(LR"(E:\logs)", harness.openedFolderPath.c_str());
Assert::IsTrue(harness.openedFolderTarget.has_value());
Assert::AreEqual(L"Updated", harness.actionSummary.c_str());
Assert::AreEqual(1, harness.libraryPropertyChanges);
Assert::AreEqual(1, harness.projectionPropertyChanges);
Assert::AreEqual(1, harness.queueRefreshCount);
Assert::IsTrue(harness.unexpectedFailure != nullptr);
Assert::AreEqual(L"maintenance", harness.unexpectedFailureEventName.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildShellSectionAndThemeContextsForwardCallbacks)
{
    CoreInteractionRuntimeHarness harness;

    auto const sectionContext = ::Stereo2Spatial::BuildShellSectionInteractionContext(
        harness.BuildSectionServices());
    Assert::IsTrue(sectionContext.hasSettingsNamespacePrefix);
    sectionContext.raisePropertyChanged(L"CurrentSectionHeading");
    Assert::AreEqual(L"CurrentSectionHeading", harness.raisedPropertyName.c_str());

    auto const themeResourceContext = ::Stereo2Spatial::BuildShellThemeResourceApplicationContext(
        harness.BuildThemeResourceServices());
    themeResourceContext.applyThemeResources();
    themeResourceContext.logUnknownException(L"theme.unknown", L"unknown");
    Assert::IsTrue(harness.applyThemeResourcesCalled);
    Assert::IsTrue(harness.logUnknownCalled);

    auto const themeContext = ::Stereo2Spatial::BuildShellThemeInteractionContext(
        harness.BuildThemeServices());
    Assert::IsTrue(themeContext.tryApplyThemeResources(L"theme_apply"));
    themeContext.updateActionSummary(L"Theme updated");
    themeContext.queueThemeVisualProbe(L"theme_probe");
    themeContext.logDiagnosticsWarning(L"theme.warn", L"warn", L"details");

    Assert::AreEqual(L"Theme updated", harness.actionSummary.c_str());
    Assert::AreEqual(L"theme.warn", harness.diagnosticsEventName.c_str());
    Assert::AreEqual(L"warn", harness.diagnosticsMessage.c_str());
    Assert::AreEqual(L"details", harness.diagnosticsDetails.c_str());
}

TEST_METHOD(BuildShellViewportAndProgressContextsForwardCallbacks)
{
    CoreInteractionRuntimeHarness harness;
    auto const viewportContext = ::Stereo2Spatial::BuildShellListViewportInteractionContext(
        harness.BuildViewportServices());

    Assert::IsTrue(viewportContext.queueThemeProbeOnContentLoaded);
    viewportContext.maybeLoadMore();
    viewportContext.queueThemeVisualProbe();
    auto const token = viewportContext.registerViewChanged(IInspectable{}, []() {});
    viewportContext.unregisterViewChanged(IInspectable{}, token);

    Assert::AreEqual(1, harness.maybeLoadMoreCount);
    Assert::AreEqual(1, harness.queueThemeVisualProbeCount);
    Assert::AreEqual(harness.registeredToken.value, token.value);
    Assert::AreEqual(harness.registeredToken.value, harness.unregisteredToken.value);

    auto const progressContext = ::Stereo2Spatial::BuildShellProgressInteractionContext(
        harness.BuildProgressServices());
    progressContext.armProgressFlushTimer();
    progressContext.updateLibraryQueueItemSummary(19, L"Processing");
    progressContext.raisePropertyChanged(L"LastActionSummary");
    progressContext.stopActionSummaryTimer();
    progressContext.startActionSummaryTimer();

    Assert::AreEqual(1, harness.armProgressFlushTimerCount);
    Assert::AreEqual(int64_t{19}, harness.queueSummaryJobId);
    Assert::AreEqual(L"Processing", harness.queueSummary.c_str());
    Assert::AreEqual(L"LastActionSummary", harness.raisedPropertyName.c_str());
    Assert::AreEqual(1, harness.stopActionSummaryTimerCount);
    Assert::AreEqual(1, harness.startActionSummaryTimerCount);
}

TEST_METHOD(BuildShellSelectionAndSettingsContextsForwardCallbacks)
{
    CoreInteractionRuntimeHarness harness;

    auto const selectionContext = ::Stereo2Spatial::BuildShellSelectionInteractionContext(
        harness.BuildSelectionServices());
    selectionContext.raiseLibraryPropertyChanges();
    selectionContext.raisePlaybackPropertyChanges();
    selectionContext.raisePropertyChanged(L"SelectedModelSummary");
    selectionContext.updateActionSummary(L"Selection updated");
    selectionContext.saveString(L"selected_model_path", LR"(E:\models\atlas)");
    selectionContext.queueProjectionRefresh();

    Assert::AreEqual(1, harness.libraryPropertyChanges);
    Assert::AreEqual(1, harness.playbackPropertyChanges);
    Assert::AreEqual(L"SelectedModelSummary", harness.raisedPropertyName.c_str());
    Assert::AreEqual(L"Selection updated", harness.actionSummary.c_str());
    Assert::AreEqual(L"selected_model_path", harness.savedKey.c_str());
    Assert::AreEqual(LR"(E:\models\atlas)", harness.savedValue.c_str());
    Assert::AreEqual(1, harness.queueRefreshCount);
    Assert::IsTrue(selectionContext.pathTokensEqual(L"left", L"left"));
    Assert::IsFalse(selectionContext.pathTokensEqual(L"left", L"right"));

    auto const settingsContext = ::Stereo2Spatial::BuildShellSettingsInteractionContext(
        harness.BuildSettingsServices());
    settingsContext.raisePropertyChanged(L"PreferGpuEnabled");
    settingsContext.queueProjectionRefresh();
    settingsContext.applyCrashDumpCollectionSetting(true);
    settingsContext.logDiagnosticsInfo(L"settings", L"updated");

    Assert::AreEqual(L"PreferGpuEnabled", harness.raisedPropertyName.c_str());
    Assert::AreEqual(2, harness.queueRefreshCount);
    Assert::IsTrue(harness.crashDumpEnabled);
    Assert::AreEqual(L"settings", harness.diagnosticsEventName.c_str());
    Assert::AreEqual(L"updated", harness.diagnosticsMessage.c_str());
}
}
;
}
