#pragma once

#include "TestSupport.h"
#include "LibraryStateDatabase.h"
#include "ShellStateDatabase.h"

#include <CppUnitTest.h>
#include <Windows.h>
#include <Ole2.h>
#include <ShObjIdl_core.h>
#include <wil/com.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <string_view>
#include <utility>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

#define S2S_PACKAGED_UI_TEST_ATTRIBUTES(testName)         \
    BEGIN_TEST_METHOD_ATTRIBUTE(testName)                 \
    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"PackagedUI") \
    END_TEST_METHOD_ATTRIBUTE()

#define S2S_PACKAGED_UI_MANUAL_GPU_TEST_ATTRIBUTES(testName) \
    BEGIN_TEST_METHOD_ATTRIBUTE(testName)                    \
    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"PackagedUI")    \
    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"ManualGpu")     \
    END_TEST_METHOD_ATTRIBUTE()

#define S2S_PACKAGED_UI_MANUAL_STORE_ASSET_ATTRIBUTES(testName)  \
    BEGIN_TEST_METHOD_ATTRIBUTE(testName)                        \
    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"PackagedUI")        \
    TEST_METHOD_ATTRIBUTE(L"TestCategory", L"ManualStoreAssets") \
    END_TEST_METHOD_ATTRIBUTE()

namespace Stereo2Spatial::Tests
{
namespace fs = std::filesystem;

constexpr wchar_t kStereo2SpatialAppUserModelId[] =
    L"Stereo2Spatial.Automation_34xvevtvyxsjy!App";
constexpr wchar_t kStereo2SpatialPackageFamilyName[] =
    L"Stereo2Spatial.Automation_34xvevtvyxsjy";
constexpr wchar_t kTestAppUserModelIdOverrideEnv[] =
    L"STEREO2SPATIAL_TEST_APP_USER_MODEL_ID";
constexpr auto kAutomationWaitPollInterval = std::chrono::milliseconds(50);

inline std::wstring ResolvePackagedTestAppUserModelId()
{
    auto const* overrideValue = _wgetenv(kTestAppUserModelIdOverrideEnv);
    if (overrideValue != nullptr && *overrideValue != L'\0')
    {
        return std::wstring(overrideValue);
    }

    return std::wstring(kStereo2SpatialAppUserModelId);
}

inline std::wstring ResolvePackagedTestPackageFamilyName()
{
    auto const appUserModelId = ResolvePackagedTestAppUserModelId();
    auto const delimiterIndex = appUserModelId.find(L'!');
    if (delimiterIndex == std::wstring::npos || delimiterIndex == 0)
    {
        return std::wstring(kStereo2SpatialPackageFamilyName);
    }

    return appUserModelId.substr(0, delimiterIndex);
}

inline void WaitForAutomationRetrySlice(std::chrono::milliseconds duration)
{
    if (duration <= std::chrono::milliseconds::zero())
    {
        return;
    }

    auto const waitMs = static_cast<DWORD>(std::max<int64_t>(1, duration.count()));
    (void)::MsgWaitForMultipleObjectsEx(
        0,
        nullptr,
        waitMs,
        QS_ALLINPUT,
        MWMO_INPUTAVAILABLE);

    MSG message{};
    while (::PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
    {
        ::TranslateMessage(&message);
        ::DispatchMessageW(&message);
    }
}

template <typename TResult, typename TObserver, typename TIsReady>
TResult WaitForObservedValue(
    TResult timeoutValue,
    std::chrono::milliseconds timeout,
    TObserver&& observe,
    TIsReady&& isReady)
{
    auto observer = std::forward<TObserver>(observe);
    auto ready = std::forward<TIsReady>(isReady);
    auto const deadline = std::chrono::steady_clock::now() + timeout;
    while (true)
    {
        auto result = std::invoke(observer);
        if (std::invoke(ready, result))
        {
            return result;
        }

        auto const now = std::chrono::steady_clock::now();
        if (now >= deadline)
        {
            return timeoutValue;
        }

        auto const remaining =
            std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now);
        WaitForAutomationRetrySlice(std::min(remaining, kAutomationWaitPollInterval));
    }
}

inline fs::path PackagedLocalStatePath()
{
    auto const* localAppData = _wgetenv(L"LOCALAPPDATA");
    if (localAppData == nullptr || *localAppData == L'\0')
    {
        throw std::runtime_error("LOCALAPPDATA is not available.");
    }

    return fs::path(localAppData) /
           L"Packages" /
           ResolvePackagedTestPackageFamilyName() /
           L"LocalState";
}

inline fs::path PackagedAutomationPath()
{
    return PackagedLocalStatePath() /
           L"automation";
}

inline fs::path PackagedLaunchOverridesPath()
{
    return PackagedAutomationPath() /
           L"pending_launch_overrides.txt";
}

inline fs::path PackagedLogsPath()
{
    return PackagedLocalStatePath() /
           L"logs";
}

inline std::string ReadUtf8File(fs::path const& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream.is_open())
    {
        throw std::runtime_error("Failed to open a packaged diagnostics log.");
    }

