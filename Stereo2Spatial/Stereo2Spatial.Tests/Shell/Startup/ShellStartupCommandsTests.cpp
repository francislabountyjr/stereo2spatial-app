#include "TestSupport.h"

#include "App/Recovery/InterruptedWorkloadRecovery.h"
#include "Shell/Startup/ShellStartupCommands.h"

#include <CppUnitTest.h>

#include <algorithm>
#include <exception>
#include <filesystem>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace winrt;

namespace
{
namespace fs = std::filesystem;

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

std::wstring const* FindCheckpointDetails(
    std::vector<std::pair<std::wstring, std::wstring>> const& checkpoints,
    std::wstring_view const checkpoint)
{
    auto const match = std::find_if(
        checkpoints.begin(),
        checkpoints.end(),
        [checkpoint](auto const& entry)
        {
            return entry.first == checkpoint;
        });
    return match == checkpoints.end() ? nullptr : &match->second;
}

struct DeferredStartupHarness
{
    std::wstring stateRootPath = L"C:\\state";
    std::wstring managedModelsPath = L"C:\\state\\Models";
    std::wstring hrtfAssetsPath = L"C:\\state\\HrtfAssets";
    std::wstring recoveredStateRoot;
    std::wstring receivedSelectedHrtfPath;
    std::wstring persistedSelectedHrtfPath;
    std::wstring appliedSelectedHrtfPath;
    std::wstring queuedRefreshSummary;
    std::wstring unexpectedDiagnosticsEventName;
    std::wstring unexpectedDiagnosticsMessage;
    std::wstring unexpectedUserSummary;
    int generationPropertyRaiseCount = 0;
    int libraryPropertyRaiseCount = 0;
    int refreshNativeModelResidencyStateCount = 0;
    int unexpectedFailureCount = 0;
    std::vector<std::pair<std::wstring, std::wstring>> checkpoints;

