#include "pch.h"
#include "App.xaml.h"
#include "App/AppProcessLaunch.h"
#include "App/AppLifecycleWorkflow.h"
#include "App/AppLaunchWorkflow.h"
#include "Workers/BrokeredGenerationRuntime.h"
#include "Diagnostics/DiagnosticsService.h"
#include "Workers/GenerationWorkerHost.h"
#include "App/Recovery/InterruptedWorkloadRecovery.h"
#include "App/LaunchOverrides.h"
#include "MainWindow.xaml.h"
#include "Workers/PlaybackWorkerHost.h"
#include "App/State/StateRootIsolation.h"

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <microsoft.ui.xaml.window.h>
#include <shellapi.h>
#include <string_view>
#include <vector>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace
{
#if defined(STEREO2SPATIAL_INTERNAL_AUTOMATION)
namespace fs = std::filesystem;
constexpr std::wstring_view kAutomationOverridesKind = L"packaged_ui_automation_v1";

std::vector<std::wstring> TokenizeLaunchArguments(winrt::hstring const& arguments)
{
    std::vector<std::wstring> tokens;
    auto commandLine = std::wstring(L"Stereo2Spatial.exe ");
    commandLine.append(arguments.c_str());

    int argumentCount = 0;
    auto rawArguments = ::CommandLineToArgvW(commandLine.c_str(), &argumentCount);
    if (rawArguments == nullptr)
    {
        return tokens;
    }

    for (int index = 1; index < argumentCount; ++index)
    {
        tokens.emplace_back(std::wstring(rawArguments[index]));
    }

    ::LocalFree(rawArguments);

    return tokens;
}

std::wstring ReadLaunchOption(
    std::vector<std::wstring> const& arguments,
    std::wstring_view optionName)
{
    auto const prefix = std::wstring(optionName) + L"=";
    for (size_t index = 0; index < arguments.size(); ++index)
    {
        auto const& token = arguments[index];
        if (token == optionName)
        {
            if (index + 1 < arguments.size())
            {
                return arguments[index + 1];
            }

            return {};
        }

        if (token.starts_with(prefix))
        {
            return token.substr(prefix.size());
        }
    }

    return {};
}

bool ParseLaunchOverrideBoolean(std::wstring_view value)
{
    if (value.empty())
    {
        return false;
    }

    std::wstring normalized(value);
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(::towlower(character));
        });

    return normalized == L"1" ||
           normalized == L"true" ||
           normalized == L"yes" ||
           normalized == L"on";
}

fs::path PendingLaunchOverridesPath()
{
    return fs::path(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()) /
           L"automation" /
           L"pending_launch_overrides.txt";
}

void ApplyLaunchOverrideValue(
    ::Stereo2Spatial::LaunchOverrides& overrides,
    std::wstring_view key,
    std::wstring_view value)
{
    if (key == L"state_root")
    {
        overrides.stateRootPath = value;
    }
    else if (key == L"settings_namespace")
    {
        overrides.settingsNamespace = value;
    }
    else if (key == L"window_title_suffix")
    {
        overrides.windowTitleSuffix = value;
    }
    else if (key == L"theme_text_strong_hex")
    {
        overrides.themeTextStrongHex = value;
    }
    else if (key == L"theme_text_muted_hex")
    {
        overrides.themeTextMutedHex = value;
    }
    else if (key == L"disable_queue_worker")
    {
        overrides.disableQueueWorker = ParseLaunchOverrideBoolean(value);
    }
    else if (key == L"simulate_playback")
    {
        overrides.simulatePlayback = ParseLaunchOverrideBoolean(value);
    }
    else if (key == L"simulate_generation")
    {
        overrides.simulateGeneration = ParseLaunchOverrideBoolean(value);
    }
}

