#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace Stereo2Spatial
{
enum class ShellCollectionReconcileStepKind
{
    Keep,
    MoveExisting,
    InsertNew,
};

struct ShellCollectionReconcileStep
{
    ShellCollectionReconcileStepKind kind = ShellCollectionReconcileStepKind::Keep;
    uint32_t desiredIndex = 0;
    uint32_t sourceIndex = 0;
};

struct ShellCollectionReconcilePlan
{
    std::vector<ShellCollectionReconcileStep> steps;
    uint32_t trailingRemoveCount = 0;
};

template <typename TKey>
ShellCollectionReconcilePlan BuildShellCollectionReconcilePlan(
    std::vector<TKey> const& currentKeys,
    std::vector<TKey> const& desiredKeys)
{
    ShellCollectionReconcilePlan plan;
    plan.steps.reserve(desiredKeys.size());

    std::vector<TKey> workingKeys = currentKeys;
    for (uint32_t desiredIndex = 0; desiredIndex < desiredKeys.size(); ++desiredIndex)
    {
        auto const& desiredKey = desiredKeys[desiredIndex];
        if (desiredIndex < workingKeys.size() &&
            workingKeys[desiredIndex] == desiredKey)
        {
            plan.steps.push_back(ShellCollectionReconcileStep{
                .kind = ShellCollectionReconcileStepKind::Keep,
                .desiredIndex = desiredIndex,
                .sourceIndex = desiredIndex,
            });
            continue;
        }

        auto const searchStart = std::min<size_t>(workingKeys.size(), desiredIndex + 1);
        auto const existingIt = std::find(
            workingKeys.begin() + searchStart,
            workingKeys.end(),
            desiredKey);
        if (existingIt != workingKeys.end())
        {
            auto const sourceIndex = static_cast<uint32_t>(
                std::distance(workingKeys.begin(), existingIt));
            auto movedKey = *existingIt;
            workingKeys.erase(existingIt);
            workingKeys.insert(workingKeys.begin() + desiredIndex, std::move(movedKey));
            plan.steps.push_back(ShellCollectionReconcileStep{
                .kind = ShellCollectionReconcileStepKind::MoveExisting,
                .desiredIndex = desiredIndex,
                .sourceIndex = sourceIndex,
            });
            continue;
        }

        workingKeys.insert(workingKeys.begin() + desiredIndex, desiredKey);
        plan.steps.push_back(ShellCollectionReconcileStep{
            .kind = ShellCollectionReconcileStepKind::InsertNew,
            .desiredIndex = desiredIndex,
            .sourceIndex = desiredIndex,
        });
    }

    if (workingKeys.size() > desiredKeys.size())
    {
        plan.trailingRemoveCount = static_cast<uint32_t>(
            workingKeys.size() - desiredKeys.size());
    }

    return plan;
}
} // namespace Stereo2Spatial
