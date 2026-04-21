#include "pch.h"

#include "Shell/Navigation/ShellChromeCommands.h"

#include "Shell/Navigation/ShellNavigationAdapter.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"
#include "Shell/Navigation/ShellSectionWorkflow.h"
#include "Shell/Catalog/ShellViewProjection.h"

using namespace winrt;

namespace
{
[[nodiscard]] bool HasValidRefreshInteractionContext(
    ::Stereo2Spatial::ShellRefreshInteractionContext const& context) noexcept
{
    return static_cast<bool>(context.buildRefreshSchedulerContext) &&
           static_cast<bool>(context.restartRefreshTimer) &&
           static_cast<bool>(context.updateActionSummary);
}
} // namespace

namespace Stereo2Spatial
{
void ShellChromeCommandAdapter::AttachNavigationAdapter(
    std::shared_ptr<ShellNavigationAdapter> const& navigationAdapter) noexcept
{
    m_navigationAdapter = navigationAdapter;
}

void ShellChromeCommandAdapter::AttachSearchQueryMutationHandler(
    std::function<void(std::wstring)> handler)
{
    m_applySearchQueryMutation = std::move(handler);
}

void ShellChromeCommandAdapter::AttachSelectSectionHandler(
    std::function<void(ShellViewSection)> handler)
{
    m_selectSection = std::move(handler);
}

void ShellChromeCommandAdapter::AttachRefreshInteractionContextFactory(
    std::function<ShellRefreshInteractionContext()> factory)
{
    m_buildRefreshInteractionContext = std::move(factory);
}

void ShellChromeCommandAdapter::AttachActionSummaryHandler(
    std::function<void(winrt::hstring const&)> handler)
{
    m_updateActionSummary = std::move(handler);
}

void ShellChromeCommandAdapter::AttachImportLibraryRootHandler(
    std::function<void()> handler)
{
    m_startImportLibraryRoot = std::move(handler);
}

void ShellChromeCommandAdapter::AttachRescanLibraryHandler(
    std::function<void()> handler)
{
    m_startRescanLibrary = std::move(handler);
}

void ShellChromeCommandAdapter::SelectSection(ShellViewSection const section) const
{
    if (m_selectSection)
    {
        m_selectSection(section);
    }
}

void ShellChromeCommandAdapter::ToggleNavigationPane() const
{
    if (auto const navigationAdapter = m_navigationAdapter.lock())
    {
        navigationAdapter->TogglePane();
    }
}

void ShellChromeCommandAdapter::StartImportLibraryRoot() const
{
    ShowLibrarySection();
    if (m_startImportLibraryRoot)
    {
        m_startImportLibraryRoot();
    }
}

void ShellChromeCommandAdapter::StartRescanLibrary() const
{
    ShowLibrarySection();
    if (m_startRescanLibrary)
    {
        m_startRescanLibrary();
    }
}

void ShellChromeCommandAdapter::QueueRefresh(std::wstring_view const summary) const
{
    if (!m_buildRefreshInteractionContext)
    {
        return;
    }

    auto const context = m_buildRefreshInteractionContext();
    if (!HasValidRefreshInteractionContext(context))
    {
        return;
    }

    ::Stereo2Spatial::ExecuteQueueRefreshInteraction(
        context,
        hstring{summary});
}

void ShellChromeCommandAdapter::SubmitSearchQuery(std::wstring_view const queryText) const
{
    if (!m_applySearchQueryMutation)
    {
        return;
    }

    auto const normalizedQuery = ::Stereo2Spatial::NormalizeShellSearchText(queryText);
    m_applySearchQueryMutation(normalizedQuery);
    QueueRefresh(L"");

    if (normalizedQuery.empty())
    {
        UpdateActionSummary(L"");
        return;
    }

    std::wstring summary{L"Showing results for: "};
    summary.append(queryText);
    summary.append(L".");
    UpdateActionSummary(hstring{summary});
}

void ShellChromeCommandAdapter::ShowLibrarySection() const
{
    if (auto const navigationAdapter = m_navigationAdapter.lock())
    {
        navigationAdapter->SelectLibraryItem();
    }

    SelectSection(ShellViewSection::Library);
}

void ShellChromeCommandAdapter::UpdateActionSummary(winrt::hstring const& summary) const
{
    if (m_updateActionSummary)
    {
        m_updateActionSummary(summary);
    }
}
} // namespace Stereo2Spatial
