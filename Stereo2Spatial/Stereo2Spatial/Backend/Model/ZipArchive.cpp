#include "Backend/Model/ZipArchive.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace s2s::model
{
namespace
{

constexpr std::uint32_t kLocalFileHeaderSignature = 0x04034b50;
constexpr std::uint32_t kCentralDirectoryHeaderSignature = 0x02014b50;
constexpr std::uint32_t kZip64EndOfCentralDirectorySignature = 0x06064b50;
constexpr std::uint32_t kZip64EndOfCentralDirectoryLocatorSignature = 0x07064b50;
constexpr std::uint32_t kEndOfCentralDirectorySignature = 0x06054b50;
constexpr std::uint16_t kZip64ExtraFieldId = 0x0001;

struct CentralDirectoryLocation
{
    std::uint64_t recordCount = 0;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
};

std::uint16_t ReadU16(const char* data)
{
    return static_cast<std::uint16_t>(static_cast<unsigned char>(data[0])) |
           (static_cast<std::uint16_t>(static_cast<unsigned char>(data[1])) << 8U);
}

std::uint32_t ReadU32(const char* data)
{
    return static_cast<std::uint32_t>(ReadU16(data)) |
           (static_cast<std::uint32_t>(ReadU16(data + 2)) << 16U);
}

std::uint64_t ReadU64(const char* data)
{
    return static_cast<std::uint64_t>(ReadU32(data)) |
           (static_cast<std::uint64_t>(ReadU32(data + 4)) << 32U);
}

void ReadExactAt(
    std::ifstream& stream,
    const std::uint64_t offset,
    char* destination,
    const std::size_t size,
    const std::string& context)
{
    stream.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    if (!stream)
    {
        throw std::runtime_error("Failed to seek while reading " + context);
    }

    stream.read(destination, static_cast<std::streamsize>(size));
    if (!stream || stream.gcount() != static_cast<std::streamsize>(size))
    {
        throw std::runtime_error("Failed to read " + context);
    }
}

std::uint64_t FindSignatureFromEnd(
    const std::vector<char>& buffer,
    const std::uint32_t signature)
{
    if (buffer.size() < sizeof(signature))
    {
        throw std::runtime_error("ZIP buffer is too small to contain a signature");
    }

    for (std::size_t index = buffer.size() - sizeof(signature) + 1; index-- > 0;)
    {
        if (ReadU32(buffer.data() + index) == signature)
        {
            return static_cast<std::uint64_t>(index);
        }
    }

    throw std::runtime_error("Failed to locate ZIP signature");
}

std::uint64_t FileSizeOrThrow(const std::filesystem::path& path)
{
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error)
    {
        throw std::runtime_error("Failed to determine ZIP archive size: " + path.string());
    }
    return size;
}

CentralDirectoryLocation LocateCentralDirectory(const std::filesystem::path& path)
{
    const auto archiveSize = FileSizeOrThrow(path);

    constexpr std::uint64_t kMaxEocdSearch = 22ULL + 0xFFFFULL + 1024ULL;
    const auto tailSize = std::min<std::uint64_t>(archiveSize, kMaxEocdSearch);
    const auto tailOffset = archiveSize - tailSize;

    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error("Failed to open ZIP archive: " + path.string());
    }

    std::vector<char> tail(static_cast<std::size_t>(tailSize));
    ReadExactAt(stream, tailOffset, tail.data(), tail.size(), "ZIP tail");

    const auto eocdOffsetInTail =
        FindSignatureFromEnd(tail, kEndOfCentralDirectorySignature);
    const auto eocdOffset = tailOffset + eocdOffsetInTail;
    const char* eocd = tail.data() + static_cast<std::size_t>(eocdOffsetInTail);

    const auto recordCount16 = ReadU16(eocd + 10);
    const auto centralDirectorySize32 = ReadU32(eocd + 12);
    const auto centralDirectoryOffset32 = ReadU32(eocd + 16);

    if (recordCount16 != std::numeric_limits<std::uint16_t>::max() &&
        centralDirectorySize32 != std::numeric_limits<std::uint32_t>::max() &&
        centralDirectoryOffset32 != std::numeric_limits<std::uint32_t>::max())
    {
        return CentralDirectoryLocation{
            static_cast<std::uint64_t>(recordCount16),
            static_cast<std::uint64_t>(centralDirectoryOffset32),
            static_cast<std::uint64_t>(centralDirectorySize32),
        };
    }

    if (eocdOffset < 20)
    {
        throw std::runtime_error("ZIP64 locator is missing before EOCD");
    }

    std::array<char, 20> locator{};
    ReadExactAt(
        stream,
        eocdOffset - locator.size(),
        locator.data(),
        locator.size(),
        "ZIP64 EOCD locator");
    if (ReadU32(locator.data()) != kZip64EndOfCentralDirectoryLocatorSignature)
    {
        throw std::runtime_error("ZIP64 EOCD locator signature was not found");
    }

    const auto zip64EocdOffset = ReadU64(locator.data() + 8);
    std::array<char, 56> zip64Eocd{};
    ReadExactAt(
        stream,
        zip64EocdOffset,
        zip64Eocd.data(),
        zip64Eocd.size(),
        "ZIP64 EOCD record");
    if (ReadU32(zip64Eocd.data()) != kZip64EndOfCentralDirectorySignature)
    {
        throw std::runtime_error("ZIP64 EOCD signature was not found");
    }

    return CentralDirectoryLocation{
        ReadU64(zip64Eocd.data() + 32),
        ReadU64(zip64Eocd.data() + 48),
        ReadU64(zip64Eocd.data() + 40),
    };
}

