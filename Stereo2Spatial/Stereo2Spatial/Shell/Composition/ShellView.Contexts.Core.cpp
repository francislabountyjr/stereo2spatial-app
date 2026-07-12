#include "pch.h"
#include "Shell/Composition/ShellView.xaml.h"

#include "Shell/Interaction/ShellCoreInteractionRuntimeFactory.h"
#include "Shell/Interaction/ShellSelectionInteractionHandlers.h"
#include "Shell/Refresh/RefreshInteractionHandlers.h"

#include <algorithm>
#include <cwctype>

using namespace winrt;

namespace winrt::Stereo2Spatial::implementation
{
bool ShellView::PathTokensEqual(std::wstring_view left, std::wstring_view right)
{
    auto normalizePathToken = [](std::wstring_view const value)
    {
        std::wstring normalized(value);
        std::replace(normalized.begin(), normalized.end(), L'/', L'\\');
        std::transform(
            normalized.begin(),
            normalized.end(),
            normalized.begin(),
            [](wchar_t character)
            {
                return static_cast<wchar_t>(std::towlower(character));
            });
        return normalized;
    };

    return normalizePathToken(left) == normalizePathToken(right);
}

bool ShellView::QueueWorkerAutomationDisabled() const noexcept
{
    return m_lifecycleState.disableQueueWorkerForAutomation;
}

::Stereo2Spatial::ShellSelectionInteractionContext ShellView::BuildSelectionInteractionContext()
{
    auto const weak = get_weak();
    return ::Stereo2Spatial::BuildShellSelectionInteractionContext({
        .raiseLibraryPropertyChanges =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->RaiseLibraryPropertyChanges();
            }
        },
        .raisePlaybackPropertyChanges =
            [weak]()
        {
            if (auto self = weak.get())
            {
                self->RaisePlaybackPropertyChanges();
            }
        },
        .raisePropertyChanged =
            [weak](std::wstring_view const propertyName)
        {
            if (auto self = weak.get())
            {
                self->RaisePropertyChanged(propertyName);
            }
        },
        .updateActionSummary =
            [weak](std::wstring_view const summary)
        {
            if (auto self = weak.get())
            {
                self->UpdateActionSummary(hstring{summary});
            }
        },
        .saveString =
            [weak](std::wstring_view const key, std::wstring_view const value)
        {
            if (auto self = weak.get())
            {
                self->m_configurationDomainState.settingsStore.SaveText(key, value);
            }
        },
        .queueProjectionRefresh =
            [weak]()
        {
            if (auto self = weak.get())
            {
                ::Stereo2Spatial::ExecuteQueueProjectionRefreshInteraction(
                    self->BuildRefreshInteractionContext());
            }
        },
        .pathTokensEqual =
            [](std::wstring_view const left, std::wstring_view const right)
        {
            return PathTokensEqual(left, right);
        },
    });
}
} // namespace winrt::Stereo2Spatial::implementation