    [[nodiscard]] ::Stereo2Spatial::ShellDeferredStartupCommandContext BuildContext()
    {
        ::Stereo2Spatial::ShellDeferredStartupCommandContext context;
        context.stateRootPath = stateRootPath;
        context.managedModelsPath = managedModelsPath;
        context.hrtfAssetsPath = hrtfAssetsPath;
        context.logStartupCheckpoint =
            [this](std::wstring_view const checkpoint, std::wstring_view const details)
        {
            checkpoints.emplace_back(checkpoint, details);
        };
        context.recoverInterruptedGenerationState =
            [this](std::wstring_view const stateRootPath)
        {
            recoveredStateRoot = stateRootPath;
            return ::Stereo2Spatial::InterruptedGenerationRecoverySummary{
                .completedShellJobs = 2,
                .failedShellJobs = 1,
                .failedLibraryJobs = 3,
            };
        };
        context.ensureDefaultHrtfSelection =
            [this](
                std::wstring_view const currentSelectedHrtfPath,
                std::function<void(std::wstring_view)> const& persistSelection)
        {
            receivedSelectedHrtfPath = currentSelectedHrtfPath;
            if (persistSelection)
            {
                persistSelection(L"C:\\hrtfs\\included");
            }

            return ::Stereo2Spatial::ShellDefaultHrtfSelectionResult{
                .changed = true,
                .selectedHrtfPath = L"C:\\hrtfs\\included",
            };
        };
        context.persistSelectedHrtfPath =
            [this](std::wstring_view const selectedHrtfPath)
        {
            persistedSelectedHrtfPath = selectedHrtfPath;
        };
        context.applySelectedHrtfPath =
            [this](std::wstring selectedHrtfPath)
        {
            appliedSelectedHrtfPath = std::move(selectedHrtfPath);
        };
        context.raiseGenerationPropertyChanges =
            [this]()
        {
            ++generationPropertyRaiseCount;
        };
        context.raiseLibraryPropertyChanges =
            [this]()
        {
            ++libraryPropertyRaiseCount;
        };
        context.refreshNativeModelResidencyState =
            [this]()
        {
            ++refreshNativeModelResidencyStateCount;
        };
        context.queueRefresh =
            [this](hstring const& summary)
        {
            queuedRefreshSummary = summary.c_str();
        };
        context.reportUnexpectedAsyncFailure =
            [this](
                std::exception_ptr const& error,
                std::wstring_view const diagnosticsEventName,
                std::wstring_view const diagnosticsMessage,
                std::wstring_view const userSummary)
        {
            Assert::IsTrue(error != nullptr);
            unexpectedDiagnosticsEventName = diagnosticsEventName;
            unexpectedDiagnosticsMessage = diagnosticsMessage;
            unexpectedUserSummary = userSummary;
            ++unexpectedFailureCount;
        };
        return context;
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellStartupCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteScheduleDeferredStartupCommandSchedulesStartupOnce)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteEnsureStartupQueuePumpCommandTriggersPumpOnce)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDeferredStartupCommandAppliesRecoveredStateAndQueuesRefresh)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDeferredStartupCommandSurfacesHandledRecoveryFailuresThroughRefreshSummary)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDeferredStartupCommandReportsUnexpectedUiFailures)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDeferredStartupCommandSurfacesInterruptedWorkloadSummaryThroughRefresh)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteDeferredStartupCommandCleansAbandonedManagedAssetStagingRoots)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(ExecuteScheduleDeferredStartupCommandSchedulesStartupOnce){
                                                                                                ::Stereo2Spatial::ShellStartupCoordinator coordinator;
std::vector<std::pair<std::wstring, std::wstring>> checkpoints;
int deferredStartupLaunchCount = 0;

::Stereo2Spatial::ShellDeferredStartupScheduleContext context{
    .startupCoordinator = coordinator,
    .dispatcher = nullptr,
    .logStartupCheckpoint =
        [&checkpoints](std::wstring_view const checkpoint, std::wstring_view const details)
    {
        checkpoints.emplace_back(checkpoint, details);
    },
    .executeDeferredStartupAsync =
        [&deferredStartupLaunchCount]()
    {
        ++deferredStartupLaunchCount;
    },
};

::Stereo2Spatial::ExecuteScheduleDeferredStartupCommand(context);
::Stereo2Spatial::ExecuteScheduleDeferredStartupCommand(context);

Assert::AreEqual(1, deferredStartupLaunchCount);
Assert::AreEqual(size_t{1}, checkpoints.size());
Assert::AreEqual(L"deferred_startup_scheduled", checkpoints[0].first.c_str());
Assert::AreEqual(L"", checkpoints[0].second.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ExecuteEnsureStartupQueuePumpCommandTriggersPumpOnce)
{
    ::Stereo2Spatial::ShellStartupCoordinator coordinator;
    int queuePumpCount = 0;

    ::Stereo2Spatial::ShellStartupQueuePumpContext context{
        .startupCoordinator = coordinator,
        .pumpLibraryGenerationQueueAsync =
            [&queuePumpCount]()
        {
            ++queuePumpCount;
        },
    };

    ::Stereo2Spatial::ExecuteEnsureStartupQueuePumpCommand(context);
    ::Stereo2Spatial::ExecuteEnsureStartupQueuePumpCommand(context);

    Assert::AreEqual(1, queuePumpCount);
}

TEST_METHOD(ExecuteDeferredStartupCommandAppliesRecoveredStateAndQueuesRefresh)
{
    DeferredStartupHarness harness;
    auto context = harness.BuildContext();

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDeferredStartupCommandAsync(context);
        });

    Assert::AreEqual(L"C:\\state", harness.recoveredStateRoot.c_str());
    Assert::AreEqual(L"", harness.receivedSelectedHrtfPath.c_str());
    Assert::AreEqual(L"C:\\hrtfs\\included", harness.persistedSelectedHrtfPath.c_str());
    Assert::AreEqual(L"C:\\hrtfs\\included", harness.appliedSelectedHrtfPath.c_str());
    Assert::AreEqual(1, harness.generationPropertyRaiseCount);
    Assert::AreEqual(1, harness.libraryPropertyRaiseCount);
    Assert::AreEqual(1, harness.refreshNativeModelResidencyStateCount);
    Assert::AreEqual(L"", harness.queuedRefreshSummary.c_str());
    Assert::AreEqual(0, harness.unexpectedFailureCount);
    Assert::IsTrue(harness.checkpoints.size() >= 2);
    Assert::AreEqual(L"deferred_startup_started", harness.checkpoints.front().first.c_str());
    Assert::AreEqual(
        L"selected_hrtf_present=false",
        harness.checkpoints.front().second.c_str());
    auto const completedDetails =
        FindCheckpointDetails(harness.checkpoints, L"deferred_startup_completed");
    Assert::IsNotNull(completedDetails);
    Assert::IsTrue(
        completedDetails->find(L"recovered_completed_shell_jobs=2") != std::wstring::npos);
    Assert::IsTrue(
        completedDetails->find(L"recovered_failed_shell_jobs=1") != std::wstring::npos);
    Assert::IsTrue(
        completedDetails->find(L"recovered_failed_library_jobs=3") != std::wstring::npos);
}

TEST_METHOD(ExecuteDeferredStartupCommandSurfacesHandledRecoveryFailuresThroughRefreshSummary)
{
    DeferredStartupHarness harness;
    auto context = harness.BuildContext();
    context.recoverInterruptedGenerationState =
        [](std::wstring_view) -> ::Stereo2Spatial::InterruptedGenerationRecoverySummary
    {
        throw std::runtime_error("recovery failed");
    };
    context.ensureDefaultHrtfSelection =
        [](std::wstring_view, std::function<void(std::wstring_view)> const&)
    {
        return ::Stereo2Spatial::ShellDefaultHrtfSelectionResult{};
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDeferredStartupCommandAsync(context);
        });

    Assert::AreEqual(
        L"Recovered app state incompletely after the previous session ended unexpectedly.",
        harness.queuedRefreshSummary.c_str());
    Assert::AreEqual(0, harness.unexpectedFailureCount);
    Assert::AreEqual(L"", harness.appliedSelectedHrtfPath.c_str());
    Assert::AreEqual(0, harness.generationPropertyRaiseCount);
    Assert::AreEqual(0, harness.libraryPropertyRaiseCount);
}

