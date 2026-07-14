#include "../../Infrastructure/PackagedUiAutomation.h"

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PackagedShellPlaybackTests){
    public :
        S2S_PACKAGED_UI_TEST_ATTRIBUTES(ComparePlaybackActivatesAndClearsFooterComparisonControls)
            TEST_METHOD(ComparePlaybackActivatesAndClearsFooterComparisonControls){
                winrt::init_apartment(winrt::apartment_type::single_threaded);

TemporaryDirectory temp(L"compare_playback_ui_automation");
auto const stateRoot = temp.Path() / L"state";
auto const libraryRoot = temp.Path() / L"library";
auto const trackTitle = std::wstring(L"Automation Compare Track");
auto const settingsNamespace = std::wstring(L"automation_compare_playback_settings");
auto const windowTitleSuffix = std::wstring(L"[compare-playback-ui]");
auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;
auto const logWriteTimeBeforeLaunch = LatestPackagedLogWriteTime();

EnsureLibraryStateDatabase(stateRoot.wstring());
EnsureShellStateDatabase(stateRoot.wstring());

auto const sourcePath = libraryRoot / (trackTitle + L".wav");
EnsureStereoPcm16WaveFile(sourcePath);
AddLibraryRoot(stateRoot.native(), libraryRoot.native());

auto const seededTracks = LoadLibraryTracks(stateRoot.native());
Assert::AreEqual(static_cast<size_t>(1), seededTracks.size(), L"Expected exactly one seeded library track.");
auto const trackId = seededTracks.front().trackId;

EnqueueLibraryTrackGeneration(
    stateRoot.native(),
    trackId,
    L"Automation Model",
    L"E:\\automation\\model",
    L"Included HRTF",
    L"E:\\automation\\hrtf",
    L"heun",
    64,
    0,
    false,
    true,
    false);

auto const queuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.native());
Assert::IsTrue(queuedJob.has_value(), L"Failed to transition the compare playback test job into running state.");

auto const outputRoot = fs::path(queuedJob->outputRoot);
auto const binauralPath = outputRoot / L"binaural.wav";
EnsureStereoPcm16WaveFile(binauralPath);

::Stereo2Spatial::GenerationJobExecutionUpdate completionUpdate;
completionUpdate.statusDetail = L"Completed compare playback automation output.";
completionUpdate.binauralArtifactPath = binauralPath.native();
completionUpdate.inputSampleRate = 48000;
completionUpdate.inputChannelCount = 2;
completionUpdate.inputFrameCount = 480000;
completionUpdate.inputDurationSeconds = 10.0;
completionUpdate.outputSampleRate = 48000;
completionUpdate.outputChannelCount = 2;
completionUpdate.outputFrameCount = 480000;
completionUpdate.outputDurationSeconds = 10.0;
CompleteLibraryGenerationJob(
    stateRoot.native(),
    queuedJob->queueJobId,
    queuedJob->trackId,
    completionUpdate);

auto const refreshedTrack = LoadLibraryTrack(stateRoot.native(), trackId);
Assert::IsTrue(refreshedTrack.has_value(), L"Failed to reload the seeded compare playback track.");
Assert::IsTrue(refreshedTrack->hasBinaural, L"Seeded compare playback track did not retain a binaural artifact.");

ScopedPackagedLaunchOverrides launchOverrides(
    stateRoot.wstring(),
    settingsNamespace,
    windowTitleSuffix,
    false,
    false);

ScopedProcess process;
Assert::IsTrue(
    process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
    L"Failed to activate the registered Stereo2Spatial package for compare playback automation.");

auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
if (windowHandle == nullptr && process.ProcessId() != 0)
{
    windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
}
Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for compare playback automation.");

auto automation = CreateUiAutomation();
Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

wil::com_ptr_nothrow<IUIAutomationElement> desktopRoot;
winrt::check_hresult(automation->GetRootElement(desktopRoot.put()));

auto const latestLogPath = WaitForLatestPackagedLogPathAfter(
    logWriteTimeBeforeLaunch,
    std::chrono::seconds(10));
Assert::IsTrue(
    !latestLogPath.empty(),
    L"Compare playback automation did not produce a packaged diagnostics log.");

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
Assert::IsNotNull(trackTitleElement.get(), L"Seeded compare playback track was not rendered.");

auto const idleSwapButton = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"SwapComparisonSidesButton",
    std::chrono::seconds(10));
