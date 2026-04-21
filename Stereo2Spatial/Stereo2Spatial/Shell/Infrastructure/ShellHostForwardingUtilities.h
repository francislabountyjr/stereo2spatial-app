#pragma once

#include <utility>

#include <winrt/base.h>

namespace Stereo2Spatial
{
template <typename TImplementation, typename THost, typename TMethod, typename... TArgs>
void ForwardToShellHost(
    THost const& host,
    TMethod method,
    TArgs&&... args)
{
    if (!host)
    {
        return;
    }

    auto& implementation = *winrt::get_self<TImplementation>(host);
    (implementation.*method)(std::forward<TArgs>(args)...);
}
} // namespace Stereo2Spatial
