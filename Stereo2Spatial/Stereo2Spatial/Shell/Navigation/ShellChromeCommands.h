#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>

#include <winrt/base.h>

namespace Stereo2Spatial
{
class ShellNavigationAdapter;
struct ShellRefreshInteractionContext;
enum class ShellViewSection : int;

class ShellChromeCommands
{
  public:
    virtual ~ShellChromeCommands() = default;

    virtual void SelectSection(ShellViewSection section) const = 0;
    virtual void ToggleNavigationPane() const = 0;
    virtual void StartImportLibraryRoot() const = 0;
    virtual void StartRescanLibrary() const = 0;
    virtual void QueueRefresh(std::wstring_view summary) const = 0;
    virtual void SubmitSearchQuery(std::wstring_view queryText) const = 0;
};

class ShellChromeCommandAdapter final : public ShellChromeCommands
{
  public:
    void AttachNavigationAdapter(std::shared_ptr<ShellNavigationAdapter> const& navigationAdapter) noexcept;
    void AttachSearchQueryMutationHandler(std::function<void(std::wstring)> handler);
    void AttachSelectSectionHandler(std::function<void(ShellViewSection)> handler);
    void AttachRefreshInteractionContextFactory(std::function<ShellRefreshInteractionContext()> factory);
    void AttachActionSummaryHandler(std::function<void(winrt::hstring const&)> handler);
    void AttachImportLibraryRootHandler(std::function<void()> handler);
    void AttachRescanLibraryHandler(std::function<void()> handler);

    void SelectSection(ShellViewSection section) const override;
    void ToggleNavigationPane() const override;
    void StartImportLibraryRoot() const override;
    void StartRescanLibrary() const override;
    void QueueRefresh(std::wstring_view summary) const override;
    void SubmitSearchQuery(std::wstring_view queryText) const override;

  private:
    void ShowLibrarySection() const;
    void UpdateActionSummary(winrt::hstring const& summary) const;

    std::weak_ptr<ShellNavigationAdapter> m_navigationAdapter;
    std::function<void(std::wstring)> m_applySearchQueryMutation;
    std::function<void(ShellViewSection)> m_selectSection;
    std::function<ShellRefreshInteractionContext()> m_buildRefreshInteractionContext;
    std::function<void(winrt::hstring const&)> m_updateActionSummary;
    std::function<void()> m_startImportLibraryRoot;
    std::function<void()> m_startRescanLibrary;
};
} // namespace Stereo2Spatial