    return std::string(
        std::istreambuf_iterator<char>(stream),
        std::istreambuf_iterator<char>());
}

inline fs::file_time_type LatestPackagedLogWriteTime()
{
    auto const logsPath = PackagedLogsPath();
    std::error_code error;
    if (!fs::exists(logsPath, error))
    {
        return fs::file_time_type::min();
    }

    auto latestWriteTime = fs::file_time_type::min();
    for (auto const& entry : fs::directory_iterator(logsPath, error))
    {
        if (error)
        {
            break;
        }

        if (!entry.is_regular_file())
        {
            continue;
        }

        if (entry.path().extension() != L".jsonl")
        {
            continue;
        }

        auto const entryWriteTime = entry.last_write_time(error);
        if (error)
        {
            break;
        }

        if (entryWriteTime > latestWriteTime)
        {
            latestWriteTime = entryWriteTime;
        }
    }

    return latestWriteTime;
}

inline fs::path LatestPackagedLogPathAfter(fs::file_time_type earliestWriteTime)
{
    auto const logsPath = PackagedLogsPath();
    std::error_code error;
    if (!fs::exists(logsPath, error))
    {
        return {};
    }

    fs::path latestPath;
    auto latestWriteTime = fs::file_time_type::min();
    for (auto const& entry : fs::directory_iterator(logsPath, error))
    {
        if (error)
        {
            break;
        }

        if (!entry.is_regular_file())
        {
            continue;
        }

        if (entry.path().extension() != L".jsonl")
        {
            continue;
        }

        auto const entryWriteTime = entry.last_write_time(error);
        if (error)
        {
            break;
        }

        if (entryWriteTime < earliestWriteTime)
        {
            continue;
        }

        if (entryWriteTime >= latestWriteTime)
        {
            latestWriteTime = entryWriteTime;
            latestPath = entry.path();
        }
    }

    return latestPath;
}

