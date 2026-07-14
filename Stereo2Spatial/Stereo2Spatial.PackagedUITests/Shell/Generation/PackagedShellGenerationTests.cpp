#include "../../Infrastructure/PackagedUiAutomation.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include <algorithm>
#include <array>
#include <cwctype>

namespace Stereo2Spatial::Tests
{
namespace
{
void StageGenerationInputAudio(
    fs::path const& libraryRoot,
    std::wstring const& trackTitle)
{
    auto const sourceInputAudioPath = ReadTestEnvironmentVariable(
        L"STEREO2SPATIAL_REAL_INPUT_AUDIO");
    if (sourceInputAudioPath.empty())
    {
        EnsureStereoPcm16WaveFile(libraryRoot / (trackTitle + L".wav"));
        return;
    }

    auto const sourceInputAudio = fs::path(sourceInputAudioPath);
    Assert::IsTrue(
        fs::exists(sourceInputAudio) && fs::is_regular_file(sourceInputAudio),
        L"STEREO2SPATIAL_REAL_INPUT_AUDIO does not point to an existing file.");
    fs::create_directories(libraryRoot);
    auto const inputExtension = sourceInputAudio.extension().empty()
                                    ? fs::path(L".wav")
                                    : sourceInputAudio.extension();
    fs::copy_file(
        sourceInputAudio,
        libraryRoot / fs::path(trackTitle + inputExtension.native()),
        fs::copy_options::overwrite_existing);
}

std::wstring NormalizeMixStylePresetId(std::wstring value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](wchar_t const character)
        {
            if (character == L'-' || character == L' ')
            {
                return L'_';
            }
            return static_cast<wchar_t>(std::towlower(character));
        });
    return value;
}

std::wstring MixStylePresetDisplayName(std::wstring_view const presetId)
{
    if (presetId == L"balanced")
    {
        return L"Balanced";
    }
    if (presetId == L"front_focus")
    {
        return L"Front focus";
    }
    if (presetId == L"wide_studio")
    {
        return L"Wide studio";
    }
    if (presetId == L"ambient_wide")
    {
        return L"Ambient wide";
    }
    if (presetId == L"cinematic")
    {
        return L"Cinematic";
    }
    if (presetId == L"energetic_motion")
    {
        return L"Energetic motion";
    }
    if (presetId == L"intimate")
    {
        return L"Intimate";
    }
    return {};
}

bool ContainsCaseInsensitive(
    std::wstring value,
    std::wstring token)
{
    auto const lower = [](std::wstring& text)
    {
        std::transform(
            text.begin(),
            text.end(),
            text.begin(),
            [](wchar_t const character)
            {
                return static_cast<wchar_t>(std::towlower(character));
            });
    };
    lower(value);
    lower(token);
    return value.find(token) != std::wstring::npos;
}

void SelectComboBoxItem(
    IUIAutomation* automation,
    IUIAutomationElement* automationRoot,
    IUIAutomationElement* comboBox,
    std::wstring_view itemName,
    std::chrono::milliseconds timeout = std::chrono::seconds(10))
{
    auto const processId = ReadElementProcessId(comboBox);
    Assert::IsTrue(processId > 0, L"Combo box did not expose its owning process.");
    ExpandElement(comboBox);
    auto const item = WaitForVisibleDescendantByNameAndControlTypeForProcess(
        automation,
        automationRoot,
        itemName,
        UIA_ListItemControlTypeId,
        processId,
        timeout);
    Assert::IsNotNull(
        item.get(),
        L"Expected combo-box item did not appear in the app's active popup.");
    ActivateElement(item.get());

    auto const selectedName = WaitForSingleSelectedElementName(
        comboBox,
        itemName,
        timeout);
    Assert::AreEqual(
        std::wstring(itemName).c_str(),
        selectedName.c_str(),
        L"The intended combo box did not accept the selected popup item.");
}

void AssertComboBoxSelection(
    IUIAutomation*,
    IUIAutomationElement*,
    IUIAutomationElement* comboBox,
    std::wstring_view itemName,
    std::wstring_view failureMessage,
    std::chrono::milliseconds timeout = std::chrono::seconds(10))
{
    auto const selectedName = WaitForSingleSelectedElementName(
        comboBox,
        itemName,
        timeout);
    Assert::AreEqual(
        std::wstring(itemName).c_str(),
        selectedName.c_str(),
        failureMessage.data());
}

