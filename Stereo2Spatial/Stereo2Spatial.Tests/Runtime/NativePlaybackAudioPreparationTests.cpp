#include "TestSupport.h"

#include "Runtime/NativePlaybackAudioPreparation.h"

#include <CppUnitTest.h>

#include <filesystem>
#include <stdexcept>

#include <winrt/base.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;
}

namespace Stereo2Spatial::Tests
{
TEST_CLASS(NativePlaybackAudioPreparationTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ReadPlaybackAudioForNativePlaybackRejectsTracksThatExceedArtifactBudget)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ReadComparisonPlaybackAudioForNativePlaybackRejectsTracksThatExceedComparisonBudget)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ReadPlaybackAudioForNativePlaybackHonorsBudgetForTypicalTracks)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(ReadPlaybackAudioForNativePlaybackRejectsTracksThatExceedArtifactBudget){
                                                TemporaryDirectory temp(L"native_playback_audio_policy_artifact");
auto const path = temp.Path() / L"epic-playback-track.wav";
EnsureFile(path);

std::wstring errorMessage;
try
{
    (void)::Stereo2Spatial::ReadPlaybackAudioForNativePlayback(
        path,
        "Playback audio");
    Assert::Fail(L"Expected oversized playback audio to be rejected.");
}
catch (std::runtime_error const& error)
{
    auto const detail = winrt::to_hstring(error.what());
    errorMessage.assign(detail.c_str(), detail.size());
}

Assert::IsTrue(
    errorMessage.find(L"Playback audio exceeded the supported decode limit") != std::wstring::npos,
    L"Expected an explicit playback decode-budget error.");
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ReadComparisonPlaybackAudioForNativePlaybackRejectsTracksThatExceedComparisonBudget)
{
    TemporaryDirectory temp(L"native_playback_audio_policy_comparison");
    auto const path = temp.Path() / L"epic-comparison-track.wav";
    EnsureFile(path);

    std::wstring errorMessage;
    try
    {
        (void)::Stereo2Spatial::ReadComparisonPlaybackAudioForNativePlayback(
            path,
            "Comparison source audio");
        Assert::Fail(L"Expected oversized comparison audio to be rejected.");
    }
    catch (std::runtime_error const& error)
    {
        auto const detail = winrt::to_hstring(error.what());
        errorMessage.assign(detail.c_str(), detail.size());
    }

    Assert::IsTrue(
        errorMessage.find(L"Comparison source audio exceeded the supported decode limit") != std::wstring::npos,
        L"Expected an explicit comparison decode-budget error.");
}

TEST_METHOD(ReadPlaybackAudioForNativePlaybackHonorsBudgetForTypicalTracks)
{
    TemporaryDirectory temp(L"native_playback_audio_policy_ok");
    auto const path = temp.Path() / L"short-playback-track.wav";
    EnsureFile(path);

    auto const audio = ::Stereo2Spatial::ReadPlaybackAudioForNativePlayback(
        path,
        "Playback audio",
        std::optional<uint32_t>{48000});

    Assert::AreEqual(static_cast<uint32_t>(48000), audio.sampleRate);
    Assert::AreEqual(static_cast<uint16_t>(2), audio.channelCount);
    Assert::IsTrue(audio.frameCount > 0);
    Assert::AreEqual(
        audio.frameCount * static_cast<std::size_t>(audio.channelCount),
        audio.interleavedSamples.size());
}
}
;
}
