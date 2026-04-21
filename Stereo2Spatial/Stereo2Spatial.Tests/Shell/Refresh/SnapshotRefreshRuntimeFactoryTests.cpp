#include "Shell/Snapshot/SnapshotRefreshRuntimeFactory.h"

#include <CppUnitTest.h>

#include <string>
#include <utility>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct SnapshotRefreshRuntimeHarness
{
    ::Stereo2Spatial::ShellRefreshCoordinator refreshCoordinator;
    ::Stereo2Spatial::ShellStartupCoordinator startupCoordinator;
    ::Stereo2Spatial::ShellSnapshotState snapshotState;
    std::wstring stateRootPath = L"C:\\state";
    std::wstring managedModelsPath = L"C:\\managed-models";
    std::wstring hrtfAssetsPath = L"C:\\state\\hrtfs";
    std::wstring outputsPath = L"C:\\outputs";
    std::wstring logsPath = L"C:\\logs";
    std::wstring searchQuery = L"atlas";
    std::wstring selectedModelPath = L"C:\\managed-models\\atlas";
    ::Stereo2Spatial::ShellViewSection currentSection = ::Stereo2Spatial::ShellViewSection::Library;
    bool loadFullModelInventoryInSettings = false;
    bool autoDeleteSpatialArtifactEnabled = true;
    bool autoSkipBinauralArtifactEnabled = false;
    bool restartRefreshTimerResult = false;
    bool refreshSnapshotStarted = false;
    bool reprojectSnapshotStarted = false;
    bool lastPublishSnapshotStable = false;
    int publishSnapshotCallCount = 0;
    int ensureStartupQueuePumpCallCount = 0;
    std::wstring actionSummary;
    std::vector<std::pair<std::wstring, std::wstring>> startupCheckpoints;

    [[nodiscard]] ::Stereo2Spatial::ShellSnapshotRefreshRuntimeServices BuildServices()
    {
        return ::Stereo2Spatial::ShellSnapshotRefreshRuntimeServices{
            .refreshCoordinator = refreshCoordinator,
            .startupCoordinator = startupCoordinator,
            .snapshotState = snapshotState,
            .stateRootPath = &stateRootPath,
            .managedModelsPath = &managedModelsPath,
            .hrtfAssetsPath = &hrtfAssetsPath,
            .outputsPath = &outputsPath,
            .logsPath = &logsPath,
            .initialLibraryTrackCount = 120,
            .initialHistoryJobCount = 80,
            .currentSection =
                [this]()
            {
                return currentSection;
            },
            .selectedModelPath =
                [this]()
            {
                return selectedModelPath;
            },
            .searchQuery =
                [this]()
            {
                return searchQuery;
            },
            .loadFullModelInventoryInSettings =
                [this]()
            {
                return loadFullModelInventoryInSettings;
            },
            .currentProjectionOptions =
                [this]()
            {
                ::Stereo2Spatial::ShellViewProjectionOptions options;
                options.searchQuery = searchQuery;
                options.autoDeleteSpatialArtifactEnabled = autoDeleteSpatialArtifactEnabled;
                options.autoSkipBinauralArtifactEnabled = autoSkipBinauralArtifactEnabled;
                return options;
            },
            .logStartupCheckpoint =
                [this](std::wstring_view const checkpoint, std::wstring_view const details)
            {
                startupCheckpoints.emplace_back(checkpoint, details);
            },
            .refreshSnapshotAsync =
                [this]()
            {
                refreshSnapshotStarted = true;
            },
            .reprojectSnapshotAsync =
                [this]()
            {
                reprojectSnapshotStarted = true;
            },
            .restartRefreshTimer =
                [this]()
            {
                return restartRefreshTimerResult;
            },
            .publishSnapshot =
                [this](bool const raiseStablePropertyChanges)
            {
                ++publishSnapshotCallCount;
                lastPublishSnapshotStable = raiseStablePropertyChanges;
            },
            .ensureStartupQueuePump =
                [this]()
            {
                ++ensureStartupQueuePumpCallCount;
            },
            .updateActionSummary =
                [this](winrt::hstring const& summary)
            {
                actionSummary = summary.c_str();
            },
            .reportUnexpectedAsyncFailure =
                [](std::exception_ptr const&, std::wstring_view, std::wstring_view, std::wstring_view) {},
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSnapshotRefreshRuntimeFactoryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellSnapshotRefreshCommandContextBuildsRefreshRequestFromLiveShellState)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellSnapshotRefreshCommandContextAppliesLoadedSnapshotAndUpdatesDerivedPaths)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellRefreshInteractionContextSchedulesProjectionUsingSnapshotState)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(BuildShellSnapshotRefreshCommandContextBuildsRefreshRequestFromLiveShellState){
                                                SnapshotRefreshRuntimeHarness harness;
harness.currentSection = ::Stereo2Spatial::ShellViewSection::Settings;
harness.loadFullModelInventoryInSettings = true;
harness.autoDeleteSpatialArtifactEnabled = true;
harness.autoSkipBinauralArtifactEnabled = true;

auto const context = ::Stereo2Spatial::BuildShellSnapshotRefreshCommandContext(
    harness.BuildServices());
auto const request = context.buildRefreshRequest();

Assert::AreEqual(L"C:\\state", request.stateRootPath.c_str());
Assert::AreEqual(L"C:\\managed-models\\atlas", request.selectedModelPathHint.c_str());
Assert::AreEqual(L"atlas", request.loadOptions.searchQuery.c_str());
Assert::AreEqual(120u, request.loadOptions.initialLibraryTrackCount);
Assert::AreEqual(80u, request.loadOptions.initialHistoryJobCount);
Assert::IsTrue(request.loadOptions.autoDeleteSpatialArtifactEnabled);
Assert::IsTrue(request.loadOptions.autoSkipBinauralArtifactEnabled);
Assert::IsTrue(request.loadOptions.loadModelInventory);
Assert::AreEqual(L"atlas", request.projectionOptions.searchQuery.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildShellSnapshotRefreshCommandContextAppliesLoadedSnapshotAndUpdatesDerivedPaths)
{
    SnapshotRefreshRuntimeHarness harness;
    auto const context = ::Stereo2Spatial::BuildShellSnapshotRefreshCommandContext(
        harness.BuildServices());

    ::Stereo2Spatial::ShellSnapshotRefreshResult refreshResult;
    refreshResult.snapshot.stateRootPath = L"D:\\state";
    refreshResult.snapshot.managedModelsPath = L"D:\\state\\models";
    refreshResult.snapshot.outputsPath = L"D:\\outputs";
    refreshResult.snapshot.logsPath = L"D:\\logs";
    refreshResult.snapshot.libraryTrackTotalCount = 1;
    refreshResult.snapshot.historyJobTotalCount = 1;
    refreshResult.snapshot.libraryRoots.push_back(
        ::Stereo2Spatial::LibraryRootSnapshot{.title = L"Music"});
    refreshResult.snapshot.libraryTracks.push_back(
        ::Stereo2Spatial::LibraryTrackSnapshot{.trackId = 7, .title = L"Atlas"});
    refreshResult.snapshot.historyJobs.push_back(
        ::Stereo2Spatial::HistoryJobSnapshot{.jobId = 11, .title = L"Atlas"});
    refreshResult.projectedSnapshot.libraryTracks.push_back(
        ::Stereo2Spatial::LibraryTrackSnapshot{.trackId = 7, .title = L"Atlas"});

    context.applyLoadedSnapshot(std::move(refreshResult));

    Assert::IsTrue(harness.snapshotState.HasLoadedSnapshot());
    Assert::AreEqual(L"D:\\state", harness.stateRootPath.c_str());
    Assert::AreEqual(L"D:\\state\\models", harness.managedModelsPath.c_str());
    Assert::AreEqual(L"D:\\state\\hrtfs", harness.hrtfAssetsPath.c_str());
    Assert::AreEqual(L"D:\\outputs", harness.outputsPath.c_str());
    Assert::AreEqual(L"D:\\logs", harness.logsPath.c_str());
    Assert::AreEqual(
        L"D:\\state",
        harness.snapshotState.LatestSnapshot().stateRootPath.c_str());
    Assert::AreEqual(
        size_t{1},
        harness.snapshotState.ProjectedSnapshot().libraryTracks.size());
}

TEST_METHOD(BuildShellRefreshInteractionContextSchedulesProjectionUsingSnapshotState)
{
    SnapshotRefreshRuntimeHarness harness;
    harness.snapshotState.HasLoadedSnapshot() = true;

    auto const context = ::Stereo2Spatial::BuildShellRefreshInteractionContext(
        harness.BuildServices());
    ::Stereo2Spatial::ExecuteQueueProjectionRefreshInteraction(context);

    Assert::IsFalse(harness.refreshSnapshotStarted);
    Assert::IsTrue(harness.reprojectSnapshotStarted);
    Assert::IsTrue(harness.refreshCoordinator.IsInFlight());
}
}
;
}
