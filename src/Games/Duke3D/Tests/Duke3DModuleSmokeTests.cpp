/**
 * @file Duke3DModuleSmokeTests.cpp
 * @brief Checks that the Duke3D module can be loaded and started by the host.
 */
#include <Core/BuildEngine.h>
#include <Runtime/BuildApplication.h>
#include <SDK/BuildGame.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <iostream>
#include <string>
#include <vector>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
/**
 * @brief Handles append u16 for this part of the game.
 * @param bytes The bytes value used by this operation.
 * @param value Value to set or check.
 */
void AppendU16(std::vector<std::uint8_t> &bytes, std::uint16_t value)
{
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    bytes.push_back(static_cast<std::uint8_t>(value));
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    bytes.push_back(static_cast<std::uint8_t>(value >> 8));
}

/**
 * @brief Handles append u32 for this part of the game.
 * @param bytes The bytes value used by this operation.
 * @param value Value to set or check.
 */
void AppendU32(std::vector<std::uint8_t> &bytes, std::uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
        /**
         * @brief Handles push_back for this part of the game.
         * @return The push_back value.
         */
        bytes.push_back(static_cast<std::uint8_t>(value >> shift));
}

/**
 * @brief Handles write bytes for this part of the game.
 * @param path File path used by this operation.
 * @param bytes The bytes value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteBytes(const std::filesystem::path &path,
                const std::vector<std::uint8_t> &bytes)
{
    /**
     * @brief Handles file for this part of the game.
     * @param path File path used by this operation.
     * @param trunc The trunc value used by this operation.
     * @return The file value.
     */
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    /**
     * @brief Handles write for this part of the game.
     * @return The write value.
     */
    file.write(reinterpret_cast<const char *>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
    return file.good();
}

/**
 * @brief Handles write art fixture for this part of the game.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteArtFixture(const std::filesystem::path &path)
{
    constexpr std::uint32_t TileCount = 4896;
    std::vector<std::uint8_t> bytes;
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, 1);
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @param TileCount The tile count value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, TileCount);
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, 0);
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, TileCount - 1);

    for (std::uint32_t tile = 0; tile < TileCount; ++tile)
        /**
         * @brief Handles append u16 for this part of the game.
         * @param bytes The bytes value used by this operation.
         * @param tile ART tile index to draw or inspect.
         * @return The append u16 value.
         */
        AppendU16(bytes, tile == 4895 ? 0 : 2);
    for (std::uint32_t tile = 0; tile < TileCount; ++tile)
        /**
         * @brief Handles append u16 for this part of the game.
         * @param bytes The bytes value used by this operation.
         * @param tile ART tile index to draw or inspect.
         * @return The append u16 value.
         */
        AppendU16(bytes, tile == 4895 ? 0 : 2);
    for (std::uint32_t tile = 0; tile < TileCount; ++tile)
        /**
         * @brief Handles append u32 for this part of the game.
         * @param bytes The bytes value used by this operation.
         * @param tile ART tile index to draw or inspect.
         * @return The append u32 value.
         */
        AppendU32(bytes, tile == 4894 ? (1u | 128u) : 0u);
    for (std::uint32_t tile = 0; tile < TileCount; ++tile)
        if (tile != 4895)
            /**
             * @brief Handles insert for this part of the game.
             * @return The insert value.
             */
            bytes.insert(bytes.end(), { 1, 2, 3, 4 });

    return WriteBytes(path, bytes);
}

