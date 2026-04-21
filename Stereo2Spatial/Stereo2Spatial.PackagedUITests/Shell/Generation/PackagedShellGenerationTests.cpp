#include "../../Infrastructure/PackagedUiAutomation.h"

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PackagedShellGenerationTests){
    public :
        S2S_PACKAGED_UI_TEST_ATTRIBUTES(LibraryQueueingFlowCreatesQueuedItemThroughPackagedShell)
            TEST_METHOD(LibraryQueueingFlowCreatesQueuedItemThroughPackagedShell){
                winrt::init_apartment(winrt::apartment_type::single_threaded);

TemporaryDirectory temp(L"library_queue_flow_ui_automation");
auto const stateRoot = temp.Path() / L"state";
auto const libraryRoot = temp.Path() / L"library";
auto const modelTitle = std::wstring(L"Automation Ready Model");
auto const trackTitle = std::wstring(L"Automation Queued From Library");
auto const settingsNamespace = std::wstring(L"automation_library_queue_flow_settings");
auto const windowTitleSuffix = std::wstring(L"[library-queue-flow-ui]");
auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;

EnsureLibraryStateDatabase(stateRoot.native());
EnsureShellStateDatabase(stateRoot.native());
EnsureReadyModelBundle(stateRoot / L"models" / modelTitle);
EnsureFile(libraryRoot / (trackTitle + L".wav"));
AddLibraryRoot(stateRoot.native(), libraryRoot.native());

auto const seededTracks = LoadLibraryTracks(stateRoot.native());
Assert::AreEqual(static_cast<size_t>(1), seededTracks.size(), L"Expected exactly one seeded library track.");
Assert::AreEqual(trackTitle.c_str(), seededTracks.front().title.c_str(), L"Seeded track title mismatch.");

ScopedPackagedLaunchOverrides launchOverrides(
    stateRoot.wstring(),
    settingsNamespace,
    windowTitleSuffix,
    true);

ScopedProcess process;
Assert::IsTrue(
    process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
    L"Failed to activate the registered Stereo2Spatial package for library queue flow automation.");

auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
if (windowHandle == nullptr && process.ProcessId() != 0)
{
    windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
}
Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for library queue flow automation.");

auto automation = CreateUiAutomation();
Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

wil::com_ptr_nothrow<IUIAutomationElement> desktopRoot;
winrt::check_hresult(automation->GetRootElement(desktopRoot.put()));

auto settingsNavItem = WaitForSettingsNavigationItem(
    automation.get(),
    rootElement.get());
Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");
ActivateElement(settingsNavItem.get());

auto const modelComboBox = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"SettingsModelComboBox",
    std::chrono::seconds(10));
Assert::IsNotNull(modelComboBox.get(), L"Settings model combo box did not appear.");
ExpandElement(modelComboBox.get());

auto const modelItem = WaitForDescendantByNameAndControlType(
    automation.get(),
    desktopRoot.get(),
    modelTitle,
    UIA_ListItemControlTypeId,
    std::chrono::seconds(10));
Assert::IsNotNull(modelItem.get(), L"Seeded model did not appear in the combo box.");
ActivateElement(modelItem.get());

auto const modelResidencyButton = WaitForEnabledDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"SettingsModelResidencyButton",
    std::chrono::seconds(10));
Assert::IsNotNull(modelResidencyButton.get(), L"Selected model did not settle into a ready state after choosing the seeded model.");

auto const libraryNavItem = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"LibraryNavItem",
    std::chrono::seconds(10));
Assert::IsNotNull(libraryNavItem.get(), L"Library navigation item was not found.");
ActivateElement(libraryNavItem.get());

auto const trackList = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"LibraryTrackListView",
    std::chrono::seconds(10));
Assert::IsNotNull(trackList.get(), L"Library track list did not appear.");

auto const trackTitleElement = WaitForDescendantByName(
    automation.get(),
    trackList.get(),
    trackTitle,
    std::chrono::seconds(10));
Assert::IsNotNull(trackTitleElement.get(), L"Seeded library track was not rendered.");

auto const selectAllButton = WaitForEnabledDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"SelectAllLibraryTracksButton",
    std::chrono::seconds(10));
