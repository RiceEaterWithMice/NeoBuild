/**
 * @file BuildAssetManager.h
 * @brief Defines game table loading and the storage and editing of ART tile images.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"
#include "../Core/BuildTypes.h"

#include <cstdint>
#include <filesystem>
#include <vector>

/**
 * @brief Loads game tables and keeps the ART tiles used by the renderer and editor.
 */

class BUILD_ENGINE_API BuildAssetManager : public BuildModule
{
public:
    /**
     * @brief Reads a named game asset from the file system or a mounted GRP archive.
     * @param path File path used for this operation.
     * @param data Data buffer used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool ReadAsset(const std::filesystem::path &path, std::vector<std::uint8_t> &data) const;
    /**
     * @brief Loads the tile and resource tables used to interpret game assets.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool LoadTables(const std::filesystem::path &path = "tables.dat");
    /**
     * @brief Loads an image file and stores its pixels under the supplied ART tile index.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool LoadTile(std::size_t tileIndex, const std::filesystem::path &path);
    /**
     * @brief Replaces the image data stored for an ART tile.
     * @param tile ART tile index to draw or inspect.
     * @return true when the operation succeeds; otherwise false.
     */

    bool StoreTile(std::size_t tileIndex, BuildTile tile);
    const BuildTile *GetTile(std::size_t tileIndex) const noexcept;
    /**
     * @brief Copies a rectangular pixel region from one ART tile into another.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @return true when the operation succeeds; otherwise false.
     */

    bool CopyTileRegion(std::size_t sourceTile, std::int32_t sourceX, std::int32_t sourceY,
                        std::uint32_t width, std::uint32_t height, std::size_t destinationTile,
                        std::int32_t destinationX, std::int32_t destinationY);
    /**
     * @brief Rotates the pixels of a square ART tile by one quarter turn.
     * @return true when the operation succeeds; otherwise false.
     */

    bool RotateSquareTile(std::size_t tileIndex);
    void Clear() noexcept;
};
