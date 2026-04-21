#pragma once

#include "App/LaunchOverrides.h"

#include <Windows.h>

#include <string>
#include <string_view>

#include <winrt/base.h>

namespace Stereo2Spatial
{
inline constexpr std::wstring_view kStateRootContentionErrorMessageText =
    L"The selected state root is already in use by another Stereo2Spatial instance. Concurrent access to the same state root is not supported.";

struct LaunchIsolationContract
{
    std::wstring resolvedStateRootPath;
    std::wstring instanceKey;
    bool usingAutomationOverrides = false;
};

std::wstring NormalizeStateRootPath(std::wstring_view stateRootPath);
std::wstring ResolveStateRootPath(LaunchOverrides const& overrides);
LaunchIsolationContract ResolveLaunchIsolationContract(LaunchOverrides const& overrides);
inline std::wstring StateRootContentionErrorMessage()
{
    return std::wstring(kStateRootContentionErrorMessageText);
}

inline std::string StateRootContentionErrorMessageUtf8()
{
    return winrt::to_string(winrt::hstring(kStateRootContentionErrorMessageText));
}

class StateRootLease
{
  public:
    StateRootLease() = default;
    ~StateRootLease();

    StateRootLease(StateRootLease const&) = delete;
    StateRootLease& operator=(StateRootLease const&) = delete;

    StateRootLease(StateRootLease&& other) noexcept;
    StateRootLease& operator=(StateRootLease&& other) noexcept;

    static StateRootLease Acquire(std::wstring_view stateRootPath);
    [[nodiscard]] bool IsHeld() const noexcept;

  private:
    void Reset() noexcept;

    HANDLE m_handle = nullptr;
    bool m_owned = false;
};
} // namespace Stereo2Spatial