class ScopedPackagedLaunchOverrides
{
  public:
    ScopedPackagedLaunchOverrides(
        std::wstring_view stateRootPath,
        std::wstring_view settingsNamespace,
        std::wstring_view windowTitleSuffix,
        bool disableQueueWorker = false,
        bool simulatePlayback = false,
        bool simulateGeneration = false,
        std::wstring_view themeTextStrongHex = {},
        std::wstring_view themeTextMutedHex = {})
        : m_path(PackagedLaunchOverridesPath())
    {
        std::error_code error;
        fs::create_directories(m_path.parent_path(), error);

        std::wofstream stream(m_path, std::ios::trunc);
        if (!stream.is_open())
        {
            throw std::runtime_error("Failed to create packaged launch overrides.");
        }

        stream << L"kind=packaged_ui_automation_v1\n";
        stream << L"state_root=" << stateRootPath << L"\n";
        stream << L"settings_namespace=" << settingsNamespace << L"\n";
        stream << L"window_title_suffix=" << windowTitleSuffix << L"\n";
        if (!themeTextStrongHex.empty())
        {
            stream << L"theme_text_strong_hex=" << themeTextStrongHex << L"\n";
        }
        if (!themeTextMutedHex.empty())
        {
            stream << L"theme_text_muted_hex=" << themeTextMutedHex << L"\n";
        }
        stream << L"disable_queue_worker=" << (disableQueueWorker ? L"true" : L"false") << L"\n";
        stream << L"simulate_playback=" << (simulatePlayback ? L"true" : L"false") << L"\n";
        stream << L"simulate_generation=" << (simulateGeneration ? L"true" : L"false") << L"\n";
        stream.close();
    }

    ~ScopedPackagedLaunchOverrides()
    {
        std::error_code error;
        fs::remove(m_path, error);
    }

    ScopedPackagedLaunchOverrides(ScopedPackagedLaunchOverrides const&) = delete;
    ScopedPackagedLaunchOverrides& operator=(ScopedPackagedLaunchOverrides const&) = delete;

  private:
    fs::path m_path;
};

class ScopedPackagedLocalStateIsolation
{
  public:
    ScopedPackagedLocalStateIsolation()
        : m_localStatePath(PackagedLocalStatePath()),
          m_backupPath(
              m_localStatePath.parent_path() /
              (std::wstring(L"LocalState.test_backup.") +
               std::to_wstring(::GetCurrentProcessId()) +
               L"." +
               std::to_wstring(
                   static_cast<uint64_t>(
                       std::chrono::steady_clock::now().time_since_epoch().count()))))
    {
        try
        {
            std::error_code error;
            fs::create_directories(m_localStatePath.parent_path(), error);
            fs::remove_all(m_backupPath, error);

            if (fs::exists(m_localStatePath, error))
            {
                fs::rename(m_localStatePath, m_backupPath, error);
                if (error)
                {
                    throw std::runtime_error(
                        "Failed to isolate the packaged LocalState root.");
                }

                m_hasBackup = true;
            }

            fs::create_directories(m_localStatePath, error);
            if (error)
            {
                throw std::runtime_error(
                    "Failed to create the isolated packaged LocalState root.");
            }
        }
        catch (...)
        {
            RestoreNoThrow();
            throw;
        }
    }

    ~ScopedPackagedLocalStateIsolation()
    {
        RestoreNoThrow();
    }

    ScopedPackagedLocalStateIsolation(ScopedPackagedLocalStateIsolation const&) = delete;
    ScopedPackagedLocalStateIsolation& operator=(ScopedPackagedLocalStateIsolation const&) = delete;

    [[nodiscard]] fs::path const& Path() const noexcept
    {
        return m_localStatePath;
    }

  private:
    void RestoreNoThrow() noexcept
    {
        std::error_code error;
        fs::remove_all(m_localStatePath, error);
        if (m_hasBackup && fs::exists(m_backupPath, error))
        {
            fs::rename(m_backupPath, m_localStatePath, error);
        }
        else
        {
            fs::remove_all(m_backupPath, error);
        }
    }

    fs::path m_localStatePath;
    fs::path m_backupPath;
    bool m_hasBackup = false;
};

class ScopedProcess
{
  public:
    ScopedProcess() = default;

    ~ScopedProcess()
    {
        Close(nullptr);

        if (m_process != nullptr)
        {
            ::CloseHandle(m_process);
        }
    }

    ScopedProcess(ScopedProcess const&) = delete;
    ScopedProcess& operator=(ScopedProcess const&) = delete;

