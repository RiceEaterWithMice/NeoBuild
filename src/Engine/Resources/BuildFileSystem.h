#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

class BUILD_ENGINE_API BuildFileSystem : public BuildModule
{
public:
    void Shutdown() noexcept override;
    bool ReadFile(const std::filesystem::path &path, std::vector<std::uint8_t> &data) const;
    bool WriteFile(const std::filesystem::path &path, const std::vector<std::uint8_t> &data) const;
    bool DeleteFile(const std::filesystem::path &path) const;
    bool MountGroupArchive(const std::filesystem::path &path);
    bool ReadGroupEntry(const std::string &name, std::vector<std::uint8_t> &data) const;
    void UnmountAll() noexcept;

private:
    struct GroupEntry
    {
        std::uint64_t offset = 0;
        std::uint32_t size = 0;
    };

    struct GroupArchive
    {
        std::filesystem::path path;
        std::unordered_map<std::string, GroupEntry> entries;
    };

    std::vector<GroupArchive> groups_;
};
