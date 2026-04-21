#include "TestSupport.h"

#include "App/Recovery/InterruptedWorkloadRecovery.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(InterruptedWorkloadRecoveryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ScopedActiveWorkloadBreadcrumbClearsOnScopeExit)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ConsumeInterruptedWorkloadBreadcrumbsReturnsRecordedEntriesAndClearsState)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ClearAllActiveWorkloadBreadcrumbsRemovesPersistedState)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(ScopedActiveWorkloadBreadcrumbClearsOnScopeExit){
                                                TemporaryDirectory temp(L"interrupted_workload_scope");
auto const stateRoot = temp.Path().native();

{
    ::Stereo2Spatial::ScopedActiveWorkloadBreadcrumb breadcrumb(
        stateRoot,
        {
            .workloadId = L"generation",
            .kind = L"generation",
            .driver = L"native",
            .title = L"Atlas",
            .path = L"C:\\library\\atlas.wav",
        });

    auto const summary =
        ::Stereo2Spatial::ConsumeInterruptedWorkloadBreadcrumbs(stateRoot);
    Assert::AreEqual(1, summary.generationCount);
    Assert::AreEqual(0, summary.playbackCount);
    Assert::AreEqual(size_t{1}, summary.breadcrumbs.size());

    ::Stereo2Spatial::RecordActiveWorkloadBreadcrumb(
        stateRoot,
        {
            .workloadId = L"generation",
            .kind = L"generation",
            .driver = L"native",
            .title = L"Atlas",
            .path = L"C:\\library\\atlas.wav",
        });
}

auto const summary =
    ::Stereo2Spatial::ConsumeInterruptedWorkloadBreadcrumbs(stateRoot);
Assert::IsTrue(summary.empty());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ConsumeInterruptedWorkloadBreadcrumbsReturnsRecordedEntriesAndClearsState)
{
    TemporaryDirectory temp(L"interrupted_workload_consume");
    auto const stateRoot = temp.Path().native();

    ::Stereo2Spatial::RecordActiveWorkloadBreadcrumb(
        stateRoot,
        {
            .workloadId = L"generation",
            .kind = L"generation",
            .driver = L"native",
            .title = L"Atlas",
            .path = L"C:\\library\\atlas.wav",
        });
    ::Stereo2Spatial::RecordActiveWorkloadBreadcrumb(
        stateRoot,
        {
            .workloadId = L"playback",
            .kind = L"playback",
            .driver = L"windows_media",
            .title = L"Atlas.wav",
            .path = L"C:\\library\\atlas.wav",
        });

    auto const summary =
        ::Stereo2Spatial::ConsumeInterruptedWorkloadBreadcrumbs(stateRoot);
    Assert::AreEqual(1, summary.generationCount);
    Assert::AreEqual(1, summary.playbackCount);
    Assert::AreEqual(size_t{2}, summary.breadcrumbs.size());
    Assert::IsTrue(
        ::Stereo2Spatial::BuildInterruptedWorkloadRecoveryUserSummary(summary).find(L"generation and playback were active") != std::wstring::npos);

    auto const secondSummary =
        ::Stereo2Spatial::ConsumeInterruptedWorkloadBreadcrumbs(stateRoot);
    Assert::IsTrue(secondSummary.empty());
}

TEST_METHOD(ClearAllActiveWorkloadBreadcrumbsRemovesPersistedState)
{
    TemporaryDirectory temp(L"interrupted_workload_clear");
    auto const stateRoot = temp.Path().native();

    ::Stereo2Spatial::RecordActiveWorkloadBreadcrumb(
        stateRoot,
        {
            .workloadId = L"playback",
            .kind = L"playback",
            .driver = L"native",
            .title = L"Atlas.wav",
            .path = L"C:\\library\\atlas.wav",
        });
    ::Stereo2Spatial::ClearAllActiveWorkloadBreadcrumbs(stateRoot);

    auto const summary =
        ::Stereo2Spatial::ConsumeInterruptedWorkloadBreadcrumbs(stateRoot);
    Assert::IsTrue(summary.empty());
}
}
;
}
