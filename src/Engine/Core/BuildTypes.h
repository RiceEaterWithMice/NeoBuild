/**
 * @file BuildTypes.h
 * @brief Defines BUILD map geometry, camera, viewport, ART tile and overlay data structures.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

inline constexpr std::size_t BuildMaxPalettes = 256;
inline constexpr std::size_t BuildPaletteColors = 256;
inline constexpr std::size_t BuildMaxSectors = 1024;
inline constexpr std::size_t BuildMaxWalls = 8192;
inline constexpr std::size_t BuildMaxSprites = 4096;
inline constexpr std::size_t BuildMaxTiles = 6144;
inline constexpr std::size_t BuildMaxSpritesOnScreen = 1024;

/**
 * @brief Stores an x/y coordinate used by BUILD map geometry and editor tools.
 */

struct BuildVector2
{
    double x = 0.0;
    double y = 0.0;
};

/**
 * @brief Stores an x/y/z position or direction used by cameras, sprites and collision queries.
 */

struct BuildVector3
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

/**
 * @brief Stores one BUILD sector's wall range, floor and ceiling heights, textures, shades and tags.
 */

struct BuildSector
{
    std::uint32_t firstWall = 0;
    std::uint32_t wallCount = 0;
    std::int32_t ceilingZ = 0;
    std::int32_t floorZ = 0;
    std::uint16_t ceilingFlags = 0;
    std::uint16_t floorFlags = 0;
    std::int16_t ceilingTexture = -1;
    std::int16_t ceilingSlope = 0;
    std::int8_t ceilingShade = 0;
    std::uint8_t ceilingPalette = 0;
    std::uint8_t ceilingXPan = 0;
    std::uint8_t ceilingYPan = 0;
    std::int16_t floorTexture = -1;
    std::int16_t floorSlope = 0;
    std::int8_t floorShade = 0;
    std::uint8_t floorPalette = 0;
    std::uint8_t floorXPan = 0;
    std::uint8_t floorYPan = 0;
    std::int8_t visibility = 0;
    std::uint8_t reserved = 0;
    std::int16_t lotag = 0;
    std::int16_t hitag = 0;
    std::int16_t extra = -1;
};

/**
 * @brief Stores one BUILD wall's vertex, portal links, texture settings and map tags.
 */

struct BuildWall
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::uint32_t point2 = 0;
    std::int32_t nextWall = -1;
    std::int32_t nextSector = -1;
    std::uint16_t flags = 0;
    std::int16_t texture = -1;
    std::int16_t overTexture = -1;
    std::int8_t shade = 0;
    std::uint8_t palette = 0;
    std::uint8_t xRepeat = 0;
    std::uint8_t yRepeat = 0;
    std::uint8_t xPan = 0;
    std::uint8_t yPan = 0;
    std::int16_t lotag = 0;
    std::int16_t hitag = 0;
    std::int16_t extra = -1;
};

/**
 * @brief Stores a map sprite's position, sector, tile, movement, ownership and drawing settings.
 */

struct BuildSprite
{
    BuildVector3 position;
    std::int16_t sector = -1;
    std::int16_t status = -1;
    std::int16_t texture = -1;
    std::uint16_t flags = 0;
    std::uint8_t palette = 0;
    std::int8_t shade = 0;
    std::uint8_t clipDistance = 32;
    std::uint8_t xRepeat = 0;
    std::uint8_t yRepeat = 0;
    std::int8_t xOffset = 0;
    std::int8_t yOffset = 0;
    std::int16_t angle = 0;
    std::int16_t owner = -1;
    std::int16_t xVelocity = 0;
    std::int16_t yVelocity = 0;
    std::int16_t zVelocity = 0;
    std::int16_t lotag = 0;
    std::int16_t hitag = 0;
    std::int16_t extra = -1;
    std::int32_t voxelAsset = -1;
    double voxelScale = 32.0;
};

/**
 * @brief Stores an ART tile's dimensions, animation flags and indexed pixel data.
 */

struct BuildTile
{
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t animation = 0;
    std::vector<std::uint8_t> pixels;
};

/**
 * @brief Stores the camera position, viewing angle, horizon, sector and clip settings.
 */

struct BuildCamera
{
    BuildVector3 position;
    std::int32_t angle = 0;
    std::int32_t horizon = 100;
    std::int32_t sector = -1;
    double fieldOfView = 90.0;
    double rollDegrees = 0.0;
    double nearClipPlane = 0.01;
    double farClipPlane = 10000.0;
};

/**
 * @brief Stores the pixel rectangle and aspect ratio used for rendering.
 */

struct BuildViewport
{
    std::uint32_t width = 640;
    std::uint32_t height = 480;
    double aspect = 4.0 / 3.0;
    // Framebuffer origin, measured from the lower-left corner.
    std::uint32_t x = 0;
    std::uint32_t y = 0;
};

/**
 * @brief Identifies the type of queued overlay command: line, text, tile or indexed image.
 */

enum class BuildOverlayType : std::uint8_t
{
    Line,
    TileQuad,
    Text,
    IndexedImage
};

/**
 * @brief Stores a screen position and texture coordinate for an overlay vertex.
 */

struct BuildOverlayVertex
{
    float x = 0.0f;
    float y = 0.0f;
    float u = 0.0f;
    float v = 0.0f;
};

/**
 * @brief Stores the geometry, palette and drawing settings for one queued overlay item.
 */

struct BuildOverlayCommand
{
    BuildOverlayType type = BuildOverlayType::Line;
    std::array<BuildOverlayVertex, 4> vertices{};
    std::string text;
    std::uint32_t tile = 0;
    std::uint8_t palette = 0;
    std::int8_t shade = 0;
    bool smallFont = false;
    bool translucent = false;
    bool flipX = false;
    bool flipY = false;
    std::vector<std::uint8_t> imagePixels;
    std::array<std::uint8_t, 768> imagePalette{};
    std::uint32_t imageWidth = 0;
    std::uint32_t imageHeight = 0;
    bool hasClip = false;
    float clipX = 0.0f;
    float clipY = 0.0f;
    float clipWidth = 0.0f;
    float clipHeight = 0.0f;
};

/**
 * @brief Controls the automap position, zoom, rotation, grid and visibility options.
 */

struct BuildAutomapOptions
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 320.0f;
    float height = 200.0f;
    double centerX = 0.0;
    double centerY = 0.0;
    double scale = 0.05;
    double gridSpacing = 1024.0;
    std::int32_t angle = 0;
    bool rotateWithCamera = false;
    bool showGrid = false;
    bool showSprites = true;
    bool showPlayerDirection = true;
    bool respectVisibility = false;
};

/**
 * @brief Stores ART tile dimensions, animation information and the archive location of its pixel data.
 */

struct BuildArtTileInfo
{
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    std::uint32_t animation = 0;
    std::uint64_t dataOffset = 0;
    std::uint16_t archive = 0;
    bool valid = false;
};
