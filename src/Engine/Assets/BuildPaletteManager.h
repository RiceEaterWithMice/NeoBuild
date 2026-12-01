#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>

class BUILD_ENGINE_API BuildPaletteManager : public BuildModule
{
public:
    bool Initialize(const BuildEngineImports &imports) override;

    bool SetBasePalette(const std::array<std::uint8_t, 768> &palette);
    bool LoadPaletteData(const std::filesystem::path &path = "palette.dat");
    bool LoadLookupPalettes(const std::filesystem::path &path = "lookup.dat");
    bool SetBrightness(std::uint8_t brightness);
    std::uint8_t GetShadeColor(std::uint16_t shade, std::uint8_t color) const noexcept;
    std::uint16_t GetShadeCount() const noexcept;
    bool HasShadeTables() const noexcept;
    std::size_t GetAlternatePaletteCount() const noexcept;
    const std::array<std::uint8_t, 768> *GetAlternatePalette(std::size_t index) const noexcept;
    bool SetLookup(std::size_t index, const std::array<std::uint8_t, 768> &palette);
    const std::array<std::uint8_t, 768> *GetLookup(std::size_t index) const noexcept;
    std::uint8_t FindNearestColor(std::uint8_t red, std::uint8_t green, std::uint8_t blue) const noexcept;

private:
    void InitializeFallback();
    void RebuildActivePalettes();
};
