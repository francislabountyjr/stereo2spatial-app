#pragma once

#include <string>

namespace Stereo2Spatial
{
// Packaged UI automation can override launch-time state only in internal automation builds.
// Each override set must use an isolated state root and settings namespace so tests never
// reuse the developer or Store-backed package state.
struct LaunchOverrides
{
    std::wstring stateRootPath;
    std::wstring settingsNamespace;
    std::wstring windowTitleSuffix;
    std::wstring themeTextStrongHex;
    std::wstring themeTextMutedHex;
    bool disableQueueWorker = false;
    bool simulatePlayback = false;
    bool simulateGeneration = false;
};

void SetLaunchOverrides(LaunchOverrides const& overrides);
LaunchOverrides GetLaunchOverrides();
} // namespace Stereo2Spatial
