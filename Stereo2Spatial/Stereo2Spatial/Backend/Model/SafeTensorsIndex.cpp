#include "Backend/Model/SafeTensorsIndex.h"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace s2s::model
{

namespace
{

TensorDType ParseDType(const std::string& dtypeName)
{
    if (dtypeName == "BF16")
    {
        return TensorDType::kBFloat16;
    }
    if (dtypeName == "F16")
    {
        return TensorDType::kFloat16;
    }
    if (dtypeName == "F32")
    {
        return TensorDType::kFloat32;
    }
    if (dtypeName == "I32")
    {
        return TensorDType::kInt32;
    }
    if (dtypeName == "I64")
    {
        return TensorDType::kInt64;
    }
    return TensorDType::kUnknown;
}

std::uint64_t DTypeSizeBytes(const TensorDType dtype)
{
    switch (dtype)
    {
    case TensorDType::kBFloat16:
    case TensorDType::kFloat16:
        return 2;
    case TensorDType::kFloat32:
    case TensorDType::kInt32:
        return 4;
    case TensorDType::kInt64:
        return 8;
    default:
        throw std::runtime_error("Unsupported safetensors dtype");
    }
}

nlohmann::json LoadHeaderJson(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error(
            "Failed to open safetensors file for header parsing: " + path.string());
    }

    std::uint64_t headerLength = 0;
    stream.read(reinterpret_cast<char*>(&headerLength), sizeof(headerLength));
    if (stream.gcount() != static_cast<std::streamsize>(sizeof(headerLength)))
    {
        throw std::runtime_error(
            "Failed to read safetensors header length from: " + path.string());
    }

    constexpr std::uint64_t kMaxHeaderBytes = 128ULL * 1024ULL * 1024ULL;
    if (headerLength == 0 || headerLength > kMaxHeaderBytes)
    {
        throw std::runtime_error(
            "Unexpected safetensors header length in: " + path.string());
    }

    std::string headerJson(static_cast<std::size_t>(headerLength), '\0');
    stream.read(headerJson.data(), static_cast<std::streamsize>(headerLength));
    if (stream.gcount() != static_cast<std::streamsize>(headerLength))
    {
        throw std::runtime_error(
            "Failed to read safetensors header JSON from: " + path.string());
    }

    try
    {
        return nlohmann::json::parse(headerJson);
    }
    catch (const nlohmann::json::exception& error)
    {
        throw std::runtime_error(
            "Failed to parse safetensors header JSON from '" + path.string() +
            "': " + error.what());
    }
}

std::uint64_t ReadHeaderLength(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error(
            "Failed to open safetensors file for header length: " + path.string());
    }

    std::uint64_t headerLength = 0;
    stream.read(reinterpret_cast<char*>(&headerLength), sizeof(headerLength));
    if (stream.gcount() != static_cast<std::streamsize>(sizeof(headerLength)))
    {
        throw std::runtime_error(
            "Failed to read safetensors header length from: " + path.string());
    }

    return headerLength;
}

} // namespace

std::uint64_t TensorDescriptor::ByteSize() const
{
    return dataEnd - dataBegin;
}

std::int64_t TensorDescriptor::ElementCount() const
{
    if (shape.empty())
    {
        return 1;
    }

    std::int64_t count = 1;
    for (const auto dimension : shape)
    {
        count *= dimension;
    }
    return count;
}

std::uint64_t TensorDescriptor::ElementSizeBytes() const
{
    return DTypeSizeBytes(dtype);
}

SafeTensorsFile SafeTensorsFile::LoadFromFile(const std::filesystem::path& path)
{
    SafeTensorsFile file;

    const auto headerJson = LoadHeaderJson(path);
    const auto headerLength = ReadHeaderLength(path);
    const auto dataSectionFileOffset = sizeof(std::uint64_t) + headerLength;

    for (const auto& [tensorName, tensorJson] : headerJson.items())
    {
        if (tensorName == "__metadata__")
        {
            continue;
        }

        TensorDescriptor descriptor;
        descriptor.name = tensorName;
        descriptor.shardPath = path;
        descriptor.dtypeName = tensorJson.at("dtype").get<std::string>();
        descriptor.dtype = ParseDType(descriptor.dtypeName);
        descriptor.shape = tensorJson.at("shape").get<std::vector<std::int64_t>>();

        const auto offsets =
            tensorJson.at("data_offsets").get<std::vector<std::uint64_t>>();
        if (offsets.size() != 2U)
        {
            throw std::runtime_error(
                "Tensor data_offsets did not contain exactly two entries: " + tensorName);
        }
        descriptor.dataBegin = offsets.at(0);
        descriptor.dataEnd = offsets.at(1);
        descriptor.dataSectionFileOffset = dataSectionFileOffset;

        if (descriptor.dtype == TensorDType::kUnknown)
        {
            throw std::runtime_error(
                "Unsupported tensor dtype '" + descriptor.dtypeName +
                "' for tensor: " + tensorName);
        }

        const auto expectedByteSize =
            static_cast<std::uint64_t>(descriptor.ElementCount()) *
            descriptor.ElementSizeBytes();
        if (descriptor.ByteSize() != expectedByteSize)
        {
            throw std::runtime_error(
                "Tensor byte size did not match shape*dtype size for tensor: " +
                tensorName);
        }

        file.tensors_.emplace(descriptor.name, std::move(descriptor));
    }

    return file;
}

bool SafeTensorsFile::Contains(const std::string& name) const
{
    return tensors_.find(name) != tensors_.end();
}

const TensorDescriptor& SafeTensorsFile::Tensor(const std::string& name) const
{
    const auto it = tensors_.find(name);
    if (it == tensors_.end())
    {
        throw std::runtime_error("Unknown safetensors tensor: " + name);
    }
    return it->second;
}

const std::unordered_map<std::string, TensorDescriptor>& SafeTensorsFile::Tensors() const
{
    return tensors_;
}

} // namespace s2s::model
