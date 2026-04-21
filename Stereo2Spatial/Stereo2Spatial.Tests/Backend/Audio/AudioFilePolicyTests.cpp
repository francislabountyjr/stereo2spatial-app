#include "TestSupport.h"

#include "Backend/Audio/AudioFile.h"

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
TEST_CLASS(AudioFilePolicyTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(ProbeAudioFileCanSkipExpensiveFrameCountingFallback)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(ReadAudioFileRejectsTracksThatExceedFrameBudget)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(ReadAudioFileHonorsFrameBudgetWhenWithinBounds)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()
                                            BEGIN_TEST_METHOD_ATTRIBUTE(ReadAudioFileAllowsLongTracksWhenNoFrameBudgetIsConfigured)
                                                TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                                    END_TEST_METHOD_ATTRIBUTE()

                                                        TEST_METHOD(ProbeAudioFileCanSkipExpensiveFrameCountingFallback){
                                                            TemporaryDirectory temp(L"audio_probe_policy");
auto const path = temp.Path() / L"unknown-duration-track.wav";
EnsureFile(path);

auto const metadataOnlyProbe = s2s::audio::ProbeAudioFile(
    path,
    {
        .allowFrameCountingDecodeFallback = false,
    });
Assert::AreEqual(static_cast<size_t>(0), metadataOnlyProbe.frameCount);
Assert::AreEqual(0.0, metadataOnlyProbe.durationSeconds);

auto const decodedProbe = s2s::audio::ProbeAudioFile(path);
Assert::IsTrue(decodedProbe.frameCount > 0);
Assert::IsTrue(decodedProbe.durationSeconds > 0.0);
} // namespace Stereo2Spatial::Tests

TEST_METHOD(ReadAudioFileRejectsTracksThatExceedFrameBudget)
{
    TemporaryDirectory temp(L"audio_read_policy_limit");
    auto const path = temp.Path() / L"long-track.wav";
    EnsureFile(path);

    std::wstring errorMessage;
    try
    {
        (void)s2s::audio::ReadAudioFile(
            path,
            {
                .maxFrameCount = static_cast<std::size_t>(48000 * 60),
            });
        Assert::Fail(L"Expected readAudioFile to reject tracks that exceed the frame budget.");
    }
    catch (std::runtime_error const& error)
    {
        auto const detail = winrt::to_hstring(error.what());
        errorMessage.assign(detail.c_str(), detail.size());
    }

    Assert::IsTrue(
        errorMessage.find(L"supported decode limit") != std::wstring::npos,
        L"Expected an explicit frame-budget violation.");
}

TEST_METHOD(ReadAudioFileHonorsFrameBudgetWhenWithinBounds)
{
    TemporaryDirectory temp(L"audio_read_policy_ok");
    auto const path = temp.Path() / L"short-track.wav";
    EnsureFile(path);

    auto const audio = s2s::audio::ReadAudioFile(
        path,
        {
            .targetSampleRate = 48000,
            .maxChannels = 2,
            .maxFrameCount = static_cast<std::size_t>(48000 * 90),
        });

    Assert::AreEqual(static_cast<uint32_t>(48000), audio.sampleRate);
    Assert::AreEqual(static_cast<uint16_t>(2), audio.channelCount);
    Assert::IsTrue(audio.frameCount > 0);
    Assert::AreEqual(
        audio.frameCount * static_cast<std::size_t>(audio.channelCount),
        audio.interleavedSamples.size());
}

TEST_METHOD(ReadAudioFileAllowsLongTracksWhenNoFrameBudgetIsConfigured)
{
    TemporaryDirectory temp(L"audio_read_policy_unbounded");
    auto const path = temp.Path() / L"long-track.wav";
    EnsureFile(path);

    auto const audio = s2s::audio::ReadAudioFile(
        path,
        {
            .targetSampleRate = 48000,
            .maxChannels = 2,
        });

    Assert::AreEqual(static_cast<uint32_t>(48000), audio.sampleRate);
    Assert::AreEqual(static_cast<uint16_t>(2), audio.channelCount);
    Assert::AreEqual(static_cast<size_t>(48000 * 600), audio.frameCount);
    Assert::AreEqual(
        audio.frameCount * static_cast<std::size_t>(audio.channelCount),
        audio.interleavedSamples.size());
}
}
;
}
