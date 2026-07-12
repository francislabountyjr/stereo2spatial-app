#include "TestSupport.h"
#include "Shell/Library/LibraryQueueCommands.h"
#include "Shell/Generation/ModelBundles/ModelBundleValidation.h"

#include <CppUnitTest.h>

#include <exception>
#include <thread>
#include <winrt/Windows.Foundation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace winrt;
using namespace Windows::Foundation;

namespace
{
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

::Stereo2Spatial::ShellLibraryQueueCommandContext BuildDefaultContext()
{
    ::Stereo2Spatial::ShellLibraryQueueCommandContext context;
    context.stateRootPath = L"C:\\state";
    context.selectedModelDetails =
        []()
    {
        return std::optional<::Stereo2Spatial::ShellSelectedModelDetails>{};
    };
    context.projectedLibraryTracks =
        []()
    {
        return std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{};
    };
    context.selectedLibraryTrackIds =
        []()
    {
        return std::vector<int64_t>{};
    };
    context.autoDeleteSpatialArtifactEnabled =
        []()
    {
        return false;
    };
    context.autoSkipBinauralArtifactEnabled =
        []()
    {
        return false;
    };
    context.generationSolverId =
        []()
    {
        return std::wstring(L"heun");
    };
    context.generationSolverSteps =
        []()
    {
        return static_cast<int64_t>(64);
    };
    context.generationSamplingOrderId =
        []()
    {
        return std::wstring(L"window_major");
    };
    context.generationSeed =
        []()
    {
        return static_cast<int64_t>(1337);
    };
    context.preferGpuEnabled =
        []()
    {
        return true;
    };
    context.historySearchActive =
        []()
    {
        return false;
    };
    context.visibleHistoryJobCount =
        []()
    {
        return static_cast<uint32_t>(0);
    };
    context.queueWorkerAutomationDisabled =
        []()
    {
        return false;
    };
    context.startedQueueJob =
        [](int64_t) {};
    context.reportQueueJobProgress =
        [](int64_t, std::wstring_view) {};
    context.clearQueueJobProgress =
        [](int64_t) {};
    context.updateActionSummary =
        [](hstring const&) {};
    context.upsertLatestLibraryTrackSnapshot =
        [](::Stereo2Spatial::LibraryTrackSnapshot const&) {};
    context.applyProjectedLibraryTrackUpdate =
        [](::Stereo2Spatial::LibraryTrackSnapshot const&) {};
    context.applyProjectedLibraryTrackUpdates =
        [](std::vector<::Stereo2Spatial::LibraryTrackSnapshot> const&) {};
    context.replaceLatestLibraryQueue =
        [](std::vector<::Stereo2Spatial::LibraryQueueSnapshot>) {};
    context.refreshProjectedLibraryQueueView =
        []() {};
    context.replaceLatestHistoryJobs =
        [](std::vector<::Stereo2Spatial::HistoryJobSnapshot>, size_t, bool) {};
    context.refreshProjectedHistoryJobsView =
        []() {};
    context.convertHistoryJobEntries =
        [](std::vector<::Stereo2Spatial::GenerationJobHistoryEntry> const&)
    {
        return std::vector<::Stereo2Spatial::HistoryJobSnapshot>{};
    };
    context.refreshNativeModelResidencyState =
        []() {};
    context.pumpLibraryGenerationQueue =
        []() {};
    context.queueRefresh =
        [](hstring const&) {};
    context.reportUnexpectedAsyncFailure =
        [](std::exception_ptr const&, std::wstring_view, std::wstring_view, std::wstring_view) {};
    context.enqueueLibraryGenerationPlan =
        [](std::wstring_view, auto const&, auto const&)
    {
        return ::Stereo2Spatial::ShellLibraryGenerationQueueExecutionResult{};
    };
    context.deleteLibraryArtifacts =
        [](std::wstring_view, auto const&, bool, bool)
    {
        return ::Stereo2Spatial::ShellLibraryArtifactDeletionResult{};
    };
    context.modifyLibraryQueueJob =
        [](std::wstring_view, int64_t, auto)
    {
        return ::Stereo2Spatial::ShellLibraryQueueMutationResult{};
    };
    context.executeNextLibraryQueueWorkerStep =
        [](auto const&)
    {
        ::Stereo2Spatial::ShellLibraryQueueWorkerStepResult result;
        result.queueEmpty = true;
        return result;
    };
    context.makePreparedGenerationExecutor =
        []()
    {
        return ::Stereo2Spatial::PreparedGenerationExecutor(
            [](auto const&, auto const&, auto const&)
            {
                return ::Stereo2Spatial::GenerationJobExecutionUpdate{};
            });
    };
    context.executeQueueFinishedNotification =
        [](int, int, int) {};
    return context;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellLibraryQueueCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueueLibraryTrackGenerationCommandEnqueuesAndPumpsWorker)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueueLibraryTrackGenerationCommandUsesDirectBundleCapabilities)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteQueueSelectedLibraryTrackGenerationCommandRefreshesBulkState)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDeleteSelectedLibraryArtifactsCommandRefreshesTracks)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteModifyLibraryQueueJobCommandRefreshesQueueAndPumpsWhenRequested)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecutePumpLibraryGenerationQueueCommandProcessesWorkerResults)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()

                                                                                TEST_METHOD(ExecuteQueueLibraryTrackGenerationCommandEnqueuesAndPumpsWorker){
                                                                                    TemporaryDirectory temp(L"queue_commands_single");
auto const modelRoot = temp.Path() / L"bundle";
EnsureValidModelBundle(modelRoot);

auto context = BuildDefaultContext();
std::wstring actionSummary;
std::wstring requestModelTitle;
std::wstring requestModelPath;
std::wstring requestModelProvenanceKind;
std::wstring requestModelProvenanceValue;
std::wstring requestHrtfTitle;
std::wstring requestHrtfPath;
std::wstring requestSolverId;
int64_t requestSolverSteps = 0;
std::wstring requestSamplingOrderId;
int64_t requestSeed = 0;
int upsertCount = 0;
int applyTrackCount = 0;
int queueRefreshCount = 0;
bool pumpCalled = false;

context.selectedHrtfPath = L"C:\\hrtfs\\Included HRTF";
context.generationSeed =
    []()
{
    return static_cast<int64_t>(9001);
};
context.selectedModelDetails =
    [modelRoot]()
{
    return std::optional<::Stereo2Spatial::ShellSelectedModelDetails>{
        ::Stereo2Spatial::ShellSelectedModelDetails{
            .title = L"Production Bundle",
            .status = L"Validated",
            .pathText = modelRoot.wstring(),
        }};
};
context.projectedLibraryTracks =
    []()
{
    return std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
        ::Stereo2Spatial::LibraryTrackSnapshot{
            .trackId = 7,
            .title = L"Atlas",
            .canQueueGeneration = true,
        }};
};
context.updateActionSummary =
    [&actionSummary](hstring const& summary)
{
    actionSummary = summary.c_str();
};
context.upsertLatestLibraryTrackSnapshot =
    [&upsertCount](auto const&)
{
    ++upsertCount;
};
context.applyProjectedLibraryTrackUpdate =
    [&applyTrackCount](auto const&)
{
    ++applyTrackCount;
};
context.replaceLatestLibraryQueue =
    [&queueRefreshCount](std::vector<::Stereo2Spatial::LibraryQueueSnapshot>)
{
    ++queueRefreshCount;
};
context.refreshProjectedLibraryQueueView =
    [&queueRefreshCount]()
{
    ++queueRefreshCount;
};
context.pumpLibraryGenerationQueue =
    [&pumpCalled]()
{
    pumpCalled = true;
};
context.enqueueLibraryGenerationPlan =
    [&](std::wstring_view, auto const& request, auto const&)
{
    requestModelTitle = request.modelTitle;
    requestModelPath = request.modelPath;
    requestModelProvenanceKind = request.modelProvenanceKind;
    requestModelProvenanceValue = request.modelProvenanceValue;
    requestHrtfTitle = request.hrtfTitle;
    requestHrtfPath = request.hrtfPath;
    requestSolverId = request.generationSolverId;
    requestSolverSteps = request.generationSolverSteps;
    requestSamplingOrderId = request.generationSamplingOrderId;
    requestSeed = request.generationSeed;
    return ::Stereo2Spatial::ShellLibraryGenerationQueueExecutionResult{
        .refreshedTracks =
            {
                ::Stereo2Spatial::LibraryTrackSnapshot{
                    .trackId = 7,
                    .title = L"Atlas",
                },
            },
        .refreshedQueue =
            {
                ::Stereo2Spatial::LibraryQueueSnapshot{
                    .queueJobId = 99,
                    .title = L"Atlas",
                },
            },
    };
};

