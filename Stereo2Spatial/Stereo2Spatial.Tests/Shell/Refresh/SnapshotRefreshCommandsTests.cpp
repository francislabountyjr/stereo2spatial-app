#include "Shell/Snapshot/SnapshotRefreshCommands.h"

#include <CppUnitTest.h>

#include <exception>
#include <thread>
#include <winrt/Windows.Foundation.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace winrt;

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

::Stereo2Spatial::ShellSnapshotRefreshSchedulerContext BuildSchedulerContext(
    ::Stereo2Spatial::ShellRefreshCoordinator& coordinator)
{
    return ::Stereo2Spatial::ShellSnapshotRefreshSchedulerContext{
        .refreshCoordinator = coordinator,
        .hasLoadedSnapshot =
            []()
        {
            return false;
        },
        .scheduleQueuedRefresh =
            []() {},
        .refreshSnapshotAsync =
            []() {},
        .reprojectSnapshotAsync =
            []() {},
    };
}

::Stereo2Spatial::ShellSnapshotRefreshCommandContext BuildCommandContext(
    ::Stereo2Spatial::ShellRefreshCoordinator& coordinator)
{
    ::Stereo2Spatial::ShellSnapshotRefreshCommandContext context{
        .refreshCoordinator = coordinator,
    };
    context.buildRefreshRequest =
        []()
    {
        ::Stereo2Spatial::ShellSnapshotRefreshRequest request;
        request.stateRootPath = L"C:\\state";
        request.selectedModelPathHint = L"C:\\models\\bundle";
        request.loadOptions.searchQuery = L"atlas";
        return request;
    };
    context.beforeRefreshLoad =
        [](::Stereo2Spatial::ShellSnapshotRefreshRequest const&) {};
    context.afterSnapshotPublished =
        []() {};
    context.loadSnapshot =
        [](auto const&)
    {
        return ::Stereo2Spatial::ShellSnapshotRefreshResult{};
    };
    context.latestSnapshot =
        []()
    {
        return ::Stereo2Spatial::ShellDataSnapshot{};
    };
    context.currentProjectionOptions =
        []()
    {
        return ::Stereo2Spatial::ShellViewProjectionOptions{};
    };
    context.snapshotVersion =
        []()
    {
        return 1ULL;
    };
    context.reprojectSnapshot =
        [](auto const&, auto const&)
    {
        return ::Stereo2Spatial::ShellViewProjectedSnapshot{};
    };
    context.applyLoadedSnapshot =
        [](::Stereo2Spatial::ShellSnapshotRefreshResult&&) {};
    context.applyProjectedSnapshot =
        [](::Stereo2Spatial::ShellViewProjectedSnapshot&&) {};
    context.publishSnapshot =
        [](bool) {};
    context.ensureStartupQueuePump =
        []() {};
    context.scheduleQueuedRefresh =
        []() {};
    context.updateActionSummary =
        [](hstring const&) {};
    context.reportUnexpectedAsyncFailure =
        [](std::exception_ptr const&, std::wstring_view, std::wstring_view, std::wstring_view) {};
    return context;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSnapshotRefreshCommandsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(QueueShellRefreshWorkSchedulesQueuedRefreshWhenIdle)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(StartQueuedShellRefreshDispatchesCoordinatorOperation)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteRefreshSnapshotCommandAppliesAndPublishesLoadedSnapshot)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteRefreshSnapshotCommandReportsLoadFailures)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteRefreshSnapshotCommandSurfacesStartupHealthWarnings)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()
                                                                    BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteReprojectSnapshotCommandAppliesProjectedSnapshot)
                                                                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                            END_TEST_METHOD_ATTRIBUTE()
                                                                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecuteReprojectSnapshotCommandRequeuesStaleProjection)
                                                                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                                        END_TEST_METHOD_ATTRIBUTE()

                                                                                            TEST_METHOD(QueueShellRefreshWorkSchedulesQueuedRefreshWhenIdle){
                                                                                                ::Stereo2Spatial::ShellRefreshCoordinator coordinator;
bool scheduled = false;

auto context = BuildSchedulerContext(coordinator);
context.scheduleQueuedRefresh =
    [&scheduled]()
{
    scheduled = true;
};

::Stereo2Spatial::QueueShellRefreshWork(context, false);

Assert::IsTrue(scheduled);
Assert::IsTrue(coordinator.HasPendingReload());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(StartQueuedShellRefreshDispatchesCoordinatorOperation)
{
    ::Stereo2Spatial::ShellRefreshCoordinator coordinator;
    bool reloadStarted = false;
    bool reprojectStarted = false;

    auto context = BuildSchedulerContext(coordinator);
    context.hasLoadedSnapshot =
        []()
    {
        return true;
    };
    context.refreshSnapshotAsync =
        [&reloadStarted]()
    {
        reloadStarted = true;
    };
    context.reprojectSnapshotAsync =
        [&reprojectStarted]()
    {
        reprojectStarted = true;
    };

    coordinator.QueueProjection(true);
    ::Stereo2Spatial::StartQueuedShellRefresh(context);

    Assert::IsFalse(reloadStarted);
    Assert::IsTrue(reprojectStarted);
    Assert::IsTrue(coordinator.IsInFlight());
}

TEST_METHOD(ExecuteRefreshSnapshotCommandAppliesAndPublishesLoadedSnapshot)
{
    ::Stereo2Spatial::ShellRefreshCoordinator coordinator;
    bool beforeCalled = false;
    bool applyCalled = false;
    bool publishStable = false;
    bool afterCalled = false;
    bool queuePumpEnsured = false;

    auto context = BuildCommandContext(coordinator);
    context.beforeRefreshLoad =
        [&beforeCalled](auto const& request)
    {
        beforeCalled = !request.stateRootPath.empty();
    };
    context.loadSnapshot =
        [](auto const&)
    {
        return ::Stereo2Spatial::ShellSnapshotRefreshResult{
            .snapshot =
                ::Stereo2Spatial::ShellDataSnapshot{
                    .stateRootPath = L"C:\\state",
                },
        };
    };
    context.applyLoadedSnapshot =
        [&applyCalled](auto&& refreshResult)
    {
        applyCalled = refreshResult.snapshot.stateRootPath == L"C:\\state";
    };
    context.publishSnapshot =
        [&publishStable](bool const raiseStablePropertyChanges)
    {
        publishStable = raiseStablePropertyChanges;
    };
    context.afterSnapshotPublished =
        [&afterCalled]()
    {
        afterCalled = true;
    };
    context.ensureStartupQueuePump =
        [&queuePumpEnsured]()
    {
        queuePumpEnsured = true;
    };

    coordinator.QueueReload();
    auto const operation = coordinator.BeginNext(false);
    Assert::AreEqual(
        static_cast<int>(::Stereo2Spatial::ShellRefreshOperationKind::Reload),
        static_cast<int>(operation.kind));

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteRefreshSnapshotCommandAsync(context);
        });

    Assert::IsTrue(beforeCalled);
    Assert::IsTrue(applyCalled);
    Assert::IsTrue(publishStable);
    Assert::IsTrue(afterCalled);
    Assert::IsTrue(queuePumpEnsured);
    Assert::IsFalse(coordinator.IsInFlight());
}

