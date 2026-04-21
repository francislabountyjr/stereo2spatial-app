#pragma once

#include "Backend/Model/ZipArchive.h"

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include <torch/torch.h>

namespace s2s::model
{

struct WeightsOnlyObject;

struct WeightsOnlyDictEntry
{
    std::string key;
    std::shared_ptr<WeightsOnlyObject> value;
};

struct WeightsOnlyDictionary
{
    std::vector<WeightsOnlyDictEntry> entries;
};

struct WeightsOnlyObject
{
    using Variant = std::variant<
        std::monostate,
        bool,
        std::int64_t,
        std::string,
        at::Tensor,
        std::shared_ptr<WeightsOnlyDictionary>>;

    Variant value;
};

WeightsOnlyObject LoadWeightsOnlyObject(const ZipArchive& archive);

const WeightsOnlyDictionary& ExpectWeightsOnlyDict(
    const WeightsOnlyObject& value,
    std::string_view context);

const WeightsOnlyObject& RequireWeightsOnlyDictEntry(
    const WeightsOnlyDictionary& dict,
    std::string_view key,
    std::string_view context);

const at::Tensor& ExpectWeightsOnlyTensor(
    const WeightsOnlyObject& value,
    std::string_view context);

bool IsWeightsOnlyNone(const WeightsOnlyObject& value);

} // namespace s2s::model