    bool LaunchPackaged(std::wstring_view appUserModelId, std::wstring_view arguments)
    {
        wil::com_ptr_nothrow<IApplicationActivationManager> activationManager;
        auto const createResult = ::CoCreateInstance(
            CLSID_ApplicationActivationManager,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(activationManager.put()));
        if (FAILED(createResult))
        {
            return false;
        }

        DWORD processId = 0;
        auto const activateResult = activationManager->ActivateApplication(
            appUserModelId.data(),
            arguments.empty() ? nullptr : arguments.data(),
            AO_NONE,
            &processId);
        if (FAILED(activateResult) || processId == 0)
        {
            return false;
        }

        m_processId = processId;
        m_process = ::OpenProcess(
            SYNCHRONIZE | PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION,
            FALSE,
            processId);
        return m_process != nullptr;
    }

    void Close(HWND windowHandle) const
    {
        if (windowHandle != nullptr)
        {
            ::PostMessageW(windowHandle, WM_CLOSE, 0, 0);
        }

        if (m_process == nullptr)
        {
            return;
        }

        DWORD exitCode = STILL_ACTIVE;
        if (::GetExitCodeProcess(m_process, &exitCode) && exitCode != STILL_ACTIVE)
        {
            return;
        }

        auto const waitResult = ::WaitForSingleObject(m_process, 10000);
        if (waitResult == WAIT_TIMEOUT)
        {
            ::TerminateProcess(m_process, 1);
            ::WaitForSingleObject(m_process, 5000);
        }
    }

    [[nodiscard]] DWORD ProcessId() const noexcept
    {
        return m_processId;
    }

  private:
    HANDLE m_process = nullptr;
    DWORD m_processId = 0;
};

struct WindowSearchContext
{
    DWORD processId = 0;
    HWND windowHandle = nullptr;
    std::wstring windowTitle;
};

inline BOOL CALLBACK FindProcessWindowCallback(HWND windowHandle, LPARAM parameter)
{
    auto* context = reinterpret_cast<WindowSearchContext*>(parameter);
    DWORD processId = 0;
    ::GetWindowThreadProcessId(windowHandle, &processId);
    if (processId != context->processId ||
        !::IsWindowVisible(windowHandle) ||
        ::GetWindow(windowHandle, GW_OWNER) != nullptr)
    {
        return TRUE;
    }

    context->windowHandle = windowHandle;
    return FALSE;
}

inline HWND WaitForProcessWindow(DWORD processId, std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<HWND>(
        nullptr,
        timeout,
        [processId]()
        {
            WindowSearchContext context{};
            context.processId = processId;
            ::EnumWindows(&FindProcessWindowCallback, reinterpret_cast<LPARAM>(&context));
            return context.windowHandle;
        },
        [](HWND const windowHandle)
        {
            return windowHandle != nullptr;
        });
}

inline BOOL CALLBACK FindWindowByTitleCallback(HWND windowHandle, LPARAM parameter)
{
    auto* context = reinterpret_cast<WindowSearchContext*>(parameter);
    if (!::IsWindowVisible(windowHandle) ||
        ::GetWindow(windowHandle, GW_OWNER) != nullptr)
    {
        return TRUE;
    }

    auto const titleLength = ::GetWindowTextLengthW(windowHandle);
    if (titleLength <= 0)
    {
        return TRUE;
    }

    std::wstring title(static_cast<size_t>(titleLength) + 1, L'\0');
    auto const written = ::GetWindowTextW(
        windowHandle,
        title.data(),
        titleLength + 1);
    if (written <= 0)
    {
        return TRUE;
    }

    title.resize(static_cast<size_t>(written));
    if (title != context->windowTitle)
    {
        return TRUE;
    }

    context->windowHandle = windowHandle;
    return FALSE;
}