void ApplyZip64ExtraField(
    const std::vector<char>& extra,
    std::uint64_t& uncompressedSize,
    std::uint64_t& compressedSize,
    std::uint64_t& localHeaderOffset)
{
    std::size_t offset = 0;
    while (offset + 4 <= extra.size())
    {
        const auto fieldId = ReadU16(extra.data() + offset);
        const auto fieldSize = ReadU16(extra.data() + offset + 2);
        offset += 4;
        if (offset + fieldSize > extra.size())
        {
            throw std::runtime_error("Malformed ZIP extra field");
        }

        if (fieldId == kZip64ExtraFieldId)
        {
            std::size_t cursor = offset;
            if (uncompressedSize == std::numeric_limits<std::uint32_t>::max())
            {
                if (cursor + 8 > offset + fieldSize)
                {
                    throw std::runtime_error("Malformed ZIP64 extra field for size");
                }
                uncompressedSize = ReadU64(extra.data() + cursor);
                cursor += 8;
            }
            if (compressedSize == std::numeric_limits<std::uint32_t>::max())
            {
                if (cursor + 8 > offset + fieldSize)
                {
                    throw std::runtime_error("Malformed ZIP64 extra field for compressed size");
                }
                compressedSize = ReadU64(extra.data() + cursor);
                cursor += 8;
            }
            if (localHeaderOffset == std::numeric_limits<std::uint32_t>::max())
            {
                if (cursor + 8 > offset + fieldSize)
                {
                    throw std::runtime_error(
                        "Malformed ZIP64 extra field for local header offset");
                }
                localHeaderOffset = ReadU64(extra.data() + cursor);
            }
            return;
        }

        offset += fieldSize;
    }
}

std::string ComputeRootPrefix(const std::vector<ZipEntry>& entries)
{
    if (entries.empty())
    {
        return {};
    }

    std::optional<std::string> rootPrefix;
    for (const auto& entry : entries)
    {
        const auto slash = entry.fullName.find('/');
        if (slash == std::string::npos)
        {
            return {};
        }

        const auto candidate = entry.fullName.substr(0, slash + 1);
        if (!rootPrefix.has_value())
        {
            rootPrefix = candidate;
            continue;
        }

        if (*rootPrefix != candidate)
        {
            return {};
        }
    }

    return rootPrefix.value_or(std::string{});
}

std::uint64_t ComputeDataOffset(
    std::ifstream& stream,
    const std::uint64_t localHeaderOffset,
    const std::string& entryName)
{
    std::array<char, 30> localHeader{};
    ReadExactAt(
        stream,
        localHeaderOffset,
        localHeader.data(),
        localHeader.size(),
        "local ZIP header for " + entryName);
    if (ReadU32(localHeader.data()) != kLocalFileHeaderSignature)
    {
        throw std::runtime_error("Invalid local ZIP header for " + entryName);
    }

    const auto fileNameLength = ReadU16(localHeader.data() + 26);
    const auto extraFieldLength = ReadU16(localHeader.data() + 28);
    return localHeaderOffset + localHeader.size() + fileNameLength + extraFieldLength;
}

} // namespace

