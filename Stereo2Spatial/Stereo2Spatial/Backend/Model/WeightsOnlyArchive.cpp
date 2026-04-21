#include "Backend/Model/WeightsOnlyArchive.h"

#include <ATen/core/ScalarType.h>

#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace s2s::model
{
namespace
{

struct MarkValue
{
};

struct NoneValue
{
};

enum class GlobalToken
{
    orderedDict,
    RebuildTensorV2,
    floatStorage,
    bfloat16Storage,
    boolStorage,
    longStorage,
};

struct GlobalValue
{
    GlobalToken token;
};

struct StorageRef
{
    at::ScalarType dtype = at::ScalarType::Float;
    std::string key;
    std::string location;
    std::int64_t elementCount = 0;
};

struct PickleValue;
using PickleValuePtr = std::shared_ptr<PickleValue>;

struct TupleValue
{
    std::vector<PickleValuePtr> items;
};

struct DictValue
{
    std::vector<std::pair<PickleValuePtr, PickleValuePtr>> items;
};

struct OrderedDictValue
{
    std::vector<std::pair<PickleValuePtr, PickleValuePtr>> items;
};

struct PickleValue
{
    using Variant = std::variant<
        MarkValue,
        NoneValue,
        GlobalValue,
        std::int64_t,
        bool,
        std::string,
        StorageRef,
        at::Tensor,
        std::shared_ptr<TupleValue>,
        std::shared_ptr<DictValue>,
        std::shared_ptr<OrderedDictValue>>;

    Variant value;
};

PickleValuePtr MakeValue(PickleValue::Variant value)
{
    return std::make_shared<PickleValue>(PickleValue{std::move(value)});
}

bool IsMark(const PickleValuePtr& value)
{
    return std::holds_alternative<MarkValue>(value->value);
}

const GlobalValue& AsGlobal(const PickleValuePtr& value)
{
    if (!std::holds_alternative<GlobalValue>(value->value))
    {
        throw std::runtime_error("Expected pickle GLOBAL");
    }
    return std::get<GlobalValue>(value->value);
}

std::int64_t AsInt(const PickleValuePtr& value)
{
    if (!std::holds_alternative<std::int64_t>(value->value))
    {
        throw std::runtime_error("Expected pickle integer");
    }
    return std::get<std::int64_t>(value->value);
}

bool AsBool(const PickleValuePtr& value)
{
    if (!std::holds_alternative<bool>(value->value))
    {
        throw std::runtime_error("Expected pickle bool");
    }
    return std::get<bool>(value->value);
}

const std::string& AsString(const PickleValuePtr& value)
{
    if (!std::holds_alternative<std::string>(value->value))
    {
        throw std::runtime_error("Expected pickle string");
    }
    return std::get<std::string>(value->value);
}

const StorageRef& AsStorageRef(const PickleValuePtr& value)
{
    if (!std::holds_alternative<StorageRef>(value->value))
    {
        throw std::runtime_error("Expected persistent storage reference");
    }
    return std::get<StorageRef>(value->value);
}

std::shared_ptr<TupleValue> AsTuple(const PickleValuePtr& value)
{
    if (!std::holds_alternative<std::shared_ptr<TupleValue>>(value->value))
    {
        throw std::runtime_error("Expected pickle tuple");
    }
    return std::get<std::shared_ptr<TupleValue>>(value->value);
}

std::shared_ptr<DictValue> AsDict(const PickleValuePtr& value)
{
    if (!std::holds_alternative<std::shared_ptr<DictValue>>(value->value))
    {
        throw std::runtime_error("Expected pickle dict");
    }
    return std::get<std::shared_ptr<DictValue>>(value->value);
}

std::shared_ptr<OrderedDictValue> AsOrderedDict(const PickleValuePtr& value)
{
    if (!std::holds_alternative<std::shared_ptr<OrderedDictValue>>(value->value))
    {
        throw std::runtime_error("Expected pickle OrderedDict");
    }
    return std::get<std::shared_ptr<OrderedDictValue>>(value->value);
}

WeightsOnlyObject ToObject(const PickleValuePtr& value);

std::shared_ptr<WeightsOnlyDictionary> MappingToObject(
    const std::vector<std::pair<PickleValuePtr, PickleValuePtr>>& items)
{
    auto dict = std::make_shared<WeightsOnlyDictionary>();
    dict->entries.reserve(items.size());
    for (const auto& [key, mappedValue] : items)
    {
        if (!std::holds_alternative<std::string>(key->value))
        {
            throw std::runtime_error("Only string-keyed weights_only dicts are supported");
        }
        dict->entries.push_back(WeightsOnlyDictEntry{
            .key = AsString(key),
            .value = std::make_shared<WeightsOnlyObject>(ToObject(mappedValue)),
        });
    }
    return dict;
}

WeightsOnlyObject ToObject(const PickleValuePtr& value)
{
    if (std::holds_alternative<NoneValue>(value->value))
    {
        return WeightsOnlyObject{std::monostate{}};
    }
    if (std::holds_alternative<std::int64_t>(value->value))
    {
        return WeightsOnlyObject{std::get<std::int64_t>(value->value)};
    }
    if (std::holds_alternative<bool>(value->value))
    {
        return WeightsOnlyObject{std::get<bool>(value->value)};
    }
    if (std::holds_alternative<std::string>(value->value))
    {
        return WeightsOnlyObject{std::get<std::string>(value->value)};
    }
    if (std::holds_alternative<at::Tensor>(value->value))
    {
        return WeightsOnlyObject{std::get<at::Tensor>(value->value)};
    }
    if (std::holds_alternative<std::shared_ptr<DictValue>>(value->value))
    {
        return WeightsOnlyObject{MappingToObject(AsDict(value)->items)};
    }
    if (std::holds_alternative<std::shared_ptr<OrderedDictValue>>(value->value))
    {
        return WeightsOnlyObject{MappingToObject(AsOrderedDict(value)->items)};
    }
    throw std::runtime_error("Unsupported intermediate pickle value reached archive root");
}

at::ScalarType StorageDTypeFromGlobal(const GlobalToken token)
{
    switch (token)
    {
    case GlobalToken::floatStorage:
        return at::ScalarType::Float;
    case GlobalToken::bfloat16Storage:
        return at::ScalarType::BFloat16;
    case GlobalToken::boolStorage:
        return at::ScalarType::Bool;
    case GlobalToken::longStorage:
        return at::ScalarType::Long;
    default:
        throw std::runtime_error("Unsupported storage global in persistent ID");
    }
}

std::size_t ElementSizeBytes(const at::ScalarType dtype)
{
    switch (dtype)
    {
    case at::ScalarType::Float:
        return 4;
    case at::ScalarType::BFloat16:
        return 2;
    case at::ScalarType::Bool:
        return 1;
    case at::ScalarType::Long:
        return 8;
    default:
        throw std::runtime_error("Unsupported storage dtype");
    }
}

void AppendMappingItem(
    const PickleValuePtr& mapping,
    const PickleValuePtr& key,
    const PickleValuePtr& value)
{
    if (std::holds_alternative<std::shared_ptr<DictValue>>(mapping->value))
    {
        AsDict(mapping)->items.emplace_back(key, value);
        return;
    }
    if (std::holds_alternative<std::shared_ptr<OrderedDictValue>>(mapping->value))
    {
        AsOrderedDict(mapping)->items.emplace_back(key, value);
        return;
    }

    throw std::runtime_error("SETITEM(S) target was not a mapping");
}

class PickleReader
{
  public:
    explicit PickleReader(std::vector<char> bytes) : bytes_(std::move(bytes)) {}

    std::uint8_t ReadOpcode()
    {
        return ReadByte();
    }

    std::uint8_t ReadByte()
    {
        if (offset_ >= bytes_.size())
        {
            throw std::runtime_error("Unexpected end of pickle stream");
        }
        return static_cast<std::uint8_t>(bytes_[offset_++]);
    }

    std::uint16_t ReadU16()
    {
        const auto lo = ReadByte();
        const auto hi = ReadByte();
        return static_cast<std::uint16_t>(lo | (hi << 8U));
    }

    std::uint32_t ReadU32()
    {
        const auto b0 = ReadByte();
        const auto b1 = ReadByte();
        const auto b2 = ReadByte();
        const auto b3 = ReadByte();
        return static_cast<std::uint32_t>(b0) |
               (static_cast<std::uint32_t>(b1) << 8U) |
               (static_cast<std::uint32_t>(b2) << 16U) |
               (static_cast<std::uint32_t>(b3) << 24U);
    }

    std::int32_t ReadI32()
    {
        return static_cast<std::int32_t>(ReadU32());
    }

    std::string ReadLine()
    {
        std::string value;
        while (offset_ < bytes_.size())
        {
            const char ch = static_cast<char>(bytes_[offset_++]);
            if (ch == '\n')
            {
                return value;
            }
            value.push_back(ch);
        }
        throw std::runtime_error("Unterminated pickle line");
    }

    std::string ReadString(const std::size_t length)
    {
        if (offset_ + length > bytes_.size())
        {
            throw std::runtime_error("Unexpected end of pickle string");
        }
        std::string value(bytes_.data() + offset_, length);
        offset_ += length;
        return value;
    }

  private:
    std::vector<char> bytes_;
    std::size_t offset_ = 0;
};

class WeightsOnlyPickleLoader
{
  public:
    explicit WeightsOnlyPickleLoader(const ZipArchive& archive)
        : archive_(archive), reader_(ReadStoredZipEntry(archive_, "data.pkl"))
    {
        ValidateByteOrder();
    }

    WeightsOnlyObject Load()
    {
        Parse();
        if (stack_.size() != 1)
        {
            throw std::runtime_error("Pickle stream did not finish with a single root object");
        }
        return ToObject(stack_.back());
    }

  private:
    void ValidateByteOrder() const
    {
        const auto* byteorderEntry = FindZipEntry(archive_, "byteorder");
        if (byteorderEntry == nullptr)
        {
            return;
        }

        const auto byteorder = ReadStoredZipTextEntry(archive_, byteorderEntry->relativeName);
        if (std::endian::native != std::endian::little || byteorder != "little")
        {
            throw std::runtime_error(
                "Only little-endian torch.save checkpoints are currently supported");
        }
    }

    void Parse()
    {
        constexpr std::uint8_t kOpcodeProto = 0x80;
        constexpr std::uint8_t kOpcodeGlobal = 'c';
        constexpr std::uint8_t kOpcodeBinInt = 'J';
        constexpr std::uint8_t kOpcodeBinInt1 = 'K';
        constexpr std::uint8_t kOpcodeBinInt2 = 'M';
        constexpr std::uint8_t kOpcodeBinUnicode = 'X';
        constexpr std::uint8_t kOpcodeBinPersId = 'Q';
        constexpr std::uint8_t kOpcodeEmptyTuple = ')';
        constexpr std::uint8_t kOpcodeTuple = 't';
        constexpr std::uint8_t kOpcodeTuple1 = 0x85;
        constexpr std::uint8_t kOpcodeTuple2 = 0x86;
        constexpr std::uint8_t kOpcodeTuple3 = 0x87;
        constexpr std::uint8_t kOpcodeMark = '(';
        constexpr std::uint8_t kOpcodeReduce = 'R';
        constexpr std::uint8_t kOpcodeBuild = 'b';
        constexpr std::uint8_t kOpcodeStop = '.';
        constexpr std::uint8_t kOpcodeEmptyDict = '}';
        constexpr std::uint8_t kOpcodeSetItem = 's';
        constexpr std::uint8_t kOpcodeSetItems = 'u';
        constexpr std::uint8_t kOpcodeBInput = 'q';
        constexpr std::uint8_t kOpcodeLongBInput = 'r';
        constexpr std::uint8_t kOpcodeBinget = 'h';
        constexpr std::uint8_t kOpcodeLongBinget = 'j';
        constexpr std::uint8_t kOpcodeNone = 'N';
        constexpr std::uint8_t kOpcodeNewFalse = 0x89;
        constexpr std::uint8_t kOpcodeNewTrue = 0x88;

        while (true)
        {
            const auto opcode = reader_.ReadOpcode();
            switch (opcode)
            {
            case kOpcodeProto:
            {
                const auto version = reader_.ReadByte();
                if (version != 2)
                {
                    throw std::runtime_error(
                        "Unsupported pickle protocol: " + std::to_string(version));
                }
                break;
            }
            case kOpcodeGlobal:
                stack_.push_back(ParseGlobal());
                break;
            case kOpcodeBinUnicode:
            {
                const auto length = reader_.ReadU32();
                stack_.push_back(MakeValue(reader_.ReadString(length)));
                break;
            }
            case kOpcodeBinInt:
                stack_.push_back(MakeValue(static_cast<std::int64_t>(reader_.ReadI32())));
                break;
            case kOpcodeBinInt1:
                stack_.push_back(MakeValue(static_cast<std::int64_t>(reader_.ReadByte())));
                break;
            case kOpcodeBinInt2:
                stack_.push_back(MakeValue(static_cast<std::int64_t>(reader_.ReadU16())));
                break;
            case kOpcodeBInput:
                Memoize(reader_.ReadByte());
                break;
            case kOpcodeLongBInput:
                Memoize(reader_.ReadU32());
                break;
            case kOpcodeBinget:
                stack_.push_back(LookupMemo(reader_.ReadByte()));
                break;
            case kOpcodeLongBinget:
                stack_.push_back(LookupMemo(reader_.ReadU32()));
                break;
            case kOpcodeMark:
                stack_.push_back(MakeValue(MarkValue{}));
                break;
            case kOpcodeEmptyTuple:
                stack_.push_back(MakeValue(std::make_shared<TupleValue>()));
                break;
            case kOpcodeTuple:
                stack_.push_back(MakeTupleFromMark());
                break;
            case kOpcodeTuple1:
                stack_.push_back(MakeTuple(PopValues(1)));
                break;
            case kOpcodeTuple2:
                stack_.push_back(MakeTuple(PopValues(2)));
                break;
            case kOpcodeTuple3:
                stack_.push_back(MakeTuple(PopValues(3)));
                break;
            case kOpcodeEmptyDict:
                stack_.push_back(MakeValue(std::make_shared<DictValue>()));
                break;
            case kOpcodeSetItem:
                ApplySetItem();
                break;
            case kOpcodeSetItems:
                ApplySetItems();
                break;
            case kOpcodeReduce:
                ApplyReduce();
                break;
            case kOpcodeBinPersId:
                stack_.push_back(PersistentLoad(PopStack()));
                break;
            case kOpcodeBuild:
                ApplyBuild();
                break;
            case kOpcodeNone:
                stack_.push_back(MakeValue(NoneValue{}));
                break;
            case kOpcodeNewFalse:
                stack_.push_back(MakeValue(false));
                break;
            case kOpcodeNewTrue:
                stack_.push_back(MakeValue(true));
                break;
            case kOpcodeStop:
                return;
            default:
                throw std::runtime_error(
                    "Unsupported pickle opcode: " + std::to_string(opcode));
            }
        }
    }

    PickleValuePtr ParseGlobal()
    {
        const auto moduleName = reader_.ReadLine();
        const auto className = reader_.ReadLine();
        const auto fullName = moduleName + " " + className;

        if (fullName == "collections OrderedDict")
        {
            return MakeValue(GlobalValue{GlobalToken::orderedDict});
        }
        if (fullName == "torch._utils _rebuild_tensor_v2")
        {
            return MakeValue(GlobalValue{GlobalToken::RebuildTensorV2});
        }
        if (fullName == "torch FloatStorage")
        {
            return MakeValue(GlobalValue{GlobalToken::floatStorage});
        }
        if (fullName == "torch BFloat16Storage")
        {
            return MakeValue(GlobalValue{GlobalToken::bfloat16Storage});
        }
        if (fullName == "torch BoolStorage")
        {
            return MakeValue(GlobalValue{GlobalToken::boolStorage});
        }
        if (fullName == "torch LongStorage")
        {
            return MakeValue(GlobalValue{GlobalToken::longStorage});
        }

        throw std::runtime_error("Unsupported pickle global: " + fullName);
    }

    void Memoize(const std::size_t index)
    {
        if (stack_.empty())
        {
            throw std::runtime_error("Memoization opcode encountered with an empty stack");
        }
        if (memo_.size() <= index)
        {
            memo_.resize(index + 1);
        }
        memo_[index] = stack_.back();
    }

    PickleValuePtr LookupMemo(const std::size_t index) const
    {
        if (index >= memo_.size() || memo_[index] == nullptr)
        {
            throw std::runtime_error("Invalid pickle memo reference");
        }
        return memo_[index];
    }

    PickleValuePtr PopStack()
    {
        if (stack_.empty())
        {
            throw std::runtime_error("Pickle stack underflow");
        }
        auto value = stack_.back();
        stack_.pop_back();
        return value;
    }

    std::vector<PickleValuePtr> PopValues(const std::size_t count)
    {
        if (stack_.size() < count)
        {
            throw std::runtime_error("Pickle stack underflow while building tuple");
        }

        std::vector<PickleValuePtr> values(count);
        for (std::size_t index = count; index-- > 0;)
        {
            values[index] = PopStack();
        }
        return values;
    }

    PickleValuePtr MakeTuple(std::vector<PickleValuePtr> items)
    {
        auto tuple = std::make_shared<TupleValue>();
        tuple->items = std::move(items);
        return MakeValue(tuple);
    }

    PickleValuePtr MakeTupleFromMark()
    {
        std::vector<PickleValuePtr> items;
        while (!stack_.empty() && !IsMark(stack_.back()))
        {
            items.push_back(PopStack());
        }
        if (stack_.empty())
        {
            throw std::runtime_error("TUPLE opcode could not find a MARK");
        }
        stack_.pop_back();
        std::reverse(items.begin(), items.end());
        return MakeTuple(std::move(items));
    }

    void ApplySetItem()
    {
        const auto value = PopStack();
        const auto key = PopStack();
        if (stack_.empty())
        {
            throw std::runtime_error("SETITEM opcode could not find its mapping");
        }
        AppendMappingItem(stack_.back(), key, value);
    }

    void ApplySetItems()
    {
        std::vector<PickleValuePtr> pending;
        while (!stack_.empty() && !IsMark(stack_.back()))
        {
            pending.push_back(PopStack());
        }
        if (stack_.empty())
        {
            throw std::runtime_error("SETITEMS opcode could not find a MARK");
        }
        stack_.pop_back();
        if (stack_.empty())
        {
            throw std::runtime_error("SETITEMS opcode could not find its mapping");
        }

        std::reverse(pending.begin(), pending.end());
        if (pending.size() % 2 != 0)
        {
            throw std::runtime_error("SETITEMS opcode received an odd number of values");
        }

        for (std::size_t index = 0; index < pending.size(); index += 2)
        {
            AppendMappingItem(stack_.back(), pending[index], pending[index + 1]);
        }
    }

    PickleValuePtr PersistentLoad(const PickleValuePtr& persistentId) const
    {
        const auto tuple = AsTuple(persistentId);
        if (tuple->items.size() != 5)
        {
            throw std::runtime_error("Persistent ID tuple had an unexpected arity");
        }
        if (AsString(tuple->items[0]) != "storage")
        {
            throw std::runtime_error("Unsupported persistent ID type");
        }

        return MakeValue(StorageRef{
            .dtype = StorageDTypeFromGlobal(AsGlobal(tuple->items[1]).token),
            .key = AsString(tuple->items[2]),
            .location = AsString(tuple->items[3]),
            .elementCount = AsInt(tuple->items[4]),
        });
    }

    at::Tensor LoadStorageTensor(const StorageRef& storageRef)
    {
        if (const auto found = storageCache_.find(storageRef.key);
            found != storageCache_.end())
        {
            return found->second;
        }

        const auto bytes = ReadStoredZipEntry(archive_, "data/" + storageRef.key);
        const auto expectedBytes =
            static_cast<std::size_t>(storageRef.elementCount) * ElementSizeBytes(storageRef.dtype);
        if (bytes.size() != expectedBytes)
        {
            throw std::runtime_error(
                "Storage record byte size mismatch for data/" + storageRef.key);
        }

        auto tensor = torch::empty(
            {storageRef.elementCount},
            torch::TensorOptions().dtype(storageRef.dtype).device(torch::kCPU));
        if (!bytes.empty())
        {
            std::memcpy(tensor.data_ptr(), bytes.data(), bytes.size());
        }

        storageCache_.emplace(storageRef.key, tensor);
        return tensor;
    }

    std::vector<std::int64_t> TupleToInts(const std::shared_ptr<TupleValue>& tuple) const
    {
        std::vector<std::int64_t> values;
        values.reserve(tuple->items.size());
        for (const auto& item : tuple->items)
        {
            values.push_back(AsInt(item));
        }
        return values;
    }

    PickleValuePtr RebuildTensorV2(const std::shared_ptr<TupleValue>& args)
    {
        if (args->items.size() != 6)
        {
            throw std::runtime_error("_rebuild_tensor_v2 received an unexpected arity");
        }

        const auto& storageRef = AsStorageRef(args->items[0]);
        const auto storageOffset = AsInt(args->items[1]);
        const auto size = TupleToInts(AsTuple(args->items[2]));
        const auto stride = TupleToInts(AsTuple(args->items[3]));
        static_cast<void>(AsBool(args->items[4]));
        if (!std::holds_alternative<std::shared_ptr<OrderedDictValue>>(args->items[5]->value) &&
            !std::holds_alternative<std::shared_ptr<DictValue>>(args->items[5]->value))
        {
            throw std::runtime_error(
                "_rebuild_tensor_v2 expected an OrderedDict for backward hooks");
        }

        auto storageTensor = LoadStorageTensor(storageRef);
        auto tensor =
            storageTensor.as_strided(size, stride, static_cast<std::int64_t>(storageOffset));
        return MakeValue(tensor);
    }

    void ApplyReduce()
    {
        const auto args = AsTuple(PopStack());
        const auto callable = AsGlobal(PopStack());

        switch (callable.token)
        {
        case GlobalToken::orderedDict:
            if (!args->items.empty())
            {
                throw std::runtime_error("OrderedDict reduce expected no constructor args");
            }
            stack_.push_back(MakeValue(std::make_shared<OrderedDictValue>()));
            return;
        case GlobalToken::RebuildTensorV2:
            stack_.push_back(RebuildTensorV2(args));
            return;
        default:
            throw std::runtime_error("Unsupported REDUCE callable in pickle");
        }
    }

    void ApplyBuild()
    {
        const auto state = PopStack();
        if (!std::holds_alternative<std::shared_ptr<OrderedDictValue>>(stack_.back()->value) &&
            !std::holds_alternative<std::shared_ptr<DictValue>>(stack_.back()->value))
        {
            throw std::runtime_error("BUILD opcode targeted an unsupported object type");
        }
        if (!std::holds_alternative<std::shared_ptr<DictValue>>(state->value))
        {
            throw std::runtime_error("BUILD opcode carried an unsupported state type");
        }
        // torch.save uses BUILD for auxiliary OrderedDict metadata. The weights-only loader
        // already has the tensor/object payload and can ignore that additional state.
    }

    const ZipArchive& archive_;
    PickleReader reader_;
    std::vector<PickleValuePtr> stack_;
    std::vector<PickleValuePtr> memo_;
    std::unordered_map<std::string, at::Tensor> storageCache_;
};

} // namespace

WeightsOnlyObject LoadWeightsOnlyObject(const ZipArchive& archive)
{
    return WeightsOnlyPickleLoader(archive).Load();
}

const WeightsOnlyDictionary& ExpectWeightsOnlyDict(
    const WeightsOnlyObject& value,
    const std::string_view context)
{
    if (!std::holds_alternative<std::shared_ptr<WeightsOnlyDictionary>>(value.value) ||
        std::get<std::shared_ptr<WeightsOnlyDictionary>>(value.value) == nullptr)
    {
        throw std::runtime_error(std::string(context) + " was not a dictionary");
    }
    return *std::get<std::shared_ptr<WeightsOnlyDictionary>>(value.value);
}

const WeightsOnlyObject& RequireWeightsOnlyDictEntry(
    const WeightsOnlyDictionary& dict,
    const std::string_view key,
    const std::string_view context)
{
    for (const auto& entry : dict.entries)
    {
        if (entry.key == key)
        {
            if (entry.value == nullptr)
            {
                throw std::runtime_error(
                    std::string(context) + " contained a null entry for key '" +
                    std::string(key) + "'");
            }
            return *entry.value;
        }
    }

    throw std::runtime_error(
        std::string(context) + " was missing key '" + std::string(key) + "'");
}

const at::Tensor& ExpectWeightsOnlyTensor(
    const WeightsOnlyObject& value,
    const std::string_view context)
{
    if (!std::holds_alternative<at::Tensor>(value.value))
    {
        throw std::runtime_error(std::string(context) + " was not a tensor");
    }
    return std::get<at::Tensor>(value.value);
}

bool IsWeightsOnlyNone(const WeightsOnlyObject& value)
{
    return std::holds_alternative<std::monostate>(value.value);
}

} // namespace s2s::model
