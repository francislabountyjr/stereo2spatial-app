#pragma once

#include <winrt/base.h>

namespace Stereo2Spatial
{
template <typename THost, typename TImplementation, typename TConfigure>
void TryConfigureShellHost(
    THost const& host,
    TConfigure&& configure)
{
    if (!host)
    {
        return;
    }

    std::forward<TConfigure>(configure)(*winrt::get_self<TImplementation>(host));
}

template <typename THost, typename TImplementation, typename TConfigure>
THost EnsureConfiguredShellHost(
    THost& host,
    TConfigure&& configure)
{
    if (!host)
    {
        host = winrt::make<TImplementation>();
    }

    std::forward<TConfigure>(configure)(*winrt::get_self<TImplementation>(host));
    return host;
}

template <typename THost, typename TImplementation, typename TOwner>
void TryAttachOwnedShellHost(
    THost const& host,
    winrt::weak_ref<TOwner> const& owner)
{
    if (!host)
    {
        return;
    }

    winrt::get_self<TImplementation>(host)->AttachOwner(owner);
}

template <typename THost, typename TImplementation, typename TOwner>
THost EnsureOwnedShellHost(
    THost& host,
    winrt::weak_ref<TOwner> const& owner)
{
    return EnsureConfiguredShellHost<THost, TImplementation>(
        host,
        [&owner](auto& implementation)
        {
            implementation.AttachOwner(owner);
        });
}
} // namespace Stereo2Spatial
