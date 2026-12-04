/**
 * @file BuildPaletteManager.h
 * @brief Defines the palette, lookup-table and shade services used by the renderer.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>

/**
 * @brief Loads base and lookup palettes, applies brightness and supplies the shade colors used by rendering.
 */

class BUILD_ENGINE_API BuildPaletteManager : public BuildModule
{
public:
    /**
     * @brief Connects the palette manager to BuildWorld and prepares its initial color tables.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Initialize(const BuildEngineImports &imports) override;

    /**
     * @brief Replaces the 256-color base palette used to draw indexed ART tiles.
     * @param palette Palette index used to draw the image.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetBasePalette(const std::array<std::uint8_t, 768> &palette);
    /**
     * @brief Loads the base palette and brightness data from palette.dat.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool LoadPaletteData(const std::filesystem::path &path = "palette.dat");
    /**
     * @brief Loads the palette lookup tables used for alternate color effects.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool LoadLookupPalettes(const std::filesystem::path &path = "lookup.dat");
    /**
     * @brief Rebuilds the active palette tables at the requested brightness level.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetBrightness(std::uint8_t brightness);
    /**
     * @brief Returns the palette color after applying the requested shade and color index.
     */

    std::uint8_t GetShadeColor(std::uint16_t shade, std::uint8_t color) const noexcept;
    std::uint16_t GetShadeCount() const noexcept;
    bool HasShadeTables() const noexcept;
    std::size_t GetAlternatePaletteCount() const noexcept;
    const std::array<std::uint8_t, 768> *GetAlternatePalette(std::size_t index) const noexcept;
    bool SetLookup(std::size_t index, const std::array<std::uint8_t, 768> &palette);
    const std::array<std::uint8_t, 768> *GetLookup(std::size_t index) const noexcept;
    /**
     * @brief Finds the closest entry in the base palette to the supplied RGB color.
     */

    std::uint8_t FindNearestColor(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const noexcept;

private:
    void InitializeFallback();
    void RebuildActivePalettes();
};
