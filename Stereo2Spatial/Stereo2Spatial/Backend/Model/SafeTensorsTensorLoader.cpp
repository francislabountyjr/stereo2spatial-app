#include "Backend/Model/SafeTensorsTensorLoader.h"

#include <cstring>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace s2s::model
{

namespace
{

torch::Dtype ToTorchDType(const TensorDType dtype)
{
    switch (dtype)
    {
    case TensorDType::kBFloat16:
        return torch::kBFloat16;
    case TensorDType::kFloat16:
        return torch::kFloat16;
    case TensorDType::kFloat32:
        return torch::kFloat32;
    case TensorDType::kInt32:
        return torch::kInt32;
    case TensorDType::kInt64:
        return torch::kInt64;
    default:
        throw std::runtime_error("Unsupported safetensors dtype for torch load");
    }
}

std::vector<char> ReadTensorBytes(const TensorDescriptor& descriptor)
{
    std::ifstream stream(descriptor.shardPath, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error(
            "Failed to open safetensors file for tensor load: " +
            descriptor.shardPath.string());
    }

    const auto fileOffset = descriptor.dataSectionFileOffset + descriptor.dataBegin;
    stream.seekg(static_cast<std::streamoff>(fileOffset), std::ios::beg);
    if (!stream)
    {
        throw std::runtime_error(
            "Failed to seek safetensors file for tensor load: " +
            descriptor.shardPath.string());
    }

    std::vector<char> bytes(static_cast<std::size_t>(descriptor.ByteSize()));
    if (!bytes.empty())
    {
        stream.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (stream.gcount() != static_cast<std::streamsize>(bytes.size()))
        {
            throw std::runtime_error(
                "Failed to read tensor bytes from safetensors file: " +
                descriptor.shardPath.string());
        }
    }

    return bytes;
}

torch::Tensor TensorFromBytes(
    const std::vector<char>& bytes,
    const std::vector<std::int64_t>& shape,
    const torch::Dtype dtype)
{
    auto tensor = torch::empty(shape, torch::TensorOptions().dtype(dtype).device(torch::kCPU));
    if (!bytes.empty())
    {
        std::memcpy(tensor.data_ptr(), bytes.data(), bytes.size());
    }
    return tensor;
}

} // namespace

torch::Tensor LoadSafeTensorsTensor(
    const TensorDescriptor& descriptor,
    const torch::Device& device,
    std::optional<torch::Dtype> targetDType)
{
    const auto sourceDType = ToTorchDType(descriptor.dtype);
    const auto bytes = ReadTensorBytes(descriptor);
    auto tensor = TensorFromBytes(bytes, descriptor.shape, sourceDType);

    if (targetDType.has_value())
    {
        tensor = tensor.to(device, *targetDType);
    }
    else
    {
        tensor = tensor.to(device);
    }

    return tensor;
}

torch::Tensor LoadSafeTensorsTensor(
    const SafeTensorsFile& file,
    const std::string& name,
    const torch::Device& device,
    std::optional<torch::Dtype> targetDType)
{
    return LoadSafeTensorsTensor(file.Tensor(name), device, targetDType);
}

} // namespace s2s::model
