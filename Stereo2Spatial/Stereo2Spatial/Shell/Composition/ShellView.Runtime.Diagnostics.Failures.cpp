#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Diagnostics/DiagnosticsService.h"

#include <exception>

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
void ShellView::HandleUnexpectedAsyncFailure(
    std::wstring_view const diagnosticsEventName,
    std::wstring_view const diagnosticsMessage,
    winrt::hresult_error const& error,
    std::wstring_view const userSummary)
{
    ::Stereo2Spatial::LogDiagnosticsException(
        diagnosticsEventName,
        std::wstring(diagnosticsMessage),
        error);
    UpdateActionSummary(hstring{userSummary});
}

void ShellView::HandleUnexpectedAsyncFailure(
    std::wstring_view const diagnosticsEventName,
    std::wstring_view const diagnosticsMessage,
    std::exception const& error,
    std::wstring_view const userSummary)
{
    ::Stereo2Spatial::LogDiagnosticsException(
        diagnosticsEventName,
        std::wstring(diagnosticsMessage),
        error);
    UpdateActionSummary(hstring{userSummary});
}

void ShellView::HandleUnexpectedAsyncFailure(
    std::wstring_view const diagnosticsEventName,
    std::wstring_view const diagnosticsMessage,
    std::wstring_view const userSummary)
{
    ::Stereo2Spatial::LogDiagnosticsUnknownException(
        diagnosticsEventName,
        std::wstring(diagnosticsMessage));
    UpdateActionSummary(hstring{userSummary});
}

void ShellView::HandleUnexpectedAsyncFailure(
    std::exception_ptr const& error,
    std::wstring_view const diagnosticsEventName,
    std::wstring_view const diagnosticsMessage,
    std::wstring_view const userSummary)
{
    if (error == nullptr)
    {
        return;
    }

    try
    {
        std::rethrow_exception(error);
    }
    catch (winrt::hresult_error const& hresultError)
    {
        HandleUnexpectedAsyncFailure(
            diagnosticsEventName,
            diagnosticsMessage,
            hresultError,
            userSummary);
    }
    catch (std::exception const& stdError)
    {
        HandleUnexpectedAsyncFailure(
            diagnosticsEventName,
            diagnosticsMessage,
            stdError,
            userSummary);
    }
    catch (...)
    {
        HandleUnexpectedAsyncFailure(
            diagnosticsEventName,
            diagnosticsMessage,
            userSummary);
    }
}
} // namespace winrt::Stereo2Spatial::implementation