::Stereo2Spatial::LaunchOverrides LoadPendingLaunchOverridesFile()
{
    ::Stereo2Spatial::LaunchOverrides overrides;
    auto const path = PendingLaunchOverridesPath();
    if (!fs::exists(path))
    {
        return overrides;
    }

    std::wifstream stream(path);
    if (!stream.is_open())
    {
        return overrides;
    }

    std::wstring line;
    std::wstring kind;
    while (std::getline(stream, line))
    {
        auto const delimiter = line.find(L'=');
        if (delimiter == std::wstring::npos)
        {
            continue;
        }

        auto const key = std::wstring_view(line).substr(0, delimiter);
        auto const value = std::wstring_view(line).substr(delimiter + 1);
        if (key == L"kind")
        {
            kind.assign(value);
            continue;
        }

        ApplyLaunchOverrideValue(overrides, key, value);
    }

    stream.close();

    std::error_code error;
    fs::remove(path, error);
    if (kind != kAutomationOverridesKind)
    {
        return {};
    }

    return overrides;
}

::Stereo2Spatial::LaunchOverrides ParseLaunchOverrides(
    winrt::hstring const& arguments)
{
    auto const tokens = TokenizeLaunchArguments(arguments);
    ::Stereo2Spatial::LaunchOverrides overrides;
    overrides.stateRootPath = ReadLaunchOption(tokens, L"--state-root");
    overrides.settingsNamespace = ReadLaunchOption(tokens, L"--settings-namespace");
    overrides.windowTitleSuffix = ReadLaunchOption(tokens, L"--window-title-suffix");
    overrides.themeTextStrongHex = ReadLaunchOption(tokens, L"--theme-text-strong-hex");
    overrides.themeTextMutedHex = ReadLaunchOption(tokens, L"--theme-text-muted-hex");
    overrides.disableQueueWorker = ParseLaunchOverrideBoolean(
        ReadLaunchOption(tokens, L"--disable-queue-worker"));
    overrides.simulatePlayback = ParseLaunchOverrideBoolean(
        ReadLaunchOption(tokens, L"--simulate-playback"));
    overrides.simulateGeneration = ParseLaunchOverrideBoolean(
        ReadLaunchOption(tokens, L"--simulate-generation"));
    return overrides;
}
#else
::Stereo2Spatial::LaunchOverrides LoadPendingLaunchOverridesFile()
{
    return {};
}

::Stereo2Spatial::LaunchOverrides ParseLaunchOverrides(
    winrt::hstring const&)
{
    return {};
}
#endif

void LogAppLifecycleFailure(
    std::exception_ptr const& error,
    std::wstring_view const eventName,
    std::wstring_view const message)
{
    try
    {
        if (error != nullptr)
        {
            std::rethrow_exception(error);
        }
    }
    catch (winrt::hresult_error const& error)
    {
        ::Stereo2Spatial::LogDiagnosticsException(
            eventName,
            message,
            error);
    }
    catch (std::exception const& error)
    {
        ::Stereo2Spatial::LogDiagnosticsException(
            eventName,
            message,
            error);
    }
    catch (...)
    {
        ::Stereo2Spatial::LogDiagnosticsUnknownException(
            eventName,
            message);
    }
}

bool TryBringWindowToFront(winrt::Microsoft::UI::Xaml::Window const& window)
{
    if (!window)
    {
        return false;
    }

    auto const windowNative = window.try_as<::IWindowNative>();
    if (!windowNative)
    {
        return false;
    }

    HWND hwnd{};
    if (FAILED(windowNative->get_WindowHandle(&hwnd)))
    {
        return false;
    }
    if (hwnd == nullptr)
    {
        return false;
    }

    if (::IsIconic(hwnd))
    {
        ::ShowWindow(hwnd, SW_RESTORE);
    }
    else
    {
        ::ShowWindow(hwnd, SW_SHOW);
    }

    window.Activate();
    auto const activeWindow = ::SetActiveWindow(hwnd);
    auto const foregroundChanged = ::SetForegroundWindow(hwnd) != FALSE;
    return activeWindow != nullptr || foregroundChanged;
}
} // namespace

