#include "../../Infrastructure/PackagedUiAutomation.h"

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PackagedShellActivityTests){
    public :
        S2S_PACKAGED_UI_TEST_ATTRIBUTES(QueueAndActivityRenderSeededStateInSeparateSections)
            TEST_METHOD(QueueAndActivityRenderSeededStateInSeparateSections){
                winrt::init_apartment(winrt::apartment_type::single_threaded);

TemporaryDirectory temp(L"queue_history_ui_automation");
auto const stateRoot = temp.Path() / L"state";
auto const libraryRoot = temp.Path() / L"library";
auto const queuedTrackTitle = std::wstring(L"Automation Queued Track");
auto const historySessionTitle = std::wstring(L"Automation Completed Session");
auto const historyInputTitle = std::wstring(L"Automation Completed Input");
auto const settingsNamespace = std::wstring(L"automation_queue_history_settings_") + temp.Path().filename().wstring();
auto const windowTitleSuffix = std::wstring(L"[queue-history-ui]");
auto const expectedWindowTitle = std::wstring(L"Stereo2Spatial ") + windowTitleSuffix;

EnsureLibraryStateDatabase(stateRoot.native());
EnsureShellStateDatabase(stateRoot.native());

auto const queuedTrackPath = libraryRoot / (queuedTrackTitle + L".wav");
EnsureFile(queuedTrackPath);

AddLibraryRoot(stateRoot.native(), libraryRoot.native());
auto const tracks = LoadLibraryTracks(stateRoot.native());

int64_t queuedTrackId = 0;
for (auto const& track : tracks)
{
    if (track.title == queuedTrackTitle)
    {
        queuedTrackId = track.trackId;
        break;
    }
}

Assert::AreNotEqual(static_cast<int64_t>(0), queuedTrackId, L"Failed to seed the automation library track.");

EnqueueLibraryTrackGeneration(
    stateRoot.native(),
    queuedTrackId,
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

auto const queueSnapshotsBeforeLaunch = LoadLibraryGenerationQueue(stateRoot.native());
Assert::AreEqual(
    static_cast<size_t>(1),
    queueSnapshotsBeforeLaunch.size(),
    L"Expected exactly one seeded queue item before launching the packaged app.");
Assert::AreEqual(
    queuedTrackTitle.c_str(),
    queueSnapshotsBeforeLaunch.front().title.c_str(),
    L"Seeded queue item title mismatch before launching the packaged app.");

auto const historyInputPath = libraryRoot / (historyInputTitle + L".wav");
EnsureFile(historyInputPath);

auto const historyOutputRoot = stateRoot / L"outputs" / L"automation_completed_session";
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
    L"Preparing seeded completed history item.");

::Stereo2Spatial::GenerationJobExecutionUpdate historyUpdate;
historyUpdate.statusDetail = L"Completed automation history entry.";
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

auto const historySnapshotsBeforeLaunch = LoadGenerationJobHistory(stateRoot.native());
Assert::IsTrue(!historySnapshotsBeforeLaunch.empty(), L"Expected at least one seeded history item before launching the packaged app.");
Assert::IsTrue(
    std::any_of(
        historySnapshotsBeforeLaunch.begin(),
        historySnapshotsBeforeLaunch.end(),
        [&](auto const& entry)
        {
            return entry.title == historySessionTitle;
        }),
    L"Seeded completed history entry was not present before launching the packaged app.");

ScopedPackagedLaunchOverrides launchOverrides(
    stateRoot.wstring(),
    settingsNamespace,
    windowTitleSuffix,
    true,
    true);

ScopedProcess process;
Assert::IsTrue(
    process.LaunchPackaged(ResolvePackagedTestAppUserModelId(), L""),
    L"Failed to activate the registered Stereo2Spatial package for queue/history automation.");

auto windowHandle = WaitForWindowByTitle(expectedWindowTitle, std::chrono::seconds(15));
if (windowHandle == nullptr && process.ProcessId() != 0)
{
    windowHandle = WaitForProcessWindow(process.ProcessId(), std::chrono::seconds(5));
}
Assert::IsNotNull(windowHandle, L"Stereo2Spatial window did not appear for queue/history automation.");

auto automation = CreateUiAutomation();
Assert::IsTrue(automation != nullptr, L"Failed to initialize UI Automation.");

wil::com_ptr_nothrow<IUIAutomationElement> rootElement;
winrt::check_hresult(automation->ElementFromHandle(windowHandle, rootElement.put()));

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

auto const queuedQueueTitleElement = WaitForDescendantByName(
    automation.get(),
    queueList.get(),
    queuedTrackTitle,
    std::chrono::seconds(10));
Assert::IsNotNull(queuedQueueTitleElement.get(), L"Seeded queued queue item was not rendered in Queue.");
Assert::IsNull(
    FindDescendantByName(automation.get(), queueList.get(), historySessionTitle).get(),
    L"Completed history item leaked into the Queue section.");
Assert::IsNull(
    FindDescendantByAutomationId(automation.get(), rootElement.get(), L"LibraryQueueEmptyState").get(),
    L"Queue empty state should not be visible when a running item exists.");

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

auto const historyTitleElement = WaitForDescendantByName(
    automation.get(),
    historyList.get(),
    historySessionTitle,
    std::chrono::seconds(10));
Assert::IsNotNull(historyTitleElement.get(), L"Seeded completed history item was not rendered in Activity.");
auto const historyPathElement = WaitForDescendantByName(
    automation.get(),
    historyList.get(),
    historyOutputRoot.native(),
    std::chrono::seconds(10));
Assert::IsNotNull(historyPathElement.get(), L"Activity item did not render the absolute output path.");
auto const historyInferenceElement = WaitForDescendantByName(
    automation.get(),
    historyList.get(),
    L"Sampler: UniPC | Steps: 27 | Whole song | Variation seed: 4242 | Sound style: No style",
    std::chrono::seconds(10));
Assert::IsNotNull(
    historyInferenceElement.get(),
    L"Activity item did not render sampler, step count, long-track processing, variation seed, and sound style.");
Assert::IsNull(
    FindDescendantByName(automation.get(), historyList.get(), queuedTrackTitle).get(),
    L"Queued queue item leaked into the Activity section.");
Assert::IsNull(
    FindDescendantByAutomationId(automation.get(), rootElement.get(), L"HistoryEmptyState").get(),
    L"Activity empty state should not be visible when completed history exists.");

process.Close(windowHandle);
} // namespace Stereo2Spatial::Tests
}
;
} // namespace Stereo2Spatial::Tests
