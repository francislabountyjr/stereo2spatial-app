#pragma once

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>

#include <winrt/Microsoft.UI.Xaml.Data.h>
#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
using ShellBindablePropertyChangedHandler =
    winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventHandler;

inline winrt::event_token AddShellBindablePropertyChangedHandler(
    winrt::event<ShellBindablePropertyChangedHandler>& propertyChanged,
    ShellBindablePropertyChangedHandler const& handler)
{
    return propertyChanged.add(handler);
}

inline void RemoveShellBindablePropertyChangedHandler(
    winrt::event<ShellBindablePropertyChangedHandler>& propertyChanged,
    winrt::event_token const& token) noexcept
{
    propertyChanged.remove(token);
}

template <typename THost>
void RaiseShellBindablePropertyChanged(
    THost& host,
    winrt::event<ShellBindablePropertyChangedHandler>& propertyChanged,
    std::wstring_view propertyName)
{
    if (!propertyChanged)
    {
        return;
    }

    propertyChanged(
        host,
        winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{
            winrt::hstring{propertyName}});
}

template <typename THost, size_t PropertyCount>
void RaiseShellBindablePropertyChanges(
    THost& host,
    winrt::event<ShellBindablePropertyChangedHandler>& propertyChanged,
    std::array<std::wstring_view, PropertyCount> const& propertyNames)
{
    for (auto const propertyName : propertyNames)
    {
        RaiseShellBindablePropertyChanged(host, propertyChanged, propertyName);
    }
}

template <typename TOwner>
void DetachShellBindableOwner(
    winrt::weak_ref<TOwner>& ownerStorage,
    winrt::event_token& ownerPropertyChangedToken) noexcept
{
    if (auto const owner = ownerStorage.get())
    {
        try
        {
            owner->PropertyChanged(ownerPropertyChangedToken);
        }
        catch (...)
        {
        }
    }

    ownerStorage = nullptr;
    ownerPropertyChangedToken = {};
}

template <typename THost, size_t PropertyCount>
void HandleShellBindablePropertySourceChanged(
    THost& host,
    winrt::event<ShellBindablePropertyChangedHandler>& propertyChanged,
    winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const& args,
    std::array<std::wstring_view, PropertyCount> const& propertyNames)
{
    auto const propertyName = args.PropertyName();
    if (propertyName.empty())
    {
        RaiseShellBindablePropertyChanges(host, propertyChanged, propertyNames);
        return;
    }

    auto const value = std::wstring_view{propertyName};
    if (std::find(propertyNames.begin(), propertyNames.end(), value) != propertyNames.end())
    {
        RaiseShellBindablePropertyChanged(host, propertyChanged, value);
    }
}

template <typename THost, size_t PropertyCount>
void HandleShellBindableOwnerPropertyChanged(
    THost& host,
    winrt::event<ShellBindablePropertyChangedHandler>& propertyChanged,
    winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const& args,
    std::array<std::wstring_view, PropertyCount> const& propertyNames)
{
    HandleShellBindablePropertySourceChanged(
        host,
        propertyChanged,
        args,
        propertyNames);
}

template <typename TSource>
void DetachShellBindablePropertySource(
    std::weak_ptr<TSource>& sourceStorage,
    winrt::event_token& sourcePropertyChangedToken) noexcept
{
    if (auto const source = sourceStorage.lock())
    {
        try
        {
            source->PropertyChanged(sourcePropertyChangedToken);
        }
        catch (...)
        {
        }
    }

    sourceStorage.reset();
    sourcePropertyChangedToken = {};
}

template <typename THost, typename TSource, size_t PropertyCount>
void AttachShellBindablePropertySource(
    THost& host,
    std::weak_ptr<TSource>& sourceStorage,
    winrt::event_token& sourcePropertyChangedToken,
    winrt::event<ShellBindablePropertyChangedHandler>& propertyChanged,
    std::shared_ptr<TSource> const& source,
    std::array<std::wstring_view, PropertyCount> const& propertyNames)
{
    auto const currentSource = sourceStorage.lock();
    if (currentSource == source)
    {
        return;
    }

    DetachShellBindablePropertySource(sourceStorage, sourcePropertyChangedToken);
    sourceStorage = source;
    if (source)
    {
        sourcePropertyChangedToken = source->PropertyChanged(
            [&host, &propertyChanged, propertyNames](
                winrt::Windows::Foundation::IInspectable const&,
                winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const& args)
            {
                HandleShellBindablePropertySourceChanged(
                    host,
                    propertyChanged,
                    args,
                    propertyNames);
            });
    }

    RaiseShellBindablePropertyChanges(host, propertyChanged, propertyNames);
}

template <typename THost, typename TOwner, size_t PropertyCount>
void AttachShellBindableOwner(
    THost& host,
    winrt::weak_ref<TOwner>& ownerStorage,
    winrt::event_token& ownerPropertyChangedToken,
    winrt::event<ShellBindablePropertyChangedHandler>& propertyChanged,
    winrt::weak_ref<TOwner> owner,
    std::array<std::wstring_view, PropertyCount> const& propertyNames)
{
    auto const currentOwner = ownerStorage.get();
    auto const nextOwner = owner.get();
    if (currentOwner == nextOwner)
    {
        return;
    }

    DetachShellBindableOwner(ownerStorage, ownerPropertyChangedToken);
    ownerStorage = std::move(owner);
    if (auto const attachedOwner = ownerStorage.get())
    {
        ownerPropertyChangedToken = attachedOwner->PropertyChanged(
            [&host, &propertyChanged, propertyNames](
                winrt::Windows::Foundation::IInspectable const&,
                winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs const& args)
            {
                HandleShellBindableOwnerPropertyChanged(
                    host,
                    propertyChanged,
                    args,
                    propertyNames);
            });
    }

    RaiseShellBindablePropertyChanges(host, propertyChanged, propertyNames);
}
} // namespace Stereo2Spatial
