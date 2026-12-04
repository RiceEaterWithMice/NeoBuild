/**
 * @file BuildPaletteManager.h
 * @brief Handles build palette manager as part of the shared engine.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>

/**
 * @brief Provides the build palette manager operations used by this part of NeoBuild.
 */
class BUILD_ENGINE_API BuildPaletteManager : public BuildModule
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;

    /**
     * @brief Sets the base palette to the value supplied by the caller.
     * @param palette Palette index used to draw the image.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetBasePalette(const std::array<std::uint8_t, 768> &palette);
    /**
     * @brief Loads palette data from the configured game data.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadPaletteData(const std::filesystem::path &path = "palette.dat");
    /**
     * @brief Loads lookup palettes from the configured game data.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadLookupPalettes(const std::filesystem::path &path = "lookup.dat");
    /**
     * @brief Sets the brightness to the value supplied by the caller.
     * @param brightness The brightness value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetBrightness(std::uint8_t brightness);
    /**
     * @brief Returns the current shade color.
     * @param shade The shade value used by this operation.
     * @param color The color value used by this operation.
     * @return The shade color value.
     */
    std::uint8_t GetShadeColor(std::uint16_t shade, std::uint8_t color) const noexcept;
    /**
     * @brief Returns the current shade count.
     * @return The shade count value.
     */
    std::uint16_t GetShadeCount() const noexcept;
    /**
     * @brief Checks whether this object has shade tables.
     * @return true when the condition is met; otherwise false.
     */
    bool HasShadeTables() const noexcept;
    /**
     * @brief Returns the current alternate palette count.
     * @return The alternate palette count value.
     */
    std::size_t GetAlternatePaletteCount() const noexcept;
    /**
     * @brief Returns the current alternate palette.
     * @param index The index value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const std::array<std::uint8_t, 768> *GetAlternatePalette(std::size_t index) const noexcept;
    /**
     * @brief Sets the lookup to the value supplied by the caller.
     * @param index The index value used by this operation.
     * @param palette Palette index used to draw the image.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetLookup(std::size_t index, const std::array<std::uint8_t, 768> &palette);
    /**
     * @brief Returns the current lookup.
     * @param index The index value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const std::array<std::uint8_t, 768> *GetLookup(std::size_t index) const noexcept;
    /**
     * @brief Finds nearest color using the supplied value.
     * @param red The red value used by this operation.
     * @param green The green value used by this operation.
     * @param blue The blue value used by this operation.
     * @return The find nearest color value.
     */
    std::uint8_t FindNearestColor(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const noexcept;

private:
    /**
     * @brief Handles initialize fallback for this object.
     */
    void InitializeFallback();
    /**
     * @brief Handles rebuild active palettes for this object.
     */
    void RebuildActivePalettes();
};