Assert::IsNotNull(selectAllButton.get(), L"Select all button was not available.");
ActivateElement(selectAllButton.get());

auto const queueSelectedButton = WaitForEnabledDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"QueueSelectedLibraryTracksButton",
    std::chrono::seconds(10));
Assert::IsNotNull(queueSelectedButton.get(), L"Queue selected button never became enabled.");
ActivateElement(queueSelectedButton.get());

auto const queueNavItem = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"QueueNavItem",
    std::chrono::seconds(10));
Assert::IsNotNull(queueNavItem.get(), L"Queue navigation item was not found.");
ActivateElement(queueNavItem.get());

auto const queueList = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"LibraryQueueListView",
    std::chrono::seconds(10));
Assert::IsNotNull(queueList.get(), L"Queue list did not appear after queueing through the shell.");

auto const queuedTrackTitleElement = WaitForDescendantByName(
    automation.get(),
    queueList.get(),
    trackTitle,
    std::chrono::seconds(10));
Assert::IsNotNull(queuedTrackTitleElement.get(), L"Queued library track was not rendered in Queue.");

process.Close(windowHandle);
} // namespace Stereo2Spatial::Tests

S2S_PACKAGED_UI_TEST_ATTRIBUTES(GenerationDefaultsQueueUsesUpdatedValuesThroughPackagedShell)
TEST_METHOD(GenerationDefaultsQueueUsesUpdatedValuesThroughPackagedShell)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    TemporaryDirectory temp(L"generation_defaults_ui_automation");
    auto const stateRoot = temp.Path() / L"state";
    auto const libraryRoot = temp.Path() / L"library";
    auto const modelTitle = std::wstring(L"Automation Ready Model");
    auto const trackTitle = std::wstring(L"Automation Defaults Queue Track");
    auto const settingsNamespace = std::wstring(L"automation_generation_defaults_settings");
    auto const windowTitleSuffix = std::wstring(L"[generation-defaults-ui]");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;

    EnsureLibraryStateDatabase(stateRoot.native());
    EnsureShellStateDatabase(stateRoot.native());
    EnsureReadyModelBundle(stateRoot / L"models" / modelTitle);
    EnsureStereoPcm16WaveFile(libraryRoot / (trackTitle + L".wav"));
    AddLibraryRoot(stateRoot.native(), libraryRoot.native());

    ScopedPackagedLaunchOverrides launchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix,
        true);

    auto verifySettingsAndQueueTrack =
        [&](
            ScopedProcess& process) -> HWND
    {
        Assert::IsTrue(
            process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
            L"Failed to activate the registered Stereo2Spatial package for generation defaults automation.");

        auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
        if (windowHandle == nullptr && process.ProcessId() != 0)
        {
            windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
        }
        Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for generation defaults automation.");

        auto automation = CreateUiAutomation();
        Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

        wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
        winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

        wil::com_ptr_nothrow<IUIAutomationElement> desktopRoot;
        winrt::check_hresult(automation->GetRootElement(desktopRoot.put()));

        auto settingsNavItem = WaitForSettingsNavigationItem(
            automation.get(),
            rootElement.get());
        Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");
        ActivateElement(settingsNavItem.get());

        auto const modelComboBox = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"SettingsModelComboBox",
            std::chrono::seconds(10));
        Assert::IsNotNull(modelComboBox.get(), L"Settings model combo box did not appear.");
        ExpandElement(modelComboBox.get());

        auto const modelItem = WaitForDescendantByNameAndControlType(
            automation.get(),
            desktopRoot.get(),
            modelTitle,
            UIA_ListItemControlTypeId,
            std::chrono::seconds(10));
        Assert::IsNotNull(modelItem.get(), L"Seeded model did not appear in the combo box.");
        ActivateElement(modelItem.get());

        auto const modelResidencyButton = WaitForEnabledDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"SettingsModelResidencyButton",
            std::chrono::seconds(10));
        Assert::IsNotNull(modelResidencyButton.get(), L"Selected model did not settle into a ready state after choosing the seeded model.");

        auto const preferGpuToggle = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"PreferGpuToggleSwitch",
            std::chrono::seconds(10));
        Assert::IsNotNull(preferGpuToggle.get(), L"Prefer GPU toggle was not found.");
        if (ReadToggleState(preferGpuToggle.get()) != ToggleState_Off)
        {
            ToggleElement(preferGpuToggle.get());
        }
        Assert::AreEqual(
            static_cast<int>(ToggleState_Off),
            static_cast<int>(WaitForToggleState(
                automation.get(),
                rootElement.get(),
                L"PreferGpuToggleSwitch",
                ToggleState_Off,
                std::chrono::seconds(10))));

        auto const samplerComboBox = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationSamplerComboBox",
            std::chrono::seconds(10));
        Assert::IsNotNull(samplerComboBox.get(), L"Generation sampler combo box did not appear.");
        ExpandElement(samplerComboBox.get());

        auto const eulerItem = WaitForDescendantByNameAndControlType(
            automation.get(),
            desktopRoot.get(),
            L"Euler",
            UIA_ListItemControlTypeId,
            std::chrono::seconds(10));
        Assert::IsNotNull(eulerItem.get(), L"Euler sampler option did not appear in the combo box.");
        ActivateElement(eulerItem.get());

        auto const stepsNumberBox = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationStepsNumberBox",
            std::chrono::seconds(10));
        Assert::IsNotNull(stepsNumberBox.get(), L"Generation steps number box was not found.");
        SetNumericElementValue(
            automation.get(),
            stepsNumberBox.get(),
            77.0);
        Assert::AreEqual(
            77.0,
            WaitForNumericElementValue(
                automation.get(),
                rootElement.get(),
                L"GenerationStepsNumberBox",
                77.0,
                std::chrono::seconds(10)),
            0.001,
            L"Generation steps did not settle to the expected value.");

        auto const seedNumberBox = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationSeedNumberBox",
            std::chrono::seconds(10));
        Assert::IsNotNull(seedNumberBox.get(), L"Generation seed number box was not found.");
        SetNumericElementValue(
            automation.get(),
            seedNumberBox.get(),
            1234.0);
        Assert::AreEqual(
            1234.0,
            WaitForNumericElementValue(
                automation.get(),
                rootElement.get(),
                L"GenerationSeedNumberBox",
                1234.0,
                std::chrono::seconds(10)),
            0.001,
            L"Generation seed did not settle to the expected value.");

        auto const libraryNavItem = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"LibraryNavItem",
            std::chrono::seconds(10));
        Assert::IsNotNull(libraryNavItem.get(), L"Library navigation item was not found.");
        ActivateElement(libraryNavItem.get());

        auto const trackList = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"LibraryTrackListView",
            std::chrono::seconds(10));
        Assert::IsNotNull(trackList.get(), L"Library track list did not appear.");

        auto const trackTitleElement = WaitForDescendantByName(
            automation.get(),
            trackList.get(),
            trackTitle,
            std::chrono::seconds(10));
        Assert::IsNotNull(trackTitleElement.get(), L"Seeded library track was not rendered.");

        auto const selectAllButton = WaitForEnabledDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"SelectAllLibraryTracksButton",
            std::chrono::seconds(10));
        Assert::IsNotNull(selectAllButton.get(), L"Select all button was not available.");
        ActivateElement(selectAllButton.get());

        auto const queueSelectedButton = WaitForEnabledDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"QueueSelectedLibraryTracksButton",
            std::chrono::seconds(10));
        Assert::IsNotNull(queueSelectedButton.get(), L"Queue selected button never became enabled.");
        ActivateElement(queueSelectedButton.get());

        auto const queueNavItem = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"QueueNavItem",
            std::chrono::seconds(10));
        Assert::IsNotNull(queueNavItem.get(), L"Queue navigation item was not found.");
        ActivateElement(queueNavItem.get());

        auto const queueList = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"LibraryQueueListView",
            std::chrono::seconds(10));
        Assert::IsNotNull(queueList.get(), L"Queue list did not appear after queueing through the shell.");

        auto const queuedTrackTitleElement = WaitForDescendantByName(
            automation.get(),
            queueList.get(),
            trackTitle,
            std::chrono::seconds(10));
        Assert::IsNotNull(queuedTrackTitleElement.get(), L"Queued library track was not rendered in Queue.");

        return windowHandle;
    };

    ScopedProcess initialProcess;
    auto const initialWindow = verifySettingsAndQueueTrack(initialProcess);
    initialProcess.Close(initialWindow);

    auto const queuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.native());
    Assert::IsTrue(queuedJob.has_value(), L"Queued generation job was not persisted after applying generation defaults.");
    Assert::AreEqual(L"euler", queuedJob->inferenceSolver.c_str(), L"Queued job did not persist the selected sampler.");
    Assert::AreEqual(static_cast<int64_t>(77), queuedJob->inferenceSolverSteps, L"Queued job did not persist the selected step count.");
    Assert::AreEqual(static_cast<int64_t>(1234), queuedJob->generationSeed, L"Queued job did not persist the selected seed.");
}

