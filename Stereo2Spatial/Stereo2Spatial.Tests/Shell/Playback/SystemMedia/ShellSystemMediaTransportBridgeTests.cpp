#include "Shell/Playback/SystemMedia/ShellSystemMediaTransportBridge.h"

#include <CppUnitTest.h>

#include <string>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Stereo2Spatial::Tests
{
TEST_CLASS(ShellSystemMediaTransportBridgeTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(DispatchShellSystemMediaButtonCommandInvokesConfiguredHandlers)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(DispatchShellSystemMediaSeekRequestInvokesConfiguredHandler)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(DispatchShellSystemMediaButtonCommandInvokesConfiguredHandlers){
                                    std::vector<std::wstring> invocations;
::Stereo2Spatial::ShellSystemMediaTransportBridgeContext context{};
context.uiDispatcher =
    [](std::function<void()> work)
{
    work();
};
context.handlePauseCommand =
    [&invocations]()
{
    invocations.emplace_back(L"pause");
};
context.handlePlayCommand =
    [&invocations]()
{
    invocations.emplace_back(L"play");
};
context.handleStopCommand =
    [&invocations]()
{
    invocations.emplace_back(L"stop");
};
context.handleAdjacentTrackCommand =
    [&invocations](int const direction)
{
    invocations.emplace_back(direction < 0 ? L"previous" : L"next");
};

::Stereo2Spatial::DispatchShellSystemMediaButtonCommand(
    context,
    winrt::Windows::Media::SystemMediaTransportControlsButton::Pause);
::Stereo2Spatial::DispatchShellSystemMediaButtonCommand(
    context,
    winrt::Windows::Media::SystemMediaTransportControlsButton::Play);
::Stereo2Spatial::DispatchShellSystemMediaButtonCommand(
    context,
    winrt::Windows::Media::SystemMediaTransportControlsButton::Stop);
::Stereo2Spatial::DispatchShellSystemMediaButtonCommand(
    context,
    winrt::Windows::Media::SystemMediaTransportControlsButton::Next);
::Stereo2Spatial::DispatchShellSystemMediaButtonCommand(
    context,
    winrt::Windows::Media::SystemMediaTransportControlsButton::Previous);

Assert::AreEqual(static_cast<size_t>(5), invocations.size());
Assert::AreEqual(L"pause", invocations[0].c_str());
Assert::AreEqual(L"play", invocations[1].c_str());
Assert::AreEqual(L"stop", invocations[2].c_str());
Assert::AreEqual(L"next", invocations[3].c_str());
Assert::AreEqual(L"previous", invocations[4].c_str());
} // namespace Stereo2Spatial::Tests

TEST_METHOD(DispatchShellSystemMediaSeekRequestInvokesConfiguredHandler)
{
    double requestedSeconds = -1.0;
    ::Stereo2Spatial::ShellSystemMediaTransportBridgeContext context{};
    context.uiDispatcher =
        [](std::function<void()> work)
    {
        work();
    };
    context.handleSeekCommand =
        [&requestedSeconds](double const value)
    {
        requestedSeconds = value;
    };

    ::Stereo2Spatial::DispatchShellSystemMediaSeekRequest(context, 12.75);
    Assert::AreEqual(12.75, requestedSeconds, 0.001);
}
}
;
}
