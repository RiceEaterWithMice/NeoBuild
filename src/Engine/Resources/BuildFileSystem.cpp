#include "BuildFileSystem.h"
#include "../Platform/BuildPlatform.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <limits>

void BuildFileSystem::Shutdown() noexcept
{
    UnmountAll();
    BuildModule::Shutdown();
}

static std::string NormalizeGroupName(std::string name)
{
        const std::size_t separator = name.find_last_of("/\\");
        if (separator != std::string::npos) name.erase(0, separator + 1);
        while (!name.empty() && (name.back() == '\0' || name.back() == ' ')) name.pop_back();
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c)
        {
            return static_cast<char>(std::toupper(c));
        });
        return name;
}

static std::uint32_t ReadU32LE(const std::uint8_t *bytes)
{
        return static_cast<std::uint32_t>(bytes[0]) |
            (static_cast<std::uint32_t>(bytes[1]) << 8) |
            (static_cast<std::uint32_t>(bytes[2]) << 16) |
            (static_cast<std::uint32_t>(bytes[3]) << 24);
}

bool BuildFileSystem::ReadFile(const std::filesystem::path &path, std::vector<std::uint8_t> &data) const
{
    if (!imports_ || !imports_->platform) return false;
    const std::filesystem::path resolved = imports_->platform->ResolvePath(path);
    std::ifstream file(resolved, std::ios::binary | std::ios::ate);
    if (!file) return false;

    const std::streamsize size = file.tellg();
    if (size < 0 || static_cast<std::uintmax_t>(size) > std::numeric_limits<std::size_t>::max())
        return false;

    data.resize(static_cast<std::size_t>(size));
    file.seekg(0, std::ios::beg);
    if (!data.empty() && !file.read(reinterpret_cast<char *>(data.data()), size))
    {
        data.clear();
        return false;
    }
    return true;
}

bool BuildFileSystem::WriteFile(const std::filesystem::path &path, const std::vector<std::uint8_t> &data) const
{
    if (!imports_ || !imports_->platform) return false;
    const std::filesystem::path resolved = imports_->platform->ResolvePath(path);
    std::error_code error;
    if (!resolved.parent_path().empty())
        std::filesystem::create_directories(resolved.parent_path(), error);

    std::ofstream file(resolved, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    if (!data.empty()) file.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
    return file.good();
}

bool BuildFileSystem::MountGroupArchive(const std::filesystem::path &path)
{
    if (!imports_ || !imports_->platform) return false;
    const std::filesystem::path resolved = imports_->platform->ResolvePath(path);
    std::ifstream file(resolved, std::ios::binary | std::ios::ate);
    if (!file) return false;

    const std::streamoff fileSize = file.tellg();
    if (fileSize < 16) return false;
    file.seekg(0, std::ios::beg);

    std::array<std::uint8_t, 16> header{};
    if (!file.read(reinterpret_cast<char *>(header.data()), static_cast<std::streamsize>(header.size()))) return false;
    static constexpr std::array<std::uint8_t, 12> signature = {
        'K', 'e', 'n', 'S', 'i', 'l', 'v', 'e', 'r', 'm', 'a', 'n'
    };
    if (!std::equal(signature.begin(), signature.end(), header.begin())) return false;

    const std::uint32_t count = ReadU32LE(header.data() + 12);
    if (count > 65536 || 16ull + static_cast<std::uint64_t>(count) * 16ull > static_cast<std::uint64_t>(fileSize))
        return false;

    GroupArchive archive;
    archive.path = resolved;
    archive.entries.reserve(count);
    std::uint64_t payloadOffset = 16ull + static_cast<std::uint64_t>(count) * 16ull;

    for (std::uint32_t i = 0; i < count; ++i)
    {
        std::array<std::uint8_t, 16> record{};
        if (!file.read(reinterpret_cast<char *>(record.data()), static_cast<std::streamsize>(record.size()))) return false;

        std::string name(reinterpret_cast<const char *>(record.data()), 12);
        name = NormalizeGroupName(name);
        const std::uint32_t size = ReadU32LE(record.data() + 12);
        if (payloadOffset + size > static_cast<std::uint64_t>(fileSize)) return false;
        archive.entries[name] = GroupEntry{ payloadOffset, size };
        payloadOffset += size;
    }

    groups_.push_back(std::move(archive));
    return true;
}

bool BuildFileSystem::ReadGroupEntry(const std::string &name, std::vector<std::uint8_t> &data) const
{
    const std::string normalized = NormalizeGroupName(name);
    for (auto archive = groups_.rbegin(); archive != groups_.rend(); ++archive)
    {
        const auto entry = archive->entries.find(normalized);
        if (entry == archive->entries.end()) continue;

        std::ifstream file(archive->path, std::ios::binary);
        if (!file) return false;
        file.seekg(static_cast<std::streamoff>(entry->second.offset), std::ios::beg);
        data.resize(entry->second.size);
        if (!data.empty() && !file.read(reinterpret_cast<char *>(data.data()), static_cast<std::streamsize>(data.size())))
        {
            data.clear();
            return false;
        }
        return true;
    }
    return false;
}

void BuildFileSystem::UnmountAll() noexcept
{
    groups_.clear();
}
