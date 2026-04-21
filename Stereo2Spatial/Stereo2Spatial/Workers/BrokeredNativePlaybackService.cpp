#include "pch.h"

#include "BrokeredNativePlaybackService.Internal.h"

namespace Stereo2Spatial::PlaybackBrokerDetail
{
std::wstring QuoteCommandLineArgument(std::wstring_view const argument)
{
    std::wstring quoted;
    quoted.push_back(L'"');
    for (wchar_t character : argument)
    {
        if (character == L'"')
        {
            quoted.append(L"\\\"");
        }
        else
        {
            quoted.push_back(character);
        }
    }
    quoted.push_back(L'"');
    return quoted;
}

std::wstring BuildPlaybackWorkerCommandLine(
    std::wstring_view const executablePath)
{
    std::wstring commandLine = QuoteCommandLineArgument(executablePath);
    commandLine.append(L" ");
    commandLine.append(kPlaybackWorkerFlag);
    return commandLine;
}

std::wstring CurrentExecutablePath()
{
    std::wstring path(MAX_PATH, L'\0');
    for (;;)
    {
        auto const written = ::GetModuleFileNameW(
            nullptr,
            path.data(),
            static_cast<DWORD>(path.size()));
        if (written == 0)
        {
            throw std::runtime_error(
                "Resolving the current executable path failed.");
        }

        if (written < path.size() - 1)
        {
            path.resize(written);
            return path;
        }

        path.resize(path.size() * 2);
    }
}

std::wstring ReadEnvironmentVariable(std::wstring_view const name)
{
    auto const requiredSize =
        ::GetEnvironmentVariableW(name.data(), nullptr, 0);
    if (requiredSize == 0)
    {
        return {};
    }

    std::wstring value(requiredSize - 1, L'\0');
    auto const written = ::GetEnvironmentVariableW(
        name.data(),
        value.data(),
        requiredSize);
    if (written == 0 || written >= requiredSize)
    {
        return {};
    }

    return value;
}

std::wstring ResolvePlaybackWorkerExecutablePath()
{
#if defined(STEREO2SPATIAL_INTERNAL_AUTOMATION) || defined(STEREO2SPATIAL_UNIT_TESTS)
    auto const overridePath =
        ReadEnvironmentVariable(kPlaybackWorkerExecutableOverrideEnv);
    if (!overridePath.empty())
    {
        return overridePath;
    }
#endif

    return CurrentExecutablePath();
}

std::wstring NarrowToWideLossy(std::string_view const value)
{
    auto const wide = winrt::to_hstring(value);
    return std::wstring(wide.c_str(), wide.size());
}

std::optional<std::string> JsonStringValue(
    nlohmann::json const& message,
    char const* const key)
{
    auto const entry = message.find(key);
    if (entry == message.end() || !entry->is_string())
    {
        return std::nullopt;
    }

    return entry->get<std::string>();
}

std::optional<uint64_t> JsonUInt64Value(
    nlohmann::json const& message,
    char const* const key)
{
    auto const entry = message.find(key);
    if (entry == message.end() || !entry->is_number_unsigned())
    {
        return std::nullopt;
    }

    return entry->get<uint64_t>();
}
} // namespace Stereo2Spatial::PlaybackBrokerDetail

namespace Stereo2Spatial
{
BrokeredNativePlaybackService::BrokeredNativePlaybackService() : m_impl(std::make_shared<Impl>())
{
}

BrokeredNativePlaybackService::~BrokeredNativePlaybackService() = default;

void BrokeredNativePlaybackService::Play(
    NativePlaybackRequest const& request,
    NativePlaybackProgressCallback const& progressCallback,
    NativePlaybackCompletionCallback const& completionCallback)
{
    m_impl->Play(request, progressCallback, completionCallback);
}

void BrokeredNativePlaybackService::Stop()
{
    m_impl->Stop();
}

void BrokeredNativePlaybackService::Pause()
{
    m_impl->Pause();
}

void BrokeredNativePlaybackService::Resume()
{
    m_impl->Resume();
}

void BrokeredNativePlaybackService::SeekToSeconds(double const positionSeconds)
{
    m_impl->SeekToSeconds(positionSeconds);
}

void BrokeredNativePlaybackService::SwapComparisonSides()
{
    m_impl->SwapComparisonSides();
}

void BrokeredNativePlaybackService::SetVolume(double const volume)
{
    m_impl->SetVolume(volume);
}

void BrokeredNativePlaybackService::SetComparisonChannelVolumes(
    double const leftVolume,
    double const rightVolume)
{
    m_impl->SetComparisonChannelVolumes(leftVolume, rightVolume);
}

double BrokeredNativePlaybackService::Volume() const
{
    return m_impl->Volume();
}

bool BrokeredNativePlaybackService::IsPlaying() const
{
    return m_impl->IsPlaying();
}

bool BrokeredNativePlaybackService::IsPaused() const
{
    return m_impl->IsPaused();
}

bool BrokeredNativePlaybackService::IsComparisonPlaybackActive() const
{
    return m_impl->IsComparisonPlaybackActive();
}
} // namespace Stereo2Spatial