RunAsyncAction(
    [&]()
    {
        return ::Stereo2Spatial::ExecuteQueueLibraryTrackGenerationCommandAsync(context, 7);
    });

Assert::AreEqual(L"Production Bundle", requestModelTitle.c_str());
Assert::AreEqual(modelRoot.wstring().c_str(), requestModelPath.c_str());
Assert::AreEqual(
    std::wstring(::Stereo2Spatial::kLocalUnverifiedSnapshotModelIdentityKind).c_str(),
    requestModelProvenanceKind.c_str());
Assert::IsFalse(requestModelProvenanceValue.empty());
Assert::AreEqual(L"Included HRTF", requestHrtfTitle.c_str());
Assert::AreEqual(L"C:\\hrtfs\\Included HRTF", requestHrtfPath.c_str());
Assert::AreEqual(L"heun", requestSolverId.c_str());
Assert::AreEqual(static_cast<int64_t>(64), requestSolverSteps);
Assert::AreEqual(L"window_major", requestSamplingOrderId.c_str());
Assert::AreEqual(static_cast<int64_t>(9001), requestSeed);
Assert::AreEqual(1, upsertCount);
Assert::AreEqual(1, applyTrackCount);
Assert::AreEqual(2, queueRefreshCount);
Assert::IsTrue(pumpCalled);
Assert::AreEqual(
    L"Queued the selected library track for generation.",
    actionSummary.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteQueueLibraryTrackGenerationCommandUsesDirectBundleCapabilities)
{
    TemporaryDirectory temp(L"queue_commands_direct_binaural");
    auto const modelRoot = temp.Path() / L"bundle";
    EnsureValidWaveformModelBundle(modelRoot);

    auto context = BuildDefaultContext();
    context.selectedHrtfPath = L"C:\\hrtfs\\Must Not Be Used";
    context.autoDeleteSpatialArtifactEnabled = []()
    {
        return true;
    };
    context.autoSkipBinauralArtifactEnabled = []()
    {
        return true;
    };
    context.generationMixStyleValues = []()
    {
        return std::optional<std::vector<float>>{
            std::vector<float>(10, 0.5F)};
    };
    context.generationMixStyleLabel = []()
    {
        return std::wstring(L"Balanced");
    };
    context.selectedModelDetails = [modelRoot]()
    {
        return std::optional<::Stereo2Spatial::ShellSelectedModelDetails>{
            ::Stereo2Spatial::ShellSelectedModelDetails{
                .title = L"Name Does Not Define Capabilities",
                .status = L"Validated",
                .pathText = modelRoot.wstring(),
            }};
    };
    context.projectedLibraryTracks = []()
    {
        return std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
            ::Stereo2Spatial::LibraryTrackSnapshot{
                .trackId = 17,
                .title = L"Direct Track",
                .hasSpatial = true,
                .hasBinaural = false,
                .canQueueGeneration = true,
            }};
    };

    s2s::model::SpatialOutputMode outputMode =
        s2s::model::SpatialOutputMode::SpeakerLayout;
    std::wstring hrtfTitle;
    std::wstring hrtfPath;
    std::wstring actionSummary;
    std::optional<std::vector<float>> mixStyle;
    std::wstring mixStyleLabel;
    bool enqueueCalled = false;
    ::Stereo2Spatial::ShellLibraryGenerationQueueWorkItem workItem;
    context.updateActionSummary =
        [&](hstring const& value)
    {
        actionSummary = value.c_str();
    };
    context.enqueueLibraryGenerationPlan =
        [&](std::wstring_view, auto const& request, auto const& plan)
    {
        enqueueCalled = true;
        outputMode = request.outputMode;
        hrtfTitle = request.hrtfTitle;
        hrtfPath = request.hrtfPath;
        mixStyle = request.mixStyle;
        mixStyleLabel = request.mixStyleLabel;
        workItem = plan.workItems.front();
        return ::Stereo2Spatial::ShellLibraryGenerationQueueExecutionResult{};
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteQueueLibraryTrackGenerationCommandAsync(context, 17);
        });

    Assert::IsTrue(
        enqueueCalled,
        (L"Direct-binaural queue command did not enqueue: " + actionSummary).c_str());
    Assert::IsTrue(
        outputMode == s2s::model::SpatialOutputMode::DirectBinaural,
        L"The queue request did not retain direct-binaural output mode.");
    Assert::IsTrue(
        hrtfTitle.empty(),
        (L"Direct-binaural queue request retained HRTF title: " + hrtfTitle).c_str());
    Assert::IsTrue(
        hrtfPath.empty(),
        (L"Direct-binaural queue request retained HRTF path: " + hrtfPath).c_str());
    Assert::IsTrue(mixStyle.has_value());
    Assert::AreEqual(static_cast<size_t>(10), mixStyle->size());
    Assert::AreEqual(L"Balanced", mixStyleLabel.c_str());
    Assert::IsFalse(
        workItem.regenerateSpatialArtifact,
        L"Direct-binaural work unexpectedly requested spatial regeneration.");
    Assert::IsTrue(
        workItem.writeBinauralArtifact,
        L"Direct-binaural work did not request its binaural output.");
    Assert::IsFalse(
        workItem.deleteSpatialArtifactAfterBinaural,
        L"Direct-binaural work unexpectedly retained the legacy spatial-delete policy.");
}

