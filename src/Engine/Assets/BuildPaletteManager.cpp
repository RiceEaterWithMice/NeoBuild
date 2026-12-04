/**
 * @file BuildPaletteManager.cpp
 * @brief Loads palette tables and prepares color data for rendering.
 */
#include "BuildPaletteManager.h"

#include "BuildAssetManager.h"
#include "../Core/BuildWorld.h"
#include "../Resources/BuildFileSystem.h"

#include <algorithm>
#include <limits>
#include <vector>

bool BuildPaletteManager::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;
    if (!imports.world->basePaletteValid)
        /**
         * @brief Handles initialize fallback for this part of NeoBuild.
         * @return The initialize fallback value.
         */
        InitializeFallback();
    return true;
}

void BuildPaletteManager::InitializeFallback()
{
    if (!imports_ || !imports_->world) return;

    BuildWorld &world = *imports_->world;
    for (std::size_t color = 0; color < 256; ++color)
    {
        world.basePalette[color * 3] = static_cast<std::uint8_t>(color & 63u);
        world.basePalette[color * 3 + 1] = static_cast<std::uint8_t>((color >> 1u) & 63u);
        world.basePalette[color * 3 + 2] = static_cast<std::uint8_t>((color >> 2u) & 63u);
    }
    world.palette = world.basePalette;
    world.basePaletteValid = true;

    constexpr std::uint16_t fallbackShadeCount = 32;
    world.paletteShadeCount = fallbackShadeCount;
    world.shadeLookupValid = false;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world.alternatePalettes.clear();
    world.brightnessLevel = 15;
    /**
     * @brief Handles resize for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The resize value.
     */
    world.shadeLookup.resize(static_cast<std::size_t>(fallbackShadeCount) * 256u);
    for (std::size_t shade = 0; shade < fallbackShadeCount; ++shade)
        for (std::size_t color = 0; color < 256; ++color)
            world.shadeLookup[shade * 256u + color] = static_cast<std::uint8_t>(color);

    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    world.translucencyTable.fill(0);
    for (std::size_t shade = 0; shade < 16; ++shade)
        for (std::size_t value = 0; value < 64; ++value)
            world.brightnessTable[shade * 64u + value] = static_cast<std::uint8_t>(
                std::min<std::size_t>(63, (value * (shade + 1u)) / 16u));
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    world.paletteLookup.fill({});
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    world.paletteLookupBase.fill({});
    world.paletteLookupBase[0] = world.basePalette;
    world.paletteLookup[0] = world.basePalette;
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return The fill value.
     */
    world.paletteLookupValid.fill(false);
    world.paletteLookupValid[0] = true;
    /**
     * @brief Handles rebuild active palettes for this part of NeoBuild.
     * @return The rebuild active palettes value.
     */
    RebuildActivePalettes();
}

bool BuildPaletteManager::SetBasePalette(const std::array<std::uint8_t, 768> &palette)
{
    if (!imports_ || !imports_->world) return false;
    BuildWorld &world = *imports_->world;
    world.basePalette = palette;
    world.palette = palette;
    world.basePaletteValid = true;
    world.paletteLookupBase[0] = palette;
    world.paletteLookupValid[0] = true;
    /**
     * @brief Handles rebuild active palettes for this part of NeoBuild.
     * @return The rebuild active palettes value.
     */
    RebuildActivePalettes();
    return true;
}

