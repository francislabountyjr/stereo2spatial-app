#include "../../Infrastructure/PackagedUiAutomation.h"

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PackagedShellThemeTests){
    public :
        S2S_PACKAGED_UI_TEST_ATTRIBUTES(ThemePresetSwitchingDoesNotEmitThemeApplyFailures)
            TEST_METHOD(ThemePresetSwitchingDoesNotEmitThemeApplyFailures){
                winrt::init_apartment(winrt::apartment_type::single_threaded);

TemporaryDirectory temp(L"theme_preset_ui_automation");
auto const stateRoot = temp.Path() / L"state";
auto const settingsNamespace = std::wstring(L"automation_theme_settings");
auto const windowTitleSuffix = std::wstring(L"[theme-ui-automation]");
auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;
auto const logWriteTimeBeforeLaunch = LatestPackagedLogWriteTime();

ScopedPackagedLaunchOverrides launchOverrides(
    stateRoot.wstring(),
    settingsNamespace,
    windowTitleSuffix,
    false,
    true);

ScopedProcess process;
Assert::IsTrue(
    process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
    L"Failed to activate the registered Stereo2Spatial package for theme preset automation.");

auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
if (windowHandle == nullptr && process.ProcessId() != 0)
{
    windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
}
Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for theme preset automation.");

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

auto themePresetComboBox = WaitForDescendantByAutomationId(
    automation.get(),
    rootElement.get(),
    L"ThemePresetComboBox",
    std::chrono::seconds(10));
Assert::IsNotNull(themePresetComboBox.get(), L"Theme preset combo box did not appear.");

auto const choosePreset =
    [&](wchar_t const* presetDisplayName, wchar_t const* expectedAccentHex)
{
    ExpandElement(themePresetComboBox.get());

    auto const presetItem = WaitForDescendantByNameAndControlType(
        automation.get(),
        desktopRoot.get(),
        presetDisplayName,
        UIA_ListItemControlTypeId,
        std::chrono::seconds(10));
    Assert::IsNotNull(presetItem.get(), L"Requested theme preset item did not appear.");
    ActivateElement(presetItem.get());

    themePresetComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"ThemePresetComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(themePresetComboBox.get(), L"Theme preset combo box disappeared after switching presets.");

    auto const accentHexLabel = WaitForDescendantByName(
        automation.get(),
        rootElement.get(),
        expectedAccentHex,
        std::chrono::seconds(10));
    Assert::IsNotNull(accentHexLabel.get(), L"Theme swatch hex values did not update after switching presets.");
};

auto const initialAccentHexLabel = WaitForDescendantByName(
    automation.get(),
    rootElement.get(),
    L"#D2A44A",
    std::chrono::seconds(10));
Assert::IsNotNull(initialAccentHexLabel.get(), L"Initial Midnight Gold accent swatch was not rendered.");

choosePreset(L"Verdant Forge", L"#D8B26E");
choosePreset(L"Carbon Blue", L"#7EA7E5");
choosePreset(L"Midnight Gold", L"#D2A44A");

process.Close(windowHandle);
auto const latestLogPath = WaitForLatestPackagedLogPathAfter(
    logWriteTimeBeforeLaunch,
    std::chrono::seconds(5));

Assert::IsTrue(
    !latestLogPath.empty(),
    L"Theme preset automation did not produce a packaged diagnostics log.");

auto const logText = ReadUtf8File(latestLogPath);
Assert::IsTrue(
    logText.find("\"event\":\"shell.theme.apply_failed\"") == std::string::npos,
    L"Theme preset automation emitted shell.theme.apply_failed diagnostics.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=verdant-forge;strong=#F5EFE0;muted=#8FA79E") != std::string::npos,
    L"Theme preset automation did not observe the expected Verdant Forge text foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=verdant-forge;strong=#F5EFE0;muted=#8FA79E;combo=#F5EFE0;toggle=#F5EFE0;toggle_on_fill=#D8B26E;toggle_knob_on=#08110E;search=#F5EFE0") != std::string::npos,
    L"Theme preset automation did not observe the expected Verdant Forge control foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=verdant-forge;strong=#F5EFE0;muted=#8FA79E;combo=#F5EFE0;toggle=#F5EFE0;toggle_on_fill=#D8B26E;toggle_knob_on=#08110E;search=#F5EFE0;titlebar=#F5EFE0;nav=#F5EFE0;commandbar=#F5EFE0;seek_slider_value=#686744;seek_slider_thumb=#686744;volume_slider_value=#D8B26E;volume_slider_thumb=#D8B26E") != std::string::npos,
    L"Theme preset automation did not observe the expected Verdant Forge shell chrome foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=verdant-forge;strong=#F5EFE0;muted=#8FA79E;combo=#F5EFE0;toggle=#F5EFE0;toggle_on_fill=#D8B26E;toggle_knob_on=#08110E;search=#F5EFE0;titlebar=#F5EFE0;nav=#F5EFE0;commandbar=#F5EFE0;seek_slider_value=#686744;seek_slider_thumb=#686744;volume_slider_value=#D8B26E;volume_slider_thumb=#D8B26E;holdouts=none") != std::string::npos,
    L"Theme preset automation detected foreground holdouts for Verdant Forge.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=carbon-blue;strong=#F3F6FB;muted=#93A1B8") != std::string::npos,
    L"Theme preset automation did not observe the expected Carbon Blue text foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=carbon-blue;strong=#F3F6FB;muted=#93A1B8;combo=#F3F6FB;toggle=#F3F6FB;toggle_on_fill=#7EA7E5;toggle_knob_on=#090B10;search=#F3F6FB") != std::string::npos,
    L"Theme preset automation did not observe the expected Carbon Blue control foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=carbon-blue;strong=#F3F6FB;muted=#93A1B8;combo=#F3F6FB;toggle=#F3F6FB;toggle_on_fill=#7EA7E5;toggle_knob_on=#090B10;search=#F3F6FB;titlebar=#F3F6FB;nav=#F3F6FB;commandbar=#F3F6FB;seek_slider_value=#445A7D;seek_slider_thumb=#445A7D;volume_slider_value=#7EA7E5;volume_slider_thumb=#7EA7E5") != std::string::npos,
    L"Theme preset automation did not observe the expected Carbon Blue shell chrome foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=carbon-blue;strong=#F3F6FB;muted=#93A1B8;combo=#F3F6FB;toggle=#F3F6FB;toggle_on_fill=#7EA7E5;toggle_knob_on=#090B10;search=#F3F6FB;titlebar=#F3F6FB;nav=#F3F6FB;commandbar=#F3F6FB;seek_slider_value=#445A7D;seek_slider_thumb=#445A7D;volume_slider_value=#7EA7E5;volume_slider_thumb=#7EA7E5;holdouts=none") != std::string::npos,
    L"Theme preset automation detected foreground holdouts for Carbon Blue.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=midnight-gold;strong=#F5EFE3;muted=#AB9F8D") != std::string::npos,
    L"Theme preset automation did not observe the expected Midnight Gold text foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=midnight-gold;strong=#F5EFE3;muted=#AB9F8D;combo=#F5EFE3;toggle=#F5EFE3;toggle_on_fill=#D2A44A;toggle_knob_on=#090909;search=#F5EFE3") != std::string::npos,
    L"Theme preset automation did not observe the expected Midnight Gold control foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=midnight-gold;strong=#F5EFE3;muted=#AB9F8D;combo=#F5EFE3;toggle=#F5EFE3;toggle_on_fill=#D2A44A;toggle_knob_on=#090909;search=#F5EFE3;titlebar=#F5EFE3;nav=#F5EFE3;commandbar=#F5EFE3;seek_slider_value=#69552D;seek_slider_thumb=#69552D;volume_slider_value=#D2A44A;volume_slider_thumb=#D2A44A") != std::string::npos,
    L"Theme preset automation did not observe the expected Midnight Gold shell chrome foregrounds.");