/**
 * @brief Handles write tables fixture for this part of the game.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteTablesFixture(const std::filesystem::path &path)
{
    // Sine table, radar angles, fonts, small font, and the 16-level brightness table.
    return WriteBytes(path, std::vector<std::uint8_t>(8448, 0));
}

/**
 * @brief Handles write palette fixture for this part of the game.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WritePaletteFixture(const std::filesystem::path &path)
{
    /**
     * @brief Handles bytes for this part of the game.
     * @return The bytes value.
     */
    std::vector<std::uint8_t> bytes(768, 32);
    /**
     * @brief Handles append u16 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(bytes, 1);
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), 256, 0);
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), 65536, 0);
    return WriteBytes(path, bytes);
}

/**
 * @brief Handles write lookup fixture for this part of the game.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteLookupFixture(const std::filesystem::path &path)
{
    std::vector<std::uint8_t> bytes = { 2 };
    for (const std::uint8_t palette : { 21, 23 })
    {
        /**
         * @brief Handles push_back for this part of the game.
         * @param palette Palette index used to draw the image.
         * @return The push_back value.
         */
        bytes.push_back(palette);
        /**
         * @brief Handles insert for this part of the game.
         * @return The insert value.
         */
        bytes.insert(bytes.end(), 256, 0);
    }
    return WriteBytes(path, bytes);
}

/**
 * @brief Handles write sound fixture for this part of the game.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteSoundFixture(const std::filesystem::path &path)
{
    std::vector<std::uint8_t> bytes;
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), { 'R', 'I', 'F', 'F' });
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, 38);
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' });
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, 16);
    /**
     * @brief Handles append u16 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(bytes, 1);
    /**
     * @brief Handles append u16 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(bytes, 1);
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, 11025);
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, 22050);
    /**
     * @brief Handles append u16 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(bytes, 2);
    /**
     * @brief Handles append u16 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(bytes, 16);
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), { 'd', 'a', 't', 'a' });
    /**
     * @brief Handles append u32 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(bytes, 2);
    /**
     * @brief Handles append u16 for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(bytes, 0);
    return WriteBytes(path, bytes);
}

/**
 * @brief Handles append u16 be for this part of the game.
 * @param bytes The bytes value used by this operation.
 * @param value Value to set or check.
 */
void AppendU16BE(std::vector<std::uint8_t> &bytes, std::uint16_t value)
{
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    bytes.push_back(static_cast<std::uint8_t>(value >> 8));
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    bytes.push_back(static_cast<std::uint8_t>(value));
}

/**
 * @brief Handles append u32 be for this part of the game.
 * @param bytes The bytes value used by this operation.
 * @param value Value to set or check.
 */
void AppendU32BE(std::vector<std::uint8_t> &bytes, std::uint32_t value)
{
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    bytes.push_back(static_cast<std::uint8_t>(value >> 24));
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    bytes.push_back(static_cast<std::uint8_t>(value >> 16));
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    bytes.push_back(static_cast<std::uint8_t>(value >> 8));
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    bytes.push_back(static_cast<std::uint8_t>(value));
}

/**
 * @brief Handles write midi fixture for this part of the game.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteMidiFixture(const std::filesystem::path &path)
{
    std::vector<std::uint8_t> bytes;
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), { 'M', 'T', 'h', 'd' });
    /**
     * @brief Handles append u32 be for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 be value.
     */
    AppendU32BE(bytes, 6);
    /**
     * @brief Handles append u16 be for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 be value.
     */
    AppendU16BE(bytes, 0);
    /**
     * @brief Handles append u16 be for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 be value.
     */
    AppendU16BE(bytes, 1);
    /**
     * @brief Handles append u16 be for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u16 be value.
     */
    AppendU16BE(bytes, 480);
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), { 'M', 'T', 'r', 'k' });
    /**
     * @brief Handles append u32 be for this part of the game.
     * @param bytes The bytes value used by this operation.
     * @return The append u32 be value.
     */
    AppendU32BE(bytes, 11);
    /**
     * @brief Handles insert for this part of the game.
     * @return The insert value.
     */
    bytes.insert(bytes.end(), {
        0, 0xff, 0x51, 3, 0x07, 0xa1, 0x20,
        0, 0xff, 0x2f, 0
    });
    return WriteBytes(path, bytes);
}

