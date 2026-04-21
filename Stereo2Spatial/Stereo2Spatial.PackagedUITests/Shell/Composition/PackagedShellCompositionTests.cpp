#include "../../Infrastructure/PackagedUiAutomation.h"

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PackagedShellCompositionTests){
    public :
        S2S_PACKAGED_UI_TEST_ATTRIBUTES(RegisteredPackagedAppLaunchesShellWindow)
            TEST_METHOD(RegisteredPackagedAppLaunchesShellWindow){
                winrt::init_apartment(winrt::apartment_type::single_threaded);

ScopedProcess process;
HWND windowHandle = nullptr;
auto const closeProcess = wil::scope_exit([&]() noexcept
                                          { process.Close(windowHandle); });
auto const appUserModelId = ResolvePackagedTestAppUserModelId();
Assert::IsTrue(
    process.LaunchPackaged(appUserModelId, L""),
    L"Failed to activate the registered Stereo2Spatial package.");

windowHandle = WaitForWindowByTitle(L"Stereo2Spatial", std::chrono::seconds(30));
if (windowHandle == nullptr && process.ProcessId() != 0)
{
    windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(10));
}
Assert::IsNotNull(windowHandle, L"The packaged Stereo2Spatial shell window did not appear.");

auto automation = CreateUiAutomation();
Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

auto settingsNavItem = WaitForSettingsNavigationItem(
    automation.get(),
    rootElement.get(),
    std::chrono::seconds(15),
    std::chrono::seconds(20));

Assert::IsNotNull(
    settingsNavItem.get(),
    L"The packaged Stereo2Spatial shell did not expose the expected navigation surface.");
} // namespace Stereo2Spatial::Tests
}
;
} // namespace Stereo2Spatial::Tests
