#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace s2s::model
{

struct ZipEntry
{
    std::string fullName;
    std::string relativeName;
    std::uint16_t compressionMethod = 0;
    std::uint64_t compressedSize = 0;
    std::uint64_t uncompressedSize = 0;
    std::uint64_t localHeaderOffset = 0;
    std::uint64_t dataOffset = 0;
};

struct ZipArchive
{
    std::filesystem::path path;
    std::string rootPrefix;
    std::vector<ZipEntry> entries;
};

ZipArchive OpenZipArchive(const std::filesystem::path& path);
const ZipEntry* FindZipEntry(const ZipArchive& archive, std::string_view relativeName);
std::vector<char> ReadStoredZipEntry(
    const ZipArchive& archive,
    std::string_view relativeName);
std::string ReadStoredZipTextEntry(
    const ZipArchive& archive,
    std::string_view relativeName);

} // namespace s2s::model
