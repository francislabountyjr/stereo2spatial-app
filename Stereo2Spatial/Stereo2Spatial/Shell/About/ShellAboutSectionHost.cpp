#include "pch.h"

#include "Shell/About/ShellAboutSectionHost.h"
#include "ShellAboutSectionHost.g.cpp"

#include "Shell/About/AboutWorkflow.h"
#include "Shell/Infrastructure/ShellBindableOwnerUtilities.h"

#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Services.Store.h>
#include <winrt/Windows.System.h>

using namespace winrt;
using namespace Windows::ApplicationModel;
using namespace Windows::Foundation;
using namespace Windows::Services::Store;
using namespace Windows::System;

namespace winrt::Stereo2Spatial::implementation
{
namespace
{
[[nodiscard]] std::wstring CurrentPackageIdentityName()
{
    try
    {
        return std::wstring(Package::Current().Id().Name());
    }
    catch (...)
    {
        return {};
    }
}

[[nodiscard]] hstring CurrentPackageVersionSummary()
{
    try
    {
        auto const version = Package::Current().Id().Version();
        return hstring{
            ::Stereo2Spatial::BuildShellAboutVersionSummary(
                version.Major,
                version.Minor,
                version.Build,
                version.Revision)};
    }
    catch (...)
    {
        return hstring{L"Version unavailable"};
    }
}
} // namespace

ShellAboutSectionHost::ShellAboutSectionHost()
    : m_appVersionSummary(CurrentPackageVersionSummary())
{
    m_checkForUpdatesSupported =
        ::Stereo2Spatial::ShellAboutPackageSupportsStoreUpdateChecks(CurrentPackageIdentityName());
    m_updateStatusSummary = hstring{
        std::wstring{
            m_checkForUpdatesSupported
                ? ::Stereo2Spatial::kShellAboutInitialUpdateCheckSummary
                : ::Stereo2Spatial::kShellAboutUnsupportedUpdateCheckSummary}};
}

hstring ShellAboutSectionHost::AppVersionSummary() const
{
    return m_appVersionSummary;
}

hstring ShellAboutSectionHost::UpdateStatusSummary() const
{
    return m_updateStatusSummary;
}

bool ShellAboutSectionHost::CanCheckForUpdates() const noexcept
{
    return m_checkForUpdatesSupported && !m_isCheckingForUpdates;
}

bool ShellAboutSectionHost::IsCheckingForUpdates() const noexcept
{
    return m_isCheckingForUpdates;
}

void ShellAboutSectionHost::OnCheckForUpdatesClick(
    Windows::Foundation::IInspectable const&,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    if (!CanCheckForUpdates())
    {
        return;
    }

    CheckForUpdatesAsync();
}

void ShellAboutSectionHost::OnOpenExternalLinkClick(
    Windows::Foundation::IInspectable const& sender,
    Microsoft::UI::Xaml::RoutedEventArgs const&)
{
    auto const element = sender.try_as<Microsoft::UI::Xaml::FrameworkElement>();
    if (!element)
    {
        return;
    }

    auto const tag = unbox_value_or<hstring>(element.Tag(), L"");
    if (tag.empty())
    {
        return;
    }

    OpenExternalLinkAsync(tag.c_str());
}

event_token ShellAboutSectionHost::PropertyChanged(
    Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
{
    return ::Stereo2Spatial::AddShellBindablePropertyChangedHandler(m_propertyChanged, handler);
}

void ShellAboutSectionHost::PropertyChanged(event_token const& token) noexcept
{
    ::Stereo2Spatial::RemoveShellBindablePropertyChangedHandler(m_propertyChanged, token);
}

void ShellAboutSectionHost::FinishUpdateCheck(hstring const& statusSummary)
{
    m_isCheckingForUpdates = false;
    m_updateStatusSummary = statusSummary;
    ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
        *this,
        m_propertyChanged,
        kUpdateStatePropertyNames);
}

fire_and_forget ShellAboutSectionHost::OpenExternalLinkAsync(std::wstring tag)
{
    auto lifetime = get_strong();

    auto const link = ::Stereo2Spatial::ResolveShellAboutLinkDefinition(tag);
    if (!link.has_value())
    {
        co_return;
    }

    try
    {
        (void)co_await Launcher::LaunchUriAsync(Uri{hstring{std::wstring{link->uri}}});
    }
    catch (...)
    {
    }
}

fire_and_forget ShellAboutSectionHost::CheckForUpdatesAsync()
{
    auto lifetime = get_strong();
    apartment_context ui;
    hstring statusSummary{std::wstring{::Stereo2Spatial::kShellAboutUpdateCheckFailureSummary}};
    bool shouldLaunchStore = false;
    Windows::Foundation::Uri targetUri{nullptr};

    m_isCheckingForUpdates = true;
    m_updateStatusSummary = hstring{std::wstring{::Stereo2Spatial::kShellAboutUpdateCheckInProgressSummary}};
    ::Stereo2Spatial::RaiseShellBindablePropertyChanges(
        *this,
        m_propertyChanged,
        kUpdateStatePropertyNames);

    try
    {
        auto const storeContext = StoreContext::GetDefault();
        auto const updates = co_await storeContext.GetAppAndOptionalStorePackageUpdatesAsync();
        if (updates.Size() == 0)
        {
            statusSummary = hstring{std::wstring{::Stereo2Spatial::kShellAboutUpToDateSummary}};
        }
        else
        {
            auto const productResult = co_await storeContext.GetStoreProductForCurrentAppAsync();
            std::wstring storeId;
            if (auto const product = productResult.Product())
            {
                storeId = product.StoreId().c_str();
            }

            targetUri = storeId.empty()
                            ? ::Stereo2Spatial::BuildShellAboutStoreUpdatesLaunchUri()
                            : ::Stereo2Spatial::BuildShellAboutStoreProductLaunchUri(storeId);
            shouldLaunchStore = true;
            statusSummary = hstring{std::wstring{::Stereo2Spatial::kShellAboutUpdateAvailableOpenStoreSummary}};
        }
    }
    catch (...)
    {
        shouldLaunchStore = false;
        statusSummary = hstring{std::wstring{::Stereo2Spatial::kShellAboutUpdateCheckFailureSummary}};
    }

    co_await ui;

    if (shouldLaunchStore)
    {
        bool launched = false;
        try
        {
            launched = co_await Launcher::LaunchUriAsync(targetUri);
        }
        catch (...)
        {
            launched = false;
        }

        statusSummary = hstring{
            std::wstring{
                launched
                    ? ::Stereo2Spatial::kShellAboutUpdateAvailableOpeningStoreSummary
                    : ::Stereo2Spatial::kShellAboutUpdateAvailableOpenStoreSummary}};
    }

    FinishUpdateCheck(statusSummary);
}
} // namespace winrt::Stereo2Spatial::implementation