ZipArchive OpenZipArchive(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error("Failed to open ZIP archive: " + path.string());
    }

    const auto centralDirectory = LocateCentralDirectory(path);

    ZipArchive archive;
    archive.path = path;
    archive.entries.reserve(static_cast<std::size_t>(centralDirectory.recordCount));

    std::uint64_t offset = centralDirectory.offset;
    for (std::uint64_t index = 0; index < centralDirectory.recordCount; ++index)
    {
        std::array<char, 46> centralHeader{};
        ReadExactAt(
            stream,
            offset,
            centralHeader.data(),
            centralHeader.size(),
            "central ZIP directory header");
        if (ReadU32(centralHeader.data()) != kCentralDirectoryHeaderSignature)
        {
            throw std::runtime_error("Invalid central ZIP directory header");
        }

        const auto compressionMethod = ReadU16(centralHeader.data() + 10);
        const auto fileNameLength = ReadU16(centralHeader.data() + 28);
        const auto extraFieldLength = ReadU16(centralHeader.data() + 30);
        const auto commentLength = ReadU16(centralHeader.data() + 32);
        std::uint64_t compressedSize = ReadU32(centralHeader.data() + 20);
        std::uint64_t uncompressedSize = ReadU32(centralHeader.data() + 24);
        std::uint64_t localHeaderOffset = ReadU32(centralHeader.data() + 42);

        std::vector<char> variableData(
            static_cast<std::size_t>(fileNameLength + extraFieldLength + commentLength));
        ReadExactAt(
            stream,
            offset + centralHeader.size(),
            variableData.data(),
            variableData.size(),
            "central ZIP directory payload");

        const std::string fullName(
            variableData.data(),
            variableData.data() + fileNameLength);
        const std::vector<char> extraField(
            variableData.begin() + fileNameLength,
            variableData.begin() + fileNameLength + extraFieldLength);

        ApplyZip64ExtraField(
            extraField,
            uncompressedSize,
            compressedSize,
            localHeaderOffset);

        archive.entries.push_back(ZipEntry{
            .fullName = fullName,
            .relativeName = {},
            .compressionMethod = compressionMethod,
            .compressedSize = compressedSize,
            .uncompressedSize = uncompressedSize,
            .localHeaderOffset = localHeaderOffset,
            .dataOffset = ComputeDataOffset(stream, localHeaderOffset, fullName),
        });

        offset += centralHeader.size() + fileNameLength + extraFieldLength + commentLength;
    }

    archive.rootPrefix = ComputeRootPrefix(archive.entries);
    for (auto& entry : archive.entries)
    {
        if (archive.rootPrefix.empty())
        {
            entry.relativeName = entry.fullName;
        }
        else if (entry.fullName.rfind(archive.rootPrefix, 0) == 0)
        {
            entry.relativeName = entry.fullName.substr(archive.rootPrefix.size());
        }
        else
        {
            entry.relativeName = entry.fullName;
        }
    }

    return archive;
}

const ZipEntry* FindZipEntry(const ZipArchive& archive, const std::string_view relativeName)
{
    const auto matchesName = [relativeName](const ZipEntry& entry)
    {
        return entry.relativeName == relativeName || entry.fullName == relativeName;
    };

    const auto found = std::find_if(archive.entries.begin(), archive.entries.end(), matchesName);
    if (found == archive.entries.end())
    {
        return nullptr;
    }

    return &*found;
}

std::vector<char> ReadStoredZipEntry(
    const ZipArchive& archive,
    const std::string_view relativeName)
{
    const ZipEntry* entry = FindZipEntry(archive, relativeName);
    if (entry == nullptr)
    {
        throw std::runtime_error("ZIP entry was not found: " + std::string(relativeName));
    }
    if (entry->compressionMethod != 0)
    {
        throw std::runtime_error(
            "ZIP entry uses unsupported compression method " +
            std::to_string(entry->compressionMethod) + ": " + entry->relativeName);
    }

    std::ifstream stream(archive.path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error("Failed to reopen ZIP archive: " + archive.path.string());
    }

    std::vector<char> buffer(static_cast<std::size_t>(entry->uncompressedSize));
    if (!buffer.empty())
    {
        ReadExactAt(
            stream,
            entry->dataOffset,
            buffer.data(),
            buffer.size(),
            "stored ZIP entry " + entry->relativeName);
    }

    return buffer;
}

std::string ReadStoredZipTextEntry(
    const ZipArchive& archive,
    const std::string_view relativeName)
{
    const auto bytes = ReadStoredZipEntry(archive, relativeName);
    return std::string(bytes.begin(), bytes.end());
}

} // namespace s2s::model