TEST_METHOD(ExecuteQueueSelectedLibraryTrackGenerationCommandRefreshesBulkState)
{
    TemporaryDirectory temp(L"queue_commands_bulk");
    auto const modelRoot = temp.Path() / L"bundle";
    EnsureValidModelBundle(modelRoot);

    auto context = BuildDefaultContext();
    std::wstring actionSummary;
    std::wstring requestModelProvenanceKind;
    std::wstring requestModelProvenanceValue;
    int upsertCount = 0;
    int projectedUpdateCount = 0;
    bool pumpCalled = false;

    context.selectedModelDetails =
        [modelRoot]()
    {
        return std::optional<::Stereo2Spatial::ShellSelectedModelDetails>{
            ::Stereo2Spatial::ShellSelectedModelDetails{
                .title = L"Production Bundle",
                .status = L"Validated",
                .pathText = modelRoot.wstring(),
            }};
    };
    context.projectedLibraryTracks =
        []()
    {
        return std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
            ::Stereo2Spatial::LibraryTrackSnapshot{
                .trackId = 1,
                .title = L"Needs Work",
                .canQueueGeneration = true,
            },
            ::Stereo2Spatial::LibraryTrackSnapshot{
                .trackId = 2,
                .title = L"Ready",
                .hasSpatial = true,
                .hasBinaural = true,
                .canQueueGeneration = true,
            },
        };
    };
    context.selectedLibraryTrackIds =
        []()
    {
        return std::vector<int64_t>{1, 2};
    };
    context.updateActionSummary =
        [&actionSummary](hstring const& summary)
    {
        actionSummary = summary.c_str();
    };
    context.upsertLatestLibraryTrackSnapshot =
        [&upsertCount](auto const&)
    {
        ++upsertCount;
    };
    context.applyProjectedLibraryTrackUpdates =
        [&projectedUpdateCount](auto const& snapshots)
    {
        projectedUpdateCount = static_cast<int>(snapshots.size());
    };
    context.pumpLibraryGenerationQueue =
        [&pumpCalled]()
    {
        pumpCalled = true;
    };
    context.enqueueLibraryGenerationPlan =
        [&requestModelProvenanceKind, &requestModelProvenanceValue](std::wstring_view, auto const& request, auto const&)
    {
        requestModelProvenanceKind = request.modelProvenanceKind;
        requestModelProvenanceValue = request.modelProvenanceValue;
        return ::Stereo2Spatial::ShellLibraryGenerationQueueExecutionResult{
            .refreshedTracks =
                {
                    ::Stereo2Spatial::LibraryTrackSnapshot{
                        .trackId = 1,
                        .title = L"Needs Work",
                    },
                },
        };
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteQueueSelectedLibraryTrackGenerationCommandAsync(
                context,
                false);
        });

    Assert::AreEqual(1, upsertCount);
    Assert::AreEqual(1, projectedUpdateCount);
    Assert::IsTrue(pumpCalled);
    Assert::AreEqual(
        std::wstring(::Stereo2Spatial::kLocalUnverifiedSnapshotModelIdentityKind).c_str(),
        requestModelProvenanceKind.c_str());
    Assert::IsFalse(requestModelProvenanceValue.empty());
    Assert::AreEqual(
        L"Queued 1 selected track(s) for generation. Skipped 1 track(s) that already match the current output policy.",
        actionSummary.c_str());
}