S2S_PACKAGED_UI_TEST_ATTRIBUTES(LibraryQueueGenerationCompletesThroughPackagedShell)
TEST_METHOD(LibraryQueueGenerationCompletesThroughPackagedShell)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    TemporaryDirectory temp(L"library_queue_generation_ui_automation");
    auto const stateRoot = temp.Path() / L"state";
    auto const libraryRoot = temp.Path() / L"library";
    auto const modelTitle = std::wstring(L"Automation Ready Model");
    auto const trackTitle = std::wstring(L"Automation Generated From Library");
    auto const settingsNamespace = std::wstring(L"automation_library_generation_settings");
    auto const windowTitleSuffix = std::wstring(L"[library-generation-ui]");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;

    EnsureLibraryStateDatabase(stateRoot.native());
    EnsureShellStateDatabase(stateRoot.native());
    EnsureReadyModelBundle(stateRoot / L"models" / modelTitle);
    EnsureStereoPcm16WaveFile(libraryRoot / (trackTitle + L".wav"));
    AddLibraryRoot(stateRoot.native(), libraryRoot.native());

    auto const seededTracks = LoadLibraryTracks(stateRoot.native());
    Assert::AreEqual(static_cast<size_t>(1), seededTracks.size(), L"Expected exactly one seeded library track.");

    ScopedPackagedLaunchOverrides launchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix,
        false,
        false,
        true);

    ScopedProcess process;
    Assert::IsTrue(
        process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
        L"Failed to activate the registered Stereo2Spatial package for library generation automation.");

    auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
    if (windowHandle == nullptr && process.ProcessId() != 0)
    {
        windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
    }
    Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for library generation automation.");

    auto automation = CreateUiAutomation();
    Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

    wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
    winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

    wil::com_ptr_nothrow<IUIAutomationElement> desktopRoot;
    winrt::check_hresult(automation->GetRootElement(desktopRoot.put()));

    auto settingsNavItem = WaitForSettingsNavigationItem(
        automation.get(),
        rootElement.get());
    Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");
    ActivateElement(settingsNavItem.get());

    auto const modelComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SettingsModelComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(modelComboBox.get(), L"Settings model combo box did not appear.");
    ExpandElement(modelComboBox.get());

    auto const modelItem = WaitForDescendantByNameAndControlType(
        automation.get(),
        desktopRoot.get(),
        modelTitle,
        UIA_ListItemControlTypeId,
        std::chrono::seconds(10));
    Assert::IsNotNull(modelItem.get(), L"Seeded model did not appear in the combo box.");
    ActivateElement(modelItem.get());

    auto const modelResidencyButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SettingsModelResidencyButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(modelResidencyButton.get(), L"Selected model did not settle into a ready state after choosing the seeded model.");

    auto const libraryNavItem = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"LibraryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(libraryNavItem.get(), L"Library navigation item was not found.");
    ActivateElement(libraryNavItem.get());

    auto const trackList = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"LibraryTrackListView",
        std::chrono::seconds(10));
    Assert::IsNotNull(trackList.get(), L"Library track list did not appear.");

    auto const trackTitleElement = WaitForDescendantByName(
        automation.get(),
        trackList.get(),
        trackTitle,
        std::chrono::seconds(10));
    Assert::IsNotNull(trackTitleElement.get(), L"Seeded library track was not rendered.");

    auto const selectAllButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SelectAllLibraryTracksButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(selectAllButton.get(), L"Select all button was not available.");
    ActivateElement(selectAllButton.get());

    auto const queueSelectedButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"QueueSelectedLibraryTracksButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(queueSelectedButton.get(), L"Queue selected button never became enabled.");
    ActivateElement(queueSelectedButton.get());

    auto const historyNavItem = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"HistoryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(historyNavItem.get(), L"Activity navigation item was not found.");
    ActivateElement(historyNavItem.get());

    auto const historyList = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"HistoryListView",
        std::chrono::seconds(10));
    Assert::IsNotNull(historyList.get(), L"Activity list did not appear after queueing through the shell.");

    auto const completedTrackTitleElement = WaitForDescendantByName(
        automation.get(),
        historyList.get(),
        trackTitle,
        std::chrono::seconds(20));
    Assert::IsNotNull(completedTrackTitleElement.get(), L"Generated library track never appeared in Activity.");

    process.Close(windowHandle);

    auto const refreshedQueue = LoadLibraryGenerationQueue(stateRoot.native());
    Assert::AreEqual(static_cast<size_t>(0), refreshedQueue.size(), L"Completed generation should not remain in Queue.");

    auto const refreshedHistory = LoadGenerationJobHistory(stateRoot.native());
    Assert::IsTrue(
        std::any_of(
            refreshedHistory.begin(),
            refreshedHistory.end(),
            [&](auto const& entry)
            {
                return entry.title == trackTitle;
            }),
        L"Completed generation did not persist to history.");

    auto const refreshedTrack = LoadLibraryTrack(stateRoot.native(), seededTracks.front().trackId);
    Assert::IsTrue(refreshedTrack.has_value(), L"Failed to reload the generated library track.");
    Assert::IsTrue(refreshedTrack->hasSpatial, L"Generated library track did not retain the simulated spatial artifact.");
    Assert::IsTrue(refreshedTrack->hasBinaural, L"Generated library track did not retain the simulated binaural artifact.");
}

