#pragma once

#include <exception>
#include <string>
#include <system_error>

#include <winrt/base.h>

namespace Stereo2Spatial
{
inline std::wstring ToWideMessage(std::exception const& error)
{
    auto const message = winrt::to_hstring(error.what());
    return std::wstring(message.c_str(), message.size());
}

inline std::wstring ToWideMessage(std::error_code const& error)
{
    return ToWideMessage(std::system_error(error));
}
} // namespace Stereo2Spatial
