#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>

namespace Stereo2Spatial::Tests
{
class TemporaryDirectory
{
  public:
    explicit TemporaryDirectory(std::wstring_view label);
    ~TemporaryDirectory();

    TemporaryDirectory(TemporaryDirectory const&) = delete;
    TemporaryDirectory& operator=(TemporaryDirectory const&) = delete;

    [[nodiscard]] std::filesystem::path const& Path() const noexcept;

  private:
    std::filesystem::path m_path;
};

class ScopedEnvironmentVariable
{
  public:
    ScopedEnvironmentVariable(std::wstring_view name, std::wstring_view value);
    ~ScopedEnvironmentVariable();

    ScopedEnvironmentVariable(ScopedEnvironmentVariable const&) = delete;
    ScopedEnvironmentVariable& operator=(ScopedEnvironmentVariable const&) = delete;

  private:
    std::wstring m_name;
    std::wstring m_previousValue;
    bool m_hadPreviousValue = false;
};

void EnsureFile(std::filesystem::path const& path, std::string_view contents = "test");
void EnsureBinaryFile(
    std::filesystem::path const& path,
    unsigned char const* bytes,
    size_t byteCount);
void EnsureStereoPcm16WaveFile(
    std::filesystem::path const& path,
    uint32_t sampleRate = 48000,
    double durationSeconds = 10.0);
void EnsureValidModelBundle(std::filesystem::path const& bundleRoot);
void EnsureValidWaveformModelBundle(std::filesystem::path const& bundleRoot);
} // namespace Stereo2Spatial::Tests