Assert::IsNotNull(idleSwapButton.get(), L"Swap compare button was not found.");
Assert::IsFalse(IsElementEnabled(idleSwapButton.get()), L"Swap compare button should be disabled while playback is idle.");
Assert::IsNull(
    FindDescendantByAutomationId(automation.get(), rootElement.get(), L"ComparisonLeftVolumeSlider").get(),
    L"Comparison trim controls should be hidden while compare playback is idle.");

auto const compareButton = WaitForDescendantByNameAndControlType(
    automation.get(),
    trackList.get(),
    L"Compare",
    UIA_ButtonControlTypeId,
    std::chrono::seconds(10));
Assert::IsNotNull(compareButton.get(), L"Compare button did not appear for the seeded track.");
ActivateElement(compareButton.get());

auto const activeSwapButton = WaitForEnabledDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"SwapComparisonSidesButton",
    std::chrono::seconds(20));
Assert::IsNotNull(activeSwapButton.get(), L"Swap compare button never became enabled during compare playback.");
Assert::IsFalse(
    WaitForLogTextContains(
        latestLogPath,
        "\"event\":\"playback.failed\"",
        std::chrono::seconds(5)),
    L"Compare playback emitted playback.failed diagnostics.");

auto const comparisonLeftSlider = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"ComparisonLeftVolumeSlider",
    std::chrono::seconds(20));
Assert::IsNotNull(comparisonLeftSlider.get(), L"Comparison trim controls never appeared during compare playback.");
auto const comparisonRightSlider = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"ComparisonRightVolumeSlider",
    std::chrono::seconds(5));
auto const playbackVolumeSlider = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"PlaybackVolumeSlider",
    std::chrono::seconds(5));
Assert::IsNotNull(comparisonRightSlider.get(), L"Right comparison trim control did not appear.");
Assert::IsNotNull(playbackVolumeSlider.get(), L"Playback volume control did not appear.");

SetNumericElementValue(automation.get(), comparisonLeftSlider.get(), 25.0);
SetNumericElementValue(automation.get(), comparisonRightSlider.get(), 75.0);
SetNumericElementValue(automation.get(), playbackVolumeSlider.get(), 42.0);
Assert::AreEqual(
    25.0,
    ReadNumericElementValue(automation.get(), comparisonLeftSlider.get()),
    0.001,
    L"Left comparison trim snapped back after it was changed.");
Assert::AreEqual(
    75.0,
    ReadNumericElementValue(automation.get(), comparisonRightSlider.get()),
    0.001,
    L"Right comparison trim snapped back after it was changed.");
Assert::AreEqual(
    42.0,
    ReadNumericElementValue(automation.get(), playbackVolumeSlider.get()),
    0.001,
    L"Playback volume snapped back after it was changed.");

auto const stopButton = WaitForEnabledDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"StopPlaybackButton",
    std::chrono::seconds(10));
Assert::IsNotNull(stopButton.get(), L"Stop button never became enabled during compare playback.");
ActivateElement(stopButton.get());

Assert::IsTrue(
    WaitForElementEnabledState(
        automation.get(),
        rootElement.get(),
        L"SwapComparisonSidesButton",
        false,
        std::chrono::seconds(10)),
    L"Swap compare button did not return to the disabled state after stopping playback.");
Assert::IsTrue(
    WaitForDescendantToDisappearByAutomationId(
        automation.get(),
        rootElement.get(),
        L"ComparisonLeftVolumeSlider",
        std::chrono::seconds(10)),
    L"Comparison trim controls did not disappear after stopping playback.");

process.Close(windowHandle);
} // namespace Stereo2Spatial::Tests