TEST_METHOD(ExecuteDeferredStartupCommandReportsUnexpectedUiFailures)
{
    DeferredStartupHarness harness;
    auto context = harness.BuildContext();
    context.refreshNativeModelResidencyState =
        []()
    {
        throw std::runtime_error("ui mutation failed");
    };

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDeferredStartupCommandAsync(context);
        });

    Assert::AreEqual(1, harness.unexpectedFailureCount);
    Assert::AreEqual(L"shell.deferred_startup", harness.unexpectedDiagnosticsEventName.c_str());
    Assert::AreEqual(
        L"Deferred shell startup work failed unexpectedly.",
        harness.unexpectedDiagnosticsMessage.c_str());
    Assert::AreEqual(
        L"App startup recovered incompletely.",
        harness.unexpectedUserSummary.c_str());
}

TEST_METHOD(ExecuteDeferredStartupCommandSurfacesInterruptedWorkloadSummaryThroughRefresh)
{
    TemporaryDirectory temp(L"shell_startup_interrupted_workload");
    DeferredStartupHarness harness;
    harness.stateRootPath = temp.Path().native();
    auto context = harness.BuildContext();

    ::Stereo2Spatial::RecordActiveWorkloadBreadcrumb(
        harness.stateRootPath,
        {
            .workloadId = L"generation",
            .kind = L"generation",
            .driver = L"native",
            .title = L"Atlas",
            .path = L"C:\\library\\atlas.wav",
        });
    ::Stereo2Spatial::RecordActiveWorkloadBreadcrumb(
        harness.stateRootPath,
        {
            .workloadId = L"playback",
            .kind = L"playback",
            .driver = L"windows_media",
            .title = L"Atlas.wav",
            .path = L"C:\\library\\atlas.wav",
        });

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDeferredStartupCommandAsync(context);
        });

    Assert::IsTrue(
        harness.queuedRefreshSummary.find(L"generation and playback were active") != std::wstring::npos);
    auto const completedDetails =
        FindCheckpointDetails(harness.checkpoints, L"deferred_startup_completed");
    Assert::IsNotNull(completedDetails);
    Assert::IsTrue(
        completedDetails->find(L"interrupted_generation_workloads=1") != std::wstring::npos);
    Assert::IsTrue(
        completedDetails->find(L"interrupted_playback_workloads=1") != std::wstring::npos);
    Assert::IsTrue(
        ::Stereo2Spatial::ConsumeInterruptedWorkloadBreadcrumbs(harness.stateRootPath).empty());
}

TEST_METHOD(ExecuteDeferredStartupCommandCleansAbandonedManagedAssetStagingRoots)
{
    TemporaryDirectory temp(L"shell_startup_asset_cleanup");
    DeferredStartupHarness harness;
    harness.stateRootPath = (temp.Path() / L"State").native();
    harness.managedModelsPath = (temp.Path() / L"Models").native();
    harness.hrtfAssetsPath = (temp.Path() / L"HrtfAssets").native();
    auto const staleDownloadRoot = fs::path(harness.managedModelsPath) / L"recommended.download";
    auto const staleStagingRoot = fs::path(harness.hrtfAssetsPath) / L"CustomHrtf.staging";
    auto const keepModelRoot = fs::path(harness.managedModelsPath) / L"recommended";
    auto const keepHrtfRoot = fs::path(harness.hrtfAssetsPath) / L"CustomHrtf";
    fs::create_directories(staleDownloadRoot / L"nested");
    fs::create_directories(staleStagingRoot / L"nested");
    fs::create_directories(keepModelRoot);
    fs::create_directories(keepHrtfRoot);
    EnsureFile(staleDownloadRoot / L"nested" / L"partial.bin", "partial");
    EnsureFile(staleStagingRoot / L"nested" / L"metadata.json", "{}");

    auto context = harness.BuildContext();

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteDeferredStartupCommandAsync(context);
        });

    Assert::IsFalse(fs::exists(staleDownloadRoot));
    Assert::IsFalse(fs::exists(staleStagingRoot));
    Assert::IsTrue(fs::exists(keepModelRoot));
    Assert::IsTrue(fs::exists(keepHrtfRoot));
    auto const assetCleanupDetails =
        FindCheckpointDetails(harness.checkpoints, L"deferred_startup_asset_cleanup_completed");
    Assert::IsNotNull(assetCleanupDetails);
    Assert::IsTrue(
        assetCleanupDetails->find(L"removed_download_staging_roots=1") != std::wstring::npos);
    Assert::IsTrue(
        assetCleanupDetails->find(L"removed_managed_asset_staging_roots=1") != std::wstring::npos);
}
}
;
}
