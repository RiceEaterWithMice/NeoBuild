/**
 * @file BuildFileSystem.h
 * @brief Reads and writes loose files and files stored inside mounted GRP archives.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * @brief Reads and writes loose files and files stored inside mounted GRP archives.
 */
class BUILD_ENGINE_API BuildFileSystem : public BuildModule
{
public:
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;
    /**
     * @brief Reads the file at path and places its bytes in data.
     * @param path File path used by this operation.
     * @param data Data buffer used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ReadFile(const std::filesystem::path &path, std::vector<std::uint8_t> &data) const;
    /**
     * @brief Writes the bytes in data to the file at path.
     * @param path File path used by this operation.
     * @param data Data buffer used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool WriteFile(const std::filesystem::path &path, const std::vector<std::uint8_t> &data) const;
    /**
     * @brief Removes the file at the supplied path.
     * @param path File path used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DeleteFile(const std::filesystem::path &path) const;
    /**
     * @brief Opens a GRP archive and records the entries it contains.
     * @param path File path used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool MountGroupArchive(const std::filesystem::path &path);
    /**
     * @brief Finds a named entry in the mounted GRP archives and copies its bytes into data.
     * @param name Name of the item to find.
     * @param data Data buffer used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ReadGroupEntry(const std::string &name, std::vector<std::uint8_t> &data) const;
    /**
     * @brief Closes every GRP archive mounted by this file system.
     */
    void UnmountAll() noexcept;

private:
    /**
     * @brief Stores the group entry data used by this part of NeoBuild.
     */
    struct GroupEntry
    {
        std::uint64_t offset = 0;
        std::uint32_t size = 0;
    };

    /**
     * @brief Stores the group archive data used by this part of NeoBuild.
     */
    struct GroupArchive
    {
        std::filesystem::path path;
        std::unordered_map<std::string, GroupEntry> entries;
    };

    std::vector<GroupArchive> groups_;
};