/**
 * @brief Handles write legacy user con for this part of the game.
 * @param directory The directory value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteLegacyUserCon(const std::filesystem::path &directory)
{
    /**
     * @brief Handles user for this part of the game.
     * @param trunc The trunc value used by this operation.
     * @return The user value.
     */
    std::ofstream user(directory / "USER.CON", std::ios::trunc);
    if (!user) return false;
    user << "definesound PIG_DYING SMOKE.WAV 0 0 0 0 0\n"
         << "definesound PIG_PAIN SMOKE.WAV 0 0 0 0 0\n"
         << "definesound DUKE_LAND_HURT SMOKE.WAV 0 0 0 0 0\n"
         << "definesound KICK_HIT SMOKE.WAV 0 0 0 0 0\n"
         << "definesound PISTOL_FIRE SMOKE.WAV 0 0 0 0 0\n"
         << "definesound SHOTGUN_FIRE SMOKE.WAV 0 0 0 0 0\n"
         << "definesound CHAINGUN_FIRE SMOKE.WAV 0 0 0 0 0\n"
         << "definesound RPG_SHOOT SMOKE.WAV 0 0 0 0 0\n"
         << "definesound PIPEBOMB_BOUNCE SMOKE.WAV 0 0 0 0 0\n"
         << "definesound SHRINKER_FIRE SMOKE.WAV 0 0 0 0 0\n"
         << "definesound CAT_FIRE SMOKE.WAV 0 0 0 0 0\n"
         << "definesound LASERTRIP_ONWALL SMOKE.WAV 0 0 0 0 0\n"
         << "definesound PISTOL_BODYHIT SMOKE.WAV 0 0 0 0 0\n"
         << "definesound RPG_EXPLODE SMOKE.WAV 0 0 0 0 0\n"
         << "definesound EXPANDERSHOOT SMOKE.WAV 0 0 0 0 0\n";
    return user.good();
}

/**
 * @brief Handles write logo anm fixture for this part of the game.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteLogoAnmFixture(const std::filesystem::path &path)
{
    constexpr std::size_t PageOffset = 0x0b00;
    constexpr std::size_t DescriptorOffset = 1280;
    const std::vector<std::uint8_t> firstFrame = {
        0x42, 0, 1, 0,
        0x80, 0xff, 0xff, 1,
        0x80, 0xff, 0xff, 1,
        0x80, 0xff, 0xff, 1,
        0x80, 0x03, 0xfa, 1,
        0x80, 0, 0
    };
    const std::vector<std::uint8_t> secondFrame = {
        0x42, 0, 1, 0,
        0x81, 1, 2,
        0x80, 0, 0
    };
    const std::size_t recordBytes = firstFrame.size() + secondFrame.size();
    /**
     * @brief Handles bytes for this part of the game.
     * @param recordBytes The record bytes value used by this operation.
     * @return The bytes value.
     */
    std::vector<std::uint8_t> bytes(PageOffset + 8u + 4u + recordBytes, 0);
    const auto writeU16 = [&bytes](std::size_t offset, std::uint16_t value)
    {
        bytes[offset] = static_cast<std::uint8_t>(value & 0xffu);
        bytes[offset + 1] = static_cast<std::uint8_t>(value >> 8);
    };
    const auto writeU32 = [&bytes](std::size_t offset, std::uint32_t value)
    {
        for (unsigned int shift = 0; shift < 32; shift += 8)
            bytes[offset + shift / 8] = static_cast<std::uint8_t>((value >> shift) & 0xffu);
    };

    std::copy_n("LPF ", 4, bytes.begin());
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(4, 256);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(6, 1);
    /**
     * @brief Handles write u32 for this part of the game.
     * @return The write u32 value.
     */
    writeU32(8, 2);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(12, 256);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(14, static_cast<std::uint16_t>(DescriptorOffset));
    std::copy_n("ANIM", 4, bytes.begin() + 16);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(20, 320);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(22, 200);
    bytes[29] = 1;
    bytes[31] = 1;
    /**
     * @brief Handles write u32 for this part of the game.
     * @return The write u32 value.
     */
    writeU32(64, 2);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(68, 18);

    bytes[256 + 4] = 63;
    bytes[256 + 5] = 32;
    bytes[256 + 6] = 16;

    /**
     * @brief Handles write u16 for this part of the game.
     * @param DescriptorOffset The descriptor offset value used by this operation.
     * @return The write u16 value.
     */
    writeU16(DescriptorOffset, 0);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(DescriptorOffset + 2, 2);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(DescriptorOffset + 4, static_cast<std::uint16_t>(recordBytes));
    /**
     * @brief Handles write u16 for this part of the game.
     * @param PageOffset The page offset value used by this operation.
     * @return The write u16 value.
     */
    writeU16(PageOffset, 0);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(PageOffset + 2, 2);
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(PageOffset + 4, static_cast<std::uint16_t>(recordBytes));
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(PageOffset + 8, static_cast<std::uint16_t>(firstFrame.size()));
    /**
     * @brief Handles write u16 for this part of the game.
     * @return The write u16 value.
     */
    writeU16(PageOffset + 10, static_cast<std::uint16_t>(secondFrame.size()));
    std::copy(firstFrame.begin(), firstFrame.end(),
        /**
         * @brief Handles begin for this part of the game.
         * @return The begin value.
         */
        bytes.begin() + static_cast<std::ptrdiff_t>(PageOffset + 12));
    std::copy(secondFrame.begin(), secondFrame.end(),
        /**
         * @brief Handles begin for this part of the game.
         * @return The begin value.
         */
        bytes.begin() + static_cast<std::ptrdiff_t>(PageOffset + 12 + firstFrame.size()));
    return WriteBytes(path, bytes);
}