Assert::IsTrue(
    logText.find("operation=theme_preset_change;preset=midnight-gold;strong=#F5EFE3;muted=#AB9F8D;combo=#F5EFE3;toggle=#F5EFE3;toggle_on_fill=#D2A44A;toggle_knob_on=#090909;search=#F5EFE3;titlebar=#F5EFE3;nav=#F5EFE3;commandbar=#F5EFE3;seek_slider_value=#69552D;seek_slider_thumb=#69552D;volume_slider_value=#D2A44A;volume_slider_thumb=#D2A44A;holdouts=none") != std::string::npos,
    L"Theme preset automation detected foreground holdouts for Midnight Gold.");
} // namespace Stereo2Spatial::Tests

S2S_PACKAGED_UI_TEST_ATTRIBUTES(ThemeTextColorsPropagateAcrossAllSectionsWithSeededContent)
TEST_METHOD(ThemeTextColorsPropagateAcrossAllSectionsWithSeededContent)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    TemporaryDirectory temp(L"theme_text_sections_ui_automation");
    auto const stateRoot = temp.Path() / L"state";
    auto const libraryRoot = temp.Path() / L"library";
    auto const libraryTrackTitleA = std::wstring(L"Automation Theme Library Track A");
    auto const libraryTrackTitleB = std::wstring(L"Automation Theme Library Track B");
    auto const historySessionTitle = std::wstring(L"Automation Theme Completed Session");
    auto const historyInputTitle = std::wstring(L"Automation Theme Completed Input");
    auto const settingsNamespace = std::wstring(L"automation_theme_text_sections_") + temp.Path().filename().wstring();
    auto const windowTitleSuffix = std::wstring(L"[theme-text-sections-ui]");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;
    auto const logWriteTimeBeforeLaunch = LatestPackagedLogWriteTime();
    auto const expectedStrongHex = std::string("#11CC77");
    auto const expectedMutedHex = std::string("#CC7711");

    EnsureLibraryStateDatabase(stateRoot.native());
    EnsureShellStateDatabase(stateRoot.native());

    EnsureFile(libraryRoot / (libraryTrackTitleA + L".wav"));
    EnsureFile(libraryRoot / (libraryTrackTitleB + L".wav"));
    AddLibraryRoot(stateRoot.native(), libraryRoot.native());

    auto const seededTracks = LoadLibraryTracks(stateRoot.native());
    Assert::AreEqual(static_cast<size_t>(2), seededTracks.size(), L"Expected two seeded library tracks for theme propagation coverage.");

    auto const expectedLibrarySampleTitle = seededTracks.front().title;

    int64_t queueTrackId = 0;
    for (auto const& track : seededTracks)
    {
        if (track.title == libraryTrackTitleA)
        {
            queueTrackId = track.trackId;
            break;
        }
    }
    Assert::AreNotEqual(static_cast<int64_t>(0), queueTrackId, L"Failed to resolve the seeded queue track.");

    EnqueueLibraryTrackGeneration(
        stateRoot.native(),
        queueTrackId,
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

    auto const historyInputPath = libraryRoot / (historyInputTitle + L".wav");
    EnsureFile(historyInputPath);

    auto const historyOutputRoot = stateRoot / L"outputs" / L"automation_theme_completed_session";
    auto const historySpatialArtifact = historyOutputRoot / L"spatial_714.wav";
    auto const historyBinauralArtifact = historyOutputRoot / L"binaural.wav";
    EnsureFile(historySpatialArtifact);
    EnsureFile(historyBinauralArtifact);

    ::Stereo2Spatial::PreparedGenerationJob completedHistoryJob;
    completedHistoryJob.sessionName = historySessionTitle;
    completedHistoryJob.inputTitle = historyInputTitle;
    completedHistoryJob.inputPath = historyInputPath.native();
    completedHistoryJob.modelTitle = L"Automation Model";
    completedHistoryJob.modelPath = L"E:\\automation\\model";
    completedHistoryJob.hrtfTitle = L"Included HRTF";
    completedHistoryJob.hrtfPath = L"E:\\automation\\hrtf";
    completedHistoryJob.outputRoot = historyOutputRoot.native();
    completedHistoryJob.inferenceSolver = L"unipc";
    completedHistoryJob.inferenceSolverSteps = 27;
    completedHistoryJob.generationSeed = 4242;

    auto const completedHistoryJobId = InsertPreparedGenerationJob(stateRoot.native(), completedHistoryJob);
    MarkGenerationJobRunning(
        stateRoot.native(),
        completedHistoryJobId,
        L"Preparing a seeded completed history item for theme propagation coverage.");

    ::Stereo2Spatial::GenerationJobExecutionUpdate historyUpdate;
    historyUpdate.statusDetail = L"Completed automation history entry for theme propagation coverage.";
    historyUpdate.spatialArtifactPath = historySpatialArtifact.native();
    historyUpdate.binauralArtifactPath = historyBinauralArtifact.native();
    historyUpdate.inputSampleRate = 48000;
    historyUpdate.inputChannelCount = 2;
    historyUpdate.inputFrameCount = 48000 * 60;
    historyUpdate.inputDurationSeconds = 60.0;
    historyUpdate.outputSampleRate = 48000;
    historyUpdate.outputChannelCount = 10;
    historyUpdate.outputFrameCount = 48000 * 60;
    historyUpdate.outputDurationSeconds = 60.0;
    CompleteGenerationJobCompleted(stateRoot.native(), completedHistoryJobId, historyUpdate);

    ScopedPackagedLaunchOverrides launchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix,
        true,
        false,
        false,
        L"#11CC77",
        L"#CC7711");

    ScopedProcess process;
    Assert::IsTrue(
        process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
        L"Failed to activate the registered Stereo2Spatial package for theme text propagation automation.");

    auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
    if (windowHandle == nullptr && process.ProcessId() != 0)
    {
        windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
    }
    Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for theme text propagation automation.");

    auto automation = CreateUiAutomation();
    Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

    wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
    winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

    auto const latestLogPath = WaitForLatestPackagedLogPathAfter(
        logWriteTimeBeforeLaunch,
        std::chrono::seconds(10));
    Assert::IsTrue(
        !latestLogPath.empty(),
        L"Theme text propagation automation did not produce a packaged diagnostics log.");
    Assert::IsTrue(
        WaitForLogTextContains(
            latestLogPath,
            std::string{"operation=theme_color_update:text_strong;preset=custom;strong="} + expectedStrongHex,
            std::chrono::seconds(10)),
        L"Automation launch overrides did not apply the primary text color.");
    Assert::IsTrue(
        WaitForLogTextContains(
            latestLogPath,
            std::string{"operation=theme_color_update:text_muted;preset=custom;strong="} + expectedStrongHex + ";muted=" + expectedMutedHex,
            std::chrono::seconds(10)),
        L"Automation launch overrides did not apply the secondary text color.");

    auto const libraryTrackList = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"LibraryTrackListView",
        std::chrono::seconds(10));
    Assert::IsNotNull(libraryTrackList.get(), L"Library track list did not appear.");
    Assert::IsNotNull(
        WaitForDescendantByName(
            automation.get(),
            libraryTrackList.get(),
            libraryTrackTitleA,
            std::chrono::seconds(10))
            .get(),
        L"First seeded library track card did not appear.");
    Assert::IsNotNull(
        WaitForDescendantByName(
            automation.get(),
            libraryTrackList.get(),
            libraryTrackTitleB,
            std::chrono::seconds(10))
            .get(),
        L"Second seeded library track card did not appear.");

    auto settingsNavItem = WaitForSettingsNavigationItem(
        automation.get(),
        rootElement.get());
    Assert::IsNotNull(settingsNavItem.get(), L"Settings navigation item was not found.");
    ActivateElement(settingsNavItem.get());
    Assert::IsTrue(
        WaitForLogTextContains(
            latestLogPath,
            std::string{"holdouts=none;section=settings;visible_tracks=2;visible_queue=1;visible_history=1;library_sample_text=missing;library_sample_color=missing;queue_sample_text=missing;queue_sample_color=missing;history_sample_text=missing;history_sample_color=missing;palette_strong="} + expectedStrongHex + ";palette_muted=" + expectedMutedHex,
            std::chrono::seconds(10)),
        L"Settings page did not fully adopt the custom text colors.");

    auto const libraryNavItem = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"LibraryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(libraryNavItem.get(), L"Library navigation item was not found.");
    ActivateElement(libraryNavItem.get());
    auto const libraryTrackTitleElement = WaitForDescendantByName(
        automation.get(),
        rootElement.get(),
        expectedLibrarySampleTitle,
        std::chrono::seconds(10));
    Assert::IsNotNull(
        libraryTrackTitleElement.get(),
        L"Seeded library track title was not visible after returning to Library.");
    Assert::IsTrue(
        WaitForLogTextContains(
            latestLogPath,
            std::string{"operation=section_content_loaded;preset=custom;strong="} + expectedStrongHex + ";muted=" + expectedMutedHex + ";combo=missing;toggle=missing;toggle_on_fill=missing;toggle_knob_on=missing;search=" + expectedStrongHex + ";titlebar=" + expectedStrongHex + ";nav=" + expectedStrongHex + ";commandbar=" + expectedStrongHex + ";seek_slider_value=#69552D;seek_slider_thumb=#69552D;volume_slider_value=#D2A44A;volume_slider_thumb=#D2A44A;holdouts=none;section=library;visible_tracks=2;visible_queue=1;visible_history=1;library_sample_text=" + winrt::to_string(winrt::hstring{expectedLibrarySampleTitle}) + ";library_sample_color=" + expectedStrongHex + ";queue_sample_text=missing;queue_sample_color=missing;history_sample_text=missing;history_sample_color=missing;palette_strong=" + expectedStrongHex + ";palette_muted=" + expectedMutedHex,
            std::chrono::seconds(10)),
        L"Library page did not fully adopt the custom text colors across populated track cards.");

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
    Assert::IsNotNull(queueList.get(), L"Queue list did not appear.");
    Assert::IsNotNull(
        WaitForDescendantByName(
            automation.get(),
            queueList.get(),
            libraryTrackTitleA,
            std::chrono::seconds(10))
            .get(),
        L"Seeded queue item title was not visible in Queue.");
    Assert::IsTrue(
        WaitForLogTextContains(
            latestLogPath,
            std::string{"operation=section_content_loaded;preset=custom;strong="} + expectedStrongHex + ";muted=" + expectedMutedHex + ";combo=missing;toggle=missing;toggle_on_fill=missing;toggle_knob_on=missing;search=" + expectedStrongHex + ";titlebar=" + expectedStrongHex + ";nav=" + expectedStrongHex + ";commandbar=" + expectedStrongHex + ";seek_slider_value=#69552D;seek_slider_thumb=#69552D;volume_slider_value=#D2A44A;volume_slider_thumb=#D2A44A;holdouts=none;section=queue;visible_tracks=2;visible_queue=1;visible_history=1;library_sample_text=missing;library_sample_color=missing;queue_sample_text=" + winrt::to_string(winrt::hstring{libraryTrackTitleA}) + ";queue_sample_color=" + expectedStrongHex + ";history_sample_text=missing;history_sample_color=missing;palette_strong=" + expectedStrongHex + ";palette_muted=" + expectedMutedHex,
            std::chrono::seconds(10)),
        L"Queue page did not fully adopt the custom text colors across populated queue cards.");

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
    Assert::IsNotNull(historyList.get(), L"Activity list did not appear.");
    Assert::IsNotNull(
        WaitForDescendantByName(
            automation.get(),
            historyList.get(),
            historySessionTitle,
            std::chrono::seconds(10))
            .get(),
        L"Seeded history item title was not visible in Activity.");
    Assert::IsTrue(
        WaitForLogTextContains(
            latestLogPath,
            std::string{"operation=section_content_loaded;preset=custom;strong="} + expectedStrongHex + ";muted=" + expectedMutedHex + ";combo=missing;toggle=missing;toggle_on_fill=missing;toggle_knob_on=missing;search=" + expectedStrongHex + ";titlebar=" + expectedStrongHex + ";nav=" + expectedStrongHex + ";commandbar=" + expectedStrongHex + ";seek_slider_value=#69552D;seek_slider_thumb=#69552D;volume_slider_value=#D2A44A;volume_slider_thumb=#D2A44A;holdouts=none;section=history;visible_tracks=2;visible_queue=1;visible_history=1;library_sample_text=missing;library_sample_color=missing;queue_sample_text=missing;queue_sample_color=missing;history_sample_text=" + winrt::to_string(winrt::hstring{historySessionTitle}) + ";history_sample_color=" + expectedStrongHex + ";palette_strong=" + expectedStrongHex + ";palette_muted=" + expectedMutedHex,
            std::chrono::seconds(10)),
        L"Activity page did not fully adopt the custom text colors across populated history cards.");

    process.Close(windowHandle);

    auto const logText = ReadUtf8File(latestLogPath);
    Assert::IsTrue(
        logText.find("\"event\":\"shell.theme.apply_failed\"") == std::string::npos,
        L"Theme text propagation automation emitted shell.theme.apply_failed diagnostics.");
}
}
;
} // namespace Stereo2Spatial::Tests
