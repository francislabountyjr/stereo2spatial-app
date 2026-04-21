#include "Shell/Playback/PlaybackNonFatalDiagnostics.h"

#include <CppUnitTest.h>

#include <stdexcept>
#include <string>
#include <vector>
#include <winerror.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
struct PlaybackNonFatalDiagnosticsHarness
{
    std::vector<std::wstring> loggedEvents;
    std::vector<std::wstring> loggedMessages;
    std::vector<std::wstring> loggedDetails;

    [[nodiscard]] ::Stereo2Spatial::PlaybackNonFatalWarningReporter BuildReporter()
    {
        return [this](
                   std::wstring_view const eventName,
                   std::wstring_view const message,
                   std::wstring_view const details)
        {
            loggedEvents.emplace_back(eventName);
            loggedMessages.emplace_back(message);
            loggedDetails.emplace_back(details);
        };
    }
};
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(PlaybackNonFatalDiagnosticsTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackNonFatalWarningsLogTypedFailuresOncePerOperation)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackNonFatalWarningsLogDistinctOperationsIndependently)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()

                                TEST_METHOD(PlaybackNonFatalWarningsLogTypedFailuresOncePerOperation){
                                    PlaybackNonFatalDiagnosticsHarness harness;
::Stereo2Spatial::PlaybackNonFatalWarningState state;

::Stereo2Spatial::ReportPlaybackNonFatalWarningOnce(
    state,
    ::Stereo2Spatial::PlaybackNonFatalWarningId::WindowsMediaStopPauseFailed,
    winrt::hresult_error(E_FAIL, L"pause failed"),
    harness.BuildReporter());
::Stereo2Spatial::ReportPlaybackNonFatalWarningOnce(
    state,
    ::Stereo2Spatial::PlaybackNonFatalWarningId::WindowsMediaStopPauseFailed,
    std::runtime_error("retry failure"),
    harness.BuildReporter());

Assert::AreEqual(static_cast<size_t>(1), harness.loggedEvents.size());
Assert::AreEqual(
    L"playback.windows_media_stop_pause_failed",
    harness.loggedEvents[0].c_str());
Assert::AreEqual(
    L"Windows media playback could not pause the active session during stop.",
    harness.loggedMessages[0].c_str());
Assert::IsTrue(
    harness.loggedDetails[0].find(L"component=windows_media_playback") != std::wstring::npos);
Assert::IsTrue(
    harness.loggedDetails[0].find(L"operation=stop.pause") != std::wstring::npos);
Assert::IsTrue(
    harness.loggedDetails[0].find(L"exception_kind=hresult") != std::wstring::npos);
Assert::IsTrue(
    harness.loggedDetails[0].find(L"hresult=0x80004005") != std::wstring::npos);
Assert::IsTrue(
    harness.loggedDetails[0].find(L"exception_message=pause failed") != std::wstring::npos);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(PlaybackNonFatalWarningsLogDistinctOperationsIndependently)
{
    PlaybackNonFatalDiagnosticsHarness harness;
    ::Stereo2Spatial::PlaybackNonFatalWarningState state;

    ::Stereo2Spatial::ReportPlaybackNonFatalWarningOnce(
        state,
        ::Stereo2Spatial::PlaybackNonFatalWarningId::WindowsMediaSeekCommandFailed,
        std::runtime_error("seek denied"),
        harness.BuildReporter());
    ::Stereo2Spatial::ReportPlaybackNonFatalUnknownWarningOnce(
        state,
        ::Stereo2Spatial::PlaybackNonFatalWarningId::SystemMediaUpdateFailed,
        harness.BuildReporter());

    Assert::AreEqual(static_cast<size_t>(2), harness.loggedEvents.size());
    Assert::AreEqual(
        L"playback.windows_media_seek_command_failed",
        harness.loggedEvents[0].c_str());
    Assert::AreEqual(
        L"playback.system_media_update_failed",
        harness.loggedEvents[1].c_str());
    Assert::IsTrue(
        harness.loggedDetails[0].find(L"exception_kind=std") != std::wstring::npos);
    Assert::IsTrue(
        harness.loggedDetails[0].find(L"exception_message=seek denied") != std::wstring::npos);
    Assert::IsTrue(
        harness.loggedDetails[1].find(L"component=system_media_transport") != std::wstring::npos);
    Assert::IsTrue(
        harness.loggedDetails[1].find(L"operation=update") != std::wstring::npos);
    Assert::IsTrue(
        harness.loggedDetails[1].find(L"exception_kind=unknown") != std::wstring::npos);
}
}
;
} // namespace Stereo2Spatial::Tests