namespace winrt::Stereo2Spatial::implementation
{
App::App()
{
    ::Stereo2Spatial::InitializeDiagnostics();
    if (::Stereo2Spatial::DiagnosticsStartupTracingEnabled())
    {
        ::Stereo2Spatial::LogDiagnosticsInfo(
            L"app.construct",
            L"Application object created.");
    }

    // App.xaml resources are loaded through generated WinUI startup code, not by calling
    // InitializeComponent from the application constructor.

    UnhandledException([](IInspectable const&, UnhandledExceptionEventArgs const& e)
                       {
                           ::Stereo2Spatial::LogDiagnosticsError(
                               L"app.unhandled_exception",
                               L"Unhandled UI exception reached the application boundary.",
                               std::wstring(e.Message()));
#if defined _DEBUG && !defined DISABLE_XAML_GENERATED_BREAK_ON_UNHANDLED_EXCEPTION
                           if (IsDebuggerPresent())
                           {
                               __debugbreak();
                           }
#endif
                       });
}

App::~App()
{
    if (!m_skipLifecycleShutdown)
    {
        ::Stereo2Spatial::ExecuteAppLifecycleShutdown(
            m_lifecycleInteractionState,
            BuildLifecycleShutdownContext());
    }
}

void App::OnLaunched([[maybe_unused]] LaunchActivatedEventArgs const& e)
{
    auto const processLaunchOptions =
        ::Stereo2Spatial::ParseAppProcessLaunchOptions(::GetCommandLineW());
    if (processLaunchOptions.runGenerationWorker)
    {
        m_skipLifecycleShutdown = true;
        auto const exitCode =
            ::Stereo2Spatial::RunGenerationWorkerProcess(processLaunchOptions);
        ::PostQuitMessage(exitCode);
        return;
    }

    if (processLaunchOptions.runPlaybackWorker)
    {
        m_skipLifecycleShutdown = true;
        auto const exitCode =
            ::Stereo2Spatial::RunPlaybackWorkerProcess(processLaunchOptions);
        ::PostQuitMessage(exitCode);
        return;
    }

    ::Stereo2Spatial::ExecuteRegisterDesktopNotifications(
        m_lifecycleInteractionState,
        BuildDesktopNotificationWorkflowContext());

    auto const launchOverrides = ::Stereo2Spatial::MergeLaunchOverrides(
        ParseLaunchOverrides(e.Arguments()),
        LoadPendingLaunchOverridesFile());

    auto const launchIsolation =
        ::Stereo2Spatial::ResolveLaunchIsolationContract(launchOverrides);
    ::Stereo2Spatial::SetLaunchOverrides(launchOverrides);
    if (launchIsolation.usingAutomationOverrides)
    {
        ::Stereo2Spatial::LogDiagnosticsInfo(
            L"automation.launch_overrides",
            L"Applied internal packaged UI automation launch overrides.",
            L"state_root=" + launchIsolation.resolvedStateRootPath +
                L"; instance_key=" + launchIsolation.instanceKey +
                L"; queue_worker_disabled=" + std::wstring(launchOverrides.disableQueueWorker ? L"true" : L"false") +
                L"; simulate_playback=" + std::wstring(launchOverrides.simulatePlayback ? L"true" : L"false") +
                L"; simulate_generation=" + std::wstring(launchOverrides.simulateGeneration ? L"true" : L"false"));
    }

    auto shouldAcquireStateRootLease = true;
    try
    {
        auto const currentInstance = winrt::Microsoft::Windows::AppLifecycle::AppInstance::GetCurrent();
        auto const primaryInstance =
            winrt::Microsoft::Windows::AppLifecycle::AppInstance::FindOrRegisterForKey(
                launchIsolation.instanceKey);
        auto const launchPlan =
            ::Stereo2Spatial::BuildAppLaunchPlan(launchIsolation, primaryInstance.IsCurrent());
        if (launchPlan.shouldRedirectToPrimaryInstance)
        {
            ::Stereo2Spatial::LogDiagnosticsInfo(
                L"app.activation_redirect",
                L"Redirecting activation to the existing primary app instance.",
                L"instance_key=" + launchIsolation.instanceKey);
            primaryInstance.RedirectActivationToAsync(currentInstance.GetActivatedEventArgs()).get();
            return;
        }

        m_primaryInstance = primaryInstance;
        if (launchPlan.shouldRegisterPrimaryActivationHandler)
        {
            RegisterPrimaryInstanceActivationHandler();
        }
        shouldAcquireStateRootLease = launchPlan.shouldAcquireStateRootLease;
    }
    catch (winrt::hresult_error const& error)
    {
        ::Stereo2Spatial::LogDiagnosticsException(
            L"app.single_instance",
            L"Single-instance activation hardening failed; continuing with local activation.",
            error);
    }
    catch (std::exception const& error)
    {
        ::Stereo2Spatial::LogDiagnosticsException(
            L"app.single_instance",
            L"Single-instance activation hardening failed; continuing with local activation.",
            error);
    }
    catch (...)
    {
        ::Stereo2Spatial::LogDiagnosticsUnknownException(
            L"app.single_instance",
            L"Single-instance activation hardening failed; continuing with local activation.");
    }

    if (shouldAcquireStateRootLease)
    {
        try
        {
            m_stateRootLease =
                ::Stereo2Spatial::StateRootLease::Acquire(launchIsolation.resolvedStateRootPath);
        }
        catch (std::exception const& error)
        {
            ::Stereo2Spatial::LogDiagnosticsException(
                L"app.state_root_lease",
                L"State-root isolation failed during launch.",
                error);
            throw;
        }
        catch (...)
        {
            ::Stereo2Spatial::LogDiagnosticsUnknownException(
                L"app.state_root_lease",
                L"State-root isolation failed during launch.");
            throw;
        }
    }

    window = make<MainWindow>();
    window.Activate();
    if (m_pendingWindowActivation)
    {
        ActivateMainWindow();
    }
    if (::Stereo2Spatial::DiagnosticsStartupTracingEnabled())
    {
        ::Stereo2Spatial::LogDiagnosticsInfo(
            L"app.launch",
            L"Main window activated.");
    }
}

void App::RegisterDesktopNotificationInvokedHandler()
{
    auto const weak = get_weak();
    m_desktopNotificationInvokedToken =
        winrt::Microsoft::Windows::AppNotifications::AppNotificationManager::Default().NotificationInvoked(
            [weak](
                auto&&,
                winrt::Microsoft::Windows::AppNotifications::AppNotificationActivatedEventArgs const&)
            {
                if (auto self = weak.get())
                {
                    self->HandleDesktopNotificationInvoked();
                }
            });
}

void App::UnregisterDesktopNotificationInvokedHandler() noexcept
{
    try
    {
        winrt::Microsoft::Windows::AppNotifications::AppNotificationManager::Default().NotificationInvoked(
            m_desktopNotificationInvokedToken);
    }
    catch (...)
    {
    }

    m_desktopNotificationInvokedToken = {};
}

void App::HandleDesktopNotificationInvoked()
{
    ::Stereo2Spatial::LogDiagnosticsInfo(
        L"notifications.invoked",
        L"Desktop notification invoked.");

    auto const weak = get_weak();
    auto const dispatcher = window ? window.DispatcherQueue() : nullptr;
    if (dispatcher &&
        dispatcher.TryEnqueue(
            [weak]()
            {
                if (auto self = weak.get())
                {
                    self->ActivateMainWindow();
                }
            }))
    {
        return;
    }

    ActivateMainWindow();
}

void App::RegisterPrimaryInstanceActivationHandler()
{
    if (!m_primaryInstance || m_lifecycleInteractionState.primaryInstanceActivationHandlerRegistered)
    {
        return;
    }

    m_primaryInstanceActivatedToken = m_primaryInstance.Activated(
        [this](auto&&, winrt::Microsoft::Windows::AppLifecycle::AppActivationArguments const&)
        {
            auto const dispatcher = window
                                        ? window.DispatcherQueue()
                                        : Microsoft::UI::Dispatching::DispatcherQueue{nullptr};
            switch (::Stereo2Spatial::BuildPrimaryActivationDispatchAction(
                static_cast<bool>(window),
                static_cast<bool>(dispatcher)))
            {
            case ::Stereo2Spatial::PrimaryActivationDispatchAction::SetPendingWindowActivation:
                m_pendingWindowActivation = true;
                return;
            case ::Stereo2Spatial::PrimaryActivationDispatchAction::EnqueueActivateMainWindow:
                if (!dispatcher.TryEnqueue([this]()
                                           { ActivateMainWindow(); }))
                {
                    ActivateMainWindow();
                }
                return;
            case ::Stereo2Spatial::PrimaryActivationDispatchAction::ActivateMainWindowImmediately:
                ActivateMainWindow();
                return;
            }
        });
    ::Stereo2Spatial::MarkPrimaryInstanceActivationHandlerRegistered(
        m_lifecycleInteractionState);
}

void App::UnregisterPrimaryInstanceActivationHandler() noexcept
{
    if (!m_primaryInstance || !m_lifecycleInteractionState.primaryInstanceActivationHandlerRegistered)
    {
        return;
    }

    try
    {
        m_primaryInstance.Activated(m_primaryInstanceActivatedToken);
    }
    catch (...)
    {
    }

    m_primaryInstanceActivatedToken = {};
}

void App::ActivateMainWindow()
{
    if (!window)
    {
        m_pendingWindowActivation = true;
        return;
    }

    m_pendingWindowActivation = false;
    if (TryBringWindowToFront(window))
    {
        return;
    }

    window.Activate();
}

::Stereo2Spatial::AppDesktopNotificationWorkflowContext App::BuildDesktopNotificationWorkflowContext()
{
    return ::Stereo2Spatial::AppDesktopNotificationWorkflowContext{
        .notificationsSupported =
            []()
        {
            return winrt::Microsoft::Windows::AppNotifications::AppNotificationManager::IsSupported();
        },
        .registerDesktopNotificationInvokedHandler =
            [this]()
        {
            RegisterDesktopNotificationInvokedHandler();
        },
        .registerDesktopNotifications =
            []()
        {
            winrt::Microsoft::Windows::AppNotifications::AppNotificationManager::Default().Register();
        },
        .logInfo =
            [](std::wstring_view const eventName, std::wstring_view const message)
        {
            ::Stereo2Spatial::LogDiagnosticsInfo(eventName, message);
        },
        .reportFailure =
            [](std::exception_ptr const& error, std::wstring_view const eventName, std::wstring_view const message)
        {
            LogAppLifecycleFailure(error, eventName, message);
        },
    };
}

::Stereo2Spatial::AppLifecycleShutdownContext App::BuildLifecycleShutdownContext()
{
    return ::Stereo2Spatial::AppLifecycleShutdownContext{
        .unregisterPrimaryInstanceActivationHandler =
            [this]()
        {
            UnregisterPrimaryInstanceActivationHandler();
        },
        .unregisterDesktopNotificationInvokedHandler =
            [this]()
        {
            UnregisterDesktopNotificationInvokedHandler();
        },
        .notificationsSupported =
            []()
        {
            return winrt::Microsoft::Windows::AppNotifications::AppNotificationManager::IsSupported();
        },
        .unregisterDesktopNotifications =
            []()
        {
            winrt::Microsoft::Windows::AppNotifications::AppNotificationManager::Default().Unregister();
        },
        .logInfo =
            [](std::wstring_view const eventName, std::wstring_view const message)
        {
            ::Stereo2Spatial::LogDiagnosticsInfo(eventName, message);
        },
        .reportFailure =
            [](std::exception_ptr const& error, std::wstring_view const eventName, std::wstring_view const message)
        {
            LogAppLifecycleFailure(error, eventName, message);
        },
        .clearInterruptedWorkloadBreadcrumbs =
            []()
        {
            ::Stereo2Spatial::ClearAllActiveWorkloadBreadcrumbs(
                ::Stereo2Spatial::ResolveStateRootPath(::Stereo2Spatial::GetLaunchOverrides()));
        },
        .shutdownDiagnostics =
            []()
        {
            ::Stereo2Spatial::ShutdownBrokeredNativeGenerationRuntime();
            ::Stereo2Spatial::ShutdownDiagnostics();
        },
    };
}
} // namespace winrt::Stereo2Spatial::implementation
