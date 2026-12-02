#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <filesystem>
#include <vector>

class BUILD_ENGINE_API BuildArtManager : public BuildModule
{
public:
    bool LoadArchives(const std::filesystem::path &firstArchive = "tiles000.art");
    bool LoadArchive(const std::filesystem::path &archivePath, std::uint16_t archiveIndex = 0);
    void Clear() noexcept;
    std::int32_t GetAnimationOffset(std::size_t tileIndex, std::uint64_t clock) const noexcept;
    // Returns the frame index even when that frame is intentionally empty.
    std::size_t GetAnimatedTile(std::size_t tileIndex, std::uint64_t clock) const noexcept;

private:
    bool DecodeArchive(const std::vector<std::uint8_t> &data, std::uint16_t archiveIndex);
};