TEST_METHOD(ExecuteDeleteSelectedLibraryArtifactsCommandRefreshesTracks)
{
    auto context = BuildDefaultContext();
    std::wstring actionSummary;
    int upsertCount = 0;
    int projectedUpdateCount = 0;

    context.projectedLibraryTracks =
        []()
    {
        return std::vector<::Stereo2Spatial::LibraryTrackSnapshot>{
            ::Stereo2Spatial::LibraryTrackSnapshot{
                .trackId = 8,
                .title = L"Artifact Track",
                .hasSpatial = true,
                .hasBinaural = true,
            }};
    };
    context.selectedLibraryTrackIds =
        []()
    {
        return std::vector<int64_t>{8};
    };
    context.updateActionSummary =
        [&actionSummary](hstring const& summary)
    {
        actionSummary = summary.c_str();
    };
    context.upsertLatestLibraryTrackSnapshot =
        [&upsertCount](auto const&)
    {
        ++upsertCount;
    };
    context.applyProjectedLibraryTrackUpdates =
        [&projectedUpdateCount](auto const& snapshots)
    {
        projectedUpdateCount = static_cast<int>(snapshots.size());
    };
    context.deleteLibraryArtifacts =
        [](std::wstring_view, auto const&, bool, bool)
    {
        return ::Stereo2Spatial::ShellLibraryArtifactDeletionResult{
            .deletedCount = 1,
            .refreshedTracks =
                {
                    ::Stereo2Spatial::LibraryTrackSnapshot{
                        .trackId = 8,
                        .title = L"Artifact Track",
                    },
                },
        };
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDeleteSelectedLibraryArtifactsCommandAsync(
                context,
                true,
                true);
        });

    Assert::AreEqual(1, upsertCount);
    Assert::AreEqual(1, projectedUpdateCount);
    Assert::AreEqual(
        L"Deleted 1 7.1.4 and binaural files from the selected track(s).",
        actionSummary.c_str());
}

