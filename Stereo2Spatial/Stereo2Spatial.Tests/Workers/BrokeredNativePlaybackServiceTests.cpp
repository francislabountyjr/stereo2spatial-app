#include "TestSupport.h"

#include "Workers/BrokeredNativePlaybackService.h"

#include <CppUnitTest.h>

#include <Windows.h>

#include <array>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <string>
#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
namespace fs = std::filesystem;

constexpr wchar_t kPlaybackWorkerExecutableOverrideEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_EXE";
constexpr wchar_t kPlaybackWorkerTestHelloDelayMsEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_TEST_HELLO_DELAY_MS";
constexpr wchar_t kPlaybackWorkerTestStallAfterHelloEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_TEST_STALL_AFTER_HELLO";
constexpr wchar_t kPlaybackWorkerTestExitAfterHelloEnv[] =
    L"STEREO2SPATIAL_PLAYBACK_WORKER_TEST_EXIT_AFTER_HELLO";

extern "C" IMAGE_DOS_HEADER __ImageBase;

std::mutex& PlaybackWorkerTestEnvironmentMutex()
{
    static std::mutex mutex;
    return mutex;
}

fs::path CurrentTestModulePath()
{
    std::wstring path(MAX_PATH, L'\0');
    for (;;)
    {
        auto const written = ::GetModuleFileNameW(
            reinterpret_cast<HMODULE>(&__ImageBase),
            path.data(),
            static_cast<DWORD>(path.size()));
        if (written == 0)
        {
            throw std::runtime_error(
                "Resolving the playback broker test module path failed.");
        }

        if (written < path.size() - 1)
        {
            path.resize(written);
            return fs::path(path);
        }

        path.resize(path.size() * 2);
    }
}

fs::path ResolveAutomationAppExecutablePath()
{
    auto const testsRoot =
        CurrentTestModulePath().parent_path().parent_path();
    auto const platformRoot = testsRoot.parent_path();
    std::array<fs::path, 2> const candidates = {
        platformRoot / L"Automation" / L"Stereo2Spatial.exe",
        platformRoot / L"Automation" / L"ReleaseStore" / L"Stereo2Spatial.exe"};

    std::error_code error;
    fs::path resolved;
    fs::file_time_type newestWriteTime{};
    bool found = false;
    for (auto const& candidate : candidates)
    {
        if (!fs::exists(candidate, error) || error)
        {
            error.clear();
            continue;
        }

        auto const writeTime = fs::last_write_time(candidate, error);
        if (error)
        {
            error.clear();
            continue;
        }

        if (!found || writeTime > newestWriteTime)
        {
            newestWriteTime = writeTime;
            resolved = candidate;
            found = true;
        }
    }

    if (!found)
    {
        Assert::Fail(
            L"These playback broker supervision tests require the Automation app build. "
            L"Build the Automation configuration before running this test slice.");
    }

    return resolved;
}

Stereo2Spatial::NativePlaybackRequest BuildPlaybackRequest(
    fs::path const& audioPath)
{
    Stereo2Spatial::NativePlaybackRequest request;
    request.audioPath = audioPath;
    request.preferredBackend = "auto";
    return request;
}
} // namespace

namespace Stereo2Spatial::Tests
{
TEST_CLASS(BrokeredNativePlaybackServiceTests){
    public :
        BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackBrokerTimesOutHandshakeWhenWorkerHelloIsDelayed)
            TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                END_TEST_METHOD_ATTRIBUTE()
                    BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackBrokerAbortsHungWorkerAfterHandshake)
                        TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                            END_TEST_METHOD_ATTRIBUTE()
                                BEGIN_TEST_METHOD_ATTRIBUTE(PlaybackBrokerFailsWhenWorkerExitsAfterHello)
                                    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"CI")
                                        END_TEST_METHOD_ATTRIBUTE()

                                            TEST_METHOD(PlaybackBrokerTimesOutHandshakeWhenWorkerHelloIsDelayed){
                                                std::lock_guard const environmentLock(PlaybackWorkerTestEnvironmentMutex());
TemporaryDirectory temp(L"PlaybackBrokerHandshakeTimeout");
auto const audioPath = temp.Path() / L"clip.wav";
EnsureStereoPcm16WaveFile(audioPath);

auto const workerPath = ResolveAutomationAppExecutablePath();
ScopedEnvironmentVariable workerOverride(
    kPlaybackWorkerExecutableOverrideEnv,
    workerPath.native());
ScopedEnvironmentVariable helloDelay(
    kPlaybackWorkerTestHelloDelayMsEnv,
    L"6000");
ScopedEnvironmentVariable stallAfterHello(
    kPlaybackWorkerTestStallAfterHelloEnv,
    L"0");

auto const startedAt = std::chrono::steady_clock::now();
{
    BrokeredNativePlaybackService service;
    Assert::ExpectException<std::runtime_error>([&]()
                                                { service.Play(BuildPlaybackRequest(audioPath)); });
}

auto const elapsed =
    std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - startedAt);
Assert::IsTrue(elapsed >= std::chrono::seconds(2));
Assert::IsTrue(elapsed < std::chrono::seconds(15));
} // namespace Stereo2Spatial::Tests

TEST_METHOD(PlaybackBrokerAbortsHungWorkerAfterHandshake)
{
    std::lock_guard const environmentLock(PlaybackWorkerTestEnvironmentMutex());
    TemporaryDirectory temp(L"PlaybackBrokerCommandTimeout");
    auto const audioPath = temp.Path() / L"clip.wav";
    EnsureStereoPcm16WaveFile(audioPath);

    auto const workerPath = ResolveAutomationAppExecutablePath();
    ScopedEnvironmentVariable workerOverride(
        kPlaybackWorkerExecutableOverrideEnv,
        workerPath.native());
    ScopedEnvironmentVariable helloDelay(
        kPlaybackWorkerTestHelloDelayMsEnv,
        L"0");
    ScopedEnvironmentVariable stallAfterHello(
        kPlaybackWorkerTestStallAfterHelloEnv,
        L"1");

    auto const startedAt = std::chrono::steady_clock::now();
    {
        BrokeredNativePlaybackService service;
        Assert::ExpectException<std::runtime_error>([&]()
                                                    { service.Play(BuildPlaybackRequest(audioPath)); });
    }

    auto const elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - startedAt);
    Assert::IsTrue(elapsed >= std::chrono::seconds(2));
    Assert::IsTrue(elapsed < std::chrono::seconds(15));
}

TEST_METHOD(PlaybackBrokerFailsWhenWorkerExitsAfterHello)
{
    std::lock_guard const environmentLock(PlaybackWorkerTestEnvironmentMutex());
    TemporaryDirectory temp(L"PlaybackBrokerExitAfterHello");
    auto const audioPath = temp.Path() / L"clip.wav";
    EnsureStereoPcm16WaveFile(audioPath);

    auto const workerPath = ResolveAutomationAppExecutablePath();
    ScopedEnvironmentVariable workerOverride(
        kPlaybackWorkerExecutableOverrideEnv,
        workerPath.native());
    ScopedEnvironmentVariable helloDelay(
        kPlaybackWorkerTestHelloDelayMsEnv,
        L"0");
    ScopedEnvironmentVariable stallAfterHello(
        kPlaybackWorkerTestStallAfterHelloEnv,
        L"0");
    ScopedEnvironmentVariable exitAfterHello(
        kPlaybackWorkerTestExitAfterHelloEnv,
        L"1");

    BrokeredNativePlaybackService service;
    Assert::ExpectException<std::runtime_error>([&]()
                                                { service.Play(BuildPlaybackRequest(audioPath)); });
}
}
;
}
