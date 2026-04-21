#include "pch.h"
#include "MainWindow.xaml.h"
#include "App/LaunchOverrides.h"
#include "Shell/Composition/ShellView.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#include <microsoft.ui.xaml.window.h>
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Windowing.h>
#include <winrt/Windows.UI.h>

using namespace winrt;
using namespace Microsoft::UI;
using namespace Microsoft::UI::Xaml;

namespace
{
std::wstring ResolveWindowTitle()
{
    auto title = std::wstring(L"Stereo2Spatial");
    auto suffix = ::Stereo2Spatial::GetLaunchOverrides().windowTitleSuffix;
    if (!suffix.empty())
    {
        title += L" ";
        title += suffix;
    }

    return title;
}
} // namespace

namespace winrt::Stereo2Spatial::implementation
{
MainWindow::MainWindow()
{
    InitializeComponent();
    InitializeWindowChrome();
}

void MainWindow::InitializeWindowChrome()
{
    auto windowNative = this->try_as<::IWindowNative>();
    check_bool(windowNative != nullptr);

    HWND hwnd{};
    check_hresult(windowNative->get_WindowHandle(&hwnd));

    auto shellView = winrt::get_self<winrt::Stereo2Spatial::implementation::ShellView>(ShellViewRoot());
    shellView->InitializeWindowHandle(hwnd);

    auto const windowId = Microsoft::UI::GetWindowIdFromWindow(hwnd);
    auto const appWindow = Windowing::AppWindow::GetFromWindowId(windowId);
    auto const titleBar = appWindow.TitleBar();

    titleBar.ExtendsContentIntoTitleBar(true);
    titleBar.PreferredHeightOption(Windowing::TitleBarHeightOption::Tall);

    auto const transparent =
        box_value(Windows::UI::Colors::Transparent()).as<Windows::Foundation::IReference<Windows::UI::Color>>();
    titleBar.ButtonBackgroundColor(transparent);
    titleBar.ButtonInactiveBackgroundColor(transparent);

    appWindow.Title(winrt::hstring{ResolveWindowTitle()});
    ExtendsContentIntoTitleBar(true);
    SetTitleBar(ShellViewRoot().TitleBarElement());
}
} // namespace winrt::Stereo2Spatial::implementation
