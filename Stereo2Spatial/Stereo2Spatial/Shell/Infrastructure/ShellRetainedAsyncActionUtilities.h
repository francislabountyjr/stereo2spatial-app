#pragma once

#include <string_view>
#include <utility>

#include <winrt/Windows.Foundation.h>
#include <winrt/base.h>

namespace Stereo2Spatial
{
template <typename TOwner, typename TStartOperation, typename TClearOperation>
void StartRetainedAsyncAction(
    TOwner& owner,
    winrt::Windows::Foundation::IAsyncAction& retainedOperation,
    bool const inFlight,
    TStartOperation&& startOperation,
    TClearOperation&& clearOperation)
{
    if (retainedOperation && inFlight)
    {
        return;
    }

    auto const dispatcher = owner.DispatcherQueue();
    retainedOperation = startOperation();
    auto const weak = owner.get_weak();
    retainedOperation.Completed(
        [dispatcher, weak, clearOperation = std::forward<TClearOperation>(clearOperation)](auto&&, auto&&) mutable
        {
            dispatcher.TryEnqueue([weak, clearOperation = std::move(clearOperation)]() mutable
                                  {
                    if (auto self = weak.get())
                    {
                        clearOperation(*self);
                    } });
        });
}

template <typename TUpdateActionSummary>
void CancelRetainedAsyncAction(
    winrt::Windows::Foundation::IAsyncAction const& retainedOperation,
    bool const inFlight,
    std::wstring_view summary,
    TUpdateActionSummary&& updateActionSummary)
{
    if (!retainedOperation || !inFlight)
    {
        return;
    }

    updateActionSummary(winrt::hstring{summary});
    retainedOperation.Cancel();
}

inline void CancelRetainedAsyncActionNoThrow(
    winrt::Windows::Foundation::IAsyncAction const& retainedOperation) noexcept
{
    try
    {
        if (retainedOperation)
        {
            retainedOperation.Cancel();
        }
    }
    catch (...)
    {
    }
}
} // namespace Stereo2Spatial
