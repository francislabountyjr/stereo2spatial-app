#include "TestSupport.h"

#include "AppProcessLaunch.h"

#include <CppUnitTest.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(AppProcessLaunchTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ParseAppProcessLaunchOptionsDetectsGenerationWorkerMode)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ParseAppProcessLaunchOptionsIgnoresNormalShellLaunches)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ParseAppProcessLaunchOptionsDetectsPlaybackWorkerMode)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(ParseAppProcessLaunchOptionsDetectsGenerationWorkerMode){
                                                auto const commandLine =
                                                    L"\"E:\\Program Files\\Stereo2Spatial\\Stereo2Spatial.exe\" "
                                                    L"--generation-worker "
                                                    L"--generation-worker-cancel-event=\"Local\\Stereo2Spatial.Cancel.42\"";

auto const options = ParseAppProcessLaunchOptions(commandLine);

Assert::IsTrue(options.runGenerationWorker);
Assert::AreEqual(
    L"Local\\Stereo2Spatial.Cancel.42",
    options.generationWorkerCancelEventName.c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ParseAppProcessLaunchOptionsIgnoresNormalShellLaunches)
{
    auto const commandLine =
        L"\"E:\\Program Files\\Stereo2Spatial\\Stereo2Spatial.exe\" --state-root E:\\Temp\\state";

    auto const options = ParseAppProcessLaunchOptions(commandLine);

    Assert::IsFalse(options.runGenerationWorker);
    Assert::IsTrue(options.generationWorkerCancelEventName.empty());
    Assert::IsFalse(options.runPlaybackWorker);
}

TEST_METHOD(ParseAppProcessLaunchOptionsDetectsPlaybackWorkerMode)
{
    auto const commandLine =
        L"\"E:\\Program Files\\Stereo2Spatial\\Stereo2Spatial.exe\" "
        L"--playback-worker";

    auto const options = ParseAppProcessLaunchOptions(commandLine);

    Assert::IsFalse(options.runGenerationWorker);
    Assert::IsTrue(options.generationWorkerCancelEventName.empty());
    Assert::IsTrue(options.runPlaybackWorker);
}
}
;
}
