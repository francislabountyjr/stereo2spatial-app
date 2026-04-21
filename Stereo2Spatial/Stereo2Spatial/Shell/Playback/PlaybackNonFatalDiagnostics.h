#pragma once

#include "Diagnostics/DiagnosticsService.h"

#include <array>
#include <cstdint>
#include <cwchar>
#include <exception>
#include <functional>
#include <string>
#include <string_view>

#include <winrt/base.h>

namespace Stereo2Spatial
{
enum class PlaybackNonFatalWarningId
{
    WindowsMediaShutdownSourceReleaseFailed,
    WindowsMediaStopPauseFailed,
    WindowsMediaStopSourceReleaseFailed,
    WindowsMediaResultDurationUnavailable,
    WindowsMediaResultPositionUnavailable,
    WindowsMediaCompletionSourceReleaseFailed,
    WindowsMediaFailureSourceReleaseFailed,
    WindowsMediaStartPlaybackFailed,
    WindowsMediaPauseCommandFailed,
    WindowsMediaResumeCommandFailed,
    WindowsMediaSeekCommandFailed,
    SystemMediaReleaseSeekHandlerFailed,
    SystemMediaReleaseButtonHandlerFailed,
    SystemMediaInitializeFailed,
    SystemMediaUpdateFailed,
    Count,
};

struct PlaybackNonFatalWarningState
{
    std::array<bool, static_cast<size_t>(PlaybackNonFatalWarningId::Count)> reportedWarnings{};
};

using PlaybackNonFatalWarningReporter =
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message,
        std::wstring_view details)>;

struct PlaybackNonFatalWarningDescriptor
{
    std::wstring_view eventName;
    std::wstring_view message;
    std::wstring_view component;
    std::wstring_view operation;
};

inline PlaybackNonFatalWarningDescriptor DescribePlaybackNonFatalWarning(
    PlaybackNonFatalWarningId const id) noexcept
{
    switch (id)
    {
    case PlaybackNonFatalWarningId::WindowsMediaShutdownSourceReleaseFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_shutdown_source_release_failed",
            .message = L"Windows media playback could not detach the current source during shutdown.",
            .component = L"windows_media_playback",
            .operation = L"shutdown.release_source",
        };
    case PlaybackNonFatalWarningId::WindowsMediaStopPauseFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_stop_pause_failed",
            .message = L"Windows media playback could not pause the active session during stop.",
            .component = L"windows_media_playback",
            .operation = L"stop.pause",
        };
    case PlaybackNonFatalWarningId::WindowsMediaStopSourceReleaseFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_stop_source_release_failed",
            .message = L"Windows media playback could not detach the active source during stop.",
            .component = L"windows_media_playback",
            .operation = L"stop.release_source",
        };
    case PlaybackNonFatalWarningId::WindowsMediaResultDurationUnavailable:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_duration_probe_failed",
            .message = L"Windows media playback could not read the media duration for diagnostics.",
            .component = L"windows_media_playback",
            .operation = L"result.read_duration",
        };
    case PlaybackNonFatalWarningId::WindowsMediaResultPositionUnavailable:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_position_probe_failed",
            .message = L"Windows media playback could not read the playback position for diagnostics.",
            .component = L"windows_media_playback",
            .operation = L"result.read_position",
        };
    case PlaybackNonFatalWarningId::WindowsMediaCompletionSourceReleaseFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_completion_source_release_failed",
            .message = L"Windows media playback could not detach the active source after completion.",
            .component = L"windows_media_playback",
            .operation = L"completion.release_source",
        };
    case PlaybackNonFatalWarningId::WindowsMediaFailureSourceReleaseFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_failure_source_release_failed",
            .message = L"Windows media playback could not detach the active source after failure.",
            .component = L"windows_media_playback",
            .operation = L"failure.release_source",
        };
    case PlaybackNonFatalWarningId::WindowsMediaStartPlaybackFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_start_failed",
            .message = L"Windows media playback could not start the selected source.",
            .component = L"windows_media_playback",
            .operation = L"start.assign_source",
        };
    case PlaybackNonFatalWarningId::WindowsMediaPauseCommandFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_pause_command_failed",
            .message = L"Windows media playback rejected a pause command.",
            .component = L"windows_media_playback",
            .operation = L"command.pause",
        };
    case PlaybackNonFatalWarningId::WindowsMediaResumeCommandFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_resume_command_failed",
            .message = L"Windows media playback rejected a resume command.",
            .component = L"windows_media_playback",
            .operation = L"command.resume",
        };
    case PlaybackNonFatalWarningId::WindowsMediaSeekCommandFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.windows_media_seek_command_failed",
            .message = L"Windows media playback rejected a seek command.",
            .component = L"windows_media_playback",
            .operation = L"command.seek",
        };
    case PlaybackNonFatalWarningId::SystemMediaReleaseSeekHandlerFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.system_media_release_seek_handler_failed",
            .message = L"System media transport controls could not unregister the seek handler cleanly.",
            .component = L"system_media_transport",
            .operation = L"release.seek_handler",
        };
    case PlaybackNonFatalWarningId::SystemMediaReleaseButtonHandlerFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.system_media_release_button_handler_failed",
            .message = L"System media transport controls could not unregister the button handler cleanly.",
            .component = L"system_media_transport",
            .operation = L"release.button_handler",
        };
    case PlaybackNonFatalWarningId::SystemMediaInitializeFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.system_media_initialize_failed",
            .message = L"System media transport controls could not be initialized for the shell window.",
            .component = L"system_media_transport",
            .operation = L"initialize",
        };
    case PlaybackNonFatalWarningId::SystemMediaUpdateFailed:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.system_media_update_failed",
            .message = L"System media transport controls could not be updated from the current playback snapshot.",
            .component = L"system_media_transport",
            .operation = L"update",
        };
    default:
        return PlaybackNonFatalWarningDescriptor{
            .eventName = L"playback.nonfatal_warning",
            .message = L"Playback reported a non-fatal platform warning.",
            .component = L"playback",
            .operation = L"unknown",
        };
    }
}

