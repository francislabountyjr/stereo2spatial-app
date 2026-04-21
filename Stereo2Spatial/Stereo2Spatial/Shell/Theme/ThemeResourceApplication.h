#pragma once

#include <exception>
#include <functional>
#include <string_view>

#include <winrt/base.h>

namespace Stereo2Spatial
{
struct ShellThemeResourceApplicationContext
{
    std::function<void()> applyThemeResources;
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message,
        winrt::hresult_error const& error)>
        logHresultError;
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message,
        std::exception const& error)>
        logStdException;
    std::function<void(
        std::wstring_view eventName,
        std::wstring_view message)>
        logUnknownException;
};

[[nodiscard]] bool TryApplyThemeResourcesWithDiagnostics(
    ShellThemeResourceApplicationContext const& context,
    std::wstring_view operation);
} // namespace Stereo2Spatial
