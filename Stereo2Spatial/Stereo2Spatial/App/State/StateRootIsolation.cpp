#include "pch.h"

#include "App/State/StateRootIsolation.h"

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <filesystem>
#include <stdexcept>
#include <string>

#include <winrt/Windows.Storage.h>
#include <winrt/base.h>

using namespace winrt;
using namespace Windows::Storage;

namespace
{
namespace fs = std::filesystem;

constexpr std::wstring_view kPrimaryInstanceKey = L"main";
constexpr std::wstring_view kStateRootLeasePrefix = L"Local\\Stereo2Spatial.StateRoot.";
constexpr uint64_t kFnvOffsetBasis = 14695981039346656037ull;
constexpr uint64_t kFnvPrime = 1099511628211ull;

std::wstring Trimmed(std::wstring_view value)
{
    auto const start = value.find_first_not_of(L" \t\r\n");
    if (start == std::wstring_view::npos)
    {
        return {};
    }

    auto const end = value.find_last_not_of(L" \t\r\n");
    return std::wstring(value.substr(start, end - start + 1));
}

std::wstring Lowercased(std::wstring_view value)
{
    std::wstring normalized(value);
    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](wchar_t const character) noexcept
        {
            return static_cast<wchar_t>(std::towlower(character));
        });
    return normalized;
}

void TrimTrailingDirectorySeparators(std::wstring& pathText)
{
    while (!pathText.empty() &&
           (pathText.back() == L'\\' || pathText.back() == L'/'))
    {
        if (pathText.size() == 3 &&
            pathText[1] == L':' &&
            (pathText[2] == L'\\' || pathText[2] == L'/'))
        {
            break;
        }

        pathText.pop_back();
    }
}

uint64_t Fnv1a64(std::wstring_view value) noexcept
{
    uint64_t hash = kFnvOffsetBasis;
    for (auto const character : value)
    {
        auto const codeUnit = static_cast<uint16_t>(character);
        hash ^= static_cast<uint8_t>(codeUnit & 0xFF);
        hash *= kFnvPrime;
        hash ^= static_cast<uint8_t>((codeUnit >> 8) & 0xFF);
        hash *= kFnvPrime;
    }

    return hash;
}

std::wstring ToLowerHex(uint64_t value)
{
    static constexpr wchar_t kHexDigits[] = L"0123456789abcdef";

    std::wstring text(16, L'0');
    for (size_t index = 0; index < text.size(); ++index)
    {
        auto const shift = static_cast<unsigned>((text.size() - index - 1) * 4);
        text[index] = kHexDigits[(value >> shift) & 0x0F];
    }

    return text;
}

bool UsesAutomationOverrides(Stereo2Spatial::LaunchOverrides const& overrides)
{
    return !Trimmed(overrides.stateRootPath).empty() ||
           !Trimmed(overrides.settingsNamespace).empty() ||
           !Trimmed(overrides.windowTitleSuffix).empty() ||
           overrides.disableQueueWorker ||
           overrides.simulatePlayback ||
           overrides.simulateGeneration;
}

std::wstring BuildStateRootLeaseName(std::wstring_view normalizedStateRootPath)
{
    return std::wstring(kStateRootLeasePrefix) + ToLowerHex(Fnv1a64(Lowercased(normalizedStateRootPath)));
}

std::runtime_error MakeStateRootLeaseFailure()
{
    return std::runtime_error(Stereo2Spatial::StateRootContentionErrorMessageUtf8());
}
} // namespace

namespace Stereo2Spatial
{
std::wstring NormalizeStateRootPath(std::wstring_view stateRootPath)
{
    auto const trimmed = Trimmed(stateRootPath);
    if (trimmed.empty())
    {
        return {};
    }

    std::error_code error;
    auto normalizedPath = fs::path(trimmed).lexically_normal();
    if (!normalizedPath.is_absolute())
    {
        normalizedPath = fs::absolute(normalizedPath, error).lexically_normal();
    }

    auto normalizedText = error ? trimmed : normalizedPath.native();
    TrimTrailingDirectorySeparators(normalizedText);
    return normalizedText;
}

std::wstring ResolveStateRootPath(LaunchOverrides const& overrides)
{
    if (auto const overridePath = NormalizeStateRootPath(overrides.stateRootPath);
        !overridePath.empty())
    {
        return overridePath;
    }

    return std::wstring(ApplicationData::Current().LocalFolder().Path());
}

LaunchIsolationContract ResolveLaunchIsolationContract(LaunchOverrides const& overrides)
{
    LaunchIsolationContract contract;
    contract.usingAutomationOverrides = UsesAutomationOverrides(overrides);

    if (!contract.usingAutomationOverrides)
    {
        contract.resolvedStateRootPath = ResolveStateRootPath(overrides);
        contract.instanceKey = std::wstring(kPrimaryInstanceKey);
        return contract;
    }

    contract.resolvedStateRootPath = NormalizeStateRootPath(overrides.stateRootPath);
    if (contract.resolvedStateRootPath.empty())
    {
        throw std::runtime_error(
            "Automation launch overrides must define an isolated state root.");
    }

    if (Trimmed(overrides.settingsNamespace).empty())
    {
        throw std::runtime_error(
            "Automation launch overrides must define an isolated settings namespace.");
    }

    contract.instanceKey =
        std::wstring(L"state-root:") +
        ToLowerHex(Fnv1a64(Lowercased(contract.resolvedStateRootPath)));
    return contract;
}

StateRootLease::~StateRootLease()
{
    Reset();
}

StateRootLease::StateRootLease(StateRootLease&& other) noexcept
    : m_handle(other.m_handle), m_owned(other.m_owned)
{
    other.m_handle = nullptr;
    other.m_owned = false;
}

StateRootLease& StateRootLease::operator=(StateRootLease&& other) noexcept
{
    if (this == &other)
    {
        return *this;
    }

    Reset();
    m_handle = other.m_handle;
    m_owned = other.m_owned;
    other.m_handle = nullptr;
    other.m_owned = false;
    return *this;
}

StateRootLease StateRootLease::Acquire(std::wstring_view stateRootPath)
{
    auto const normalizedStateRootPath = NormalizeStateRootPath(stateRootPath);
    if (normalizedStateRootPath.empty())
    {
        throw std::runtime_error("The selected state root is invalid.");
    }

    auto const leaseName = BuildStateRootLeaseName(normalizedStateRootPath);
    auto const handle = ::CreateSemaphoreW(nullptr, 1, 1, leaseName.c_str());
    if (handle == nullptr)
    {
        throw std::runtime_error("Failed to create the state root lease.");
    }

    auto const waitResult = ::WaitForSingleObject(handle, 0);
    if (waitResult != WAIT_OBJECT_0)
    {
        ::CloseHandle(handle);
        if (waitResult == WAIT_TIMEOUT)
        {
            throw MakeStateRootLeaseFailure();
        }

        throw std::runtime_error("Failed to acquire the state root lease.");
    }

    StateRootLease lease;
    lease.m_handle = handle;
    lease.m_owned = true;
    return lease;
}

bool StateRootLease::IsHeld() const noexcept
{
    return m_handle != nullptr && m_owned;
}

void StateRootLease::Reset() noexcept
{
    if (m_handle != nullptr)
    {
        if (m_owned)
        {
            ::ReleaseSemaphore(m_handle, 1, nullptr);
            m_owned = false;
        }

        ::CloseHandle(m_handle);
        m_handle = nullptr;
    }
}
} // namespace Stereo2Spatial