S2S_PACKAGED_UI_TEST_ATTRIBUTES(SourcePlaybackPauseResumeAndStopUpdateFooterTransportControls)
TEST_METHOD(SourcePlaybackPauseResumeAndStopUpdateFooterTransportControls)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    TemporaryDirectory temp(L"source_playback_transport_ui_automation");
    auto const stateRoot = temp.Path() / L"state";
    auto const libraryRoot = temp.Path() / L"library";
    auto const trackTitle = std::wstring(L"Automation Source Playback Track");
    auto const settingsNamespace = std::wstring(L"automation_source_playback_settings");
    auto const windowTitleSuffix = std::wstring(L"[source-playback-ui]");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;
    auto const logWriteTimeBeforeLaunch = LatestPackagedLogWriteTime();

    EnsureLibraryStateDatabase(stateRoot.wstring());
    EnsureShellStateDatabase(stateRoot.wstring());

    auto const sourcePath = libraryRoot / (trackTitle + L".wav");
    EnsureStereoPcm16WaveFile(sourcePath);
    AddLibraryRoot(stateRoot.native(), libraryRoot.native());

    auto const seededTracks = LoadLibraryTracks(stateRoot.native());
    Assert::AreEqual(static_cast<size_t>(1), seededTracks.size(), L"Expected exactly one seeded library track.");

    ScopedPackagedLaunchOverrides launchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix,
        false,
        false);

    ScopedProcess process;
    Assert::IsTrue(
        process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
        L"Failed to activate the registered Stereo2Spatial package for source playback automation.");

    auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
    if (windowHandle == nullptr && process.ProcessId() != 0)
    {
        windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
    }
    Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for source playback automation.");

    auto automation = CreateUiAutomation();
    Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

    wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
    winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

    auto const latestLogPath = WaitForLatestPackagedLogPathAfter(
        logWriteTimeBeforeLaunch,
        std::chrono::seconds(10));
    Assert::IsTrue(
        !latestLogPath.empty(),
        L"Source playback automation did not produce a packaged diagnostics log.");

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
    Assert::IsNotNull(trackTitleElement.get(), L"Seeded source playback track was not rendered.");

    auto const idlePauseButton = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"PausePlaybackButton",
        std::chrono::seconds(10));
    auto const idleResumeButton = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"ResumePlaybackButton",
        std::chrono::seconds(10));
    auto const idleStopButton = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"StopPlaybackButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(idlePauseButton.get(), L"Pause button was not found.");
    Assert::IsNotNull(idleResumeButton.get(), L"Resume button was not found.");
    Assert::IsNotNull(idleStopButton.get(), L"Stop button was not found.");
    Assert::IsFalse(IsElementEnabled(idlePauseButton.get()), L"Pause should be disabled while playback is idle.");
    Assert::IsFalse(IsElementEnabled(idleResumeButton.get()), L"Resume should be disabled while playback is idle.");
    Assert::IsFalse(IsElementEnabled(idleStopButton.get()), L"Stop should be disabled while playback is idle.");
    Assert::IsFalse(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"SwapComparisonSidesButton",
            true,
            std::chrono::seconds(1)),
        L"Swap compare button should not enable during idle state.");

    auto const sourceButton = WaitForDescendantByNameAndControlType(
        automation.get(),
        trackList.get(),
        L"Source",
        UIA_ButtonControlTypeId,
        std::chrono::seconds(10));
    Assert::IsNotNull(sourceButton.get(), L"Source button did not appear for the seeded track.");
    ActivateElement(sourceButton.get());

    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"PausePlaybackButton",
            true,
            std::chrono::seconds(20)),
        L"Pause button never became enabled during source playback.");
    Assert::IsFalse(
        WaitForLogTextContains(
            latestLogPath,
            "\"event\":\"playback.failed\"",
            std::chrono::seconds(5)),
        L"Source playback emitted playback.failed diagnostics.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"StopPlaybackButton",
            true,
            std::chrono::seconds(10)),
        L"Stop button never became enabled during source playback.");
    auto const playingResumeButton = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"ResumePlaybackButton",
        std::chrono::seconds(5));
    Assert::IsNotNull(playingResumeButton.get(), L"Resume button disappeared while playback was active.");
    Assert::IsFalse(IsElementEnabled(playingResumeButton.get()), L"Resume should remain disabled while playback is actively playing.");

    auto const pauseButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"PausePlaybackButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(pauseButton.get(), L"Pause button did not become invokable.");
    ActivateElement(pauseButton.get());

    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"ResumePlaybackButton",
            true,
            std::chrono::seconds(10)),
        L"Resume button never became enabled after pausing playback.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"PausePlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Pause button did not disable after pausing playback.");

    auto const resumeButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"ResumePlaybackButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(resumeButton.get(), L"Resume button did not become invokable.");
    ActivateElement(resumeButton.get());

    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"PausePlaybackButton",
            true,
            std::chrono::seconds(10)),
        L"Pause button never re-enabled after resuming playback.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"ResumePlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Resume button did not disable after resuming playback.");

    auto const stopButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"StopPlaybackButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(stopButton.get(), L"Stop button did not become invokable.");
    ActivateElement(stopButton.get());

    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"PausePlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Pause button did not return to the disabled state after stopping playback.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"ResumePlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Resume button did not return to the disabled state after stopping playback.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"StopPlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Stop button did not return to the disabled state after stopping playback.");
    Assert::IsTrue(
        WaitForDescendantToDisappearByAutomationId(
            automation.get(),
            rootElement.get(),
            L"ComparisonLeftVolumeSlider",
            std::chrono::seconds(2)),
        L"Comparison controls should remain hidden during source playback.");

    process.Close(windowHandle);
}