/**
 * @brief Handles write required manifests for this part of the game.
 * @param directory The directory value used by this operation.
 * @param useLegacyUserCon The use legacy user con value used by this operation.
 * @param sharewareEdition The shareware edition value used by this operation.
 * @param atomicEdition The atomic edition value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteRequiredManifests(const std::filesystem::path &directory,
                            bool useLegacyUserCon, bool sharewareEdition,
                            bool atomicEdition)
{
    /**
     * @brief Handles edition for this part of the game.
     * @param trunc The trunc value used by this operation.
     * @return The edition value.
     */
    std::ofstream edition(directory / "DUKE3D.EDITION", std::ios::trunc);
    if (!edition) return false;
    edition << (sharewareEdition ? "shareware\n" :
        (atomicEdition ? "atomic\n" : "registered\n"));
    if (!edition.good()) return false;

    if (useLegacyUserCon)
        return WriteLegacyUserCon(directory);
    /**
     * @brief Handles sounds for this part of the game.
     * @param trunc The trunc value used by this operation.
     * @return The sounds value.
     */
    std::ofstream sounds(directory / "DUKE3D.SOUNDS", std::ios::trunc);
    if (!sounds) return false;
    sounds << "enemy_death SMOKE.WAV\n"
           << "enemy_pain SMOKE.WAV\n"
           << "player_pain SMOKE.WAV\n"
           << "kick_fire SMOKE.WAV\n"
           << "pistol_fire SMOKE.WAV\n"
           << "shotgun_fire SMOKE.WAV\n"
           << "chaingun_fire SMOKE.WAV\n"
           << "rpg_fire SMOKE.WAV\n"
           << "pipebomb_throw SMOKE.WAV\n"
           << "shrinker_fire SMOKE.WAV\n"
           << "devastator_fire SMOKE.WAV\n"
           << "tripmine_place SMOKE.WAV\n"
           // The synthetic 1.3D-style fixture intentionally omits Atomic-only
           // Freeze Ray and Expander sounds. Their unavailable weapon slots must
           // not prevent the module from initializing.
           << "bullet_impact SMOKE.WAV\n"
           << "explosion SMOKE.WAV\n";
    if (!sounds.good()) return false;

    /**
     * @brief Handles music for this part of the game.
     * @param trunc The trunc value used by this operation.
     * @return The music value.
     */
    std::ofstream music(directory / "DUKE3D.MUSIC", std::ios::trunc);
    if (!music) return false;
    music << "E1L1.MAP SMOKE.MID\n";
    return music.good();
}