bool BuildPaletteManager::LoadPaletteData(const std::filesystem::path &path)
{
    if (!imports_ || !imports_->world || !imports_->assets) return false;
    std::vector<std::uint8_t> data;
    if (!imports_->assets->ReadAsset(path, data) || data.size() < 770u)
        return false;

    const std::uint16_t shadeCount = static_cast<std::uint16_t>(data[768]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[769]) << 8);
    if (shadeCount == 0 || shadeCount > 256) return false;

    const std::size_t shadeBytes = static_cast<std::size_t>(shadeCount) * 256u;
    const std::size_t translucencyOffset = 770u + shadeBytes;
    constexpr std::size_t translucencyBytes = 256u * 256u;
    if (translucencyOffset > data.size() ||
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        translucencyBytes > data.size() - translucencyOffset)
        return false;

    BuildWorld &world = *imports_->world;
    std::array<std::uint8_t, 768> basePalette{};
    std::copy_n(data.begin(), basePalette.size(), basePalette.begin());
    if (std::any_of(basePalette.begin(), basePalette.end(),
                    [](std::uint8_t value) { return value > 63u; }))
        return false;
    /**
     * @brief Handles shade lookup for this part of NeoBuild.
     * @return The shade lookup value.
     */
    std::vector<std::uint8_t> shadeLookup(
        /**
         * @brief Handles begin for this part of NeoBuild.
         * @return The begin value.
         */
        data.begin() + 770,
        /**
         * @brief Handles begin for this part of NeoBuild.
         * @return The begin value.
         */
        data.begin() + static_cast<std::ptrdiff_t>(translucencyOffset));
    std::array<std::uint8_t, 65536> translucency{};
    std::copy_n(data.begin() + static_cast<std::ptrdiff_t>(translucencyOffset),
                /**
                 * @brief Handles size for this part of NeoBuild.
                 * @return The size value.
                 */
                translucency.size(), translucency.begin());

    world.basePalette = basePalette;
    world.palette = basePalette;
    world.basePaletteValid = true;
    world.paletteShadeCount = shadeCount;
    world.shadeLookup = std::move(shadeLookup);
    world.shadeLookupValid = true;
    world.translucencyTable = translucency;
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    world.paletteLookupBase.fill({});
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @param false The false value used by this operation.
     * @return The fill value.
     */
    world.paletteLookupValid.fill(false);
    world.paletteLookupBase[0] = basePalette;
    world.paletteLookupValid[0] = true;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world.alternatePalettes.clear();
    /**
     * @brief Handles rebuild active palettes for this part of NeoBuild.
     * @return The rebuild active palettes value.
     */
    RebuildActivePalettes();
    return true;
}
bool BuildPaletteManager::LoadLookupPalettes(const std::filesystem::path &path)
{
    if (!imports_ || !imports_->world || !imports_->assets) return false;
    BuildWorld &world = *imports_->world;
    if (!world.basePaletteValid) InitializeFallback();

    std::vector<std::uint8_t> data;
    if (!imports_->assets->ReadAsset(path, data) || data.empty()) return false;

    const std::size_t count = data[0];
    const std::size_t lookupBytes = 1u + count * 257u;
    if (lookupBytes > data.size() || (data.size() - lookupBytes) % 768u != 0)
        return false;

    std::array<std::array<std::uint8_t, 768>, BuildMaxPalettes> lookupPalettesBase{};
    std::array<bool, BuildMaxPalettes> lookupReady{};
    lookupPalettesBase[0] = world.basePalette;
    lookupReady[0] = true;
    std::array<bool, BuildMaxPalettes> seen{};
    seen[0] = true;

    std::size_t cursor = 1;
    for (std::size_t entry = 0; entry < count; ++entry)
    {
        const std::size_t paletteIndex = data[cursor++];
        if (paletteIndex == 0 || paletteIndex >= BuildMaxPalettes || seen[paletteIndex])
            return false;
        seen[paletteIndex] = true;

        std::array<std::uint8_t, 768> paletteBase{};
        for (std::size_t color = 0; color < 256; ++color)
        {
            // BUILD reserves index 255 for transparency in ART tiles.
            const std::uint8_t remapped = color == 255 ? 255 : data[cursor + color];
            const std::size_t sourceOffset = static_cast<std::size_t>(remapped) * 3u;
            paletteBase[color * 3] = world.basePalette[sourceOffset];
            paletteBase[color * 3 + 1] = world.basePalette[sourceOffset + 1];
            paletteBase[color * 3 + 2] = world.basePalette[sourceOffset + 2];
        }
        cursor += 256;
        lookupPalettesBase[paletteIndex] = paletteBase;
        lookupReady[paletteIndex] = true;
    }

    std::vector<std::array<std::uint8_t, 768>> alternatePalettes;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The reserve value.
     */
    alternatePalettes.reserve((data.size() - lookupBytes) / 768u);
    while (cursor < data.size())
    {
        std::array<std::uint8_t, 768> alternatePalette{};
        std::copy_n(data.begin() + static_cast<std::ptrdiff_t>(cursor),
                    /**
                     * @brief Handles size for this part of NeoBuild.
                     * @return The size value.
                     */
                    alternatePalette.size(), alternatePalette.begin());
        if (std::any_of(alternatePalette.begin(), alternatePalette.end(),
                        [](std::uint8_t value) { return value > 63u; }))
            return false;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param alternatePalette The alternate palette value used by this operation.
         * @return The push_back value.
         */
        alternatePalettes.push_back(alternatePalette);
        cursor += alternatePalette.size();
    }

    world.paletteLookupBase = std::move(lookupPalettesBase);
    world.paletteLookupValid = lookupReady;
    world.alternatePalettes = std::move(alternatePalettes);
    /**
     * @brief Handles rebuild active palettes for this part of NeoBuild.
     * @return The rebuild active palettes value.
     */
    RebuildActivePalettes();
    return true;
}
bool BuildPaletteManager::SetBrightness(std::uint8_t brightness)
{
    if (!imports_ || !imports_->world) return false;
    imports_->world->brightnessLevel = static_cast<std::uint8_t>(
        std::min<std::size_t>(brightness, 15));
    /**
     * @brief Handles rebuild active palettes for this part of NeoBuild.
     * @return The rebuild active palettes value.
     */
    RebuildActivePalettes();
    return true;
}

