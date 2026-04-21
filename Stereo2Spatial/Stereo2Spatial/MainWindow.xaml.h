#pragma once

#include "MainWindow.g.h"

namespace winrt::Stereo2Spatial::implementation
{
struct MainWindow : MainWindowT<MainWindow>
{
    MainWindow();

  private:
    void InitializeWindowChrome();
};
} // namespace winrt::Stereo2Spatial::implementation

namespace winrt::Stereo2Spatial::factory_implementation
{
struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
{
};
} // namespace winrt::Stereo2Spatial::factory_implementation
