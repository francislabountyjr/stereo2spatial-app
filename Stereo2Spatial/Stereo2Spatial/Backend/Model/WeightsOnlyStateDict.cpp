#include "Backend/Model/WeightsOnlyStateDict.h"

#include "Backend/Model/WeightsOnlyArchive.h"

#include <stdexcept>

namespace s2s::model
{

WeightsOnlyStateDict LoadWeightsOnlyStateDict(const ZipArchive& archive)
{
    const auto root = LoadWeightsOnlyObject(archive);
    const auto& dict = ExpectWeightsOnlyDict(root, "weights_only state dict root");
    WeightsOnlyStateDict result;
    result.entries.reserve(dict.entries.size());

    for (const auto& item : dict.entries)
    {
        result.entries.push_back(WeightsOnlyStateDictEntry{
            .key = item.key,
            .tensor = ExpectWeightsOnlyTensor(
                *item.value,
                "weights_only state dict value for key '" + item.key + "'"),
        });
    }

    return result;
}

} // namespace s2s::model
