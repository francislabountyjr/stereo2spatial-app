#include "../../Infrastructure/PackagedUiAutomation.h"

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PackagedShellAboutTests){
    public :
        S2S_PACKAGED_UI_TEST_ATTRIBUTES(AboutSectionRendersStableBrandingAndNavigationPlacement)
            TEST_METHOD(AboutSectionRendersStableBrandingAndNavigationPlacement){
                winrt::init_apartment(winrt::apartment_type::single_threaded);

ScopedProcess process;
HWND windowHandle = nullptr;
auto const closeProcess = wil::scope_exit([&]() noexcept
                                          { process.Close(windowHandle); });
Assert::IsTrue(
    process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
    L"Failed to activate the registered Stereo2Spatial package for About-page automation.");

windowHandle = WaitForWindowByTitle(L"Stereo2Spatial", std::chrono::seconds(30));
if (windowHandle == nullptr && process.ProcessId() != 0)
{
    windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(10));
}
Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for About-page automation.");

auto automation = CreateUiAutomation();
Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

auto const aboutNavItem = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"AboutNavItem",
    std::chrono::seconds(10));
auto const settingsNavItem = WaitForSettingsNavigationItem(
    automation.get(),
    rootElement.get());

Assert::IsNotNull(aboutNavItem.get(), L"About navigation item was not found.");
Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");

auto const aboutBounds = ElementBoundingRectangle(aboutNavItem.get());
auto const settingsBounds = ElementBoundingRectangle(settingsNavItem.get());
Assert::IsTrue(
    aboutBounds.bottom <= settingsBounds.top,
    L"About navigation item should render above the built-in Settings item.");

ActivateElement(aboutNavItem.get());

Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutSectionTitleText",
        std::chrono::seconds(10))
        .get(),
    L"About section title did not appear.");
Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutSectionLogo",
        std::chrono::seconds(5))
        .get(),
    L"About section logo did not appear.");
Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutSectionDescriptionText",
        std::chrono::seconds(5))
        .get(),
    L"About section description did not appear.");
Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutCreatorLinkButton",
        std::chrono::seconds(5))
        .get(),
    L"About section creator link did not appear.");
Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutModelRepoButton",
        std::chrono::seconds(5))
        .get(),
    L"About section model repo button did not appear.");
Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutAppRepoButton",
        std::chrono::seconds(5))
        .get(),
    L"About section app repo button did not appear.");
auto const huggingFaceButton = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"AboutHuggingFaceRepoButton",
    std::chrono::seconds(5));
Assert::IsNotNull(
    huggingFaceButton.get(),
    L"About section Hugging Face button did not appear.");
Assert::AreEqual(
    L"V2 Model on Hugging Face",
    ReadElementName(huggingFaceButton.get()).c_str());
Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutDocsButton",
        std::chrono::seconds(5))
        .get(),
    L"About section docs button did not appear.");
Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutGitHubButton",
        std::chrono::seconds(5))
        .get(),
    L"About section GitHub button did not appear.");
Assert::IsNotNull(
    WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"AboutCaseStudyButton",
        std::chrono::seconds(5))
        .get(),
    L"About section case-study button did not appear.");

auto const versionText = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"AboutSectionVersionText",
    std::chrono::seconds(5));
Assert::IsNotNull(versionText.get(), L"About section version summary did not appear.");
Assert::AreEqual(
    L"Version 2.0.0.0",
    ReadElementName(versionText.get()).c_str(),
    L"About section version summary should expose the release package version.");

auto const checkForUpdatesButton = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"AboutCheckForUpdatesButton",
    std::chrono::seconds(5));
Assert::IsNotNull(checkForUpdatesButton.get(), L"About section update button did not appear.");
Assert::IsFalse(
    IsElementEnabled(checkForUpdatesButton.get()),
    L"The automation package should not expose a live Microsoft Store update check action.");

auto const updateStatusText = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"AboutUpdateStatusText",
    std::chrono::seconds(5));
Assert::IsNotNull(updateStatusText.get(), L"About section update status summary did not appear.");
Assert::AreEqual(
    L"Microsoft Store update checks are available only in the public Store build.",
    ReadElementName(updateStatusText.get()).c_str());
} // namespace Stereo2Spatial::Tests
}
;
} // namespace Stereo2Spatial::Tests
