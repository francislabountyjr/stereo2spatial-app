#include "Backend/Audio/AudioFile.h"

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace
{
std::wstring Lowercase(std::wstring value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](wchar_t character)
        {
            return static_cast<wchar_t>(::towlower(character));
        });
    return value;
}

bool ContainsToken(std::wstring const& value, std::wstring_view token)
{
    return value.find(std::wstring(token)) != std::wstring::npos;
}

std::string NarrowAscii(std::wstring_view value)
{
    std::string result;
    result.reserve(value.size());
    for (wchar_t character : value)
    {
        if (character > 0x7F)
        {
            throw std::runtime_error("Test audio extension contained a non-ASCII character.");
        }

        result.push_back(static_cast<char>(character));
    }

    return result;
}

std::size_t StubFrameCountForPath(std::filesystem::path const& path, uint32_t sampleRate)
{
    auto const stem = Lowercase(path.stem().wstring());
    if (ContainsToken(stem, L"short"))
    {
        return static_cast<std::size_t>(sampleRate) * 30;
    }
    if (ContainsToken(stem, L"epic"))
    {
        return static_cast<std::size_t>(sampleRate) * 3600;
    }
    if (ContainsToken(stem, L"long"))
    {
        return static_cast<std::size_t>(sampleRate) * 600;
    }

    return static_cast<std::size_t>(sampleRate) * 120;
}

void ThrowIfFrameLimitExceeded(
    std::size_t actualFrameCount,
    std::optional<std::size_t> const& maxFrameCount)
{
    if (!maxFrameCount.has_value() || actualFrameCount <= *maxFrameCount)
    {
        return;
    }

    std::ostringstream stream;
    stream << "Audio file exceeded the supported decode limit of "
           << *maxFrameCount
           << " frames.";
    throw std::runtime_error(stream.str());
}
} // namespace

namespace s2s::audio
{
AudioFileProbe ProbeAudioFile(
    const std::filesystem::path& path,
    const AudioFileProbeOptions& options)
{
    if (!std::filesystem::exists(path))
    {
        throw std::runtime_error("Missing test audio file.");
    }

    {
        std::ifstream stream(path, std::ios::binary);
        std::string prefix(16, '\0');
        stream.read(prefix.data(), static_cast<std::streamsize>(prefix.size()));
        prefix.resize(static_cast<size_t>(stream.gcount()));
        if (prefix.find("probe-fail") != std::string::npos)
        {
            throw std::runtime_error("Intentional test probe failure.");
        }
    }

    AudioFileProbe probe;
    probe.canonicalPath = std::filesystem::weakly_canonical(path);
    probe.formatName = "stub";
    probe.title = path.stem().wstring();
    probe.artist = L"Test Artist";
    probe.albumTitle = L"Test Album";
    probe.albumArtist = L"Test Album Artist";
    probe.trackNumber = 1;
    probe.sampleRate = 48000;
    probe.channelCount = 2;

    auto const stem = Lowercase(path.stem().wstring());
    if (stem.find(L"probe-fail") != std::wstring::npos ||
        stem.find(L"corrupt") != std::wstring::npos)
    {
        throw std::runtime_error("Intentional test probe failure.");
    }

    auto const extension = Lowercase(path.extension().wstring());
    if (extension == L".mp3")
    {
        probe.sampleRate = 44100;
    }
    else if (extension != L".wav" && extension != L".flac" && extension != L".ogg" &&
             extension != L".m4a" && extension != L".aac" && extension != L".aif" &&
             extension != L".aiff" && extension != L".wma")
    {
        throw std::runtime_error("Unsupported test audio extension.");
    }

    auto const frameCount = StubFrameCountForPath(path, probe.sampleRate);
    if (!ContainsToken(stem, L"unknown-duration"))
    {
        ThrowIfFrameLimitExceeded(frameCount, options.maxFrameCount);
        probe.frameCount = frameCount;
        probe.durationSeconds =
            static_cast<double>(probe.frameCount) / static_cast<double>(probe.sampleRate);
        return probe;
    }

    if (options.allowFrameCountingDecodeFallback)
    {
        ThrowIfFrameLimitExceeded(frameCount, options.maxFrameCount);
        probe.frameCount = frameCount;
        probe.durationSeconds =
            static_cast<double>(probe.frameCount) / static_cast<double>(probe.sampleRate);
    }

    return probe;
}

AudioFileData ReadAudioFile(
    const std::filesystem::path& path,
    const AudioFileLoadOptions& options)
{
    if (!std::filesystem::exists(path))
    {
        throw std::runtime_error("Missing test audio file.");
    }

    auto const canonicalPath = std::filesystem::weakly_canonical(path);
    auto const stem = Lowercase(path.stem().wstring());
    auto const extension = Lowercase(path.extension().wstring());

    AudioFileData audio;
    audio.canonicalPath = canonicalPath;
    audio.formatName = extension.empty() ? "stub" : NarrowAscii(std::wstring_view(extension).substr(1));
    audio.sampleRate = options.targetSampleRate.value_or(extension == L".mp3" ? 44100u : 48000u);
    audio.channelCount = ContainsToken(stem, L"mono") ? 1 : 2;
    if (options.maxChannels > 0 && audio.channelCount > options.maxChannels)
    {
        throw std::runtime_error(
            "Audio file has " + std::to_string(audio.channelCount) +
            " channels but the current path accepts at most " +
            std::to_string(options.maxChannels));
    }

    audio.frameCount = StubFrameCountForPath(path, audio.sampleRate);
    ThrowIfFrameLimitExceeded(audio.frameCount, options.maxFrameCount);
    audio.interleavedSamples.assign(
        audio.frameCount * static_cast<std::size_t>(audio.channelCount),
        0.0f);
    return audio;
}
} // namespace s2s::audio
