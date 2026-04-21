#include "../../Infrastructure/PackagedUiAutomation.h"

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PackagedShellSettingsTests){
    public :
        S2S_PACKAGED_UI_TEST_ATTRIBUTES(SettingsTogglePersistsAcrossSectionNavigation)
            TEST_METHOD(SettingsTogglePersistsAcrossSectionNavigation){
                winrt::init_apartment(winrt::apartment_type::single_threaded);

TemporaryDirectory temp(L"shell_ui_automation");
auto const stateRoot = temp.Path() / L"state";
auto const settingsNamespace = std::wstring(L"automation_shell_settings");
auto const windowTitleSuffix = std::wstring(L"[ui-automation]");
auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;
ScopedPackagedLaunchOverrides launchOverrides(
    stateRoot.wstring(),
    settingsNamespace,
    windowTitleSuffix,
    false,
    true);

ScopedProcess process;
Assert::IsTrue(
    process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
    L"Failed to activate the registered Stereo2Spatial package for UI automation. Register x64\\Release\\AppxManifest.xml first.");

auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
if (windowHandle == nullptr && process.ProcessId() != 0)
{
    windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
}
Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear.");

auto automation = CreateUiAutomation();
Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

auto const settingsNavItem = WaitForSettingsNavigationItem(
    automation.get(),
    rootElement.get());
Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");
ActivateElement(settingsNavItem.get());

auto startupToggle = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"CollectStartupTracesToggle",
    std::chrono::seconds(10));
Assert::IsNotNull(startupToggle.get(), L"Collect startup traces toggle was not found.");

auto const initialState = ReadToggleState(startupToggle.get());
auto const expectedState = initialState == ToggleState_On ? ToggleState_Off : ToggleState_On;
ToggleElement(startupToggle.get());
Assert::AreEqual(
    static_cast<int>(expectedState),
    static_cast<int>(WaitForToggleState(
        automation.get(),
        rootElement.get(),
        L"CollectStartupTracesToggle",
        expectedState,
        std::chrono::seconds(5))));

auto const libraryNavItem = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"LibraryNavItem",
    std::chrono::seconds(10));
Assert::IsNotNull(libraryNavItem.get(), L"Library navigation item was not found.");
ActivateElement(libraryNavItem.get());

auto resolvedSettingsNavItem = WaitForSettingsNavigationItem(
    automation.get(),
    rootElement.get(),
    std::chrono::seconds(5),
    std::chrono::seconds(5));
Assert::IsNotNull(resolvedSettingsNavItem.get(), L"Settings navigation item disappeared during navigation.");
ActivateElement(resolvedSettingsNavItem.get());

startupToggle = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"CollectStartupTracesToggle",
    std::chrono::seconds(10));
Assert::IsNotNull(startupToggle.get(), L"Collect startup traces toggle did not reappear after navigation.");
Assert::AreEqual(static_cast<int>(expectedState), static_cast<int>(ReadToggleState(startupToggle.get())));

process.Close(windowHandle);

ScopedPackagedLaunchOverrides relaunchOverrides(
    stateRoot.wstring(),
    settingsNamespace,
    windowTitleSuffix,
    false,
    true);
ScopedProcess relaunchedProcess;
Assert::IsTrue(
    relaunchedProcess.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
    L"Failed to reactivate the registered Stereo2Spatial package for startup-traces persistence verification.");

windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
if (windowHandle == nullptr && relaunchedProcess.ProcessId() != 0)
{
    windowHandle = WaitForProcessWindow(relaunchedProcess.ProcessId(), std::chrono::seconds(5));
}
Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not reappear for startup-traces persistence verification.");

winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

resolvedSettingsNavItem = WaitForSettingsNavigationItem(
    automation.get(),
    rootElement.get());
Assert::IsNotNull(
    resolvedSettingsNavItem.get(),
    L"Settings navigation item was not found after relaunch.");
ActivateElement(resolvedSettingsNavItem.get());

startupToggle = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"CollectStartupTracesToggle",
    std::chrono::seconds(10));
