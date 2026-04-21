#include "pch.h"

#include "AppProcessLaunch.h"

#include <shellapi.h>

namespace
{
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

bool HasLaunchFlag(
    std::vector<std::wstring> const& arguments,
    std::wstring_view flag)
{
    for (auto const& token : arguments)
    {
        if (token == flag)
        {
            return true;
        }
    }

    return false;
}
} // namespace

namespace Stereo2Spatial
{
std::vector<std::wstring> TokenizeProcessCommandLine(std::wstring_view const commandLine)
{
    std::vector<std::wstring> tokens;
    if (commandLine.empty())
    {
        return tokens;
    }

    int argumentCount = 0;
    auto rawArguments = ::CommandLineToArgvW(
        std::wstring(commandLine).c_str(),
        &argumentCount);
    if (rawArguments == nullptr)
    {
        return tokens;
    }

    for (int index = 1; index < argumentCount; ++index)
    {
        tokens.emplace_back(rawArguments[index]);
    }

    ::LocalFree(rawArguments);
    return tokens;
}

AppProcessLaunchOptions ParseAppProcessLaunchOptions(std::wstring_view const commandLine)
{
    auto const tokens = TokenizeProcessCommandLine(commandLine);

    AppProcessLaunchOptions options;
    options.runGenerationWorker = HasLaunchFlag(tokens, L"--generation-worker");
    options.generationWorkerCancelEventName = ReadLaunchOption(
        tokens,
        L"--generation-worker-cancel-event");
    options.runPlaybackWorker = HasLaunchFlag(tokens, L"--playback-worker");
    return options;
}
} // namespace Stereo2Spatial