void BuildPaletteManager::RebuildActivePalettes()
{
    if (!imports_ || !imports_->world) return;
    BuildWorld &world = *imports_->world;
    const std::size_t brightnessOffset = static_cast<std::size_t>(world.brightnessLevel) * 64u;

    for (std::size_t paletteIndex = 0; paletteIndex < BuildMaxPalettes; ++paletteIndex)
    {
        if (!world.paletteLookupValid[paletteIndex]) continue;
        const auto &source = world.paletteLookupBase[paletteIndex];
        auto &destination = world.paletteLookup[paletteIndex];
        for (std::size_t channel = 0; channel < destination.size(); ++channel)
        {
            const std::size_t component = std::min<std::size_t>(source[channel], 63u);
            destination[channel] = world.brightnessTable[brightnessOffset + component];
        }
    }

    world.palette = world.paletteLookupValid[0]
        ? world.paletteLookup[0] : world.basePalette;
    ++world.resourceRevision;
}

std::uint8_t BuildPaletteManager::GetShadeColor(std::uint16_t shade, std::uint8_t color) const noexcept
{
    if (!imports_ || !imports_->world) return color;
    const BuildWorld &world = *imports_->world;
    if (world.paletteShadeCount == 0 || world.shadeLookup.empty()) return color;
    const std::size_t row = std::min<std::size_t>(shade, world.paletteShadeCount - 1);
    return world.shadeLookup[row * 256u + color];
}

std::uint16_t BuildPaletteManager::GetShadeCount() const noexcept
{
    return imports_ && imports_->world ? imports_->world->paletteShadeCount : 0;
}

bool BuildPaletteManager::HasShadeTables() const noexcept
{
    return imports_ && imports_->world && imports_->world->shadeLookupValid;
}

std::size_t BuildPaletteManager::GetAlternatePaletteCount() const noexcept
{
    return imports_ && imports_->world ? imports_->world->alternatePalettes.size() : 0;
}

/**
 * @brief Returns the current alternate palette.
 * @param index Index of the item to read or update.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const std::array<std::uint8_t, 768> *BuildPaletteManager::GetAlternatePalette(
    std::size_t index) const noexcept
{
    if (!imports_ || !imports_->world || index >= imports_->world->alternatePalettes.size())
        return nullptr;
    return &imports_->world->alternatePalettes[index];
}

bool BuildPaletteManager::SetLookup(std::size_t index, const std::array<std::uint8_t, 768> &palette)
{
    if (!imports_ || !imports_->world || index >= BuildMaxPalettes) return false;
    imports_->world->paletteLookupBase[index] = palette;
    imports_->world->paletteLookupValid[index] = true;
    /**
     * @brief Handles rebuild active palettes for this part of NeoBuild.
     * @return The rebuild active palettes value.
     */
    RebuildActivePalettes();
    return true;
}

/**
 * @brief Returns the current lookup.
 * @param index Index of the item to read or update.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
const std::array<std::uint8_t, 768> *BuildPaletteManager::GetLookup(std::size_t index) const noexcept
{
    if (!imports_ || !imports_->world || index >= BuildMaxPalettes ||
        !imports_->world->paletteLookupValid[index])
        return nullptr;
    return &imports_->world->paletteLookup[index];
}

std::uint8_t BuildPaletteManager::FindNearestColor(std::uint8_t red, std::uint8_t green,
                                                   std::uint8_t blue) const noexcept
{
    if (!imports_ || !imports_->world) return 0;
    const auto &palette = imports_->world->basePaletteValid
        ? imports_->world->basePalette : imports_->world->palette;
    std::uint32_t bestDistance = std::numeric_limits<std::uint32_t>::max();
    std::uint8_t bestIndex = 0;

    for (std::uint32_t index = 0; index < 256; ++index)
    {
        const std::int32_t dr = static_cast<std::int32_t>(palette[index * 3]) - red;
        const std::int32_t dg = static_cast<std::int32_t>(palette[index * 3 + 1]) - green;
        const std::int32_t db = static_cast<std::int32_t>(palette[index * 3 + 2]) - blue;
        const std::uint32_t distance = static_cast<std::uint32_t>(dr * dr + dg * dg + db * db);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestIndex = static_cast<std::uint8_t>(index);
        }
    }
    return bestIndex;
}