TEST_METHOD(ExecuteRefreshSnapshotCommandReportsLoadFailures)
{
    ::Stereo2Spatial::ShellRefreshCoordinator coordinator;
    std::wstring actionSummary;
    bool publishCalled = false;

    auto context = BuildCommandContext(coordinator);
    context.loadSnapshot =
        [](auto const&) -> ::Stereo2Spatial::ShellSnapshotRefreshResult
    {
        throw std::runtime_error("database busy");
    };
    context.updateActionSummary =
        [&actionSummary](hstring const& summary)
    {
        actionSummary = summary.c_str();
    };
    context.publishSnapshot =
        [&publishCalled](bool)
    {
        publishCalled = true;
    };

    coordinator.QueueReload();
    [[maybe_unused]] auto const operation = coordinator.BeginNext(false);

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteRefreshSnapshotCommandAsync(context);
        });

    Assert::AreEqual(
        L"Couldn't refresh the library and app data: database busy",
        actionSummary.c_str());
    Assert::IsFalse(publishCalled);
    Assert::IsFalse(coordinator.IsInFlight());
}

TEST_METHOD(ExecuteRefreshSnapshotCommandSurfacesStartupHealthWarnings)
{
    ::Stereo2Spatial::ShellRefreshCoordinator coordinator;
    bool applyCalled = false;
    bool publishCalled = false;
    std::wstring actionSummary;

    auto context = BuildCommandContext(coordinator);
    context.loadSnapshot =
        [](auto const&)
    {
        return ::Stereo2Spatial::ShellSnapshotRefreshResult{
            .snapshot =
                ::Stereo2Spatial::ShellDataSnapshot{
                    .stateRootPath = L"C:\\state",
                    .healthWarningSummary =
                        L"Startup is degraded: Stereo2Spatial couldn't prepare 1 required state folder(s).",
                },
        };
    };
    context.applyLoadedSnapshot =
        [&applyCalled](auto&& refreshResult)
    {
        applyCalled = refreshResult.snapshot.stateRootPath == L"C:\\state";
    };
    context.publishSnapshot =
        [&publishCalled](bool const raiseStablePropertyChanges)
    {
        publishCalled = raiseStablePropertyChanges;
    };
    context.updateActionSummary =
        [&actionSummary](hstring const& summary)
    {
        actionSummary = summary.c_str();
    };

    coordinator.QueueReload();
    [[maybe_unused]] auto const operation = coordinator.BeginNext(false);

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteRefreshSnapshotCommandAsync(context);
        });

    Assert::IsTrue(applyCalled);
    Assert::IsTrue(publishCalled);
    Assert::AreEqual(
        L"Startup is degraded: Stereo2Spatial couldn't prepare 1 required state folder(s).",
        actionSummary.c_str());
    Assert::IsFalse(coordinator.IsInFlight());
}

