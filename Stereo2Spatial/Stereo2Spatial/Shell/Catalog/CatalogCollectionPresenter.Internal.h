#pragma once

#include "Shell/Infrastructure/ShellCollectionReconcilePlan.h"

#include <stdexcept>
#include <string>
#include <vector>

#include <winrt/Windows.Foundation.Collections.h>

namespace Stereo2Spatial::Detail::ShellCatalogCollectionPresenter
{
template <typename TVector>
inline void RequireVector(
    TVector const& vector,
    char const* const vectorName)
{
    if (!vector)
    {
        throw std::logic_error(std::string("Required vector missing: ") + vectorName);
    }
}

template <typename TCallback>
inline void RequireCallback(
    TCallback const& callback,
    char const* const callbackName)
{
    if (!callback)
    {
        throw std::logic_error(std::string("Required callback missing: ") + callbackName);
    }
}

template <typename TItem, typename TKey, typename TSnapshotAt, typename TCurrentKey, typename TDesiredKey, typename TMakeItem, typename TUpdateExisting>
void ReconcileObservableItems(
    winrt::Windows::Foundation::Collections::IObservableVector<TItem> const& items,
    uint32_t const desiredCount,
    TSnapshotAt&& snapshotAt,
    TCurrentKey&& currentKey,
    TDesiredKey&& desiredKey,
    TMakeItem&& makeItem,
    TUpdateExisting&& updateExisting)
{
    std::vector<TKey> currentKeys;
    currentKeys.reserve(items.Size());
    for (uint32_t index = 0; index < items.Size(); ++index)
    {
        auto const item = items.GetAt(index);
        currentKeys.push_back(currentKey(item, index));
    }

    std::vector<TKey> desiredKeys;
    desiredKeys.reserve(desiredCount);
    for (uint32_t index = 0; index < desiredCount; ++index)
    {
        desiredKeys.push_back(desiredKey(index));
    }

    auto const plan = ::Stereo2Spatial::BuildShellCollectionReconcilePlan(
        currentKeys,
        desiredKeys);
    for (auto const& step : plan.steps)
    {
        auto const& snapshot = snapshotAt(step.desiredIndex);
        switch (step.kind)
        {
        case ::Stereo2Spatial::ShellCollectionReconcileStepKind::Keep:
            updateExisting(
                step.desiredIndex,
                items.GetAt(step.desiredIndex),
                snapshot);
            break;
        case ::Stereo2Spatial::ShellCollectionReconcileStepKind::MoveExisting:
        {
            auto const movedItem = items.GetAt(step.sourceIndex);
            items.RemoveAt(step.sourceIndex);
            items.InsertAt(step.desiredIndex, movedItem);
            updateExisting(
                step.desiredIndex,
                movedItem,
                snapshot);
            break;
        }
        case ::Stereo2Spatial::ShellCollectionReconcileStepKind::InsertNew:
            items.InsertAt(step.desiredIndex, makeItem(snapshot));
            break;
        }
    }

    for (uint32_t index = 0; index < plan.trailingRemoveCount; ++index)
    {
        items.RemoveAtEnd();
    }
}
} // namespace Stereo2Spatial::Detail::ShellCatalogCollectionPresenter
