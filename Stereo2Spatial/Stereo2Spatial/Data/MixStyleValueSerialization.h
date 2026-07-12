#pragma once

#include "SqliteUtils.h"

#include <nlohmann/json.hpp>

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace Stereo2Spatial::MixStyleValueSerialization
{
inline std::wstring Serialize(std::optional<std::vector<float>> const& values)
{
    if (!values.has_value())
    {
        return {};
    }

    auto const utf8 = nlohmann::json(*values).dump();
    return Sqlite::Utf8ToWide(utf8.c_str());
}

inline std::optional<std::vector<float>> Deserialize(std::wstring_view const serialized)
{
    if (serialized.empty())
    {
        return std::nullopt;
    }

    try
    {
        auto const payload = nlohmann::json::parse(Sqlite::WideToUtf8(serialized));
        if (!payload.is_array())
        {
            throw std::runtime_error("Stored mix-style values must be a JSON array.");
        }

        std::vector<float> values;
        values.reserve(payload.size());
        for (auto const& entry : payload)
        {
            if (!entry.is_number())
            {
                throw std::runtime_error("Stored mix-style values must contain only numbers.");
            }
            values.push_back(entry.get<float>());
        }
        return values;
    }
    catch (nlohmann::json::exception const& error)
    {
        throw std::runtime_error(
            std::string("Stored mix-style values are invalid: ") + error.what());
    }
}
} // namespace Stereo2Spatial::MixStyleValueSerialization
