#include "pch.h"
#include "Shell/Theme/ThemeResourceApplication.h"

namespace Stereo2Spatial
{
bool TryApplyThemeResourcesWithDiagnostics(
    ShellThemeResourceApplicationContext const& context,
    std::wstring_view const operation)
{
    if (!context.applyThemeResources)
    {
        return false;
    }

    auto const message =
        std::wstring{L"Applying theme resources failed during "} +
        std::wstring(operation) +
        L".";

    try
    {
        context.applyThemeResources();
        return true;
    }
    catch (winrt::hresult_error const& error)
    {
        if (context.logHresultError)
        {
            context.logHresultError(
                L"shell.theme.apply_failed",
                message,
                error);
        }
    }
    catch (std::exception const& error)
    {
        if (context.logStdException)
        {
            context.logStdException(
                L"shell.theme.apply_failed",
                message,
                error);
        }
    }
    catch (...)
    {
        if (context.logUnknownException)
        {
            context.logUnknownException(
                L"shell.theme.apply_failed",
                message);
        }
    }

    return false;
}
} // namespace Stereo2Spatial