S2S_PACKAGED_UI_MANUAL_GPU_TEST_ATTRIBUTES(LibraryRealGenerationCompletesThroughPackagedShell)
TEST_METHOD(LibraryRealGenerationCompletesThroughPackagedShell)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    auto const sourceModelBundlePath = ReadTestEnvironmentVariable(
        L"STEREO2SPATIAL_REAL_MODEL_BUNDLE");
    if (sourceModelBundlePath.empty())
    {
        Logger::WriteMessage(
            L"STEREO2SPATIAL_REAL_MODEL_BUNDLE was not set. "
            L"This manual packaged UI validation requires a real local model bundle.");
        return;
    }

    auto const sourceModelBundle = fs::path(sourceModelBundlePath);
    if (!fs::exists(sourceModelBundle) || !fs::is_directory(sourceModelBundle))
    {
        Assert::Fail(L"STEREO2SPATIAL_REAL_MODEL_BUNDLE does not point to an existing directory.");
    }

    TemporaryDirectory temp(L"library_real_generation_ui_automation");
    ScopedPackagedLocalStateIsolation packagedLocalStateIsolation;
    auto const stateRoot = packagedLocalStateIsolation.Path();
    auto const libraryRoot = temp.Path() / L"library";
    auto const modelTitle = sourceModelBundle.filename().native().empty()
                                ? std::wstring(L"Manual Real Model")
                                : sourceModelBundle.filename().native();
    auto const trackTitle = std::wstring(L"Manual Real Generation Track");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial");
    auto const completionTimeout = std::chrono::seconds(ReadGenerationTimeoutSeconds());

    EnsureLibraryStateDatabase(stateRoot.native());
    EnsureShellStateDatabase(stateRoot.native());
    StageRealModelBundle(
        sourceModelBundle,
        stateRoot / L"models" / modelTitle);
    EnsureStereoPcm16WaveFile(libraryRoot / (trackTitle + L".wav"));
    AddLibraryRoot(stateRoot.native(), libraryRoot.native());

    auto const seededTracks = LoadLibraryTracks(stateRoot.native());
    Assert::AreEqual(static_cast<size_t>(1), seededTracks.size(), L"Expected exactly one seeded library track.");

    ScopedProcess process;
    Assert::IsTrue(
        process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
        L"Failed to activate the registered Stereo2Spatial package for manual real-generation automation.");

    auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
    if (windowHandle == nullptr && process.ProcessId() != 0)
    {
        windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
    }
    Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for manual real-generation automation.");

    auto automation = CreateUiAutomation();
    Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

    wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
    winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

    wil::com_ptr_nothrow<IUIAutomationElement> desktopRoot;
    winrt::check_hresult(automation->GetRootElement(desktopRoot.put()));

    auto settingsNavItem = WaitForSettingsNavigationItem(
        automation.get(),
        rootElement.get());
    Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");
    ActivateElement(settingsNavItem.get());

    auto const modelComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SettingsModelComboBox",
        std::chrono::seconds(20));
    Assert::IsNotNull(modelComboBox.get(), L"Settings model combo box did not appear.");
    ExpandElement(modelComboBox.get());

    auto const modelItem = WaitForDescendantByNameAndControlType(
        automation.get(),
        desktopRoot.get(),
        modelTitle,
        UIA_ListItemControlTypeId,
        std::chrono::seconds(20));
    Assert::IsNotNull(modelItem.get(), L"Staged real model did not appear in the combo box.");
    ActivateElement(modelItem.get());

    auto const modelResidencyButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SettingsModelResidencyButton",
        std::chrono::seconds(20));
    Assert::IsNotNull(modelResidencyButton.get(), L"Selected real model did not settle into a ready state after choosing it.");

    auto const libraryNavItem = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"LibraryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(libraryNavItem.get(), L"Library navigation item was not found.");
    ActivateElement(libraryNavItem.get());

    auto const trackList = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"LibraryTrackListView",
        std::chrono::seconds(10));
    Assert::IsNotNull(trackList.get(), L"Library track list did not appear.");

    auto const trackTitleElement = WaitForDescendantByName(
        automation.get(),
        trackList.get(),
        trackTitle,
        std::chrono::seconds(10));
    Assert::IsNotNull(trackTitleElement.get(), L"Seeded manual real-generation track was not rendered.");

    auto const selectAllButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SelectAllLibraryTracksButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(selectAllButton.get(), L"Select all button was not available.");
    ActivateElement(selectAllButton.get());

    auto const queueSelectedButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"QueueSelectedLibraryTracksButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(queueSelectedButton.get(), L"Queue selected button never became enabled.");
    ActivateElement(queueSelectedButton.get());

    auto const historyNavItem = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"HistoryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(historyNavItem.get(), L"Activity navigation item was not found.");
    ActivateElement(historyNavItem.get());

    auto const historyList = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"HistoryListView",
        completionTimeout);
    Assert::IsNotNull(historyList.get(), L"Activity list did not appear after queueing through the shell.");

    auto const completedTrackTitleElement = WaitForDescendantByName(
        automation.get(),
        historyList.get(),
        trackTitle,
        completionTimeout);
    Assert::IsNotNull(completedTrackTitleElement.get(), L"Real generated library track never appeared in Activity.");

    process.Close(windowHandle);

    auto const refreshedQueue = LoadLibraryGenerationQueue(stateRoot.native());
    Assert::AreEqual(static_cast<size_t>(0), refreshedQueue.size(), L"Completed real generation should not remain in Queue.");

    auto const refreshedHistory = LoadGenerationJobHistory(stateRoot.native());
    Assert::IsTrue(
        std::any_of(
            refreshedHistory.begin(),
            refreshedHistory.end(),
            [&](auto const& entry)
            {
                return entry.title == trackTitle;
            }),
        L"Completed real generation did not persist to history.");

    auto const refreshedTrack = LoadLibraryTrack(stateRoot.native(), seededTracks.front().trackId);
    Assert::IsTrue(refreshedTrack.has_value(), L"Failed to reload the real generated library track.");
    Assert::IsTrue(refreshedTrack->hasSpatial, L"Real generated library track did not retain the spatial artifact.");
    Assert::IsTrue(refreshedTrack->hasBinaural, L"Real generated library track did not retain the binaural artifact.");
}
}
;
} // namespace Stereo2Spatial::Tests