inline HWND WaitForWindowByTitle(std::wstring_view title, std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<HWND>(
        nullptr,
        timeout,
        [title]()
        {
            WindowSearchContext context{};
            context.windowTitle.assign(title);
            ::EnumWindows(&FindWindowByTitleCallback, reinterpret_cast<LPARAM>(&context));
            return context.windowHandle;
        },
        [](HWND const windowHandle)
        {
            return windowHandle != nullptr;
        });
}

inline fs::path WaitForLatestPackagedLogPathAfter(
    fs::file_time_type earliestWriteTime,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<fs::path>(
        {},
        timeout,
        [earliestWriteTime]()
        {
            return LatestPackagedLogPathAfter(earliestWriteTime);
        },
        [](fs::path const& path)
        {
            return !path.empty();
        });
}

inline bool WaitForLogTextContains(
    fs::path const& path,
    std::string_view expectedSubstring,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<bool>(
        false,
        timeout,
        [&path, expectedSubstring]()
        {
            return fs::exists(path) &&
                   ReadUtf8File(path).find(expectedSubstring) != std::string::npos;
        },
        [](bool const matched)
        {
            return matched;
        });
}

inline std::wstring ReadTestEnvironmentVariable(std::wstring_view name)
{
    auto const requiredSize = ::GetEnvironmentVariableW(name.data(), nullptr, 0);
    if (requiredSize == 0)
    {
        return {};
    }

    std::wstring value(requiredSize - 1, L'\0');
    auto const written = ::GetEnvironmentVariableW(name.data(), value.data(), requiredSize);
    if (written == 0 || written >= requiredSize)
    {
        return {};
    }

    value.resize(written);
    return value;
}

inline int ReadGenerationTimeoutSeconds()
{
    auto const rawValue = ReadTestEnvironmentVariable(
        L"STEREO2SPATIAL_REAL_GENERATION_TIMEOUT_SECONDS");
    if (rawValue.empty())
    {
        return 900;
    }

    try
    {
        auto const parsed = std::stoi(rawValue);
        return parsed > 0 ? parsed : 900;
    }
    catch (...)
    {
        return 900;
    }
}

inline void HardLinkOrCopyFile(
    fs::path const& sourcePath,
    fs::path const& destinationPath)
{
    std::error_code error;
    fs::create_directories(destinationPath.parent_path(), error);
    if (error)
    {
        throw std::runtime_error("Failed to create the staged model bundle directory.");
    }

    if (::CreateHardLinkW(
            destinationPath.c_str(),
            sourcePath.c_str(),
            nullptr) != FALSE)
    {
        return;
    }

    fs::copy_file(
        sourcePath,
        destinationPath,
        fs::copy_options::overwrite_existing,
        error);
    if (error)
    {
        throw std::runtime_error("Failed to stage a model bundle file.");
    }
}

inline void StageRealModelBundle(
    fs::path const& sourceRoot,
    fs::path const& destinationRoot)
{
    std::error_code error;
    fs::create_directories(destinationRoot, error);
    if (error)
    {
        throw std::runtime_error("Failed to create the staged model bundle root.");
    }

    for (auto const& entry : fs::recursive_directory_iterator(sourceRoot))
    {
        auto const relativePath = fs::relative(entry.path(), sourceRoot, error);
        if (error)
        {
            throw std::runtime_error("Failed to compute a staged model bundle path.");
        }

        auto const destinationPath = destinationRoot / relativePath;
        if (entry.is_directory())
        {
            fs::create_directories(destinationPath, error);
            if (error)
            {
                throw std::runtime_error("Failed to create a staged model bundle directory.");
            }
            continue;
        }

        if (!entry.is_regular_file())
        {
            throw std::runtime_error("The real model bundle contains an unsupported filesystem entry.");
        }

        HardLinkOrCopyFile(entry.path(), destinationPath);
    }
}

inline void EnsureReadyModelBundle(fs::path const& modelRoot)
{
    Stereo2Spatial::Tests::EnsureValidModelBundle(modelRoot);
}
} // namespace Stereo2Spatial::Tests
