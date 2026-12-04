/**
 * @file BuildFileSystem.cpp
 * @brief Reads and writes loose files and files stored inside mounted GRP archives.
 */
#include "BuildFileSystem.h"
#include "../Platform/BuildPlatform.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <limits>
#include <system_error>

void BuildFileSystem::Shutdown() noexcept
{
    /**
     * @brief Handles unmount all for this part of NeoBuild.
     * @return The unmount all value.
     */
    UnmountAll();
    BuildModule::Shutdown();
}

/**
 * @brief Handles normalize group name for this part of NeoBuild.
 * @param name Name of the item to find.
 * @return The normalize group name value.
 */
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

/**
 * @brief Handles read u32 le for this part of NeoBuild.
 * @param bytes The bytes value used by this operation.
 * @return The read u32 le value.
 */
static std::uint32_t ReadU32LE(const std::uint8_t *bytes)
{
        return static_cast<std::uint32_t>(bytes[0]) |
            (static_cast<std::uint32_t>(bytes[1]) << 8) |
            (static_cast<std::uint32_t>(bytes[2]) << 16) |
            (static_cast<std::uint32_t>(bytes[3]) << 24);
}

// Build data ships with upper-case names (STUFF.DAT, NUKELAND.MAP) that games ask for in any
// case. Case-sensitive file systems need a match against the directory contents; an exact match
// is always preferred so existing behavior is unchanged.
/**
 * @brief Handles build match existing case for this part of NeoBuild.
 * @param path File path used by this operation.
 * @return The build match existing case value.
 */
static std::filesystem::path BuildMatchExistingCase(const std::filesystem::path &path)
{
    std::error_code error;
    if (std::filesystem::exists(path, error)) return path;

    const auto lower = [](std::string text)
    {
        for (char &c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return text;
    };

    std::filesystem::path result = path.root_path();
    for (const std::filesystem::path &part : path.relative_path())
    {
        const std::filesystem::path candidate = result / part;
        if (std::filesystem::exists(candidate, error))
        {
            result = candidate;
            continue;
        }
        const std::string wanted = lower(part.string());
        bool found = false;
        /**
         * @brief Handles iterator for this part of NeoBuild.
         * @param result The result value used by this operation.
         * @param error Receives a readable explanation if the operation fails.
         * @return The iterator value.
         */
        std::filesystem::directory_iterator iterator(
            /**
             * @brief Handles empty for this part of NeoBuild.
             * @return The empty value.
             */
            result.empty() ? std::filesystem::path(".") : result, error);
        if (!error)
        {
            for (const std::filesystem::directory_entry &entry : iterator)
            {
                if (lower(entry.path().filename().string()) != wanted) continue;
                result /= entry.path().filename();
                found = true;
                break;
            }
        }
        if (!found) return path;
    }
    return result;
}

bool BuildFileSystem::ReadFile(const std::filesystem::path &path, std::vector<std::uint8_t> &data) const
{
    if (!imports_ || !imports_->platform) return false;
    const std::filesystem::path resolved =
        /**
         * @brief Handles build match existing case for this part of NeoBuild.
         * @return The build match existing case value.
         */
        BuildMatchExistingCase(imports_->platform->ResolvePath(path));
    /**
     * @brief Handles file for this part of NeoBuild.
     * @param resolved The resolved value used by this operation.
     * @param ate The ate value used by this operation.
     * @return The file value.
     */
    std::ifstream file(resolved, std::ios::binary | std::ios::ate);
    if (!file) return false;

    const std::streamsize size = file.tellg();
    if (size < 0 || static_cast<std::uintmax_t>(size) > std::numeric_limits<std::size_t>::max())
        return false;

    /**
     * @brief Handles resize for this part of NeoBuild.
     * @return The resize value.
     */
    data.resize(static_cast<std::size_t>(size));
    /**
     * @brief Handles seekg for this part of NeoBuild.
     * @param beg The beg value used by this operation.
     * @return The seekg value.
     */
    file.seekg(0, std::ios::beg);
    if (!data.empty() && !file.read(reinterpret_cast<char *>(data.data()), size))
    {
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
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

    /**
     * @brief Handles file for this part of NeoBuild.
     * @param resolved The resolved value used by this operation.
     * @param trunc The trunc value used by this operation.
     * @return The file value.
     */
    std::ofstream file(resolved, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    if (!data.empty()) file.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
    return file.good();
}

bool BuildFileSystem::DeleteFile(const std::filesystem::path &path) const
{
    if (!imports_ || !imports_->platform || path.empty()) return false;
    const std::filesystem::path resolved =
        /**
         * @brief Handles build match existing case for this part of NeoBuild.
         * @return The build match existing case value.
         */
        BuildMatchExistingCase(imports_->platform->ResolvePath(path));
    std::error_code error;
    return std::filesystem::remove(resolved, error) && !error;
}

bool BuildFileSystem::MountGroupArchive(const std::filesystem::path &path)
{
    if (!imports_ || !imports_->platform) return false;
    const std::filesystem::path resolved =
        /**
         * @brief Handles build match existing case for this part of NeoBuild.
         * @return The build match existing case value.
         */
        BuildMatchExistingCase(imports_->platform->ResolvePath(path));
    /**
     * @brief Handles file for this part of NeoBuild.
     * @param resolved The resolved value used by this operation.
     * @param ate The ate value used by this operation.
     * @return The file value.
     */
    std::ifstream file(resolved, std::ios::binary | std::ios::ate);
    if (!file) return false;

    const std::streamoff fileSize = file.tellg();
    if (fileSize < 16) return false;
    /**
     * @brief Handles seekg for this part of NeoBuild.
     * @param beg The beg value used by this operation.
     * @return The seekg value.
     */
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
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param count The count value used by this operation.
     * @return The reserve value.
     */
    archive.entries.reserve(count);
    std::uint64_t payloadOffset = 16ull + static_cast<std::uint64_t>(count) * 16ull;

    for (std::uint32_t i = 0; i < count; ++i)
    {
        std::array<std::uint8_t, 16> record{};
        if (!file.read(reinterpret_cast<char *>(record.data()), static_cast<std::streamsize>(record.size()))) return false;

        /**
         * @brief Handles name for this part of NeoBuild.
         * @return The name value.
         */
        std::string name(reinterpret_cast<const char *>(record.data()), 12);
        name = NormalizeGroupName(name);
        const std::uint32_t size = ReadU32LE(record.data() + 12);
        if (payloadOffset + size > static_cast<std::uint64_t>(fileSize)) return false;
        archive.entries[name] = GroupEntry{ payloadOffset, size };
        payloadOffset += size;
    }

    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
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

        /**
         * @brief Handles file for this part of NeoBuild.
         * @param binary The binary value used by this operation.
         * @return The file value.
         */
        std::ifstream file(archive->path, std::ios::binary);
        if (!file) return false;
        /**
         * @brief Handles seekg for this part of NeoBuild.
         * @param beg The beg value used by this operation.
         * @return The seekg value.
         */
        file.seekg(static_cast<std::streamoff>(entry->second.offset), std::ios::beg);
        /**
         * @brief Handles resize for this part of NeoBuild.
         * @param size The size value used by this operation.
         * @return The resize value.
         */
        data.resize(entry->second.size);
        if (!data.empty() && !file.read(reinterpret_cast<char *>(data.data()), static_cast<std::streamsize>(data.size())))
        {
            /**
             * @brief Handles clear for this part of NeoBuild.
             * @return The clear value.
             */
            data.clear();
            return false;
        }
        return true;
    }
    return false;
}

void BuildFileSystem::UnmountAll() noexcept
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    groups_.clear();
}