wil::com_ptr_nothrow<IUIAutomationElement> OpenGenerationOverrideDialogWithRetry(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view triggerAutomationId,
    std::chrono::milliseconds timeout = std::chrono::seconds(10))
{
    auto const deadline = std::chrono::steady_clock::now() + timeout;
    while (true)
    {
        if (auto const dialog = FindVisibleDescendantByAutomationId(
                automation,
                root,
                L"GenerationOverrideDialog"))
        {
            return dialog;
        }

        auto const now = std::chrono::steady_clock::now();
        if (now >= deadline)
        {
            return nullptr;
        }

        if (auto const trigger = FindDescendantByAutomationId(
                automation,
                root,
                triggerAutomationId))
        {
            try
            {
                if (IsElementEnabled(trigger.get()))
                {
                    ActivateElement(trigger.get());
                }
            }
            catch (winrt::hresult_error const&)
            {
                // A queue refresh can replace the row between lookup and invoke.
                // Re-resolve it on the next retry slice.
            }
        }

        auto const remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - std::chrono::steady_clock::now());
        WaitForAutomationRetrySlice(std::min(
            remaining,
            std::chrono::milliseconds(250)));
    }
}

void SetVerticalScrollPercent(
    IUIAutomationElement* scrollViewer,
    double const percent)
{
    wil::com_ptr_nothrow<IUIAutomationScrollPattern> scrollPattern;
    winrt::check_hresult(scrollViewer->GetCurrentPatternAs(
        UIA_ScrollPatternId,
        IID_PPV_ARGS(scrollPattern.put())));
    Assert::IsNotNull(
        scrollPattern.get(),
        L"Generation settings did not expose a scroll pattern.");

    BOOL verticallyScrollable = FALSE;
    winrt::check_hresult(
        scrollPattern->get_CurrentVerticallyScrollable(&verticallyScrollable));
    Assert::IsTrue(
        verticallyScrollable != FALSE,
        L"Generation settings content was expected to be vertically scrollable.");
    winrt::check_hresult(scrollPattern->SetScrollPercent(
        UIA_ScrollPatternNoScroll,
        std::clamp(percent, 0.0, 100.0)));
    WaitForAutomationRetrySlice(std::chrono::milliseconds(150));
}
} // namespace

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
    EnsureValidWaveformModelBundle(stateRoot / L"models" / modelTitle);
    StageGenerationInputAudio(libraryRoot, trackTitle);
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

        auto const mixStyleComboBox = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationMixStylePresetComboBox",
            std::chrono::seconds(10));
        Assert::IsNotNull(
            mixStyleComboBox.get(),
            L"Conditioned waveform model did not expose its mix-style preset selector.");
        ExpandElement(mixStyleComboBox.get());

        auto const balancedItem = WaitForDescendantByNameAndControlType(
            automation.get(),
            desktopRoot.get(),
            L"Balanced",
            UIA_ListItemControlTypeId,
            std::chrono::seconds(10));
        Assert::IsNotNull(
            balancedItem.get(),
            L"Balanced mix-style preset did not appear in the app-owned selector.");
        ActivateElement(balancedItem.get());

        auto const centerFocusSlider = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationMixStyle_center_focus_Slider",
            std::chrono::seconds(10));
        Assert::IsNotNull(
            centerFocusSlider.get(),
            L"Selecting a mix-style preset did not expose the model's dynamic controls.");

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
    Assert::IsTrue(
        queuedJob->mixStyle.has_value(),
        L"Queued conditioned generation did not snapshot its mix-style vector.");
    Assert::AreEqual(
        size_t{10},
        queuedJob->mixStyle->size(),
        L"Queued direct-binaural mix-style vector used the wrong trained schema.");
    Assert::AreEqual(
        L"Balanced",
        queuedJob->mixStyleLabel.c_str(),
        L"Queued conditioned generation did not snapshot its preset label.");
}

