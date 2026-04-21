#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace s2s::model
{

enum class TensorDType
{
    kUnknown,
    kBFloat16,
    kFloat16,
    kFloat32,
    kInt32,
    kInt64,
};

struct TensorDescriptor
{
    std::string name;
    std::filesystem::path shardPath;
    TensorDType dtype = TensorDType::kUnknown;
    std::string dtypeName;
    std::vector<std::int64_t> shape;
    std::uint64_t dataBegin = 0;
    std::uint64_t dataEnd = 0;
    std::uint64_t dataSectionFileOffset = 0;

    std::uint64_t ByteSize() const;
    std::int64_t ElementCount() const;
    std::uint64_t ElementSizeBytes() const;
};

class SafeTensorsFile
{
  public:
    static SafeTensorsFile LoadFromFile(const std::filesystem::path& path);

    bool Contains(const std::string& name) const;
    const TensorDescriptor& Tensor(const std::string& name) const;
    const std::unordered_map<std::string, TensorDescriptor>& Tensors() const;

  private:
    std::unordered_map<std::string, TensorDescriptor> tensors_;
};

} // namespace s2s::model
