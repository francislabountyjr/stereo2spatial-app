#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>

#include <winrt/Windows.Foundation.h>

namespace Stereo2Spatial
{
struct ShellAboutLinkDefinition
{
    std::wstring_view tag;
    std::wstring_view label;
    std::wstring_view uri;
};

inline constexpr std::wstring_view kShellAboutAppTitle = L"Stereo2Spatial";
inline constexpr std::wstring_view kShellAboutAppDescription =
    L"Stereo2Spatial is a Windows desktop app for spatial audio playback and stereo-to-spatial AI conversion.";
inline constexpr std::wstring_view kShellAboutStorePackageIdentityName = L"FrancisLaBounty.Stereo2Spatial";
inline constexpr std::wstring_view kShellAboutDevPackageIdentityName = L"Stereo2Spatial.Dev";
inline constexpr std::wstring_view kShellAboutAutomationPackageIdentityName = L"Stereo2Spatial.Automation";
inline constexpr std::wstring_view kShellAboutInitialUpdateCheckSummary =
    L"Check Microsoft Store for updates to this app.";
inline constexpr std::wstring_view kShellAboutUnsupportedUpdateCheckSummary =
    L"Microsoft Store update checks are available only in the public Store build.";
inline constexpr std::wstring_view kShellAboutUpdateCheckInProgressSummary =
    L"Checking Microsoft Store for updates...";
inline constexpr std::wstring_view kShellAboutUpToDateSummary =
    L"You're on the latest version available in Microsoft Store.";
inline constexpr std::wstring_view kShellAboutUpdateAvailableOpeningStoreSummary =
    L"An update is available. Opening Microsoft Store...";
inline constexpr std::wstring_view kShellAboutUpdateAvailableOpenStoreSummary =
    L"An update is available. Open Microsoft Store to update Stereo2Spatial.";
inline constexpr std::wstring_view kShellAboutUpdateCheckFailureSummary =
    L"Couldn't check Microsoft Store for updates right now.";
inline constexpr std::array<ShellAboutLinkDefinition, 7> kShellAboutLinkDefinitions{{
    {L"creator", L"Francis LaBounty", L"https://francislabounty.com"},
    {L"github_profile", L"GitHub", L"https://github.com/francislabountyjr/"},
    {L"model_repo", L"Model Repo", L"https://github.com/francislabountyjr/stereo2spatial"},
    {L"app_repo", L"App Repo", L"https://github.com/francislabountyjr/stereo2spatial-app"},
    {L"huggingface_v2", L"V2 Model on Hugging Face", L"https://huggingface.co/francislabounty/stereo2spatial-v2-binaural"},
    {L"app_docs", L"App Docs", L"https://stereo2spatial.francislabounty.com/docs"},
    {L"case_study", L"Case Study", L"https://francislabounty.com/blog/stereo2spatial"},
}};

[[nodiscard]] inline constexpr auto ShellAboutLinkDefinitions() noexcept
    -> std::array<ShellAboutLinkDefinition, 7> const&
{
    return kShellAboutLinkDefinitions;
}

[[nodiscard]] inline std::optional<ShellAboutLinkDefinition> ResolveShellAboutLinkDefinition(
    std::wstring_view const tag) noexcept
{
    for (auto const& definition : ShellAboutLinkDefinitions())
    {
        if (definition.tag == tag)
        {
            return definition;
        }
    }

    return std::nullopt;
}

[[nodiscard]] inline bool ShellAboutPackageSupportsStoreUpdateChecks(
    std::wstring_view const packageIdentityName) noexcept
{
    return !packageIdentityName.empty() &&
           packageIdentityName != kShellAboutDevPackageIdentityName &&
           packageIdentityName != kShellAboutAutomationPackageIdentityName;
}

[[nodiscard]] inline std::wstring BuildShellAboutVersionSummary(
    uint16_t const major,
    uint16_t const minor,
    uint16_t const build,
    uint16_t const revision)
{
    return L"Version " +
           std::to_wstring(major) + L"." +
           std::to_wstring(minor) + L"." +
           std::to_wstring(build) + L"." +
           std::to_wstring(revision);
}

[[nodiscard]] inline winrt::Windows::Foundation::Uri BuildShellAboutStoreProductLaunchUri(
    std::wstring_view const storeId)
{
    return winrt::Windows::Foundation::Uri{
        winrt::hstring{std::wstring(L"ms-windows-store://pdp/?ProductId=") + std::wstring(storeId)}};
}

[[nodiscard]] inline winrt::Windows::Foundation::Uri BuildShellAboutStoreUpdatesLaunchUri()
{
    return winrt::Windows::Foundation::Uri{winrt::hstring{L"ms-windows-store://downloadsandupdates"}};
}
} // namespace Stereo2Spatial
