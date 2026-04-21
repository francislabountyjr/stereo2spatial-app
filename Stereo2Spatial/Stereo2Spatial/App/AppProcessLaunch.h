#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial
{
struct AppProcessLaunchOptions
{
    bool runGenerationWorker = false;
    std::wstring generationWorkerCancelEventName;
    bool runPlaybackWorker = false;
};

std::vector<std::wstring> TokenizeProcessCommandLine(std::wstring_view commandLine);
AppProcessLaunchOptions ParseAppProcessLaunchOptions(std::wstring_view commandLine);
} // namespace Stereo2Spatial
