#pragma once

#include <string>

#include "Shell/Settings/SettingsCoordinator.h"
#include "Shell/Settings/SettingsStore.h"
#include "Shell/Startup/ShellStartupCoordinator.h"
#include "Shell/Theme/ThemeCoordinator.h"
#include "Shell/Theme/ThemeInteractionHandlers.h"

namespace Stereo2Spatial
{
struct ShellConfigurationDomainState
{
    std::wstring stateRootPath;
    std::wstring managedModelsPath;
    std::wstring hrtfAssetsPath;
    std::wstring outputsPath;
    std::wstring logsPath;
    bool loadFullModelInventoryInSettings = false;
    ShellThemeInteractionState themeInteractionState;
    ShellThemeCoordinator themeCoordinator;
    ShellSettingsCoordinator settingsCoordinator;
    ShellSettingsStore settingsStore;
    ShellStartupCoordinator startupCoordinator;
};
} // namespace Stereo2Spatial
