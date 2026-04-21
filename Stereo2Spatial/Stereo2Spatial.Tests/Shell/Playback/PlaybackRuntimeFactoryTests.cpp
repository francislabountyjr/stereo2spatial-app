#include "TestSupport.h"

#include "App/Recovery/InterruptedWorkloadRecovery.h"
#include "Shell/Playback/PlaybackRuntimeFactory.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellPlaybackRuntimeFactoryTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellPlaybackRuntimeRecordsAndClearsPlaybackBreadcrumbs)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(BuildShellPlaybackRuntimeForwardsServiceCallbacks)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(BuildShellPlaybackRuntimeRecordsAndClearsPlaybackBreadcrumbs){
                                    TemporaryDirectory temp(L"playback_runtime_factory");
auto const runtime = ::Stereo2Spatial::BuildShellPlaybackRuntime(
    temp.Path().native(),
    {});

::Stereo2Spatial::NativePlaybackRequest request;
request.comparisonSourceAudioPath = LR"(C:\library\atlas-source.wav)";
request.comparisonBinauralAudioPath = LR"(C:\library\atlas-binaural.wav)";

runtime.recordActivePlayback(
    ::Stereo2Spatial::ShellPlaybackDriver::WindowsMedia,
    request);

auto const recorded =
    ::Stereo2Spatial::ConsumeInterruptedWorkloadBreadcrumbs(temp.Path().native());
Assert::AreEqual(0, recorded.generationCount);
Assert::AreEqual(1, recorded.playbackCount);
Assert::AreEqual(size_t{1}, recorded.breadcrumbs.size());
Assert::AreEqual(L"windows_media", recorded.breadcrumbs.front().driver.c_str());
Assert::AreEqual(L"atlas-binaural.wav", recorded.breadcrumbs.front().title.c_str());

runtime.recordActivePlayback(
    ::Stereo2Spatial::ShellPlaybackDriver::Native,
    {.audioPath = LR"(C:\library\atlas.wav)"});
runtime.clearActivePlayback(::Stereo2Spatial::ShellPlaybackDriver::Native);

auto const cleared =
    ::Stereo2Spatial::ConsumeInterruptedWorkloadBreadcrumbs(temp.Path().native());
Assert::IsTrue(cleared.empty());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(BuildShellPlaybackRuntimeForwardsServiceCallbacks)
{
    int nativePlayCount = 0;
    int managedStopCount = 0;
    double nativeSeekSeconds = -1.0;
    int swapCount = 0;

    auto const runtime = ::Stereo2Spatial::BuildShellPlaybackRuntime(
        L"",
        {
            .playNative =
                [&](auto const&, auto const&, auto const&)
            {
                ++nativePlayCount;
            },
            .stopManaged =
                [&]()
            {
                ++managedStopCount;
            },
            .seekNative =
                [&](double const positionSeconds)
            {
                nativeSeekSeconds = positionSeconds;
            },
            .nativeComparisonPlaybackActive =
                []()
            {
                return true;
            },
            .swapNativeComparisonSides =
                [&]()
            {
                ++swapCount;
            },
        });

    runtime.playNative({}, {}, {});
    runtime.stopManaged();
    runtime.seekNative(4.25);
    Assert::IsTrue(runtime.nativeComparisonPlaybackActive());
    runtime.swapNativeComparisonSides();

    Assert::AreEqual(1, nativePlayCount);
    Assert::AreEqual(1, managedStopCount);
    Assert::AreEqual(4.25, nativeSeekSeconds, 0.001);
    Assert::AreEqual(1, swapCount);
}
}
;
}