TEST_METHOD(ExecuteModifyLibraryQueueJobCommandRefreshesQueueAndPumpsWhenRequested)
{
    auto context = BuildDefaultContext();
    std::wstring actionSummary;
    int upsertCount = 0;
    int applyTrackCount = 0;
    int queueRefreshCount = 0;
    bool pumpCalled = false;

    context.updateActionSummary =
        [&actionSummary](hstring const& summary)
    {
        actionSummary = summary.c_str();
    };
    context.upsertLatestLibraryTrackSnapshot =
        [&upsertCount](auto const&)
    {
        ++upsertCount;
    };
    context.applyProjectedLibraryTrackUpdate =
        [&applyTrackCount](auto const&)
    {
        ++applyTrackCount;
    };
    context.replaceLatestLibraryQueue =
        [&queueRefreshCount](std::vector<::Stereo2Spatial::LibraryQueueSnapshot>)
    {
        ++queueRefreshCount;
    };
    context.refreshProjectedLibraryQueueView =
        [&queueRefreshCount]()
    {
        ++queueRefreshCount;
    };
    context.pumpLibraryGenerationQueue =
        [&pumpCalled]()
    {
        pumpCalled = true;
    };
    context.modifyLibraryQueueJob =
        [](std::wstring_view, int64_t, auto)
    {
        return ::Stereo2Spatial::ShellLibraryQueueMutationResult{
            .refreshedTrack =
                ::Stereo2Spatial::LibraryTrackSnapshot{
                    .trackId = 12,
                    .title = L"Atlas",
                },
            .refreshedQueue =
                {
                    ::Stereo2Spatial::LibraryQueueSnapshot{
                        .queueJobId = 5,
                        .title = L"Atlas",
                    },
                },
            .successSummary = L"Moved the selected job to the front of the queue.",
            .shouldPumpQueue = true,
        };
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteModifyLibraryQueueJobCommandAsync(
                context,
                5,
                ::Stereo2Spatial::ShellLibraryQueueMutationAction::Prioritize);
        });

    Assert::AreEqual(1, upsertCount);
    Assert::AreEqual(1, applyTrackCount);
    Assert::AreEqual(2, queueRefreshCount);
    Assert::IsTrue(pumpCalled);
    Assert::AreEqual(
        L"Moved the selected job to the front of the queue.",
        actionSummary.c_str());
}

