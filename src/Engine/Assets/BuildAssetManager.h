/**
 * @file BuildAssetManager.h
 * @brief Handles build asset manager as part of the shared engine.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>
#include <filesystem>
#include <vector>

/**
 * @brief Provides the build asset manager operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildAssetManager : public BuildModule
{
public:
    /**
     * @brief Handles read asset for this object.
     * @param path File path used for this operation.
     * @param data Data buffer used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ReadAsset(const std::filesystem::path &path, std::vector<std::uint8_t> &data) const;
    /**
     * @brief Loads tables from the configured game data.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadTables(const std::filesystem::path &path = "tables.dat");
    /**
     * @brief Loads tile from the configured game data.
     * @param tileIndex The tile index value used by this operation.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadTile(std::size_t tileIndex, const std::filesystem::path &path);
    /**
     * @brief Handles store tile for this object.
     * @param tileIndex The tile index value used by this operation.
     * @param tile ART tile index to draw or inspect.
     * @return true when the operation succeeds; otherwise false.
     */
    bool StoreTile(std::size_t tileIndex, BuildTile tile);
    /**
     * @brief Returns the current tile.
     * @param tileIndex The tile index value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const BuildTile *GetTile(std::size_t tileIndex) const noexcept;
    /**
     * @brief Handles copy tile region for this object.
     * @param sourceTile The source tile value used by this operation.
     * @param sourceX The source x value used by this operation.
     * @param sourceY The source y value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param destinationTile The destination tile value used by this operation.
     * @param destinationX The destination x value used by this operation.
     * @param destinationY The destination y value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool CopyTileRegion(std::size_t sourceTile, std::int32_t sourceX, std::int32_t sourceY,
                        std::uint32_t width, std::uint32_t height, std::size_t destinationTile,
                        std::int32_t destinationX, std::int32_t destinationY);
    /**
     * @brief Handles rotate square tile for this object.
     * @param tileIndex The tile index value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RotateSquareTile(std::size_t tileIndex);
    /**
     * @brief Handles clear for this object.
     */
    void Clear() noexcept;
};