/**
 * @brief Handles write map fixture for this part of the game.
 * @param directory The directory value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteMapFixture(const std::filesystem::path &directory)
{
    auto engine = std::make_unique<BuildEngine>();
    if (!engine->ConfigureRenderer(nullptr) || !engine->Initialize()) return false;

    /**
     * @brief Returns the current exports.
     * @return The get exports value.
     */
    engine->GetExports().platform->SetGameContentDirectory(directory);
    BuildWorld &world = engine->GetWorld();
    BuildSector sector;
    sector.firstWall = 0;
    sector.wallCount = 4;
    sector.ceilingZ = -4096;
    sector.floorZ = 4096;
    sector.ceilingTexture = 0;
    sector.floorTexture = 0;
    world.sectors = { sector };
    world.walls = {
        BuildWall{ 0, 0, 1 },
        BuildWall{ 4096, 0, 2 },
        BuildWall{ 4096, 4096, 3 },
        BuildWall{ 0, 4096, 0 }
    };
    world.camera.position = { 2048.0, 2048.0, 0.0 };
    world.camera.angle = 0;
    world.camera.horizon = 100;
    world.camera.sector = 0;

    const bool saved = engine->GetExports().maps->Save("E1L1.MAP");
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    engine->Shutdown();
    return saved;
}

/**
 * @brief Handles write manifest for this part of the game.
 * @param path File path used by this operation.
 * @param modulePath The module path value used by this operation.
 * @param contentDirectory The content directory value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
bool WriteManifest(const std::filesystem::path &path,
                   const std::filesystem::path &modulePath,
                   const std::string &contentDirectory)
{
    /**
     * @brief Handles file for this part of the game.
     * @param path File path used by this operation.
     * @param trunc The trunc value used by this operation.
     * @return The file value.
     */
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file << "{\n"
         << "  \"id\": \"duke3d-smoke\",\n"
         << "  \"name\": \"Duke3D Module Smoke Test\",\n"
         << "  \"version\": \"test\",\n"
         << "  \"apiVersion\": " << BuildGameApiVersion << ",\n"
         /**
          * @brief Handles filename for this part of the game.
          * @return The filename value.
          */
         << "  \"module\": \"" << modulePath.filename().string() << "\",\n"
         << "  \"contentDirectory\": \"" << contentDirectory << "\"\n"
         << "}\n";
    return file.good();
}
}

/**
 * @brief Handles run duke3 d module smoke tests for this part of the game.
 * @param argc The argc value used by this operation.
 * @param argv The argv value used by this operation.
 * @return The run duke3 d module smoke tests value.
 */
