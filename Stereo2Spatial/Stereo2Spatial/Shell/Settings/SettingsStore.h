#pragma once

#include <string>
#include <string_view>

namespace Stereo2Spatial
{
class ShellSettingsStore
{
  public:
    ShellSettingsStore() = default;
    explicit ShellSettingsStore(std::wstring namespacePrefix);

    [[nodiscard]] static std::wstring NormalizeNamespacePrefix(std::wstring_view prefix);
    [[nodiscard]] bool HasNamespacePrefix() const noexcept;

    [[nodiscard]] std::wstring StorageKey(std::wstring_view key) const;
    [[nodiscard]] bool LoadBoolean(std::wstring_view key, bool defaultValue) const;
    [[nodiscard]] double LoadDouble(std::wstring_view key, double defaultValue) const;
    [[nodiscard]] std::wstring LoadText(std::wstring_view key) const;

    void SaveBoolean(std::wstring_view key, bool value) const;
    void SaveDouble(std::wstring_view key, double value) const;
    void SaveText(std::wstring_view key, std::wstring_view value) const;
    void Clear(std::wstring_view key) const;

  private:
    std::wstring m_namespacePrefix;
};
} // namespace Stereo2Spatial