Assert::IsNotNull(startupToggle.get(), L"Collect startup traces toggle was not found after relaunch.");
Assert::AreEqual(
    static_cast<int>(expectedState),
    static_cast<int>(ReadToggleState(startupToggle.get())),
    L"Collect startup traces toggle did not persist across relaunch.");

relaunchedProcess.Close(windowHandle);
} // namespace Stereo2Spatial::Tests

S2S_PACKAGED_UI_TEST_ATTRIBUTES(BehaviorSettingsTogglePersistsAcrossSectionNavigation)
TEST_METHOD(BehaviorSettingsTogglePersistsAcrossSectionNavigation)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    TemporaryDirectory temp(L"behavior_settings_ui_automation");
    auto const stateRoot = temp.Path() / L"state";
    auto const settingsNamespace = std::wstring(L"automation_behavior_settings");
    auto const windowTitleSuffix = std::wstring(L"[behavior-ui-automation]");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;
    ScopedPackagedLaunchOverrides launchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix,
        false,
        true);

    ScopedProcess process;
    Assert::IsTrue(
        process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
        L"Failed to activate the registered Stereo2Spatial package for behavior settings automation. Register x64\\Release\\AppxManifest.xml first.");

    auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
    if (windowHandle == nullptr && process.ProcessId() != 0)
    {
        windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
    }
    Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear.");

    auto automation = CreateUiAutomation();
    Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

    wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
    winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

    auto settingsNavItem = WaitForSettingsNavigationItem(
        automation.get(),
        rootElement.get());
    Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");
    ActivateElement(settingsNavItem.get());

    auto queueCompletionToggle = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"QueueCompletionNotificationsToggle",
        std::chrono::seconds(10));
    Assert::IsNotNull(queueCompletionToggle.get(), L"Queue completion notifications toggle was not found.");

    auto const initialState = ReadToggleState(queueCompletionToggle.get());
    auto const expectedState = initialState == ToggleState_On ? ToggleState_Off : ToggleState_On;

    ToggleElement(queueCompletionToggle.get());
    Assert::AreEqual(
        static_cast<int>(expectedState),
        static_cast<int>(WaitForToggleState(
            automation.get(),
            rootElement.get(),
            L"QueueCompletionNotificationsToggle",
            expectedState,
            std::chrono::seconds(5))));

    auto const libraryNavItem = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"LibraryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(libraryNavItem.get(), L"Library navigation item was not found.");
    ActivateElement(libraryNavItem.get());

    settingsNavItem = WaitForSettingsNavigationItem(
        automation.get(),
        rootElement.get());
    Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item disappeared during navigation.");
    ActivateElement(settingsNavItem.get());

    queueCompletionToggle = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"QueueCompletionNotificationsToggle",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        queueCompletionToggle.get(),
        L"Queue completion notifications toggle did not reappear after navigation.");
    Assert::AreEqual(
        static_cast<int>(expectedState),
        static_cast<int>(ReadToggleState(queueCompletionToggle.get())));

    process.Close(windowHandle);

    ScopedPackagedLaunchOverrides relaunchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix,
        false,
        true);
    ScopedProcess relaunchedProcess;
    Assert::IsTrue(
        relaunchedProcess.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
        L"Failed to reactivate the registered Stereo2Spatial package for behavior settings persistence verification.");

    windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
    if (windowHandle == nullptr && relaunchedProcess.ProcessId() != 0)
    {
        windowHandle = WaitForProcessWindow(relaunchedProcess.ProcessId(), std::chrono::seconds(5));
    }
    Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not reappear for behavior settings persistence verification.");

    winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

    settingsNavItem = WaitForSettingsNavigationItem(
        automation.get(),
        rootElement.get());
    Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found after relaunch.");
    ActivateElement(settingsNavItem.get());

    queueCompletionToggle = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"QueueCompletionNotificationsToggle",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        queueCompletionToggle.get(),
        L"Queue completion notifications toggle was not found after relaunch.");
    Assert::AreEqual(
        static_cast<int>(expectedState),
        static_cast<int>(ReadToggleState(queueCompletionToggle.get())),
        L"Queue completion notifications toggle did not persist across relaunch.");

    relaunchedProcess.Close(windowHandle);
}
}
;
} // namespace Stereo2Spatial::Tests