TEST_METHOD(ExecuteReprojectSnapshotCommandAppliesProjectedSnapshot)
{
    ::Stereo2Spatial::ShellRefreshCoordinator coordinator;
    bool projectedApplied = false;
    bool projectionPublished = false;

    auto context = BuildCommandContext(coordinator);
    context.latestSnapshot =
        []()
    {
        return ::Stereo2Spatial::ShellDataSnapshot{
            .stateRootPath = L"C:\\state",
        };
    };
    context.currentProjectionOptions =
        []()
    {
        ::Stereo2Spatial::ShellViewProjectionOptions options;
        options.searchQuery = L"atlas";
        return options;
    };
    context.reprojectSnapshot =
        [](auto const& snapshot, auto const& options)
    {
        ::Stereo2Spatial::ShellViewProjectedSnapshot projectedSnapshot;
        if (snapshot.stateRootPath == L"C:\\state")
        {
            projectedSnapshot.libraryTracks.push_back(
                ::Stereo2Spatial::LibraryTrackSnapshot{
                    .trackId = 7,
                    .title = options.searchQuery,
                });
        }
        return projectedSnapshot;
    };
    context.applyProjectedSnapshot =
        [&projectedApplied](auto&& projectedSnapshot)
    {
        projectedApplied =
            projectedSnapshot.libraryTracks.size() == 1 &&
            projectedSnapshot.libraryTracks[0].title == L"atlas";
    };
    context.publishSnapshot =
        [&projectionPublished](bool const raiseStablePropertyChanges)
    {
        projectionPublished = !raiseStablePropertyChanges;
    };

    coordinator.QueueProjection(true);
    [[maybe_unused]] auto const operation = coordinator.BeginNext(true);

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteReprojectSnapshotCommandAsync(context);
        });

    Assert::IsTrue(projectedApplied);
    Assert::IsTrue(projectionPublished);
    Assert::IsFalse(coordinator.IsInFlight());
}

TEST_METHOD(ExecuteReprojectSnapshotCommandRequeuesStaleProjection)
{
    ::Stereo2Spatial::ShellRefreshCoordinator coordinator;
    bool projectedApplied = false;
    bool scheduled = false;

    auto context = BuildCommandContext(coordinator);
    context.snapshotVersion =
        []()
    {
        static uint64_t version = 1;
        return version++;
    };
    context.applyProjectedSnapshot =
        [&projectedApplied](auto&&)
    {
        projectedApplied = true;
    };
    context.scheduleQueuedRefresh =
        [&scheduled]()
    {
        scheduled = true;
    };

    coordinator.QueueProjection(true);
    [[maybe_unused]] auto const operation = coordinator.BeginNext(true);

    RunAsyncAction(
        [&]()
        {
            return ::Stereo2Spatial::ExecuteReprojectSnapshotCommandAsync(context);
        });

    Assert::IsFalse(projectedApplied);
    Assert::IsTrue(scheduled);
    Assert::IsTrue(coordinator.HasPendingProjection());
}
}
;
}