TEST_METHOD(ExecutePumpLibraryGenerationQueueCommandProcessesWorkerResults)
{
    auto context = BuildDefaultContext();
    std::wstring actionSummary;
    int startedQueueJobId = 0;
    int clearedQueueJobId = 0;
    std::wstring progressSummary;
    int upsertCount = 0;
    int applyTrackCount = 0;
    int queueRefreshCount = 0;
    int historyReplaceCount = 0;
    int historyViewRefreshCount = 0;
    int residencyRefreshCount = 0;
    int notificationProcessed = 0;
    int notificationCompleted = 0;
    int notificationFailed = 0;
    int executeStepCount = 0;

    context.visibleHistoryJobCount =
        []()
    {
        return static_cast<uint32_t>(24);
    };
    context.updateActionSummary =
        [&actionSummary](hstring const& summary)
    {
        actionSummary = summary.c_str();
    };
    context.startedQueueJob =
        [&startedQueueJobId](int64_t queueJobId)
    {
        startedQueueJobId = static_cast<int>(queueJobId);
    };
    context.reportQueueJobProgress =
        [&progressSummary](int64_t, std::wstring_view statusDetail)
    {
        progressSummary = std::wstring(statusDetail);
    };
    context.clearQueueJobProgress =
        [&clearedQueueJobId](int64_t queueJobId)
    {
        clearedQueueJobId = static_cast<int>(queueJobId);
    };
    context.upsertLatestLibraryTrackSnapshot =
        [&upsertCount](auto const&)
    {
        ++upsertCount;
    };
    context.applyProjectedLibraryTrackUpdate =
        [&applyTrackCount](auto const&)
    {
        ++applyTrackCount;
    };
    context.replaceLatestLibraryQueue =
        [&queueRefreshCount](std::vector<::Stereo2Spatial::LibraryQueueSnapshot>)
    {
        ++queueRefreshCount;
    };
    context.refreshProjectedLibraryQueueView =
        [&queueRefreshCount]()
    {
        ++queueRefreshCount;
    };
    context.replaceLatestHistoryJobs =
        [&historyReplaceCount](std::vector<::Stereo2Spatial::HistoryJobSnapshot>, size_t, bool)
    {
        ++historyReplaceCount;
    };
    context.refreshProjectedHistoryJobsView =
        [&historyViewRefreshCount]()
    {
        ++historyViewRefreshCount;
    };
    context.convertHistoryJobEntries =
        [](std::vector<::Stereo2Spatial::GenerationJobHistoryEntry> const& entries)
    {
        std::vector<::Stereo2Spatial::HistoryJobSnapshot> result;
        result.reserve(entries.size());
        for (auto const& entry : entries)
        {
            result.push_back(::Stereo2Spatial::HistoryJobSnapshot{
                .jobId = entry.jobId,
                .title = entry.title,
            });
        }
        return result;
    };
    context.refreshNativeModelResidencyState =
        [&residencyRefreshCount]()
    {
        ++residencyRefreshCount;
    };
    context.executeNextLibraryQueueWorkerStep =
        [&](auto const& stepContext)
    {
        ++executeStepCount;
        if (executeStepCount == 1)
        {
            stepContext.startedCallback(42);
            stepContext.progressCallback(42, L"Rendering...");

            ::Stereo2Spatial::ShellLibraryQueueWorkerStepResult result;
            result.queuedJob = ::Stereo2Spatial::QueuedLibraryGenerationJob{
                .queueJobId = 42,
                .trackId = 9,
                .title = L"Atlas",
            };
            result.executionResult.completed = true;
            result.executionResult.refreshedCollections = true;
            result.executionResult.terminalSummary = L"Completed queued generation for 'Atlas'.";
            result.executionResult.refreshedTrack = ::Stereo2Spatial::LibraryTrackSnapshot{
                .trackId = 9,
                .title = L"Atlas",
            };
            result.executionResult.refreshedQueue = {
                ::Stereo2Spatial::LibraryQueueSnapshot{
                    .queueJobId = 42,
                    .title = L"Atlas",
                },
            };
            result.executionResult.refreshedHistoryState.totalCount = 1;
            result.executionResult.refreshedHistoryState.fullyLoaded = true;
            result.executionResult.refreshedHistoryState.entries = {
                ::Stereo2Spatial::GenerationJobHistoryEntry{
                    .jobId = 88,
                    .title = L"Atlas",
                },
            };
            return result;
        }

        ::Stereo2Spatial::ShellLibraryQueueWorkerStepResult result;
        result.queueEmpty = true;
        return result;
    };
    context.executeQueueFinishedNotification =
        [&](int processedCount, int completedCount, int failedCount)
    {
        notificationProcessed = processedCount;
        notificationCompleted = completedCount;
        notificationFailed = failedCount;
    };

    ::Stereo2Spatial::ShellLibraryQueueOperationState state;
    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecutePumpLibraryGenerationQueueCommandAsync(
                context,
                ::Stereo2Spatial::BindShellLibraryQueueOperationState(state));
        });

    Assert::IsFalse(state.workerInFlight);
    Assert::AreEqual(42, startedQueueJobId);
    Assert::AreEqual(42, clearedQueueJobId);
    Assert::AreEqual(L"Rendering...", progressSummary.c_str());
    Assert::AreEqual(1, upsertCount);
    Assert::AreEqual(1, applyTrackCount);
    Assert::AreEqual(2, queueRefreshCount);
    Assert::AreEqual(1, historyReplaceCount);
    Assert::AreEqual(1, historyViewRefreshCount);
    Assert::IsTrue(residencyRefreshCount >= 2);
    Assert::AreEqual(1, notificationProcessed);
    Assert::AreEqual(1, notificationCompleted);
    Assert::AreEqual(0, notificationFailed);
    Assert::AreEqual(L"Queue finished.", actionSummary.c_str());
}
}
;
}