S2S_PACKAGED_UI_TEST_ATTRIBUTES(BinauralPlaybackPauseResumeAndStopUpdateFooterTransportControls)
TEST_METHOD(BinauralPlaybackPauseResumeAndStopUpdateFooterTransportControls)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    TemporaryDirectory temp(L"binaural_playback_transport_ui_automation");
    auto const stateRoot = temp.Path() / L"state";
    auto const libraryRoot = temp.Path() / L"library";
    auto const trackTitle = std::wstring(L"Automation Binaural Playback Track");
    auto const settingsNamespace = std::wstring(L"automation_binaural_playback_settings");
    auto const windowTitleSuffix = std::wstring(L"[binaural-playback-ui]");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;
    auto const logWriteTimeBeforeLaunch = LatestPackagedLogWriteTime();

    EnsureLibraryStateDatabase(stateRoot.wstring());
    EnsureShellStateDatabase(stateRoot.wstring());

    auto const sourcePath = libraryRoot / (trackTitle + L".wav");
    EnsureStereoPcm16WaveFile(sourcePath);
    AddLibraryRoot(stateRoot.native(), libraryRoot.native());

    auto const seededTracks = LoadLibraryTracks(stateRoot.native());
    Assert::AreEqual(static_cast<size_t>(1), seededTracks.size(), L"Expected exactly one seeded library track.");
    auto const trackId = seededTracks.front().trackId;

    EnqueueLibraryTrackGeneration(
        stateRoot.native(),
        trackId,
        L"Automation Model",
        L"E:\\automation\\model",
        L"Included HRTF",
        L"E:\\automation\\hrtf",
        L"heun",
        64,
        0,
        false,
        true,
        false);

    auto const queuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.native());
    Assert::IsTrue(queuedJob.has_value(), L"Failed to transition the binaural playback test job into running state.");

    auto const outputRoot = fs::path(queuedJob->outputRoot);
    auto const binauralPath = outputRoot / L"binaural.wav";
    EnsureStereoPcm16WaveFile(binauralPath);

    ::Stereo2Spatial::GenerationJobExecutionUpdate completionUpdate;
    completionUpdate.statusDetail = L"Completed binaural playback automation output.";
    completionUpdate.binauralArtifactPath = binauralPath.native();
    completionUpdate.inputSampleRate = 48000;
    completionUpdate.inputChannelCount = 2;
    completionUpdate.inputFrameCount = 480000;
    completionUpdate.inputDurationSeconds = 10.0;
    completionUpdate.outputSampleRate = 48000;
    completionUpdate.outputChannelCount = 2;
    completionUpdate.outputFrameCount = 480000;
    completionUpdate.outputDurationSeconds = 10.0;
    CompleteLibraryGenerationJob(
        stateRoot.native(),
        queuedJob->queueJobId,
        queuedJob->trackId,
        completionUpdate);

    auto const refreshedTrack = LoadLibraryTrack(stateRoot.native(), trackId);
    Assert::IsTrue(refreshedTrack.has_value(), L"Failed to reload the seeded binaural playback track.");
    Assert::IsTrue(refreshedTrack->hasBinaural, L"Seeded binaural playback track did not retain a binaural artifact.");

    ScopedPackagedLaunchOverrides launchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix,
        false,
        false);

    ScopedProcess process;
    Assert::IsTrue(
        process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
        L"Failed to activate the registered Stereo2Spatial package for binaural playback automation.");

    auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
    if (windowHandle == nullptr && process.ProcessId() != 0)
    {
        windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
    }
    Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for binaural playback automation.");

    auto automation = CreateUiAutomation();
    Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

    wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
    winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

    auto const latestLogPath = WaitForLatestPackagedLogPathAfter(
        logWriteTimeBeforeLaunch,
        std::chrono::seconds(10));
    Assert::IsTrue(
        !latestLogPath.empty(),
        L"Binaural playback automation did not produce a packaged diagnostics log.");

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
    Assert::IsNotNull(trackTitleElement.get(), L"Seeded binaural playback track was not rendered.");

    auto const idlePauseButton = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"PausePlaybackButton",
        std::chrono::seconds(10));
    auto const idleResumeButton = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"ResumePlaybackButton",
        std::chrono::seconds(10));
    auto const idleStopButton = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"StopPlaybackButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(idlePauseButton.get(), L"Pause button was not found.");
    Assert::IsNotNull(idleResumeButton.get(), L"Resume button was not found.");
    Assert::IsNotNull(idleStopButton.get(), L"Stop button was not found.");
    Assert::IsFalse(IsElementEnabled(idlePauseButton.get()), L"Pause should be disabled while playback is idle.");
    Assert::IsFalse(IsElementEnabled(idleResumeButton.get()), L"Resume should be disabled while playback is idle.");
    Assert::IsFalse(IsElementEnabled(idleStopButton.get()), L"Stop should be disabled while playback is idle.");

    auto const binauralButton = WaitForDescendantByNameAndControlType(
        automation.get(),
        trackList.get(),
        L"Binaural",
        UIA_ButtonControlTypeId,
        std::chrono::seconds(10));
    Assert::IsNotNull(binauralButton.get(), L"Binaural button did not appear for the seeded track.");
    ActivateElement(binauralButton.get());

    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"PausePlaybackButton",
            true,
            std::chrono::seconds(20)),
        L"Pause button never became enabled during binaural playback.");
    Assert::IsFalse(
        WaitForLogTextContains(
            latestLogPath,
            "\"event\":\"playback.failed\"",
            std::chrono::seconds(5)),
        L"Binaural playback emitted playback.failed diagnostics.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"StopPlaybackButton",
            true,
            std::chrono::seconds(10)),
        L"Stop button never became enabled during binaural playback.");
    auto const playingResumeButton = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"ResumePlaybackButton",
        std::chrono::seconds(5));
    Assert::IsNotNull(playingResumeButton.get(), L"Resume button disappeared while binaural playback was active.");
    Assert::IsFalse(IsElementEnabled(playingResumeButton.get()), L"Resume should remain disabled while playback is actively playing.");

    auto const pauseButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"PausePlaybackButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(pauseButton.get(), L"Pause button did not become invokable.");
    ActivateElement(pauseButton.get());

    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"ResumePlaybackButton",
            true,
            std::chrono::seconds(10)),
        L"Resume button never became enabled after pausing playback.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"PausePlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Pause button did not disable after pausing playback.");

    auto const resumeButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"ResumePlaybackButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(resumeButton.get(), L"Resume button did not become invokable.");
    ActivateElement(resumeButton.get());

    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"PausePlaybackButton",
            true,
            std::chrono::seconds(10)),
        L"Pause button never re-enabled after resuming playback.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"ResumePlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Resume button did not disable after resuming playback.");

    auto const stopButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"StopPlaybackButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(stopButton.get(), L"Stop button did not become invokable.");
    ActivateElement(stopButton.get());

    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"PausePlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Pause button did not return to the disabled state after stopping playback.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"ResumePlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Resume button did not return to the disabled state after stopping playback.");
    Assert::IsTrue(
        WaitForElementEnabledState(
            automation.get(),
            rootElement.get(),
            L"StopPlaybackButton",
            false,
            std::chrono::seconds(10)),
        L"Stop button did not return to the disabled state after stopping playback.");
    Assert::IsTrue(
        WaitForDescendantToDisappearByAutomationId(
            automation.get(),
            rootElement.get(),
            L"ComparisonLeftVolumeSlider",
            std::chrono::seconds(2)),
        L"Comparison controls should remain hidden during binaural playback.");

    process.Close(windowHandle);
}
}
;
} // namespace Stereo2Spatial::Tests