int RunDuke3DModuleSmokeTests(int argc, char **argv)
{
    bool useLegacyUserCon = false;
    bool sharewareEdition = false;
    bool atomicEdition = false;
    bool logoAnm = false;
    if (argc < 2 || argc > 6)
    {
        std::cerr << "Usage: duke3d_module_smoke_tests <Duke3DGame-module> "
                     "[--legacy-user-con] [--shareware-edition] "
                     "[--atomic-edition] [--logo-anm]\n";
        return 2;
    }
    for (int index = 2; index < argc; ++index)
    {
        const std::string option = argv[index];
        if (option == "--legacy-user-con")
            useLegacyUserCon = true;
        /**
         * @brief Handles if for this part of the game.
         * @param option The option value used by this operation.
         * @return The if value.
         */
        else if (option == "--shareware-edition")
            sharewareEdition = true;
        /**
         * @brief Handles if for this part of the game.
         * @param option The option value used by this operation.
         * @return The if value.
         */
        else if (option == "--atomic-edition")
            atomicEdition = true;
        /**
         * @brief Handles if for this part of the game.
         * @param option The option value used by this operation.
         * @return The if value.
         */
        else if (option == "--logo-anm")
            logoAnm = true;
        else
        {
            std::cerr << "Unknown module smoke option: " << option << '\n';
            return 2;
        }
    }

    const std::filesystem::path modulePath = std::filesystem::absolute(argv[1]);
    std::error_code error;
    if (!std::filesystem::is_regular_file(modulePath, error) || error)
    {
        /**
         * @brief Handles string for this part of the game.
         * @return The string value.
         */
        std::cerr << "Duke3D game module does not exist: " << modulePath.string() << '\n';
        return 2;
    }

    if ((sharewareEdition && atomicEdition) ||
        (logoAnm && sharewareEdition))
    {
        std::cerr << "LOGO.ANM is only valid for registered/Atomic editions\\n";
        return 2;
    }

    const std::string suffix = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const std::string contentDirectory = "DataSmoke-" + suffix;
    const std::filesystem::path contentPath = modulePath.parent_path() / contentDirectory;
    const std::filesystem::path manifestPath =
        /**
         * @brief Handles parent_path for this part of the game.
         * @return The parent_path value.
         */
        modulePath.parent_path() / ("duke3d-smoke-" + suffix + ".json");

    std::filesystem::create_directories(contentPath, error);
    if (error || !WriteArtFixture(contentPath / "TILES000.ART") ||
        /**
         * @brief Handles write tables fixture for this part of the game.
         * @return The write tables fixture value.
         */
        !WriteTablesFixture(contentPath / "TABLES.DAT") ||
        /**
         * @brief Handles write palette fixture for this part of the game.
         * @return The write palette fixture value.
         */
        !WritePaletteFixture(contentPath / "PALETTE.DAT") ||
        /**
         * @brief Handles write lookup fixture for this part of the game.
         * @return The write lookup fixture value.
         */
        !WriteLookupFixture(contentPath / "LOOKUP.DAT") ||
        /**
         * @brief Handles write sound fixture for this part of the game.
         * @return The write sound fixture value.
         */
        !WriteSoundFixture(contentPath / "SMOKE.WAV") ||
        /**
         * @brief Handles write midi fixture for this part of the game.
         * @return The write midi fixture value.
         */
        !WriteMidiFixture(contentPath / "SMOKE.MID") ||
        /**
         * @brief Handles write required manifests for this part of the game.
         * @param contentPath The content path value used by this operation.
         * @param useLegacyUserCon The use legacy user con value used by this operation.
         * @param sharewareEdition The shareware edition value used by this operation.
         * @param atomicEdition The atomic edition value used by this operation.
         * @return The write required manifests value.
         */
        !WriteRequiredManifests(contentPath, useLegacyUserCon, sharewareEdition, atomicEdition) ||
        (logoAnm && !WriteLogoAnmFixture(contentPath / "LOGO.ANM")) ||
        /**
         * @brief Handles write map fixture for this part of the game.
         * @param contentPath The content path value used by this operation.
         * @return The write map fixture value.
         */
        !WriteMapFixture(contentPath) ||
        /**
         * @brief Handles write manifest for this part of the game.
         * @param manifestPath The manifest path value used by this operation.
         * @param modulePath The module path value used by this operation.
         * @param contentDirectory The content directory value used by this operation.
         * @return The write manifest value.
         */
        !WriteManifest(manifestPath, modulePath, contentDirectory))
    {
        std::cerr << "Could not create the synthetic Duke3D content fixture\n";
        std::filesystem::remove_all(contentPath, error);
        std::filesystem::remove(manifestPath, error);
        return 3;
    }

    BuildApplicationOptions options;
    options.gameModule = manifestPath;
    options.window.headless = true;
    options.enableAudio = false;
    options.maximumFrames = 4;
    options.fixedUpdateSeconds = 1.0 / 60.0;

    auto application = std::make_unique<BuildApplication>();
    std::string runError;
    const bool succeeded = application->Run(options, &runError);
    std::filesystem::remove_all(contentPath, error);
    std::filesystem::remove(manifestPath, error);

    if (!succeeded)
    {
        std::cerr << "Duke3D module smoke test failed: " << runError << '\n';
        return 4;
    }

    std::cout << "Duke3D module loaded with "
              << (useLegacyUserCon ? "legacy USER.CON audio" : "a DUKE3D.SOUNDS manifest")
              << " and " << (sharewareEdition ? "shareware" : "registered")
              << " edition selection, ran four headless frames and shut down cleanly\n";
    return 0;
}