inline void AppendPlaybackNonFatalWarningDetail(
    std::wstring& details,
    std::wstring_view const key,
    std::wstring_view const value)
{
    if (value.empty())
    {
        return;
    }

    if (!details.empty())
    {
        details += L"; ";
    }

    details += key;
    details += L"=";
    details += value;
}

inline std::wstring ToPlaybackNonFatalWarningHex(uint32_t const value)
{
    wchar_t buffer[11]{};
    swprintf_s(buffer, _countof(buffer), L"0x%08X", static_cast<uint32_t>(value));
    return std::wstring(buffer);
}

inline std::wstring BuildPlaybackNonFatalWarningDetails(
    PlaybackNonFatalWarningDescriptor const& descriptor,
    std::wstring_view const exceptionKind,
    std::wstring_view const exceptionMessage = {},
    std::wstring_view const hresult = {})
{
    std::wstring details;
    AppendPlaybackNonFatalWarningDetail(details, L"component", descriptor.component);
    AppendPlaybackNonFatalWarningDetail(details, L"operation", descriptor.operation);
    AppendPlaybackNonFatalWarningDetail(details, L"exception_kind", exceptionKind);
    AppendPlaybackNonFatalWarningDetail(details, L"hresult", hresult);
    AppendPlaybackNonFatalWarningDetail(details, L"exception_message", exceptionMessage);
    return details;
}

inline bool TryMarkPlaybackNonFatalWarningReported(
    PlaybackNonFatalWarningState& state,
    PlaybackNonFatalWarningId const id) noexcept
{
    auto const index = static_cast<size_t>(id);
    if (index >= state.reportedWarnings.size())
    {
        return false;
    }

    if (state.reportedWarnings[index])
    {
        return false;
    }

    state.reportedWarnings[index] = true;
    return true;
}

inline void EmitPlaybackNonFatalWarning(
    PlaybackNonFatalWarningDescriptor const& descriptor,
    std::wstring&& details,
    PlaybackNonFatalWarningReporter const& reporter)
{
    if (reporter)
    {
        reporter(descriptor.eventName, descriptor.message, details);
        return;
    }

    LogDiagnosticsWarning(descriptor.eventName, descriptor.message, details);
}

inline void ReportPlaybackNonFatalWarningOnce(
    PlaybackNonFatalWarningState& state,
    PlaybackNonFatalWarningId const id,
    winrt::hresult_error const& error,
    PlaybackNonFatalWarningReporter const& reporter = {})
{
    if (!TryMarkPlaybackNonFatalWarningReported(state, id))
    {
        return;
    }

    auto const descriptor = DescribePlaybackNonFatalWarning(id);
    auto const errorMessage = std::wstring(error.message().c_str());
    EmitPlaybackNonFatalWarning(
        descriptor,
        BuildPlaybackNonFatalWarningDetails(
            descriptor,
            L"hresult",
            errorMessage,
            ToPlaybackNonFatalWarningHex(static_cast<uint32_t>(error.code()))),
        reporter);
}

inline void ReportPlaybackNonFatalWarningOnce(
    PlaybackNonFatalWarningState& state,
    PlaybackNonFatalWarningId const id,
    std::exception const& error,
    PlaybackNonFatalWarningReporter const& reporter = {})
{
    if (!TryMarkPlaybackNonFatalWarningReported(state, id))
    {
        return;
    }

    auto const descriptor = DescribePlaybackNonFatalWarning(id);
    auto const* message = error.what();
    auto const errorMessage =
        message == nullptr
            ? std::wstring{}
            : std::wstring(winrt::to_hstring(message).c_str());
    EmitPlaybackNonFatalWarning(
        descriptor,
        BuildPlaybackNonFatalWarningDetails(
            descriptor,
            L"std",
            errorMessage),
        reporter);
}

inline void ReportPlaybackNonFatalUnknownWarningOnce(
    PlaybackNonFatalWarningState& state,
    PlaybackNonFatalWarningId const id,
    PlaybackNonFatalWarningReporter const& reporter = {})
{
    if (!TryMarkPlaybackNonFatalWarningReported(state, id))
    {
        return;
    }

    auto const descriptor = DescribePlaybackNonFatalWarning(id);
    EmitPlaybackNonFatalWarning(
        descriptor,
        BuildPlaybackNonFatalWarningDetails(descriptor, L"unknown"),
        reporter);
}
} // namespace Stereo2Spatial