S2S_PACKAGED_UI_TEST_ATTRIBUTES(GenerationOverrideDialogQueuesBulkAndSingleWithPersistedPreset)
TEST_METHOD(GenerationOverrideDialogQueuesBulkAndSingleWithPersistedPreset)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    TemporaryDirectory temp(L"generation_override_dialog_ui_automation");
    auto const stateRoot = temp.Path() / L"state";
    auto const libraryRoot = temp.Path() / L"library";
    auto const modelTitle = std::wstring(L"Automation Override Model");
    auto const legacyModelTitle = std::wstring(L"Automation Override Legacy Model");
    auto const firstTrackTitle = std::wstring(L"Automation Override Alpha");
    auto const secondTrackTitle = std::wstring(L"Automation Override Beta");
    auto const capabilityTrackTitle = std::wstring(L"Automation Override Capability");
    auto const savedPresetName = std::wstring(L"Automation spatial override");
    auto const settingsNamespace =
        std::wstring(L"automation_generation_override_dialog_settings_") +
        temp.Path().filename().wstring();
    auto const windowTitleSuffix = std::wstring(L"[generation-override-dialog-ui]");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;

    EnsureLibraryStateDatabase(stateRoot.native());
    EnsureShellStateDatabase(stateRoot.native());
    EnsureValidWaveformModelBundle(stateRoot / L"models" / modelTitle);
    EnsureValidModelBundle(stateRoot / L"models" / legacyModelTitle);
    EnsureStereoPcm16WaveFile(libraryRoot / (firstTrackTitle + L".wav"));
    EnsureStereoPcm16WaveFile(libraryRoot / (secondTrackTitle + L".wav"));
    EnsureStereoPcm16WaveFile(libraryRoot / (capabilityTrackTitle + L".wav"));
    AddLibraryRoot(stateRoot.native(), libraryRoot.native());

    auto const seededTracks = LoadLibraryTracks(stateRoot.native());
    Assert::AreEqual(
        static_cast<size_t>(3),
        seededTracks.size(),
        L"Expected exactly three seeded tracks for override-dialog automation.");
    auto const firstTrack = std::find_if(
        seededTracks.begin(),
        seededTracks.end(),
        [&](auto const& track)
        {
            return track.title == firstTrackTitle;
        });
    auto const secondTrack = std::find_if(
        seededTracks.begin(),
        seededTracks.end(),
        [&](auto const& track)
        {
            return track.title == secondTrackTitle;
        });
    auto const capabilityTrack = std::find_if(
        seededTracks.begin(),
        seededTracks.end(),
        [&](auto const& track)
        {
            return track.title == capabilityTrackTitle;
        });
    Assert::IsTrue(firstTrack != seededTracks.end(), L"First override-dialog track was not indexed.");
    Assert::IsTrue(secondTrack != seededTracks.end(), L"Second override-dialog track was not indexed.");
    Assert::IsTrue(
        capabilityTrack != seededTracks.end(),
        L"Capability-gating track was not indexed.");

    ScopedPackagedLaunchOverrides launchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix,
        true);

    ScopedProcess process;
    Assert::IsTrue(
        process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
        L"Failed to activate the registered Stereo2Spatial package for override-dialog automation.");

    auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
    if (windowHandle == nullptr && process.ProcessId() != 0)
    {
        windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
    }
    Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for override-dialog automation.");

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
    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        modelComboBox.get(),
        modelTitle);

    auto const modelResidencyButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SettingsModelResidencyButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        modelResidencyButton.get(),
        L"Selected override-dialog model did not settle into a ready state.");

    auto const settingsSamplerComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"GenerationSamplerComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(settingsSamplerComboBox.get(), L"Settings sampler combo box did not appear.");
    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        settingsSamplerComboBox.get(),
        L"Heun");

    auto const settingsStepsNumberBox = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"GenerationStepsNumberBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(settingsStepsNumberBox.get(), L"Settings step count did not appear.");
    SetNumericElementValue(
        automation.get(),
        settingsStepsNumberBox.get(),
        23.0);
    Assert::AreEqual(
        23.0,
        WaitForNumericElementValue(
            automation.get(),
            rootElement.get(),
            L"GenerationStepsNumberBox",
            23.0,
            std::chrono::seconds(10)),
        0.001,
        L"Settings step count did not settle before opening the override dialog.");

    auto const settingsMixStyleComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"GenerationMixStylePresetComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        settingsMixStyleComboBox.get(),
        L"Conditioned waveform model did not expose its Settings mix-style selector.");
    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        settingsMixStyleComboBox.get(),
        L"Front focus");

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

    auto const firstTrackTitleElement = WaitForDescendantByName(
        automation.get(),
        trackList.get(),
        firstTrackTitle,
        std::chrono::seconds(10));
    Assert::IsNotNull(firstTrackTitleElement.get(), L"First override-dialog track was not rendered.");
    auto const firstTrackListItem = FindAncestorByControlType(
        automation.get(),
        firstTrackTitleElement.get(),
        UIA_ListItemControlTypeId);
    Assert::IsNotNull(
        firstTrackListItem.get(),
        L"First override-dialog track did not have a selectable list item.");
    ActivateElement(firstTrackListItem.get());
    Assert::IsTrue(
        IsSelectionItemSelected(firstTrackListItem.get()),
        L"The bulk override action did not begin with exactly the intended selected track.");

    auto const bulkSettingsButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"QueueSelectedLibraryTracksSettingsButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        bulkSettingsButton.get(),
        L"Bulk generation settings button never became enabled.");
    ActivateElement(bulkSettingsButton.get());

    auto const bulkDialog = WaitForVisibleDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"GenerationOverrideDialog",
        std::chrono::seconds(10));
    Assert::IsNotNull(bulkDialog.get(), L"Bulk generation override dialog did not open.");

    auto const dialogScopeSummary = WaitForDescendantByName(
        automation.get(),
        bulkDialog.get(),
        L"These settings apply only to this generation. Your defaults will stay the same.",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        dialogScopeSummary.get(),
        L"Generation settings did not explain their scope in plain language.");
    auto const savedPresetsHeading = WaitForDescendantByName(
        automation.get(),
        bulkDialog.get(),
        L"Saved presets",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        savedPresetsHeading.get(),
        L"Generation settings did not expose the Saved presets heading.");
    Assert::IsNull(
        FindDescendantByName(
            automation.get(),
            bulkDialog.get(),
            L"Presets are stored by the app and apply sampler, step-count, and mix-style overrides to the currently selected model.")
            .get(),
        L"Generation settings still showed the removed technical preset explanation.");
    Assert::IsNull(
        FindDescendantByAutomationId(
            automation.get(),
            bulkDialog.get(),
            L"GenerationOverrideInheritedSettingsText")
            .get(),
        L"Generation settings still showed the removed inherited-settings explanation.");

    auto const bulkSamplerComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        bulkDialog.get(),
        L"GenerationOverrideSamplerComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(bulkSamplerComboBox.get(), L"Override sampler combo box was not found.");
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        bulkSamplerComboBox.get(),
        L"Heun",
        L"First-use override sampler did not inherit the current Settings value.");

    auto const bulkStepsNumberBox = WaitForDescendantByAutomationId(
        automation.get(),
        bulkDialog.get(),
        L"GenerationOverrideStepsNumberBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(bulkStepsNumberBox.get(), L"Override step count was not found.");
    Assert::AreEqual(
        23.0,
        ReadNumericElementValue(automation.get(), bulkStepsNumberBox.get()),
        0.001,
        L"First-use override step count did not inherit the current Settings value.");

    auto const bulkMixStyleComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        bulkDialog.get(),
        L"GenerationOverrideMixStyleComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(bulkMixStyleComboBox.get(), L"Override mix-style combo box was not found.");
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        bulkMixStyleComboBox.get(),
        L"Front focus",
        L"First-use override mix style did not inherit the current Settings value.");
    auto const mixStyleDescription = WaitForDescendantByAutomationId(
        automation.get(),
        bulkDialog.get(),
        L"GenerationOverrideMixStyleDescriptionText",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        mixStyleDescription.get(),
        L"Override sound style description was not found.");
    Assert::AreEqual(
        L"Keeps vocals and lead sounds clearly in front.",
        ReadElementName(mixStyleDescription.get()).c_str(),
        L"Override sound style did not use the plain-language preset description.");

    auto const dialogScrollViewer = WaitForDescendantByAutomationId(
        automation.get(),
        bulkDialog.get(),
        L"GenerationOverrideDialogScrollViewer",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        dialogScrollViewer.get(),
        L"Generation settings scroll viewer was not found.");

    constexpr std::array<std::wstring_view, 10> directBinauralControlIds{
        L"center_focus",
        L"center_lock",
        L"front_width",
        L"surround_amount",
        L"ambience_amount",
        L"placement_sharpness",
        L"spatial_contrast",
        L"chorus_expansion",
        L"lead_bloom",
        L"motion_amount",
    };
    constexpr std::array<std::wstring_view, 3> speakerOnlyControlIds{
        L"rear_depth",
        L"height_amount",
        L"lfe_amount",
    };
    std::array<bool, directBinauralControlIds.size()> foundDirectBinauralControls{};
    auto foundSpeakerOnlyControl = false;
    constexpr std::array<double, 11> scrollPositions{
        0.0,
        10.0,
        20.0,
        30.0,
        40.0,
        50.0,
        60.0,
        70.0,
        80.0,
        90.0,
        100.0,
    };
    for (auto const scrollPosition : scrollPositions)
    {
        SetVerticalScrollPercent(dialogScrollViewer.get(), scrollPosition);
        for (size_t index = 0; index < directBinauralControlIds.size(); ++index)
        {
            auto const sliderAutomationId =
                L"GenerationOverrideMixStyle_" +
                std::wstring(directBinauralControlIds[index]) + L"_Slider";
            if (FindDescendantByAutomationId(
                    automation.get(),
                    bulkDialog.get(),
                    sliderAutomationId)
                    .get() != nullptr)
            {
                foundDirectBinauralControls[index] = true;
            }
        }

        for (auto const controlId : speakerOnlyControlIds)
        {
            auto const sliderAutomationId =
                L"GenerationOverrideMixStyle_" + std::wstring(controlId) + L"_Slider";
            foundSpeakerOnlyControl =
                foundSpeakerOnlyControl ||
                FindDescendantByAutomationId(
                    automation.get(),
                    bulkDialog.get(),
                    sliderAutomationId)
                        .get() != nullptr;
        }
    }
    SetVerticalScrollPercent(dialogScrollViewer.get(), 0.0);

    for (size_t index = 0; index < directBinauralControlIds.size(); ++index)
    {
        Assert::IsTrue(
            foundDirectBinauralControls[index],
            (L"Direct-binaural mix-style slider was missing: " +
             std::wstring(directBinauralControlIds[index]))
                .c_str());
    }
    Assert::IsFalse(
        foundSpeakerOnlyControl,
        L"Direct-binaural UI incorrectly exposed a speaker-only mix-style slider.");

    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        bulkSamplerComboBox.get(),
        L"Euler");
    SetNumericElementValue(
        automation.get(),
        bulkStepsNumberBox.get(),
        37.0);
    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        bulkMixStyleComboBox.get(),
        L"Balanced");

    auto const presetNameTextBox = WaitForDescendantByAutomationId(
        automation.get(),
        bulkDialog.get(),
        L"GenerationOverrideProfileNameTextBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(presetNameTextBox.get(), L"Override preset name text box was not found.");
    SetTextElementValue(
        automation.get(),
        presetNameTextBox.get(),
        savedPresetName);

    auto const savePresetButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        bulkDialog.get(),
        L"GenerationOverrideSaveProfileButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(savePresetButton.get(), L"Override Save preset button was not available.");
    ActivateElement(savePresetButton.get());

    auto const profileComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        bulkDialog.get(),
        L"GenerationOverrideProfileComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(profileComboBox.get(), L"Override saved-preset combo box was not found.");
    Assert::AreEqual(
        L"Saved preset",
        ReadElementName(profileComboBox.get()).c_str(),
        L"Saved-preset selector did not expose its updated accessible label.");
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        profileComboBox.get(),
        savedPresetName,
        L"Saved generation preset was not selected after saving.");

    auto const queueSelectedDialogButton = WaitForDescendantByNameAndControlType(
        automation.get(),
        bulkDialog.get(),
        L"Queue selected",
        UIA_ButtonControlTypeId,
        std::chrono::seconds(10));
    Assert::IsNotNull(
        queueSelectedDialogButton.get(),
        L"Bulk override dialog primary button was not found.");
    ActivateElement(queueSelectedDialogButton.get());
    Assert::IsTrue(
        WaitForDescendantToDisappearByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationOverrideDialog",
            std::chrono::seconds(10)),
        L"Bulk generation override dialog did not close after queueing.");

    auto const secondTrackSettingsAutomationId =
        std::wstring(L"QueueLibraryTrackSettingsButton_") +
        std::to_wstring(secondTrack->trackId);
    auto const singleDialog = OpenGenerationOverrideDialogWithRetry(
        automation.get(),
        rootElement.get(),
        secondTrackSettingsAutomationId,
        std::chrono::seconds(10));
    Assert::IsNotNull(
        singleDialog.get(),
        L"Per-track generation override dialog did not open after the prior queue action completed.");

    auto const singleSamplerComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        singleDialog.get(),
        L"GenerationOverrideSamplerComboBox",
        std::chrono::seconds(10));
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        singleSamplerComboBox.get(),
        L"Euler",
        L"Per-track dialog did not restore the last confirmed sampler.");

    auto const singleStepsNumberBox = WaitForDescendantByAutomationId(
        automation.get(),
        singleDialog.get(),
        L"GenerationOverrideStepsNumberBox",
        std::chrono::seconds(10));
    Assert::AreEqual(
        37.0,
        ReadNumericElementValue(automation.get(), singleStepsNumberBox.get()),
        0.001,
        L"Per-track dialog did not restore the last confirmed step count.");

    auto const singleMixStyleComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        singleDialog.get(),
        L"GenerationOverrideMixStyleComboBox",
        std::chrono::seconds(10));
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        singleMixStyleComboBox.get(),
        L"Balanced",
        L"Per-track dialog did not restore the last confirmed mix style.");

    auto const reopenedProfileComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        singleDialog.get(),
        L"GenerationOverrideProfileComboBox",
        std::chrono::seconds(10));
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        reopenedProfileComboBox.get(),
        L"Last used",
        L"Fresh dialog did not begin from the last confirmed custom values.");

    auto const profileComboBoxProcessId = ReadElementProcessId(
        reopenedProfileComboBox.get());
    Assert::IsTrue(
        profileComboBoxProcessId > 0,
        L"Saved-preset combo box did not expose its owning process.");
    ExpandElement(reopenedProfileComboBox.get());
    auto const persistedPresetItem =
        WaitForVisibleDescendantByNameAndControlTypeForProcess(
            automation.get(),
            desktopRoot.get(),
            savedPresetName,
            UIA_ListItemControlTypeId,
            profileComboBoxProcessId,
            std::chrono::seconds(10));
    Assert::IsNotNull(
        persistedPresetItem.get(),
        L"Saved generation preset did not survive opening a fresh dialog.");
    CollapseElement(reopenedProfileComboBox.get());

    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        singleSamplerComboBox.get(),
        L"Heun");
    SetNumericElementValue(
        automation.get(),
        singleStepsNumberBox.get(),
        19.0);
    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        singleMixStyleComboBox.get(),
        L"Front focus");

    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        reopenedProfileComboBox.get(),
        savedPresetName);
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        reopenedProfileComboBox.get(),
        savedPresetName,
        L"Selecting the named preset did not keep it active.");
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        singleSamplerComboBox.get(),
        L"Euler",
        L"Selecting the named preset did not reapply its sampler.");
    Assert::AreEqual(
        37.0,
        ReadNumericElementValue(automation.get(), singleStepsNumberBox.get()),
        0.001,
        L"Selecting the named preset did not reapply its step count.");
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        singleMixStyleComboBox.get(),
        L"Balanced",
        L"Selecting the named preset did not reapply its mix style.");

    // Give the individual action a deliberately distinct snapshot so the
    // persisted jobs prove which queue path produced each record.
    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        singleSamplerComboBox.get(),
        L"Heun");
    SetNumericElementValue(
        automation.get(),
        singleStepsNumberBox.get(),
        19.0);
    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        singleMixStyleComboBox.get(),
        L"Front focus");

    auto const queueTrackDialogButton = WaitForDescendantByNameAndControlType(
        automation.get(),
        singleDialog.get(),
        L"Queue binaural",
        UIA_ButtonControlTypeId,
        std::chrono::seconds(10));
    Assert::IsNotNull(
        queueTrackDialogButton.get(),
        L"Per-track override dialog primary button was not found.");
    ActivateElement(queueTrackDialogButton.get());
    Assert::IsTrue(
        WaitForDescendantToDisappearByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationOverrideDialog",
            std::chrono::seconds(10)),
        L"Per-track generation override dialog did not close after queueing.");

    auto const legacySettingsNavItem = WaitForSettingsNavigationItem(
        automation.get(),
        rootElement.get());
    Assert::IsNotNull(
        legacySettingsNavItem.get(),
        L"Settings navigation item was not available for legacy capability verification.");
    ActivateElement(legacySettingsNavItem.get());

    auto const legacyModelComboBox = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SettingsModelComboBox",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        legacyModelComboBox.get(),
        L"Settings model combo box did not reappear for legacy capability verification.");
    SelectComboBoxItem(
        automation.get(),
        desktopRoot.get(),
        legacyModelComboBox.get(),
        legacyModelTitle);
    AssertComboBoxSelection(
        automation.get(),
        desktopRoot.get(),
        legacyModelComboBox.get(),
        legacyModelTitle,
        L"The V1 model was not selected for unsupported mix-style verification.");
    Assert::IsTrue(
        WaitForDescendantToDisappearByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationMixStylePresetComboBox",
            std::chrono::seconds(10)),
        L"Settings did not settle into the V1 model's unconditioned capability state.");

    auto const legacyModelResidencyButton = WaitForEnabledDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"SettingsModelResidencyButton",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        legacyModelResidencyButton.get(),
        L"Selected V1 model did not settle into a ready state.");

    auto const capabilityLibraryNavItem = WaitForDescendantByAutomationId(
        automation.get(),
        rootElement.get(),
        L"LibraryNavItem",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        capabilityLibraryNavItem.get(),
        L"Library navigation item was unavailable for legacy capability verification.");
    ActivateElement(capabilityLibraryNavItem.get());

    auto const capabilityTrackSettingsAutomationId =
        std::wstring(L"QueueLibraryTrackSettingsButton_") +
        std::to_wstring(capabilityTrack->trackId);
    auto const legacyDialog = OpenGenerationOverrideDialogWithRetry(
        automation.get(),
        rootElement.get(),
        capabilityTrackSettingsAutomationId,
        std::chrono::seconds(10));
    Assert::IsNotNull(
        legacyDialog.get(),
        L"Generation override dialog did not open for the V1 model after the prior queue action completed.");

    auto const unavailableMixStyleText = WaitForVisibleDescendantByAutomationId(
        automation.get(),
        legacyDialog.get(),
        L"GenerationOverrideMixStyleUnavailableText",
        std::chrono::seconds(10));
    Assert::IsNotNull(
        unavailableMixStyleText.get(),
        L"V1 model did not expose the unsupported mix-style explanation.");
    Assert::AreEqual(
        L"Sound styles aren't available for this model. Your saved settings will be kept for models that support them.",
        ReadElementName(unavailableMixStyleText.get()).c_str(),
        L"V1 sound-style explanation did not use the expected plain-language copy.");
    Assert::IsNull(
        FindDescendantByAutomationId(
            automation.get(),
            legacyDialog.get(),
            L"GenerationOverrideMixStyleComboBox")
            .get(),
        L"V1 model incorrectly exposed a mix-style preset selector.");
    Assert::IsNull(
        FindDescendantByAutomationId(
            automation.get(),
            legacyDialog.get(),
            L"GenerationOverrideMixStyleControlsPanel")
            .get(),
        L"V1 model incorrectly exposed a mix-style controls panel.");
    for (auto const controlId : directBinauralControlIds)
    {
        auto const sliderAutomationId =
            L"GenerationOverrideMixStyle_" + std::wstring(controlId) + L"_Slider";
        Assert::IsNull(
            FindDescendantByAutomationId(
                automation.get(),
                legacyDialog.get(),
                sliderAutomationId)
                .get(),
            L"V1 model incorrectly exposed a direct-binaural mix-style slider.");
    }
    for (auto const controlId : speakerOnlyControlIds)
    {
        auto const sliderAutomationId =
            L"GenerationOverrideMixStyle_" + std::wstring(controlId) + L"_Slider";
        Assert::IsNull(
            FindDescendantByAutomationId(
                automation.get(),
                legacyDialog.get(),
                sliderAutomationId)
                .get(),
            L"V1 model incorrectly exposed a speaker-layout mix-style slider.");
    }

    auto const cancelLegacyDialogButton = WaitForDescendantByNameAndControlType(
        automation.get(),
        legacyDialog.get(),
        L"Cancel",
        UIA_ButtonControlTypeId,
        std::chrono::seconds(10));
    Assert::IsNotNull(
        cancelLegacyDialogButton.get(),
        L"V1 generation override dialog cancel button was not found.");
    ActivateElement(cancelLegacyDialogButton.get());
    Assert::IsTrue(
        WaitForDescendantToDisappearByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationOverrideDialog",
            std::chrono::seconds(10)),
        L"V1 generation override dialog did not close after cancellation.");

    process.Close(windowHandle);

    auto const firstQueuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.native());
    auto const secondQueuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.native());
    auto const excessQueuedJob = TakeNextQueuedLibraryGenerationJob(stateRoot.native());
    Assert::IsTrue(firstQueuedJob.has_value(), L"Bulk override action did not persist a queue job.");
    Assert::IsTrue(secondQueuedJob.has_value(), L"Per-track override action did not persist a queue job.");
    Assert::IsFalse(
        excessQueuedJob.has_value(),
        L"Override actions persisted an unexpected extra queue job.");

    Assert::AreEqual(
        firstTrack->trackId,
        firstQueuedJob->trackId,
        L"The first persisted job did not come from the bulk-selected track.");
    Assert::AreEqual(
        L"euler",
        firstQueuedJob->inferenceSolver.c_str(),
        L"Bulk override path did not snapshot its explicit sampler.");
    Assert::AreEqual(
        static_cast<int64_t>(37),
        firstQueuedJob->inferenceSolverSteps,
        L"Bulk override path did not snapshot its explicit step count.");
    Assert::AreEqual(
        L"Balanced",
        firstQueuedJob->mixStyleLabel.c_str(),
        L"Bulk override path did not snapshot its app-owned mix preset label.");
    Assert::IsTrue(
        firstQueuedJob->mixStyle.has_value(),
        L"Bulk override path did not snapshot its conditioned mix vector.");
    Assert::AreEqual(
        static_cast<size_t>(10),
        firstQueuedJob->mixStyle->size(),
        L"Bulk override path projected the wrong direct-binaural mix dimension.");

    Assert::AreEqual(
        secondTrack->trackId,
        secondQueuedJob->trackId,
        L"The second persisted job did not come from the keyed per-track action.");
    Assert::AreEqual(
        L"heun",
        secondQueuedJob->inferenceSolver.c_str(),
        L"Per-track override path did not snapshot its distinct sampler.");
    Assert::AreEqual(
        static_cast<int64_t>(19),
        secondQueuedJob->inferenceSolverSteps,
        L"Per-track override path did not snapshot its distinct step count.");
    Assert::AreEqual(
        L"Front focus",
        secondQueuedJob->mixStyleLabel.c_str(),
        L"Per-track override path did not snapshot its distinct mix preset label.");
    Assert::IsTrue(
        secondQueuedJob->mixStyle.has_value(),
        L"Per-track override path did not snapshot its conditioned mix vector.");
    Assert::AreEqual(
        static_cast<size_t>(10),
        secondQueuedJob->mixStyle->size(),
        L"Per-track override path projected the wrong direct-binaural mix dimension.");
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
    StageGenerationInputAudio(libraryRoot, trackTitle);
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
    auto const settingsNamespace =
        std::wstring(L"manual_real_generation_") +
        std::to_wstring(std::chrono::steady_clock::now().time_since_epoch().count());
    auto const windowTitleSuffix = std::wstring(L"[manual-real-generation-ui]");
    auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;
    auto const completionTimeout = std::chrono::seconds(ReadGenerationTimeoutSeconds());

    ScopedPackagedLaunchOverrides launchOverrides(
        stateRoot.wstring(),
        settingsNamespace,
        windowTitleSuffix);

    EnsureLibraryStateDatabase(stateRoot.native());
    EnsureShellStateDatabase(stateRoot.native());
    auto const stagedModelBundle = stateRoot / L"models" / modelTitle;
    StageRealModelBundle(
        sourceModelBundle,
        stagedModelBundle);
    auto const stagedBundleValidation = ValidateModelBundle(stagedModelBundle);
    Assert::IsTrue(
        stagedBundleValidation.isValid,
        L"The staged real model bundle did not pass validation.");
    Assert::IsTrue(
        stagedBundleValidation.capabilities.has_value(),
        L"The staged real model bundle did not expose typed capabilities.");
    auto const directBinauralOutput =
        stagedBundleValidation.capabilities->outputMode ==
        s2s::model::SpatialOutputMode::DirectBinaural;
    auto const mixStylePresetId = NormalizeMixStylePresetId(
        ReadTestEnvironmentVariable(L"STEREO2SPATIAL_REAL_MIX_STYLE_PRESET"));
    auto const mixStylePresetDisplayName = MixStylePresetDisplayName(mixStylePresetId);
    if (!mixStylePresetId.empty())
    {
        Assert::IsFalse(
            mixStylePresetDisplayName.empty(),
            L"STEREO2SPATIAL_REAL_MIX_STYLE_PRESET is not an app-owned preset ID.");
        auto const& capabilities = *stagedBundleValidation.capabilities;
        auto const supportsRequestedMixStyle =
            capabilities.architecture == s2s::model::SpatialModelArchitecture::Waveform &&
            ((capabilities.outputMode == s2s::model::SpatialOutputMode::DirectBinaural &&
              capabilities.targetChannels == 2 &&
              capabilities.mixStyleDim == 10) ||
             (capabilities.outputMode == s2s::model::SpatialOutputMode::SpeakerLayout &&
              capabilities.targetChannels == 12 &&
              capabilities.mixStyleDim == 13));
        Assert::IsTrue(
            supportsRequestedMixStyle,
            L"The requested real mix-style preset requires a supported conditioned waveform model.");
    }
    StageGenerationInputAudio(libraryRoot, trackTitle);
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

    if (!mixStylePresetId.empty())
    {
        auto const mixStyleComboBox = WaitForDescendantByAutomationId(
            automation.get(),
            rootElement.get(),
            L"GenerationMixStylePresetComboBox",
            std::chrono::seconds(20));
        Assert::IsNotNull(
            mixStyleComboBox.get(),
            L"Mix-style preset selector did not appear for the conditioned real model.");
        ExpandElement(mixStyleComboBox.get());

        auto const presetItem = WaitForDescendantByNameAndControlType(
            automation.get(),
            desktopRoot.get(),
            mixStylePresetDisplayName,
            UIA_ListItemControlTypeId,
            std::chrono::seconds(10));
        Assert::IsNotNull(
            presetItem.get(),
            L"Requested app-owned mix-style preset did not appear in the selector.");
        ActivateElement(presetItem.get());
    }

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
    auto const completedHistory = std::find_if(
        refreshedHistory.begin(),
        refreshedHistory.end(),
        [&](auto const& entry)
        {
            return entry.title == trackTitle;
        });
    Assert::IsTrue(
        completedHistory != refreshedHistory.end(),
        L"Completed real generation did not persist to history.");
    Assert::IsTrue(
        ContainsCaseInsensitive(completedHistory->summary, L"cuda"),
        L"Manual real-generation verification did not complete on CUDA.");
    if (mixStylePresetId.empty())
    {
        Assert::IsFalse(
            completedHistory->mixStyle.has_value(),
            L"The explicit default must remain unconditioned when no preset was requested.");
        Assert::IsTrue(
            completedHistory->mixStyleLabel.empty(),
            L"Unconditioned generation unexpectedly persisted a mix-style label.");
    }
    else
    {
        Assert::IsTrue(
            completedHistory->mixStyle.has_value(),
            L"Conditioned generation did not persist its queued mix-style vector.");
        Assert::AreEqual(
            static_cast<size_t>(stagedBundleValidation.capabilities->mixStyleDim),
            completedHistory->mixStyle->size(),
            L"Conditioned generation persisted a vector with the wrong model dimension.");
        Assert::AreEqual(
            mixStylePresetDisplayName.c_str(),
            completedHistory->mixStyleLabel.c_str(),
            L"Conditioned generation did not persist the selected preset label.");
    }

    auto const refreshedTrack = LoadLibraryTrack(stateRoot.native(), seededTracks.front().trackId);
    Assert::IsTrue(refreshedTrack.has_value(), L"Failed to reload the real generated library track.");
    Assert::IsTrue(refreshedTrack->hasBinaural, L"Real generated library track did not retain the binaural artifact.");
    if (directBinauralOutput)
    {
        Assert::IsFalse(
            refreshedTrack->hasSpatial,
            L"Direct-binaural generation unexpectedly retained a 7.1.4 artifact.");
    }
    else
    {
        Assert::IsTrue(
            refreshedTrack->hasSpatial,
            L"Speaker-layout generation did not retain the 7.1.4 artifact.");
    }
}
}
;
} // namespace Stereo2Spatial::Tests
