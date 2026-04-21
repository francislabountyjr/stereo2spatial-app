#include "Shell/Settings/SettingsStore.h"

#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>

namespace Stereo2Spatial
{
ShellSettingsStore::ShellSettingsStore(std::wstring namespacePrefix)
    : m_namespacePrefix(NormalizeNamespacePrefix(namespacePrefix))
{
}

std::wstring ShellSettingsStore::NormalizeNamespacePrefix(std::wstring_view prefix)
{
    auto normalized = std::wstring(prefix);
    while (!normalized.empty() &&
           (normalized.back() == L'.' || normalized.back() == L':' || normalized.back() == L' '))
    {
        normalized.pop_back();
    }

    return normalized.empty() ? std::wstring{} : normalized + L".";
}

bool ShellSettingsStore::HasNamespacePrefix() const noexcept
{
    return !m_namespacePrefix.empty();
}

std::wstring ShellSettingsStore::StorageKey(std::wstring_view key) const
{
    return m_namespacePrefix + std::wstring(key);
}

bool ShellSettingsStore::LoadBoolean(std::wstring_view key, bool defaultValue) const
{
    auto const values = winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values();
    auto const stored = values.TryLookup(winrt::hstring{StorageKey(key)});
    if (!stored)
    {
        return defaultValue;
    }

    return winrt::unbox_value_or<bool>(stored, defaultValue);
}

double ShellSettingsStore::LoadDouble(std::wstring_view key, double defaultValue) const
{
    auto const values = winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values();
    auto const stored = values.TryLookup(winrt::hstring{StorageKey(key)});
    if (!stored)
    {
        return defaultValue;
    }

    return winrt::unbox_value_or<double>(stored, defaultValue);
}

std::wstring ShellSettingsStore::LoadText(std::wstring_view key) const
{
    auto const values = winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values();
    auto const stored = values.TryLookup(winrt::hstring{StorageKey(key)});
    if (!stored)
    {
        return {};
    }

    return std::wstring(winrt::unbox_value_or<winrt::hstring>(stored, L""));
}

void ShellSettingsStore::SaveBoolean(std::wstring_view key, bool value) const
{
    winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values().Insert(
        winrt::hstring{StorageKey(key)},
        winrt::box_value(value));
}

void ShellSettingsStore::SaveDouble(std::wstring_view key, double value) const
{
    winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values().Insert(
        winrt::hstring{StorageKey(key)},
        winrt::box_value(value));
}

void ShellSettingsStore::SaveText(std::wstring_view key, std::wstring_view value) const
{
    if (value.empty())
    {
        Clear(key);
        return;
    }

    winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values().Insert(
        winrt::hstring{StorageKey(key)},
        winrt::box_value(winrt::hstring{value}));
}

void ShellSettingsStore::Clear(std::wstring_view key) const
{
    auto const values = winrt::Windows::Storage::ApplicationData::Current().LocalSettings().Values();
    auto const storageKey = winrt::hstring{StorageKey(key)};
    if (values.HasKey(storageKey))
    {
        values.Remove(storageKey);
    }
}
} // namespace Stereo2Spatial
