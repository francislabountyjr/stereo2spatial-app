#include "TestSupport.h"

#include "Shell/Library/LibraryMaintenance.h"
#include "LibraryStateDatabase.h"

#include <CppUnitTest.h>

#include <filesystem>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;
}

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellLibraryMaintenanceTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ImportLibraryRootValidatesDirectoriesAndReportsScanFailures)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(RescanIndexedLibraryReportsUpdatedFailureCounts)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ExecutionWrappersSurfaceMaintenanceResults)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ExecutionWrappersSurfaceMaintenanceCancellation)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()
                                                        BEGIN_TEST_METHOD_ATTRIBUTE(LibraryRootRemovalExecutionSurfacesResults)
                                                            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                                END_TEST_METHOD_ATTRIBUTE()

                                                                    TEST_METHOD(ImportLibraryRootValidatesDirectoriesAndReportsScanFailures){
                                                                        TemporaryDirectory temp(L"shell_library_maintenance_import");
auto const stateRoot = temp.Path() / L"state";
auto const musicRoot = temp.Path() / L"music";
auto const cleanRoot = temp.Path() / L"clean";
auto const albumRoot = musicRoot / L"Album";
fs::create_directories(stateRoot);
EnsureStereoPcm16WaveFile(albumRoot / L"Healthy Track.wav");
EnsureFile(albumRoot / L"Broken Track.wav", "probe-fail");
EnsureStereoPcm16WaveFile(cleanRoot / L"Album" / L"Clean Track.wav");

auto const imported = ::Stereo2Spatial::ImportLibraryRoot(
    stateRoot.wstring(),
    musicRoot);

Assert::AreEqual(L"music", imported.displayName.c_str());
Assert::AreEqual(static_cast<size_t>(1), imported.scanFailureCount);
Assert::AreEqual(
    L"Added library root: music. 1 source file(s) need repair before they can be indexed.",
    ::Stereo2Spatial::BuildLibraryImportSummary(
        imported.displayName,
        imported.scanFailureCount)
        .c_str());

auto threw = false;
try
{
    (void)::Stereo2Spatial::ImportLibraryRoot(
        stateRoot.wstring(),
        temp.Path() / L"missing");
}
catch (std::exception const&)
{
    threw = true;
}

Assert::IsTrue(threw, L"Missing library roots should be rejected before indexing.");

auto const cleanImported = ::Stereo2Spatial::ImportLibraryRoot(
    stateRoot.wstring(),
    cleanRoot);
Assert::AreEqual(static_cast<size_t>(0), cleanImported.scanFailureCount);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(RescanIndexedLibraryReportsUpdatedFailureCounts)
{
    TemporaryDirectory temp(L"shell_library_maintenance_rescan");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const albumRoot = musicRoot / L"Album";
    auto const trackPath = albumRoot / L"Healthy Track.wav";
    fs::create_directories(stateRoot);
    EnsureStereoPcm16WaveFile(trackPath);

    (void)::Stereo2Spatial::ImportLibraryRoot(stateRoot.wstring(), musicRoot);

    EnsureFile(trackPath, "probe-fail");
    auto const rescan = ::Stereo2Spatial::RescanIndexedLibrary(stateRoot.wstring());
    Assert::AreEqual(static_cast<size_t>(1), rescan.scanFailureCount);
    Assert::AreEqual(
        L"Rescanned the library roots and refreshed track status. 1 source file(s) still need repair before they can be indexed.",
        ::Stereo2Spatial::BuildLibraryRescanSummary(rescan.scanFailureCount).c_str());
}

TEST_METHOD(ExecutionWrappersSurfaceMaintenanceResults)
{
    TemporaryDirectory temp(L"shell_library_maintenance_execution");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const albumRoot = musicRoot / L"Album";
    auto const trackPath = albumRoot / L"Healthy Track.wav";
    fs::create_directories(stateRoot);
    EnsureStereoPcm16WaveFile(trackPath);

    auto const imported = ::Stereo2Spatial::ExecuteLibraryRootImport(
        stateRoot.wstring(),
        musicRoot);
    Assert::IsTrue(imported.errorSummary.empty());
    Assert::AreEqual(L"music", imported.displayName.c_str());

    EnsureFile(trackPath, "probe-fail");
    auto const rescan = ::Stereo2Spatial::ExecuteLibraryRescan(stateRoot.wstring());
    Assert::IsTrue(rescan.errorSummary.empty());
    Assert::AreEqual(static_cast<size_t>(1), rescan.scanFailureCount);

    auto const failedImport = ::Stereo2Spatial::ExecuteLibraryRootImport(
        stateRoot.wstring(),
        temp.Path() / L"missing");
    Assert::IsTrue(failedImport.errorSummary.find(L"Failed to add library root:") == 0);
}

TEST_METHOD(ExecutionWrappersSurfaceMaintenanceCancellation)
{
    TemporaryDirectory temp(L"shell_library_maintenance_cancel");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const albumRoot = musicRoot / L"Album";
    auto const trackPath = albumRoot / L"Healthy Track.wav";
    fs::create_directories(stateRoot);
    EnsureStereoPcm16WaveFile(trackPath);

    auto const cancelledImport = ::Stereo2Spatial::ExecuteLibraryRootImport(
        stateRoot.wstring(),
        musicRoot,
        []() noexcept
        {
            return true;
        });
    Assert::AreEqual(L"Library import cancelled.", cancelledImport.errorSummary.c_str());
    Assert::IsTrue(
        ::Stereo2Spatial::LoadLibraryRoots(stateRoot.wstring()).empty(),
        L"Cancelled imports should not leave a tracked root behind.");

    auto const imported = ::Stereo2Spatial::ExecuteLibraryRootImport(
        stateRoot.wstring(),
        musicRoot);
    Assert::IsTrue(imported.errorSummary.empty());

    auto const cancelledRescan = ::Stereo2Spatial::ExecuteLibraryRescan(
        stateRoot.wstring(),
        []() noexcept
        {
            return true;
        });
    Assert::AreEqual(
        L"Library refresh cancelled. Completed updates were kept.",
        cancelledRescan.errorSummary.c_str());
}

TEST_METHOD(LibraryRootRemovalExecutionSurfacesResults)
{
    TemporaryDirectory temp(L"shell_library_maintenance_remove");
    auto const stateRoot = temp.Path() / L"state";
    auto const musicRoot = temp.Path() / L"music";
    auto const albumRoot = musicRoot / L"Album";
    auto const trackPath = albumRoot / L"Keep Me.wav";
    fs::create_directories(stateRoot);
    EnsureStereoPcm16WaveFile(trackPath);

    auto const imported = ::Stereo2Spatial::ExecuteLibraryRootImport(
        stateRoot.wstring(),
        musicRoot);
    Assert::IsTrue(imported.errorSummary.empty());

    auto const removed = ::Stereo2Spatial::ExecuteLibraryRootRemoval(
        stateRoot.wstring(),
        musicRoot.wstring());
    Assert::IsTrue(removed.errorSummary.empty());
    Assert::AreEqual(L"music", removed.displayName.c_str());
    Assert::AreEqual(static_cast<size_t>(1), removed.removedTrackCount);
    Assert::AreEqual(
        L"Stopped tracking library root: music. Removed 1 track(s) from the app. Files and activity history were left untouched.",
        ::Stereo2Spatial::BuildLibraryRootRemovalSummary(
            removed.displayName,
            removed.removedTrackCount,
            removed.removedQueueJobCount)
            .c_str());

    auto const failedRemoval = ::Stereo2Spatial::ExecuteLibraryRootRemoval(
        stateRoot.wstring(),
        musicRoot.wstring());
    Assert::IsTrue(failedRemoval.errorSummary.find(L"Failed to remove library root:") == 0);
}
}
;
}
