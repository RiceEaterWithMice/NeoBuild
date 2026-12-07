#include <Core/BuildEngine.h>
#include <Assets/BuildArtManager.h>
#include <Assets/BuildMapManager.h>
#include <Resources/BuildLzwCompression.h>
#include <Resources/BuildAnmAnimation.h>
#include <Systems/BuildAnmPlayer.h>
#include <Resources/BuildVoxel.h>
#include <Core/BuildMirrorSystem.h>
#include <Geometry/BuildPortalVisibility.h>
#include <Renderer/BuildSurfaceTextureMapping.h>
#include <Renderer/BuildWallTextureMapping.h>
#include <Renderer/BuildPortalWallSpanGeometry.h>
#include <Systems/BuildReliableUdpNetwork.h>
#include <Systems/BuildTimer.h>
#include <View/BuildViewSystem.h>
#include <Runtime/BuildGameManifest.h>
#include <SDK/BuildGame.h>
#include <Systems/BuildInputSystem.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <memory>
#include <vector>
#include <thread>
#include <chrono>

static void AppendU16(std::vector<std::uint8_t> &data, std::uint16_t value)
{
    data.push_back(static_cast<std::uint8_t>(value & 0xffu));
    data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
}

static void AppendU32(std::vector<std::uint8_t> &data, std::uint32_t value)
{
    data.push_back(static_cast<std::uint8_t>(value & 0xffu));
    data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
    data.push_back(static_cast<std::uint8_t>((value >> 16) & 0xffu));
    data.push_back(static_cast<std::uint8_t>((value >> 24) & 0xffu));
}

static void TestEngineOwnershipAndGeometry(BuildEngine &engine)
{
    const BuildEngineImports &imports = engine.GetImports();
    const BuildEngineExports &exports = engine.GetExports();
    assert(imports.engine == &engine);
    assert(imports.world == &engine.GetWorld());
    assert(imports.assets == exports.assets);
    assert(imports.art == exports.art);
    assert(imports.maps == exports.maps);
    assert(exports.engine == &engine);
    assert(exports.world == &engine.GetWorld());
    assert(exports.fileSystem != nullptr);
    assert(exports.assets != nullptr);
    assert(exports.art != nullptr);
    assert(exports.maps != nullptr);
    assert(exports.geometry != nullptr);
    assert(exports.sprites != nullptr);
    assert(exports.renderer == nullptr);
    assert(exports.network != nullptr);
    assert(exports.input != nullptr);
    assert(exports.console != nullptr);
    assert(exports.debugOverlay != nullptr);
    assert(exports.animations != nullptr);
    assert(imports.animations == exports.animations);
    assert(exports.audio != nullptr);

    BuildWorld &world = engine.GetWorld();
    world.sectors.push_back(BuildSector{ 0, 4, -100, 100 });
    world.walls = {
        BuildWall{ 0, 0, 1 },
        BuildWall{ 10, 0, 2 },
        BuildWall{ 10, 10, 3 },
        BuildWall{ 0, 10, 0 }
    };

    assert(exports.mirrors != nullptr);
    std::uint64_t mirrorId = 0;
    assert(exports.mirrors->AddSurface(0, mirrorId, 0.8f, 0.75f));
    assert(mirrorId != 0);
    assert(exports.mirrors->IsMirrorWall(0));
    assert(exports.mirrors->FindSurface(mirrorId) != nullptr);
    assert(exports.mirrors->SetReflectivity(mirrorId, 0.5f));
    assert(exports.mirrors->SetResolutionScale(mirrorId, 0.5f));
    assert(!exports.mirrors->SetReflectivity(mirrorId, std::numeric_limits<float>::quiet_NaN()));
    assert(exports.mirrors->SetEnabled(mirrorId, false));
    assert(!exports.mirrors->IsMirrorWall(0));
    std::uint64_t duplicateMirrorId = 0;
    assert(!exports.mirrors->AddSurface(0, duplicateMirrorId));
    assert(exports.mirrors->SetEnabled(mirrorId, true));
    assert(exports.mirrors->IsMirrorWall(0));
    assert(!exports.mirrors->AddSurface(0, mirrorId));
    assert(exports.mirrors->RemoveSurface(mirrorId));
    assert(!exports.mirrors->IsMirrorWall(0));
    assert(!exports.mirrors->AddSurface(99, mirrorId));

    assert(exports.geometry->IsInsideSector(0, BuildVector2{ 5.0, 5.0 }));
    assert(!exports.geometry->IsInsideSector(0, BuildVector2{ 15.0, 5.0 }));
    assert(exports.geometry->FindSector(BuildVector2{ 5.0, 5.0 }) == 0);

    BuildSprite sprite;
    sprite.sector = 0;
    const std::int32_t spriteIndex = exports.sprites->Create(sprite);
    assert(spriteIndex == 0);
    assert(exports.sprites->Get(0) != nullptr);
    assert(exports.sprites->Destroy(0));
    assert(exports.sprites->Get(0) == nullptr);

    BuildTile tile;
    tile.width = 2;
    tile.height = 2;
    tile.pixels = { 1, 2, 3, 4 };
    assert(exports.assets->StoreTile(0, std::move(tile)));
    assert(exports.assets->GetTile(0)->pixels.size() == 4);

    std::array<std::uint8_t, 768> palette{};
    palette[3] = 255;
    assert(exports.palette->SetBasePalette(palette));
    assert(exports.palette->FindNearestColor(255, 0, 0) == 1);
}


static void TestGroupArchives(BuildEngine &engine, const std::filesystem::path &directory)
{
    std::filesystem::create_directories(directory);
    const auto writeGroup = [&](const std::filesystem::path &path, std::uint8_t value)
    {
        std::vector<std::uint8_t> archive;
        const char signature[] = "KenSilverman";
        archive.insert(archive.end(), signature, signature + 12);
        AppendU32(archive, 1);
        const char filename[12] = { 'A', 'S', 'S', 'E', 'T', '.', 'D', 'A', 'T', 0, 0, 0 };
        archive.insert(archive.end(), filename, filename + 12);
        AppendU32(archive, 3);
        archive.insert(archive.end(), { value, static_cast<std::uint8_t>(value + 1),
                                       static_cast<std::uint8_t>(value + 2) });
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char *>(archive.data()),
                   static_cast<std::streamsize>(archive.size()));
        assert(file.good());
    };

    const auto firstGroup = directory / "first.grp";
    const auto secondGroup = directory / "second.grp";
    writeGroup(firstGroup, 10);
    writeGroup(secondGroup, 20);

    BuildFileSystem *fileSystem = engine.GetExports().fileSystem;
    assert(fileSystem->MountGroupArchive(firstGroup));
    assert(fileSystem->MountGroupArchive(secondGroup));

    std::vector<std::uint8_t> data;
    assert(fileSystem->ReadGroupEntry("asset.dat", data));
    assert((data == std::vector<std::uint8_t>{ 20, 21, 22 }));
    assert(engine.GetExports().assets->ReadAsset("ASSET.DAT", data));
    assert((data == std::vector<std::uint8_t>{ 20, 21, 22 }));
}

static std::vector<std::uint8_t> MakeSyntheticAnmFixture()
{
    constexpr std::size_t DescriptorOffset = 1280;
    constexpr std::size_t PageOffset = 0x0b00;
    constexpr std::size_t PageStride = 0x10000;
    const auto makeRecord = [](const std::vector<std::uint8_t> &runSkipDump)
    {
        std::vector<std::uint8_t> record = { 0x42, 0, 1, 0 };
        record.insert(record.end(), runSkipDump.begin(), runSkipDump.end());
        return record;
    };

    const std::vector<std::uint8_t> firstFrame = {
        0x80, 0xff, 0xff, 1,
        0x80, 0xff, 0xff, 1,
        0x80, 0xff, 0xff, 1,
        0x80, 0x03, 0xfa, 1,
        0x80, 0, 0
    };
    const std::vector<std::uint8_t> secondFrame = {
        0x81, 1, 2,
        0x80, 0x02, 0x00,             // Long skip, kind zero.
        0x80, 0x01, 0x40,             // Long skip, kind one.
        0x80, 0x02, 0x80, 3, 4,       // Long dump.
        0x80, 0x02, 0xc0, 5,          // Long run.
        0x80, 0, 0
    };
    const std::vector<std::uint8_t> loopDelta = {
        0x81, 1, 1,
        0x80, 0, 0
    };
    const std::vector<std::vector<std::uint8_t>> records = {
        makeRecord(firstFrame),
        makeRecord(secondFrame),
        {},
        makeRecord(loopDelta)
    };

    const std::size_t firstPageBytes = records[2].size() + records[3].size();
    const std::size_t secondPageBytes = records[0].size() + records[1].size();
    const std::size_t secondPageOffset = PageOffset + PageStride;
    std::vector<std::uint8_t> anm(
        secondPageOffset + 8u + 4u + secondPageBytes, 0);
    const auto writeU16 = [&anm](std::size_t offset, std::uint16_t value)
    {
        anm[offset] = static_cast<std::uint8_t>(value & 0xffu);
        anm[offset + 1] = static_cast<std::uint8_t>((value >> 8) & 0xffu);
    };
    const auto writeU32 = [&anm](std::size_t offset, std::uint32_t value)
    {
        for (unsigned int shift = 0; shift < 32; shift += 8)
            anm[offset + shift / 8] = static_cast<std::uint8_t>((value >> shift) & 0xffu);
    };

    std::copy_n("LPF ", 4, anm.begin());
    writeU16(4, 256);
    writeU16(6, 2);
    writeU32(8, static_cast<std::uint32_t>(records.size()));
    writeU16(12, 256);
    writeU16(14, static_cast<std::uint16_t>(DescriptorOffset));
    std::copy_n("ANIM", 4, anm.begin() + 16);
    writeU16(20, 320);
    writeU16(22, 200);
    anm[26] = 1;
    anm[27] = 1;
    anm[29] = 1;
    anm[31] = 1;
    writeU32(64, static_cast<std::uint32_t>(records.size()));
    writeU16(68, 18);

    // Palette-cycle data is retained, but original Duke3D leaves the palette fixed.
    writeU16(128, 0x1234);
    writeU16(130, 0x2345);
    writeU16(132, 0x0003); // Active and reverse flags are preserved, not applied.
    anm[134] = 10;
    anm[135] = 12;

    // Palette entries are B,G,R,pad. The decoder exports six-bit RGB values.
    anm[256 + 4] = 120;
    anm[256 + 5] = 80;
    anm[256 + 6] = 40;
    anm[256 + 7] = 255;
    anm[256 + 10 * 4] = 4;
    anm[256 + 10 * 4 + 1] = 8;
    anm[256 + 10 * 4 + 2] = 12;
    anm[256 + 11 * 4] = 16;
    anm[256 + 11 * 4 + 1] = 20;
    anm[256 + 11 * 4 + 2] = 24;
    anm[256 + 12 * 4] = 28;
    anm[256 + 12 * 4 + 1] = 32;
    anm[256 + 12 * 4 + 2] = 36;

    // Physical page order intentionally differs from logical frame order:
    // the first page contains records 2 and 3, while the second has 0 and 1.
    writeU16(DescriptorOffset, 2);
    writeU16(DescriptorOffset + 2, 2);
    writeU16(DescriptorOffset + 4, static_cast<std::uint16_t>(firstPageBytes));
    writeU16(DescriptorOffset + 6, 0);
    writeU16(DescriptorOffset + 8, 2);
    writeU16(DescriptorOffset + 10, static_cast<std::uint16_t>(secondPageBytes));

    const auto writePage = [&](std::size_t pageOffset,
                               std::size_t firstRecord,
                               std::size_t recordCount,
                               std::uint16_t pageFlags,
                               std::size_t pageBytes)
    {
        // The descriptor is repeated at the front of each large page.
        writeU16(pageOffset, static_cast<std::uint16_t>(firstRecord));
        writeU16(pageOffset + 2, static_cast<std::uint16_t>(recordCount) | pageFlags);
        writeU16(pageOffset + 4, static_cast<std::uint16_t>(pageBytes));
        std::size_t dataOffset = pageOffset + 8u + recordCount * 2u;
        for (std::size_t index = 0; index < recordCount; ++index)
        {
            const auto &record = records[firstRecord + index];
            writeU16(pageOffset + 8u + index * 2u,
                     static_cast<std::uint16_t>(record.size()));
            std::copy(record.begin(), record.end(),
                      anm.begin() + static_cast<std::ptrdiff_t>(dataOffset));
            dataOffset += record.size();
        }
    };
    writePage(PageOffset, 2, 2, 0, firstPageBytes);
    writePage(secondPageOffset, 0, 2, 0, secondPageBytes);
    return anm;
}

static void TestAnmAnimation()
{
    const std::vector<std::uint8_t> anm = MakeSyntheticAnmFixture();
    BuildAnmAnimation decoder;
    std::string error;
    assert(decoder.Load(anm, &error));
    assert(error.empty());
    assert(decoder.IsLoaded());
    assert(decoder.GetFrameCount() == 4);
    assert(decoder.GetPlaybackFrameCount() == 3);
    assert(decoder.HasValidLoopDelta());
    assert(decoder.GetFramesPerSecond() == 18);
    assert(decoder.GetPalette()[3] == 10);
    assert(decoder.GetPalette()[4] == 20);
    assert(decoder.GetPalette()[5] == 30);
    const auto &paletteCycles = decoder.GetPaletteCycles();
    assert(paletteCycles.size() == BuildAnmAnimation::PaletteCycleCount);
    assert(paletteCycles[0].firstWord == 0x1234);
    assert(paletteCycles[0].rate == 0x2345);
    assert(paletteCycles[0].flags == 0x0003);
    assert(paletteCycles[0].low == 10 && paletteCycles[0].high == 12);
    assert(paletteCycles[1].firstWord == 0 && paletteCycles[1].rate == 0 &&
           paletteCycles[1].flags == 0 && paletteCycles[1].low == 0 &&
           paletteCycles[1].high == 0);
    const std::array<std::uint8_t, 768> fixedPalette = decoder.GetPalette();

    std::vector<std::uint8_t> pixels;
    assert(decoder.DecodeFrame(0, pixels, &error));
    assert(pixels.size() == BuildAnmAnimation::PixelCount);
    assert(std::all_of(pixels.begin(), pixels.end(),
                       [](std::uint8_t pixel) { return pixel == 1; }));

    assert(decoder.DecodeFrame(1, pixels, &error));
    assert(decoder.GetPalette() == fixedPalette);
    assert(pixels[0] == 1 && pixels[1] == 2);
    // The first short skip moves one pixel, then the following short dump writes pixel 2.
    // The two long skips therefore place the long dump at index 16,389.
    assert(std::all_of(pixels.begin() + 2, pixels.begin() + 16389,
                       [](std::uint8_t pixel) { return pixel == 1; }));
    assert(pixels[16389] == 3 && pixels[16390] == 4);
    assert(pixels[16391] == 5 && pixels[16392] == 5);

    assert(decoder.DecodeFrame(2, pixels, &error));
    assert(pixels[0] == 1 && pixels[1] == 2); // Empty record holds the previous image.

    assert(decoder.DecodeFrame(3, pixels, &error));
    // This fixture's final record is a partial loop delta: it rewrites pixel 1.
    // Other changed pixels remain as they were in the preceding displayed frame.
    assert(pixels[0] == 1 && pixels[1] == 1);
    assert(std::all_of(pixels.begin() + 2, pixels.begin() + 16389,
                       [](std::uint8_t pixel) { return pixel == 1; }));
    assert(pixels[16389] == 3 && pixels[16390] == 4);
    assert(pixels[16391] == 5 && pixels[16392] == 5);

    // Seeking backwards resets the image before applying the requested delta chain.
    assert(decoder.DecodeFrame(1, pixels, &error));
    assert(pixels[0] == 1 && pixels[1] == 2);
    assert(!decoder.DecodeFrame(4, pixels, &error));
    assert(pixels.empty());

    // Both long skips must stay inside ANIMLIB's 64 KiB image work buffer.
    std::vector<std::uint8_t> overflowingRunSkip = anm;
    const auto replaceWord = [&overflowingRunSkip](const std::array<std::uint8_t, 3> &pattern)
    {
        const auto found = std::search(
            overflowingRunSkip.begin(), overflowingRunSkip.end(),
            pattern.begin(), pattern.end());
        assert(found != overflowingRunSkip.end());
        found[1] = 0xff;
        found[2] = 0x7f;
    };
    replaceWord({ 0x80, 0x02, 0x00 });
    replaceWord({ 0x80, 0x01, 0x40 });
    BuildAnmAnimation overflowDecoder;
    assert(overflowDecoder.Load(overflowingRunSkip, &error));
    assert(overflowDecoder.DecodeFrame(0, pixels, &error));
    assert(!overflowDecoder.DecodeFrame(1, pixels, &error));
    assert(pixels.empty());


    // In the original RunSkipDump format, a zero short/long run count means 65,536.
    const auto makeSingleRunAnimation = [](const std::vector<std::uint8_t> &operations)
    {
        constexpr std::size_t TableOffset = 1280;
        constexpr std::size_t FirstPageOffset = 0x0b00;
        const std::vector<std::uint8_t> record = { 0x42, 0, 1, 0 };
        std::vector<std::uint8_t> result(
            FirstPageOffset + 8u + 2u + record.size() + operations.size(), 0);
        const auto put16 = [&result](std::size_t offset, std::uint16_t value)
        {
            result[offset] = static_cast<std::uint8_t>(value & 0xffu);
            result[offset + 1] = static_cast<std::uint8_t>(value >> 8);
        };
        const auto put32 = [&result](std::size_t offset, std::uint32_t value)
        {
            for (unsigned int shift = 0; shift < 32; shift += 8)
                result[offset + shift / 8] = static_cast<std::uint8_t>((value >> shift) & 0xffu);
        };
        std::copy_n("LPF ", 4, result.begin());
        put16(4, 256);
        put16(6, 1);
        put32(8, 1);
        put16(12, 256);
        put16(14, static_cast<std::uint16_t>(TableOffset));
        std::copy_n("ANIM", 4, result.begin() + 16);
        put16(20, 320);
        put16(22, 200);
        result[29] = 1;
        result[31] = 1;
        put32(64, 1);
        put16(68, 18);
        put16(TableOffset, 0);
        put16(TableOffset + 2, 1);
        put16(TableOffset + 4, static_cast<std::uint16_t>(record.size() + operations.size()));
        put16(FirstPageOffset, 0);
        put16(FirstPageOffset + 2, 1);
        put16(FirstPageOffset + 4, static_cast<std::uint16_t>(record.size() + operations.size()));
        put16(FirstPageOffset + 8, static_cast<std::uint16_t>(record.size() + operations.size()));
        std::copy(record.begin(), record.end(), result.begin() + FirstPageOffset + 10);
        std::copy(operations.begin(), operations.end(),
            result.begin() + FirstPageOffset + 10 + static_cast<std::ptrdiff_t>(record.size()));
        return result;
    };

    const std::vector<std::uint8_t> zeroShortRun = { 0, 0, 7, 0x80, 0, 0 };
    const std::vector<std::uint8_t> zeroLongRun = { 0x80, 0, 0xc0, 7, 0x80, 0, 0 };
    for (const std::vector<std::uint8_t> &run : { zeroShortRun, zeroLongRun })
    {
        BuildAnmAnimation runDecoder;
        assert(runDecoder.Load(makeSingleRunAnimation(run), &error));
        assert(runDecoder.DecodeFrame(0, pixels, &error));
        assert(pixels.size() == BuildAnmAnimation::PixelCount);
        assert(std::all_of(pixels.begin(), pixels.end(),
                           [](std::uint8_t pixel) { return pixel == 7; }));
    }

    // A zero-count long dump copies exactly 65,536 bytes. Its record spans
    // two large pages because each page descriptor stores a 16-bit byte count.
    {
        constexpr std::size_t TableOffset = 1280;
        constexpr std::size_t FirstPageOffset = 0x0b00;
        constexpr std::size_t PageStride = 0x10000;
        constexpr std::size_t SplitOffset = 32768;
        std::vector<std::uint8_t> record = { 0x42, 0, 1, 0, 0x80, 0, 0x80 };
        record.insert(record.end(), BuildAnmAnimation::ImageBufferSize, 3);
        record.insert(record.end(), { 0x80, 0, 0 });
        const std::size_t secondFragmentSize = record.size() - SplitOffset;
        const std::size_t secondPageOffset = FirstPageOffset + PageStride;
        std::vector<std::uint8_t> longDumpAnm(
            secondPageOffset + 8u + 2u + secondFragmentSize, 0);
        const auto put16 = [&longDumpAnm](std::size_t offset, std::uint16_t value)
        {
            longDumpAnm[offset] = static_cast<std::uint8_t>(value & 0xffu);
            longDumpAnm[offset + 1] = static_cast<std::uint8_t>(value >> 8);
        };
        const auto put32 = [&longDumpAnm](std::size_t offset, std::uint32_t value)
        {
            for (unsigned int shift = 0; shift < 32; shift += 8)
                longDumpAnm[offset + shift / 8] =
                    static_cast<std::uint8_t>((value >> shift) & 0xffu);
        };
        std::copy_n("LPF ", 4, longDumpAnm.begin());
        put16(4, 256);
        put16(6, 2);
        put32(8, 1);
        put16(12, 256);
        put16(14, static_cast<std::uint16_t>(TableOffset));
        std::copy_n("ANIM", 4, longDumpAnm.begin() + 16);
        put16(20, 320);
        put16(22, 200);
        longDumpAnm[29] = 1;
        longDumpAnm[31] = 1;
        put32(64, 1);
        put16(68, 18);
        put16(TableOffset, 0);
        put16(TableOffset + 2, 0x4001);
        put16(TableOffset + 4, static_cast<std::uint16_t>(SplitOffset));
        put16(TableOffset + 6, 0);
        put16(TableOffset + 8, 0x8001);
        put16(TableOffset + 10, static_cast<std::uint16_t>(secondFragmentSize));
        put16(FirstPageOffset, 0);
        put16(FirstPageOffset + 2, 0x4001);
        put16(FirstPageOffset + 4, static_cast<std::uint16_t>(SplitOffset));
        put16(FirstPageOffset + 8, static_cast<std::uint16_t>(SplitOffset));
        std::copy(record.begin(), record.begin() + static_cast<std::ptrdiff_t>(SplitOffset),
                  longDumpAnm.begin() + FirstPageOffset + 10);
        put16(secondPageOffset, 0);
        put16(secondPageOffset + 2, 0x8001);
        put16(secondPageOffset + 4, static_cast<std::uint16_t>(secondFragmentSize));
        put16(secondPageOffset + 8, static_cast<std::uint16_t>(secondFragmentSize));
        std::copy(record.begin() + static_cast<std::ptrdiff_t>(SplitOffset), record.end(),
                  longDumpAnm.begin() + secondPageOffset + 10);

        BuildAnmAnimation dumpDecoder;
        assert(dumpDecoder.Load(longDumpAnm, &error));
        assert(dumpDecoder.DecodeFrame(0, pixels, &error));
        assert(std::all_of(pixels.begin(), pixels.end(),
                           [](std::uint8_t pixel) { return pixel == 3; }));
    }

    std::vector<std::uint8_t> truncated(anm.begin(), anm.begin() + 100);
    BuildAnmAnimation invalid;
    assert(!invalid.Load(truncated, &error));
    assert(!invalid.IsLoaded());

    std::vector<std::uint8_t> brokenPage = anm;
    brokenPage[1280 + 4]--;
    assert(!invalid.Load(brokenPage, &error));
    std::vector<std::uint8_t> mismatchedPage = anm;
    mismatchedPage[0x0b00]++;
    assert(!invalid.Load(mismatchedPage, &error));

    // A page record may be split between physical pages. The descriptor flags
    // and logical base record join the two byte ranges before decoding.
    const std::vector<std::uint8_t> frame = {
        0x42, 0, 1, 0,
        0x80, 0xff, 0xff, 1,
        0x80, 0xff, 0xff, 1,
        0x80, 0xff, 0xff, 1,
        0x80, 0x03, 0xfa, 1,
        0x80, 0, 0
    };
    const std::size_t split = 5;
    const std::size_t secondPage = 0x0b00 + 0x10000;
    std::vector<std::uint8_t> continued(secondPage + 8u + 4u + frame.size() - split, 0);
    std::copy_n("LPF ", 4, continued.begin());
    const auto put16 = [&continued](std::size_t offset, std::uint16_t value)
    {
        continued[offset] = static_cast<std::uint8_t>(value & 0xffu);
        continued[offset + 1] = static_cast<std::uint8_t>(value >> 8);
    };
    const auto put32 = [&continued](std::size_t offset, std::uint32_t value)
    {
        for (unsigned int shift = 0; shift < 32; shift += 8)
            continued[offset + shift / 8] = static_cast<std::uint8_t>((value >> shift) & 0xffu);
    };
    put16(4, 256);
    put16(6, 2);
    put32(8, 2);
    put16(12, 256);
    put16(14, 1280);
    std::copy_n("ANIM", 4, continued.begin() + 16);
    put16(20, 320);
    put16(22, 200);
    continued[29] = 1;
    continued[31] = 1;
    put32(64, 2);
    put16(68, 18);
    put16(1280, 0);
    put16(1280 + 2, static_cast<std::uint16_t>(0x4001));
    put16(1280 + 4, static_cast<std::uint16_t>(split));
    put16(1280 + 6, 0);
    put16(1280 + 8, static_cast<std::uint16_t>(0x8002));
    put16(1280 + 10, static_cast<std::uint16_t>(frame.size() - split));
    put16(0x0b00, 0);
    put16(0x0b00 + 2, 0x4001);
    put16(0x0b00 + 4, static_cast<std::uint16_t>(split));
    put16(0x0b00 + 8, static_cast<std::uint16_t>(split));
    std::copy(frame.begin(), frame.begin() + static_cast<std::ptrdiff_t>(split),
              continued.begin() + static_cast<std::ptrdiff_t>(0x0b00 + 10));
    put16(secondPage, 0);
    put16(secondPage + 2, 0x8002);
    put16(secondPage + 4, static_cast<std::uint16_t>(frame.size() - split));
    put16(secondPage + 8, static_cast<std::uint16_t>(frame.size() - split));
    put16(secondPage + 10, 0);
    std::copy(frame.begin() + static_cast<std::ptrdiff_t>(split), frame.end(),
              continued.begin() + static_cast<std::ptrdiff_t>(secondPage + 12));
    assert(decoder.Load(continued, &error));
    assert(decoder.DecodeFrame(0, pixels, &error));
    assert(std::all_of(pixels.begin(), pixels.end(),
                       [](std::uint8_t pixel) { return pixel == 1; }));
    assert(decoder.DecodeFrame(1, pixels, &error));
    assert(std::all_of(pixels.begin(), pixels.end(),
                       [](std::uint8_t pixel) { return pixel == 1; }));
}

static void TestAnmPlayer(BuildEngine &engine, const std::filesystem::path &directory)
{
    const std::vector<std::uint8_t> anm = MakeSyntheticAnmFixture();
    std::vector<std::uint8_t> archive;
    const char signature[] = "KenSilverman";
    archive.insert(archive.end(), signature, signature + 12);
    AppendU32(archive, 1);
    const char filename[12] = {
        'L', 'O', 'G', 'O', '.', 'A', 'N', 'M', 0, 0, 0, 0
    };
    archive.insert(archive.end(), filename, filename + 12);
    AppendU32(archive, static_cast<std::uint32_t>(anm.size()));
    archive.insert(archive.end(), anm.begin(), anm.end());

    const std::filesystem::path groupPath = directory / "anm-smoke.grp";
    std::ofstream group(groupPath, std::ios::binary | std::ios::trunc);
    group.write(reinterpret_cast<const char *>(archive.data()),
                static_cast<std::streamsize>(archive.size()));
    assert(group.good());
    group.close();

    BuildFileSystem *fileSystem = engine.GetExports().fileSystem;
    BuildAnmPlayer *player = engine.GetExports().animations;
    BuildViewSystem *view = engine.GetExports().view;
    assert(fileSystem && player && view);
    assert(fileSystem->MountGroupArchive(groupPath));
    assert(view->SetViewport(24, 32, 640, 480));
    assert(engine.GetWorld().viewport.x == 24 && engine.GetWorld().viewport.y == 32);
    assert(engine.GetWorld().viewport.width == 640 && engine.GetWorld().viewport.height == 480);
    assert(view->SetViewport(640, 480));
    assert(engine.GetWorld().viewport.x == 0 && engine.GetWorld().viewport.y == 0);

    std::string error;
    assert(player->PlayResource("LOGO.ANM", &error));
    assert(error.empty());
    assert(player->IsPlaying());
    assert(player->GetCurrentFrame() == 0);
    assert(player->GetPlaybackFrameCount() == 3);
    const std::array<std::uint8_t, 768> playerPalette = player->GetPalette();
    assert(playerPalette[10 * 3] == 3 && playerPalette[12 * 3] == 9);
    assert(player->Render());
    assert(view->GetPendingOverlayCount() == 2);
    view->ClearOverlay();

    player->Update(1.0 / 18.0 + 0.001);
    assert(player->GetCurrentFrame() == 1);
    assert(player->GetPalette() == playerPalette);
    assert(player->Render());
    assert(view->GetPendingOverlayCount() == 2);
    view->ClearOverlay();

    player->Update(0.25);
    assert(player->GetPalette() == playerPalette);
    assert(player->GetState() == BuildAnmPlayer::State::Finished);
    assert(!player->Render());

    assert(player->PlayResource("LOGO.ANM", &error));
    player->Skip();
    assert(player->GetState() == BuildAnmPlayer::State::Skipped);

    assert(!player->PlayResource("MISSING.ANM", &error));
    assert(player->GetState() == BuildAnmPlayer::State::Failed);
    assert(!error.empty());
    player->Stop();
    assert(player->GetState() == BuildAnmPlayer::State::Stopped);
}

static void TestLzwBlocksAndRecordStreams()
{
    BuildLzwCompression compression;
    std::vector<std::uint8_t> input(BuildLzwCompression::BlockSize);
    for (std::size_t index = 0; index < input.size(); ++index)
        input[index] = static_cast<std::uint8_t>((index * 31u + 7u) & 0xffu);

    std::vector<std::uint8_t> encoded;
    std::vector<std::uint8_t> decoded;
    assert(compression.Compress(input, encoded));
    assert(compression.Decompress(encoded, decoded));
    assert(decoded == input);

    // A minimal dictionary-coded BUILD block: one 8-bit code (ASCII 'A').
    const std::vector<std::uint8_t> dictionaryBlock = { 1, 0, 1, 1, 65 };
    assert(compression.Decompress(dictionaryBlock, decoded));
    assert(decoded == std::vector<std::uint8_t>{ 65 });

    const std::vector<std::uint8_t> records = {
        10, 20, 30, 40,
        11, 22, 33, 44,
        15, 26, 37, 48,
        1, 2, 3, 4
    };
    assert(compression.CompressRecords(records, 4, 4, encoded));
    assert(compression.DecompressRecords(encoded, 4, 4, decoded));
    assert(decoded == records);

    std::vector<std::uint8_t> largeRecord(20 * 1024);
    for (std::size_t index = 0; index < largeRecord.size(); ++index)
        largeRecord[index] = static_cast<std::uint8_t>(index & 0xffu);
    assert(compression.CompressRecords(largeRecord, largeRecord.size(), 1, encoded));
    assert(compression.DecompressRecords(encoded, largeRecord.size(), 1, decoded));
    assert(decoded == largeRecord);

    // BUILD flushes multi-byte records only at record boundaries. With 10 KB
    // records each 16 KB LZW block carries exactly one complete record.
    std::vector<std::uint8_t> wideRecords(3u * 10000u);
    for (std::size_t index = 0; index < wideRecords.size(); ++index)
        wideRecords[index] = static_cast<std::uint8_t>((index * 13u) & 0xffu);
    assert(compression.CompressRecords(wideRecords, 10000, 3, encoded));
    assert(encoded.size() > 4);
    assert(encoded[2] == static_cast<std::uint8_t>(10000u & 0xffu));
    assert(encoded[3] == static_cast<std::uint8_t>(10000u >> 8u));
    assert(compression.DecompressRecords(encoded, 10000, 3, decoded));
    assert(decoded == wideRecords);
}

static std::vector<std::uint8_t> MakeMinimalKvx(bool corruptFinalOffset = false)
{
    std::vector<std::uint8_t> mip;
    AppendU32(mip, 1); // X dimension.
    AppendU32(mip, 1); // Y dimension.
    AppendU32(mip, 1); // Z dimension.
    AppendU32(mip, 0); // X pivot, 8.8 fixed point.
    AppendU32(mip, 0); // Y pivot, 8.8 fixed point.
    AppendU32(mip, 0); // Z pivot, 8.8 fixed point.
    AppendU32(mip, 12); // First X slab-data offset, relative to mip start.
    AppendU32(mip, corruptFinalOffset ? 32u : 16u); // End of X column.
    AppendU16(mip, 0); // First slab offset in X column.
    AppendU16(mip, 4); // End of slab list.
    mip.insert(mip.end(), { 0, 1, 0x3f, 7 }); // One one-voxel slab, all faces exposed.

    std::vector<std::uint8_t> file;
    AppendU32(file, static_cast<std::uint32_t>(mip.size()));
    file.insert(file.end(), mip.begin(), mip.end());
    file.resize(file.size() + 768u, 0);
    file[file.size() - 768u + 7u * 3u + 0u] = 63;
    file[file.size() - 768u + 7u * 3u + 1u] = 32;
    file[file.size() - 768u + 7u * 3u + 2u] = 16;
    return file;
}

static void TestVoxelAssets(BuildEngine &engine)
{
    const std::vector<std::uint8_t> data = MakeMinimalKvx();
    BuildVoxelLoader loader;
    BuildVoxelAsset decoded;
    std::string error;
    assert(loader.Load(data, decoded, &error));
    assert(error.empty());
    assert(decoded.mipLevels.size() == 1);
    assert(decoded.mipLevels[0].width == 1);
    assert(decoded.mipLevels[0].depth == 1);
    assert(decoded.mipLevels[0].height == 1);
    assert(decoded.mipLevels[0].columns.size() == 1);
    assert(decoded.mipLevels[0].columns[0].slabs.size() == 1);
    assert(decoded.mipLevels[0].columns[0].slabs[0].colors == std::vector<std::uint8_t>{ 7 });
    assert(decoded.palette[7u * 3u] == 63);
    assert(decoded.palette[7u * 3u + 1u] == 32);
    assert(decoded.palette[7u * 3u + 2u] == 16);

    const std::vector<std::uint8_t> singleMip = MakeMinimalKvx();
    const std::uint32_t mipBytes = static_cast<std::uint32_t>(singleMip[0]) |
        (static_cast<std::uint32_t>(singleMip[1]) << 8u) |
        (static_cast<std::uint32_t>(singleMip[2]) << 16u) |
        (static_cast<std::uint32_t>(singleMip[3]) << 24u);
    const std::size_t mipRecordSize = static_cast<std::size_t>(mipBytes) + 4u;
    std::vector<std::uint8_t> multiMip;
    multiMip.insert(multiMip.end(), singleMip.begin(),
                    singleMip.begin() + static_cast<std::ptrdiff_t>(mipRecordSize));
    multiMip.insert(multiMip.end(), singleMip.begin(),
                    singleMip.begin() + static_cast<std::ptrdiff_t>(mipRecordSize));
    multiMip.insert(multiMip.end(), singleMip.end() - 768, singleMip.end());
    BuildVoxelAsset multipleLevels;
    assert(loader.Load(multiMip, multipleLevels, &error));
    assert(multipleLevels.mipLevels.size() == 2);

    BuildVoxelMeshBuilder meshBuilder;
    BuildVoxelMesh mesh;
    assert(meshBuilder.Build(decoded.mipLevels[0], mesh));
    assert(mesh.quads.size() == 6);
    for (const BuildVoxelQuad &quad : mesh.quads)
        assert(quad.colorIndex == 7);

    BuildVoxelAsset unchanged;
    unchanged.name = "unchanged";
    assert(!loader.Load(MakeMinimalKvx(true), unchanged, &error));
    assert(unchanged.name == "unchanged");
    assert(!error.empty());

    BuildVoxelSystem *voxels = engine.GetExports().voxels;
    assert(voxels != nullptr);
    const std::int32_t assetId = voxels->LoadData("unit-test.kvx", data, &error);
    assert(assetId >= 0);
    assert(voxels->GetAsset(assetId) != nullptr);
    assert(voxels->GetMesh(assetId) != nullptr);
    assert(voxels->GetMesh(assetId)->quads.size() == 6);
    assert(voxels->GetAssetCount() == 1);

    BuildSprite voxelSprite;
    const std::int32_t voxelSpriteIndex = engine.GetExports().sprites->Create(voxelSprite);
    assert(voxelSpriteIndex >= 0);
    assert(engine.GetExports().sprites->SetVoxelAsset(
        static_cast<std::size_t>(voxelSpriteIndex), assetId, 24.0));
    const BuildSprite *storedVoxelSprite = engine.GetExports().sprites->Get(
        static_cast<std::size_t>(voxelSpriteIndex));
    assert(storedVoxelSprite != nullptr);
    assert(storedVoxelSprite->voxelAsset == assetId);
    assert(storedVoxelSprite->voxelScale == 24.0);
    assert((storedVoxelSprite->flags & 48u) == 48u);
    assert(!engine.GetExports().sprites->SetVoxelAsset(
        static_cast<std::size_t>(voxelSpriteIndex), assetId,
        std::numeric_limits<double>::quiet_NaN()));
    assert(!voxels->Remove(assetId));
    assert(engine.GetExports().sprites->ClearVoxelAsset(
        static_cast<std::size_t>(voxelSpriteIndex)));
    assert(engine.GetExports().sprites->Get(
        static_cast<std::size_t>(voxelSpriteIndex))->voxelAsset == -1);
    assert(engine.GetExports().sprites->Destroy(
        static_cast<std::size_t>(voxelSpriteIndex)));

    assert(voxels->Remove(assetId));
    const std::int32_t secondAssetId = voxels->LoadData("clear-test.kvx", data, &error);
    assert(secondAssetId >= 0);
    const std::int32_t attachedSpriteIndex = engine.GetExports().sprites->Create(BuildSprite{});
    assert(attachedSpriteIndex >= 0);
    assert(engine.GetExports().sprites->SetVoxelAsset(
        static_cast<std::size_t>(attachedSpriteIndex), secondAssetId));
    voxels->Clear();
    const BuildSprite *clearedSprite = engine.GetExports().sprites->Get(
        static_cast<std::size_t>(attachedSpriteIndex));
    assert(clearedSprite != nullptr && clearedSprite->voxelAsset == -1);
    assert((clearedSprite->flags & 48u) == 0);
    assert(engine.GetExports().sprites->Destroy(
        static_cast<std::size_t>(attachedSpriteIndex)));
    assert(voxels->GetAssetCount() == 0);
    assert(voxels->GetAssetCount() == 0);
    assert(voxels->GetAsset(assetId) == nullptr);
}

static void TestArtArchive(BuildEngine &engine, const std::filesystem::path &directory)
{
    std::vector<std::uint8_t> art;
    AppendU32(art, 1); // ART version.
    AppendU32(art, 1); // Declared tile count.
    AppendU32(art, 3); // First tile.
    AppendU32(art, 3); // Last tile.
    AppendU16(art, 2); // Width.
    AppendU16(art, 2); // Height.
    AppendU32(art, 0); // Animation metadata.
    art.insert(art.end(), { 4, 3, 2, 1 });

    const auto path = directory / "tiles000.art";
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    assert(file.good());
    file.write(reinterpret_cast<const char *>(art.data()), static_cast<std::streamsize>(art.size()));
    file.close();

    assert(engine.GetExports().art->LoadArchive(path, 0));
    const BuildTile *tile = engine.GetExports().assets->GetTile(3);
    assert(tile != nullptr);
    assert(tile->width == 2 && tile->height == 2);
    assert((tile->pixels == std::vector<std::uint8_t>{ 4, 3, 2, 1 }));
    assert(engine.GetWorld().artTiles[3].valid);

    // ART files with one zero dimension or a truncated pixel payload must not
    // replace tiles that were already loaded successfully.
    std::vector<std::uint8_t> invalidArt = art;
    invalidArt[16] = 0;
    invalidArt[17] = 0;
    const auto invalidArtPath = directory / "invalid-dimensions.art";
    {
        std::ofstream invalidFile(invalidArtPath, std::ios::binary | std::ios::trunc);
        invalidFile.write(reinterpret_cast<const char *>(invalidArt.data()),
                          static_cast<std::streamsize>(invalidArt.size()));
        assert(invalidFile.good());
    }
    assert(!engine.GetExports().art->LoadArchive(invalidArtPath, 1));
    assert(engine.GetExports().assets->GetTile(3)->pixels ==
           std::vector<std::uint8_t>({ 4, 3, 2, 1 }));

    std::vector<std::uint8_t> truncatedArt = art;
    truncatedArt.pop_back();
    const auto truncatedArtPath = directory / "truncated.art";
    {
        std::ofstream truncatedFile(truncatedArtPath, std::ios::binary | std::ios::trunc);
        truncatedFile.write(reinterpret_cast<const char *>(truncatedArt.data()),
                             static_cast<std::streamsize>(truncatedArt.size()));
        assert(truncatedFile.good());
    }
    assert(!engine.GetExports().art->LoadArchive(truncatedArtPath, 1));
    assert(engine.GetExports().assets->GetTile(3)->pixels ==
           std::vector<std::uint8_t>({ 4, 3, 2, 1 }));

    BuildTile animated;
    animated.width = 1;
    animated.height = 1;
    animated.pixels = { 7 };
    animated.animation = 2u | 64u;
    assert(engine.GetExports().assets->StoreTile(4, std::move(animated)));
    BuildTile animationFrame;
    animationFrame.width = 1;
    animationFrame.height = 1;
    animationFrame.pixels = { 8 };
    assert(engine.GetExports().assets->StoreTile(6, std::move(animationFrame)));
    assert(engine.GetExports().art->GetAnimationOffset(4, 0) == 0);
    assert(engine.GetExports().art->GetAnimationOffset(4, 1) == 1);
    assert(engine.GetExports().art->GetAnimationOffset(4, 2) == 2);
    assert(engine.GetExports().art->GetAnimationOffset(4, 3) == 1);
    assert(engine.GetExports().art->GetAnimatedTile(4, 1) == 5);
    assert(engine.GetExports().art->GetAnimatedTile(4, 2) == 6);
    assert(engine.GetExports().art->GetAnimatedTile(4, 3) == 5);
}

static void TestMapRoundTripAndPreservedAssets(BuildEngine &engine,
                                                const std::filesystem::path &directory)
{
    BuildWorld &world = engine.GetWorld();
    world.sectors = { BuildSector{ 0, 4, -4096, 4096 } };
    world.walls = {
        BuildWall{ 0, 0, 1 },
        BuildWall{ 4096, 0, 2 },
        BuildWall{ 4096, 4096, 3 },
        BuildWall{ 0, 4096, 0 }
    };
    BuildSprite sprite;
    sprite.position = { 1024, 2048, 512 };
    sprite.sector = 0;
    sprite.status = 1;
    sprite.texture = 3;
    world.sprites = { sprite };
    world.camera.position = { 512.0, 512.0, -1024.0 };
    world.camera.angle = 256;
    world.camera.sector = 0;

    // Map replacement must not erase data owned by the tables/palette/assets modules.
    world.brightnessTable[15 * 64 + 63] = 42;
    world.textFont[17] = 91;
    world.translucencyTable[1234] = 77;
    world.palette[7] = 55;
    const std::uint64_t frameNumber = world.frameNumber;

    const auto path = directory / "roundtrip.map";
    assert(engine.GetExports().maps->Save(path));

    const BuildCamera validCamera = world.camera;
    world.camera.position.x = 8192.0;
    assert(!engine.GetExports().maps->Save(directory / "outside-start.map"));
    world.camera = validCamera;

    std::vector<std::uint8_t> invalidMap;
    {
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        assert(input.good());
        const std::streamsize size = input.tellg();
        assert(size > 64);
        invalidMap.resize(static_cast<std::size_t>(size));
        input.seekg(0, std::ios::beg);
        assert(input.read(reinterpret_cast<char *>(invalidMap.data()), size));
    }
    invalidMap[64 + 8] = 0xff;
    invalidMap[64 + 9] = 0x7f;
    const auto invalidPath = directory / "invalid-geometry.map";
    {
        std::ofstream output(invalidPath, std::ios::binary | std::ios::trunc);
        output.write(reinterpret_cast<const char *>(invalidMap.data()),
                     static_cast<std::streamsize>(invalidMap.size()));
        assert(output.good());
    }

    std::uint64_t mirrorId = 0;
    assert(engine.GetExports().mirrors->AddSurface(0, mirrorId));
    assert(engine.GetExports().mirrors->FindSurface(mirrorId) != nullptr);

    world.sectors.clear();
    world.walls.clear();
    world.sprites.clear();
    assert(engine.GetExports().maps->Load(path));
    const std::string loadedMapName = world.mapName;
    const BuildVector3 loadedCameraPosition = world.camera.position;
    assert(!engine.GetExports().maps->Load(invalidPath));

    std::vector<std::uint8_t> invalidPortalMap;
    {
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        assert(input.good());
        const std::streamsize size = input.tellg();
        invalidPortalMap.resize(static_cast<std::size_t>(size));
        input.seekg(0, std::ios::beg);
        assert(input.read(reinterpret_cast<char *>(invalidPortalMap.data()), size));
    }
    invalidPortalMap[64 + 12] = 1;
    invalidPortalMap[64 + 13] = 0;
    invalidPortalMap[64 + 14] = 0;
    invalidPortalMap[64 + 15] = 0;
    const auto invalidPortalPath = directory / "invalid-portal.map";
    {
        std::ofstream output(invalidPortalPath, std::ios::binary | std::ios::trunc);
        output.write(reinterpret_cast<const char *>(invalidPortalMap.data()),
                     static_cast<std::streamsize>(invalidPortalMap.size()));
        assert(output.good());
    }
    assert(!engine.GetExports().maps->Load(invalidPortalPath));
    assert(world.mapName == loadedMapName);
    assert(world.sectors.size() == 1 && world.walls.size() == 4);
    assert(world.camera.position.x == loadedCameraPosition.x);
    assert(world.camera.position.y == loadedCameraPosition.y);
    assert(engine.GetExports().mirrors->GetSurfaces().empty());

    assert(world.sectors.size() == 1);
    assert(world.walls.size() == 4);
    assert(world.sprites.size() == 1);
    assert(world.camera.angle == 256);
    assert(world.camera.sector == 0);
    assert(engine.GetExports().view->GetCamera().angle == 256);
    assert(world.sprites[0].position.x == 1024.0);
    assert(world.brightnessTable[15 * 64 + 63] == 42);
    assert(world.textFont[17] == 91);
    assert(world.translucencyTable[1234] == 77);
    assert(world.palette[7] == 55);
    assert(world.frameNumber == frameNumber + 1);
}



static void TestPaletteFiles(BuildEngine &engine, const std::filesystem::path &directory)
{
    std::vector<std::uint8_t> paletteData(768, 0);
    for (std::size_t index = 0; index < 768; ++index)
        paletteData[index] = static_cast<std::uint8_t>(index % 64);
    AppendU16(paletteData, 2);
    for (std::size_t index = 0; index < 512; ++index)
        paletteData.push_back(static_cast<std::uint8_t>(index < 256 ? index : 255 - (index - 256)));
    paletteData.resize(paletteData.size() + 65536, 0);
    paletteData[770 + 256] = 9;
    paletteData[770 + 512] = 123;

    const auto palettePath = directory / "palette.dat";
    {
        std::ofstream file(palettePath, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char *>(paletteData.data()),
                   static_cast<std::streamsize>(paletteData.size()));
        assert(file.good());
    }

    std::vector<std::uint8_t> lookupData;
    lookupData.push_back(1);
    lookupData.push_back(2);
    for (std::size_t index = 0; index < 256; ++index)
        lookupData.push_back(static_cast<std::uint8_t>(255 - index));
    for (std::size_t index = 0; index < 768; ++index)
        lookupData.push_back(static_cast<std::uint8_t>(index % 64u));
    const auto lookupPath = directory / "lookup.dat";
    {
        std::ofstream file(lookupPath, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char *>(lookupData.data()),
                   static_cast<std::streamsize>(lookupData.size()));
        assert(file.good());
    }

    BuildPaletteManager *palette = engine.GetExports().palette;
    assert(palette->LoadPaletteData(palettePath));
    assert(palette->GetShadeCount() == 2);
    assert(palette->HasShadeTables());
    assert(palette->GetShadeColor(1, 0) == 9);
    assert(engine.GetWorld().translucencyTable[0] == 123);
    assert(palette->GetLookup(0) != nullptr);
    assert(palette->LoadLookupPalettes(lookupPath));
    assert(palette->GetAlternatePaletteCount() == 1);
    const auto *alternate = palette->GetAlternatePalette(0);
    assert(alternate != nullptr);
    assert((*alternate)[0] == 0);
    assert((*alternate)[1] == 1);
    assert(palette->GetAlternatePalette(1) == nullptr);
    const auto *remap = palette->GetLookup(2);
    assert(remap != nullptr);
    assert((*remap)[0] == engine.GetWorld().basePalette[255 * 3]);
    assert((*remap)[3] == engine.GetWorld().basePalette[254 * 3]);
    assert((*remap)[255 * 3] == engine.GetWorld().basePalette[255 * 3]);

    const std::uint8_t originalComponent = (*remap)[3];
    assert(palette->SetBrightness(8));
    const std::uint8_t dimmedComponent = palette->GetLookup(2)->at(3);
    assert(dimmedComponent <= originalComponent);
    assert(palette->SetBrightness(8));
    assert(palette->GetLookup(2)->at(3) == dimmedComponent);
    assert(palette->SetBrightness(15));
    assert(palette->GetLookup(2)->at(3) == originalComponent);

    std::vector<std::uint8_t> truncatedPalette = paletteData;
    truncatedPalette.pop_back();
    const auto truncatedPalettePath = directory / "truncated-palette.dat";
    {
        std::ofstream file(truncatedPalettePath, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char *>(truncatedPalette.data()),
                   static_cast<std::streamsize>(truncatedPalette.size()));
        assert(file.good());
    }
    const std::uint8_t paletteBeforeFailure = engine.GetWorld().basePalette[0];
    assert(!palette->LoadPaletteData(truncatedPalettePath));
    assert(engine.GetWorld().basePalette[0] == paletteBeforeFailure);

    std::vector<std::uint8_t> malformedLookup = lookupData;
    malformedLookup.push_back(1);
    const auto malformedLookupPath = directory / "malformed-lookup.dat";
    {
        std::ofstream file(malformedLookupPath, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char *>(malformedLookup.data()),
                   static_cast<std::streamsize>(malformedLookup.size()));
        assert(file.good());
    }
    assert(!palette->LoadLookupPalettes(malformedLookupPath));
    assert(palette->GetAlternatePaletteCount() == 1);
    assert(palette->SetBrightness(15));
    assert(palette->GetLookup(2)->at(3) == originalComponent);

    // tables.dat replaces the brightness ramps; active palette lookups must be
    // rebuilt from their unmodified source colors when the table changes.
    std::vector<std::uint8_t> tables(2048u * 2u + 1280u + 1024u + 1024u + 16u * 64u, 0);
    const std::size_t brightnessOffset = 2048u * 2u + 1280u + 1024u + 1024u;
    tables[brightnessOffset + 15u * 64u + 63u] = 10;
    const auto tablesPath = directory / "tables.dat";
    {
        std::ofstream file(tablesPath, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char *>(tables.data()),
                   static_cast<std::streamsize>(tables.size()));
        assert(file.good());
    }
    assert(engine.GetExports().assets->LoadTables(tablesPath));
    assert(engine.GetWorld().palette[21u * 3u] == 10);
}

static void TestSurfaceTextureMapping()
{
    BuildWorld world;
    BuildSector sector;
    sector.floorXPan = 64;
    sector.floorYPan = 128;

    const BuildSurfaceTextureCoordinate base =
        BuildSurfaceTextureMapping::Map(world, sector, false, 160.0, 320.0, 64.0, 64.0);
    assert(std::abs(base.u - (160.0 / 1024.0 + 0.25)) < 1.0e-9);
    assert(std::abs(base.v - (320.0 / 1024.0 + 0.5)) < 1.0e-9);

    sector.floorFlags = 4;
    const BuildSurfaceTextureCoordinate swapped =
        BuildSurfaceTextureMapping::Map(world, sector, false, 160.0, 320.0, 64.0, 64.0);
    assert(std::abs(swapped.u - (320.0 / 1024.0 + 0.25)) < 1.0e-9);
    assert(std::abs(swapped.v - (160.0 / 1024.0 + 0.5)) < 1.0e-9);

    sector.floorFlags = 16u | 32u;
    const BuildSurfaceTextureCoordinate flipped =
        BuildSurfaceTextureMapping::Map(world, sector, false, 160.0, 320.0, 64.0, 64.0);
    assert(std::abs(flipped.u - (-160.0 / 1024.0 + 0.25)) < 1.0e-9);
    assert(std::abs(flipped.v - (-320.0 / 1024.0 + 0.5)) < 1.0e-9);

    sector.floorFlags = 8;
    const BuildSurfaceTextureCoordinate smooshed =
        BuildSurfaceTextureMapping::Map(world, sector, false, 160.0, 320.0, 64.0, 64.0);
    assert(std::abs(smooshed.u - (160.0 / 512.0 + 0.25)) < 1.0e-9);
    assert(std::abs(smooshed.v - (320.0 / 512.0 + 0.5)) < 1.0e-9);

    world.walls.resize(2);
    world.walls[0].x = 10;
    world.walls[0].y = 20;
    world.walls[0].point2 = 1;
    world.walls[1].x = 10;
    world.walls[1].y = 120;
    sector.firstWall = 0;
    sector.floorFlags = 64;
    sector.floorXPan = 0;
    sector.floorYPan = 0;
    const BuildSurfaceTextureCoordinate aligned =
        BuildSurfaceTextureMapping::Map(world, sector, false, 30.0, 120.0, 64.0, 64.0);
    assert(std::abs(aligned.u - (100.0 / 1024.0)) < 1.0e-9);
    assert(std::abs(aligned.v - (20.0 / 1024.0)) < 1.0e-9);

    sector.floorFlags = 64u | 2u;
    sector.floorSlope = 4096;
    const BuildSurfaceTextureCoordinate alignedSlope =
        BuildSurfaceTextureMapping::Map(world, sector, false, 30.0, 120.0, 64.0, 64.0);
    assert(std::abs(alignedSlope.u - (100.0 / 1024.0)) < 1.0e-9);
    assert(std::abs(alignedSlope.v - (20.0 * std::sqrt(2.0) / 1024.0)) < 1.0e-9);

    sector.floorFlags = 64u | 4u | 2u;
    const BuildSurfaceTextureCoordinate alignedSwappedSlope =
        BuildSurfaceTextureMapping::Map(world, sector, false, 30.0, 120.0, 64.0, 64.0);
    assert(std::abs(alignedSwappedSlope.u -
                    (20.0 * std::sqrt(2.0) / 1024.0)) < 1.0e-9);
    assert(std::abs(alignedSwappedSlope.v - (100.0 / 1024.0)) < 1.0e-9);
}

static void TestWallTextureMapping()
{
    BuildWall wall;
    wall.xRepeat = 8;
    wall.yRepeat = 8;
    wall.xPan = 32;
    wall.yPan = 64;

    const BuildWallTextureCoordinates base = BuildWallTextureMapping::Map(
        wall, 0.0, 0.0, 16384.0, 0.0,
        0.0, 0.0, 16384.0, 16384.0, 64.0, 64.0);
    assert(std::abs(base.u0 - 0.5) < 1.0e-9);
    assert(std::abs(base.u1 - 1.5) < 1.0e-9);
    assert(std::abs(base.vTop1 - 0.25) < 1.0e-9);
    assert(std::abs(base.vBottom1 - 1.25) < 1.0e-9);

    wall.flags = 4u;
    const BuildWallTextureCoordinates bottomAligned = BuildWallTextureMapping::Map(
        wall, 0.0, 0.0, 16384.0, 0.0,
        0.0, 0.0, 16384.0, 16384.0, 64.0, 64.0);
    assert(std::abs(bottomAligned.vTop1 + 0.75) < 1.0e-9);
    assert(std::abs(bottomAligned.vBottom1 - 0.25) < 1.0e-9);

    wall.flags = 8u;
    const BuildWallTextureCoordinates flippedX = BuildWallTextureMapping::Map(
        wall, 0.0, 0.0, 16384.0, 0.0,
        0.0, 0.0, 16384.0, 16384.0, 64.0, 64.0);
    assert(std::abs(flippedX.u0 - 1.5) < 1.0e-9);
    assert(std::abs(flippedX.u1 - 0.5) < 1.0e-9);

    wall.flags = 256u;
    const BuildWallTextureCoordinates flippedY = BuildWallTextureMapping::Map(
        wall, 0.0, 0.0, 16384.0, 0.0,
        0.0, 0.0, 16384.0, 16384.0, 64.0, 64.0);
    assert(std::abs(flippedY.vTop1 + 0.25) < 1.0e-9);
    assert(std::abs(flippedY.vBottom1 + 1.25) < 1.0e-9);
}

static void TestPortalWallSpanGeometry()
{
    const BuildPortalWallSpan upperFromParent = BuildPortalWallSpanGeometry::Create(
        -4096.0, -4096.0, -2048.0, -2048.0);
    const BuildPortalWallSpan upperFromChild = BuildPortalWallSpanGeometry::Create(
        -2048.0, -2048.0, -4096.0, -4096.0);
    assert(upperFromParent.visible && upperFromChild.visible);
    assert(std::abs(upperFromParent.top1 - upperFromChild.top1) < 1.0e-9);
    assert(std::abs(upperFromParent.bottom1 - upperFromChild.bottom1) < 1.0e-9);
    assert(std::abs(upperFromParent.top1 + 4096.0) < 1.0e-9);
    assert(std::abs(upperFromParent.bottom1 + 2048.0) < 1.0e-9);

    const BuildPortalWallSpan lowerFromParent = BuildPortalWallSpanGeometry::Create(
        4096.0, 4096.0, 2048.0, 2048.0);
    const BuildPortalWallSpan lowerFromChild = BuildPortalWallSpanGeometry::Create(
        2048.0, 2048.0, 4096.0, 4096.0);
    assert(lowerFromParent.visible && lowerFromChild.visible);
    assert(std::abs(lowerFromParent.top1 - lowerFromChild.top1) < 1.0e-9);
    assert(std::abs(lowerFromParent.bottom1 - lowerFromChild.bottom1) < 1.0e-9);
    assert(std::abs(lowerFromParent.top1 - 2048.0) < 1.0e-9);
    assert(std::abs(lowerFromParent.bottom1 - 4096.0) < 1.0e-9);

    const BuildPortalWallSpan noStep = BuildPortalWallSpanGeometry::Create(
        2048.0, 4096.0, 2048.0, 4096.0);
    assert(!noStep.visible);

    BuildPortalWallSpanPiece pieces[2];
    assert(BuildPortalWallSpanGeometry::CreatePieces(4096.0, 4096.0, 2048.0, 2048.0, pieces) == 1);
    assert(std::abs(pieces[0].start) < 1.0e-9 && std::abs(pieces[0].end - 1.0) < 1.0e-9);

    // A sloped floor crossing a flat neighbor splits at the crossing so each
    // piece's edges stay on the two real floor edges.
    assert(BuildPortalWallSpanGeometry::CreatePieces(0.0, 4096.0, 1024.0, 1024.0, pieces) == 2);
    assert(std::abs(pieces[0].end - 0.25) < 1.0e-9 && std::abs(pieces[1].start - 0.25) < 1.0e-9);
    assert(std::abs(pieces[0].span.top1) < 1.0e-9 && std::abs(pieces[0].span.bottom1 - 1024.0) < 1.0e-9);
    assert(std::abs(pieces[0].span.top2 - 1024.0) < 1.0e-9 && std::abs(pieces[0].span.bottom2 - 1024.0) < 1.0e-9);
    assert(std::abs(pieces[1].span.top1 - 1024.0) < 1.0e-9 && std::abs(pieces[1].span.bottom1 - 1024.0) < 1.0e-9);
    assert(std::abs(pieces[1].span.top2 - 1024.0) < 1.0e-9 && std::abs(pieces[1].span.bottom2 - 4096.0) < 1.0e-9);

    BuildWall wall;
    wall.x = 10;
    wall.y = 0;
    BuildWall endWall;
    endWall.x = 10;
    endWall.y = 10;
    BuildWall opposite;
    opposite.x = 10;
    opposite.y = 10;
    BuildWall oppositeEnd;
    oppositeEnd.x = 10;
    oppositeEnd.y = 0;

    assert(BuildPortalWallSpanGeometry::IsCameraOnWallSide(
        wall, endWall, 5.0, 5.0, 1, 7));
    assert(!BuildPortalWallSpanGeometry::IsCameraOnWallSide(
        opposite, oppositeEnd, 5.0, 5.0, 7, 1));
    assert(!BuildPortalWallSpanGeometry::IsCameraOnWallSide(
        wall, endWall, 15.0, 5.0, 1, 7));
    assert(BuildPortalWallSpanGeometry::IsCameraOnWallSide(
        opposite, oppositeEnd, 15.0, 5.0, 7, 1));
    assert(BuildPortalWallSpanGeometry::IsCameraOnWallSide(
        wall, endWall, 10.0, 5.0, 1, 7));
    assert(!BuildPortalWallSpanGeometry::IsCameraOnWallSide(
        opposite, oppositeEnd, 10.0, 5.0, 7, 1));
}

static void TestPortalVisibilityAndCollision(BuildEngine &engine)
{
    BuildWorld &world = engine.GetWorld();
    world.sectors = {
        BuildSector{ 0, 4, -100, 100 },
        BuildSector{ 4, 4, -100, 100 }
    };
    world.walls.clear();

    BuildWall wall0; wall0.x = 0; wall0.y = 0; wall0.point2 = 1;
    BuildWall wall1; wall1.x = 10; wall1.y = 0; wall1.point2 = 2; wall1.nextSector = 1;
    BuildWall wall2; wall2.x = 10; wall2.y = 10; wall2.point2 = 3;
    BuildWall wall3; wall3.x = 0; wall3.y = 10; wall3.point2 = 0;

    BuildWall wall4; wall4.x = 10; wall4.y = 0; wall4.point2 = 5;
    BuildWall wall5; wall5.x = 20; wall5.y = 0; wall5.point2 = 6;
    BuildWall wall6; wall6.x = 20; wall6.y = 10; wall6.point2 = 7;
    BuildWall wall7; wall7.x = 10; wall7.y = 10; wall7.point2 = 4; wall7.nextSector = 0;
    world.walls = { wall0, wall1, wall2, wall3, wall4, wall5, wall6, wall7 };

    BuildGeometry *geometry = engine.GetExports().geometry;
    assert(geometry->CanSee({ 5, 5, 0 }, 0, { 15, 5, 0 }, 1));

    // BUILD cansee treats cstat 32 as a one-way visibility blocker.
    world.walls[1].flags = 32;
    assert(!geometry->CanSee({ 5, 5, 0 }, 0, { 15, 5, 0 }, 1));
    world.walls[1].flags = 1;

    const BuildMoveResult clipped = geometry->ClipMove(
        { 5, 5, 0 }, 0, { 10, 0 }, 1, 10, 10, 1u);
    assert(clipped.collided);
    assert(clipped.hitWall == 1);
    assert(clipped.position.x < 9.1);

    const BuildMoveResult pushed = geometry->PushMove({ 9.5, 5, 0 }, 0, 1, 10, 10, 1u);
    assert(pushed.collided);
    assert(pushed.position.x < 9.1);

    // A zero mask permits travel through a connected portal even if the wall has
    // nonzero cstat bits, matching the caller-selected clip mask semantics.
    const BuildMoveResult throughPortal = geometry->ClipMove(
        { 5, 5, 0 }, 0, { 10, 0 }, 1, 10, 10, 0u);
    assert(!throughPortal.collided);
    assert(throughPortal.sector == 1);
    assert(throughPortal.position.x > 14.9);

    world.sectors[0].floorFlags = 2;
    world.sectors[0].floorSlope = 256;
    assert(std::abs(geometry->GetFloorZ(0, 5.0, 5.0) - 105.0) < 0.01);
    const BuildVerticalRange verticalRange = geometry->GetZRange({ 5, 5, 0 }, 0);
    assert(std::abs(verticalRange.ceilingZ + 100.0) < 0.01);
    assert(std::abs(verticalRange.floorZ - 105.0) < 0.01);
    const BuildRayHit floorHit = geometry->HitScan({ 5, 5, 0 }, 0, { 0, 0, 1 }, 200, false);
    assert(floorHit.hit);
    assert(floorHit.type == BuildRayHit::Type::Floor);
    assert(std::abs(floorHit.position.z - 105.0) < 0.01);

    world.sectors[1].floorZ = 200;
    assert(geometry->NextSectorNeighborZ(0, 150.0, true, true) == 1);

    world.walls[1].flags = 0;
    const BuildRayHit wallHit = geometry->HitScan({ 5, 5, 0 }, 0, { 1, 0, 0 }, 50, false);
    assert(wallHit.hit);
    assert(wallHit.type == BuildRayHit::Type::Wall);
    assert(wallHit.wall == 5);
    assert(std::abs(wallHit.position.x - 20.0) < 0.01);

    // HitScan must use the real shape of each BUILD sprite alignment rather than
    // treating every sprite as a circular face sprite.
    BuildTile hitTile;
    hitTile.width = 8;
    hitTile.height = 8;
    hitTile.pixels.assign(64, 1);
    assert(engine.GetExports().assets->StoreTile(10, std::move(hitTile)));

    BuildSprite faceSprite;
    faceSprite.position = { 8, 5, 16 };
    faceSprite.sector = 0;
    faceSprite.texture = 10;
    faceSprite.flags = 1;
    faceSprite.xRepeat = 1;
    faceSprite.yRepeat = 1;
    world.sprites = { faceSprite };
    BuildRayHit spriteHit = geometry->HitScan({ 5, 5, 0 }, 0, { 1, 0, 0 }, 50, true);
    assert(spriteHit.hit && spriteHit.type == BuildRayHit::Type::Sprite);
    assert(spriteHit.sprite == 0);
    assert(std::abs(spriteHit.position.x - 8.0) < 0.01);

    BuildSprite wallSprite = faceSprite;
    wallSprite.position = { 8, 5, 16 };
    wallSprite.flags = 17; // Wall-aligned, with clip bit one.
    wallSprite.angle = 0;
    world.sprites = { wallSprite };
    spriteHit = geometry->HitScan({ 5, 5, 0 }, 0, { 1, 0, 0 }, 50, true);
    assert(spriteHit.hit && spriteHit.type == BuildRayHit::Type::Sprite);
    assert(std::abs(spriteHit.position.x - 8.0) < 0.01);

    BuildSprite floorSprite = faceSprite;
    floorSprite.position = { 7, 3, -16 };
    floorSprite.flags = 33; // Floor-aligned, with clip bit one.
    floorSprite.angle = 0;
    world.sprites = { floorSprite };
    spriteHit = geometry->HitScan({ 7, 3, -50 }, 0, { 0, 0, 1 }, 200, true);
    assert(spriteHit.hit && spriteHit.type == BuildRayHit::Type::Sprite);
    assert(std::abs(spriteHit.position.z + 16.0) < 0.01);
    // Floor-aligned sprites are support surfaces, not round horizontal walls.
    const BuildMoveResult acrossFloorSprite = geometry->ClipMove(
        { 5, 5, -16 }, 0, { 4, 0 }, 1, 1, 1, 0x00010001u);
    assert(!acrossFloorSprite.collided);
    assert(std::abs(acrossFloorSprite.position.x - 9.0) < 0.01);
    const BuildMoveResult outOfFloorSprite = geometry->PushMove(
        { 7, 3, -16 }, 0, 1, 1, 1, 0x00010001u);
    assert(!outOfFloorSprite.collided);
    world.sprites.clear();

    world.sectors = {
        BuildSector{ 0, 4, -4096, 4096 },
        BuildSector{ 4, 4, -512, 512 }
    };
    BuildWall portalWalls[8];
    portalWalls[0].x = 0; portalWalls[0].y = 0; portalWalls[0].point2 = 1;
    portalWalls[1].x = 4096; portalWalls[1].y = 0; portalWalls[1].point2 = 2;
    portalWalls[1].nextWall = 7; portalWalls[1].nextSector = 1;
    portalWalls[2].x = 4096; portalWalls[2].y = 4096; portalWalls[2].point2 = 3;
    portalWalls[3].x = 0; portalWalls[3].y = 4096; portalWalls[3].point2 = 0;
    portalWalls[4].x = 4096; portalWalls[4].y = 0; portalWalls[4].point2 = 5;
    portalWalls[5].x = 8192; portalWalls[5].y = 0; portalWalls[5].point2 = 6;
    portalWalls[6].x = 8192; portalWalls[6].y = 4096; portalWalls[6].point2 = 7;
    portalWalls[7].x = 4096; portalWalls[7].y = 4096; portalWalls[7].point2 = 4;
    portalWalls[7].nextWall = 1; portalWalls[7].nextSector = 0;
    world.walls.assign(std::begin(portalWalls), std::end(portalWalls));
    world.camera.position = { 2048.0, 2048.0, 0.0 };
    world.camera.angle = 0;
    world.camera.horizon = 100;
    world.camera.sector = 0;
    world.camera.fieldOfView = 90.0;
    world.viewport = { 640, 480, 4.0 / 3.0 };

    BuildPortalVisibility *portalVisibility = engine.GetExports().portalVisibility;
    assert(portalVisibility != nullptr);
    assert(portalVisibility->Scan(world.camera, world.viewport));
    const BuildPortalSectorState *farSector = portalVisibility->GetSectorState(1);
    assert(farSector != nullptr && farSector->visible);
    const auto &portalScissors = portalVisibility->GetScissorRectangles(1);
    assert(!portalScissors.empty());
    std::int32_t maximumPortalHeight = 0;
    std::int32_t minimumPortalX = static_cast<std::int32_t>(world.viewport.width);
    std::int32_t maximumPortalX = 0;
    for (const BuildPortalScissor &rectangle : portalScissors)
    {
        maximumPortalHeight = std::max(maximumPortalHeight, rectangle.height);
        minimumPortalX = std::min(minimumPortalX, rectangle.x);
        maximumPortalX = std::max(maximumPortalX, rectangle.x + rectangle.width);
    }
    assert(maximumPortalHeight > 0);
    assert(maximumPortalHeight < 40);
    assert(minimumPortalX == 0);
    assert(maximumPortalX == static_cast<std::int32_t>(world.viewport.width));

    // Fractional portal edges must retain their boundary pixels. Rounding both
    // sides inward can expose a crack between adjacent sector meshes.
    world.camera.position = { 1769.0, 2048.5, 0.0 };
    world.camera.angle = 0;
    assert(portalVisibility->Scan(world.camera, world.viewport));
    const auto &fractionalScissors = portalVisibility->GetScissorRectangles(1);
    bool includesFractionalPortalEdges = false;
    for (const BuildPortalScissor &rectangle : fractionalScissors)
    {
        if (320 >= rectangle.x && 320 < rectangle.x + rectangle.width &&
            rectangle.y <= 235 && rectangle.y + rectangle.height >= 245)
        {
            includesFractionalPortalEdges = true;
            break;
        }
    }
    assert(includesFractionalPortalEdges);

    // Slanted portal edges must not turn into one draw per few columns.
    for (std::int16_t angle = 0; angle < 2048; angle += 64)
    {
        world.camera.position = { 1769.0, 2048.5, 0.0 };
        world.camera.angle = angle;
        if (!portalVisibility->Scan(world.camera, world.viewport)) continue;
        for (std::size_t sector = 0; sector < 2; ++sector)
        {
            const auto &swept = portalVisibility->GetScissorRectangles(sector);
            assert(swept.size() <= 6);
            for (std::size_t first = 0; first < swept.size(); ++first)
                for (std::size_t second = first + 1; second < swept.size(); ++second)
                    assert(swept[first].x + swept[first].width <= swept[second].x ||
                           swept[second].x + swept[second].width <= swept[first].x ||
                           swept[first].y + swept[first].height <= swept[second].y ||
                           swept[second].y + swept[second].height <= swept[first].y);
        }
    }

    // Move the camera close enough that a portal endpoint crosses the near plane.
    world.camera.position = { 4015.25, 2048.5, 0.0 };
    world.camera.angle = 128;
    assert(portalVisibility->Scan(world.camera, world.viewport));
    const BuildPortalSectorState *nearSector = portalVisibility->GetSectorState(1);
    assert(nearSector != nullptr && nearSector->visible);
    const auto &nearScissors = portalVisibility->GetScissorRectangles(1);
    assert(!nearScissors.empty());
    for (const BuildPortalScissor &rectangle : nearScissors)
    {
        assert(rectangle.x >= 0);
        assert(rectangle.width > 0);
        assert(rectangle.x + rectangle.width <= static_cast<std::int32_t>(world.viewport.width));
    }

    // A sector seen on one scan must not keep stale intervals on the next scan
    // once the camera turns away from it.
    world.camera.position = { 2048.0, 2048.0, 0.0 };
    world.camera.angle = 0;
    assert(portalVisibility->Scan(world.camera, world.viewport));
    assert(portalVisibility->GetSectorState(1)->visible);
    assert(!portalVisibility->GetScissorRectangles(1).empty());
    world.camera.angle = 1024;
    assert(portalVisibility->Scan(world.camera, world.viewport));
    assert(!portalVisibility->GetSectorState(1)->visible);
    assert(portalVisibility->GetScissorRectangles(1).empty());
    world.camera.angle = 0;
    assert(portalVisibility->Scan(world.camera, world.viewport));
    assert(portalVisibility->GetSectorState(1)->visible);
    assert(!portalVisibility->GetScissorRectangles(1).empty());
}

static void TestTimerScheduler(BuildEngine &engine)
{
    BuildTimer *timer = engine.GetExports().timer;
    assert(timer != nullptr);
    timer->CancelAll();

    int oneShotCalls = 0;
    const BuildTimer::TimerId oneShot = timer->ScheduleAfter(
        std::chrono::milliseconds(0), [&](BuildTimer::TimerId) { ++oneShotCalls; });
    assert(oneShot != 0);
    assert(timer->Pump() == 1);
    assert(oneShotCalls == 1);
    assert(timer->GetScheduledCount() == 0);

    int repeatingCalls = 0;
    BuildTimer::TimerId repeating = 0;
    repeating = timer->ScheduleAfter(std::chrono::milliseconds(0),
        [&](BuildTimer::TimerId id)
        {
            ++repeatingCalls;
            assert(id == repeating);
            timer->Cancel(id);
        }, std::chrono::milliseconds(1));
    assert(timer->Pump() == 1);
    assert(repeatingCalls == 1);
    assert(timer->GetScheduledCount() == 0);
}

static void TestOverlayAndTileOperations(BuildEngine &engine)
{
    BuildWorld &world = engine.GetWorld();
    world.sectors = { BuildSector{ 0, 4, -100, 100 } };
    world.walls = {
        BuildWall{ 0, 0, 1 }, BuildWall{ 100, 0, 2 },
        BuildWall{ 100, 100, 3 }, BuildWall{ 0, 100, 0 }
    };
    BuildSprite sprite;
    sprite.sector = 0;
    sprite.position = { 50.0, 50.0, 0.0 };
    sprite.palette = 12;
    world.sprites = { sprite };
    world.camera.position = { 50.0, 50.0, 0.0 };
    world.camera.angle = 0;

    BuildTile source;
    source.width = 2;
    source.height = 2;
    source.pixels = { 1, 2, 3, 4 };
    BuildTile destination;
    destination.width = 2;
    destination.height = 2;
    destination.pixels = { 0, 0, 0, 0 };
    assert(engine.GetExports().assets->StoreTile(0, std::move(source)));
    assert(engine.GetExports().assets->StoreTile(1, std::move(destination)));
    assert(engine.GetExports().assets->CopyTileRegion(0, 0, 0, 2, 2, 1, 0, 0));
    assert(engine.GetExports().assets->GetTile(1)->pixels ==
           std::vector<std::uint8_t>({ 1, 2, 3, 4 }));
    assert(engine.GetExports().assets->RotateSquareTile(1));
    assert(engine.GetExports().assets->GetTile(1)->pixels ==
           std::vector<std::uint8_t>({ 2, 4, 1, 3 }));

    BuildViewSystem *view = engine.GetExports().view;
    assert(view != nullptr);
    BuildAutomapOptions options;
    options.x = 10.0f;
    options.y = 20.0f;
    options.width = 160.0f;
    options.height = 120.0f;
    options.centerX = 50.0;
    options.centerY = 50.0;
    options.scale = 1.0;
    options.showGrid = true;
    assert(view->DrawAutomap(options));
    assert(view->DrawText(4.0f, 4.0f, "BUILD", 15));
    assert(view->DrawRotatedTile(1, 0, 0, 80.0f, 60.0f, 32.0f, 32.0f, 0.5f));
    const std::array<std::uint8_t, 4> indexedPixels = { 0, 1, 2, 3 };
    std::array<std::uint8_t, 768> indexedPalette{};
    indexedPalette[3] = 63;
    indexedPalette[4] = 32;
    indexedPalette[8] = 16;
    assert(view->DrawIndexedImage(indexedPixels.data(), indexedPixels.size(),
                                  2, 2, indexedPalette.data(),
                                  160.0f, 100.0f, 320.0f, 200.0f));
    assert(view->GetPendingOverlayCount() > 5);
    view->ClearOverlay();
    assert(view->GetPendingOverlayCount() == 0);
}


class TestRenderer final : public BuildRenderer
{
public:
    bool Resize(const BuildViewport &viewport) override
    {
        viewport_ = viewport;
        return true;
    }

    bool BeginFrame(const BuildWorld &, const BuildCamera &) override
    {
        frameActive_ = true;
        return true;
    }

    bool RenderWorld(const BuildWorld &) override
    {
        return frameActive_;
    }

    bool RenderOverlays(const BuildWorld &,
                        const std::vector<BuildOverlayCommand> &commands) override
    {
        lastOverlayCount_ = commands.size();
        return frameActive_;
    }

    bool EndFrame() override
    {
        const bool wasActive = frameActive_;
        frameActive_ = false;
        return wasActive;
    }

    bool ReadFrameRGBA(std::vector<std::uint8_t> &pixels) override
    {
        pixels = {
            255, 0, 0, 255, 0, 255, 0, 255,
            0, 0, 255, 255, 255, 255, 255, 255
        };
        return viewport_.width == 2 && viewport_.height == 2;
    }

    std::size_t GetLastOverlayCount() const noexcept { return lastOverlayCount_; }

private:
    BuildViewport viewport_{};
    bool frameActive_ = false;
    std::size_t lastOverlayCount_ = 0;
};

static void TestViewRendererIntegration(const std::filesystem::path &directory)
{
    auto renderer = std::make_unique<TestRenderer>();
    TestRenderer *rendererPtr = renderer.get();
    BuildEngine engine({}, std::move(renderer));
    assert(engine.Initialize());

    BuildViewSystem *view = engine.GetExports().view;
    assert(view != nullptr);
    assert(view->SetViewport(2, 2));
    assert(view->DrawText(0.0f, 0.0f, "OK", 15));
    assert(view->DrawLine(0.0f, 0.0f, 1.0f, 1.0f, 12));
    assert(view->RenderFrame());
    assert(rendererPtr->GetLastOverlayCount() == 2);

    const auto screenshot = directory / "frame.bmp";
    assert(view->CaptureScreenshot(screenshot));
    std::ifstream file(screenshot, std::ios::binary);
    assert(file.good());
    std::array<std::uint8_t, 54> header{};
    file.read(reinterpret_cast<char *>(header.data()), static_cast<std::streamsize>(header.size()));
    assert(file.gcount() == static_cast<std::streamsize>(header.size()));
    assert(header[0] == 'B' && header[1] == 'M');
    assert(header[18] == 2 && header[22] == 2);
    engine.Shutdown();
}

static void TestGeometryUtilities()
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    BuildWorld &world = engine.GetWorld();
    world.sectors = { BuildSector{ 0, 4, -1024, 0 } };
    world.walls = {
        BuildWall{ 0, 0, 1 }, BuildWall{ 100, 0, 2 },
        BuildWall{ 100, 100, 3 }, BuildWall{ 0, 100, 0 }
    };
    world.walls[1].lotag = 42;
    world.camera.position = { 10.0, 10.0, 0.0 };
    world.camera.angle = 0;
    world.camera.sector = 0;

    BuildGeometry *geometry = engine.GetExports().geometry;
    BuildCollision *collision = geometry;
    assert(geometry->FindLastWall(0) == 3);
    assert(geometry->FindLastWall(1) == 0);
    assert(geometry->FindSectorOfWall(2) == 0);
    assert(collision->WallFront(0, 2) == 1);

    BuildSprite sprite;
    sprite.position = { 10.0, 10.0, 0.0 };
    sprite.sector = 0;
    const std::int32_t spriteIndex = engine.GetExports().sprites->Create(sprite);
    assert(spriteIndex == 0);
    assert(collision->SpriteWallFront(0, 0));

    const BuildVector2 rotated = geometry->RotatePoint({ 0.0, 0.0 }, { 10.0, 0.0 }, 512);
    assert(std::abs(rotated.x) < 0.01);
    assert(std::abs(rotated.y - 10.0) < 0.01);

    assert(geometry->AlignFloorSlope(0, 0, 100, 100));
    assert(std::abs(geometry->GetFloorZ(0, 0, 100) - 100.0) < 0.1);

    const int boxResult = geometry->ClipInsideBoxLine(50, 50,
        BuildVector2{ 0.0, 50.0 }, BuildVector2{ 100.0, 50.0 }, 5);
    assert(boxResult != 0);

    BuildMirrorCamera mirror;
    assert(geometry->ReflectCameraAcrossWall(world.camera, 0, mirror));
    assert(std::abs(mirror.camera.position.x - 10.0) < 0.001);
    assert(std::abs(mirror.camera.position.y + 10.0) < 0.001);
    assert(mirror.camera.angle == 0);
    assert(mirror.mirrorWall == 0);
    world.camera.angle = 512;
    assert(geometry->ReflectCameraAcrossWall(world.camera, 0, mirror));
    assert(mirror.camera.angle == 1536);
    assert(std::abs(mirror.camera.position.y + 10.0) < 0.001);
    world.camera.angle = 0;

    const BuildNearTagResult tag = collision->FindNearTag(
        { 50.0, 50.0, 0.0 }, 0, 0, 100.0);
    assert(tag.found);
    assert(tag.wall == 1);
    assert(tag.lotag == 42);

    assert(geometry->MoveWallPoint(0, -10, 0));
    assert(world.walls[0].x == -10);
    assert(world.walls[0].y == 0);
    engine.Shutdown();
}


static void TestInputSystem(BuildEngine &engine)
{
    BuildInputSystem *input = engine.GetExports().input;
    assert(input != nullptr);

    BuildInputEvent keyDown;
    keyDown.type = BuildInputEventType::KeyDown;
    keyDown.scanCode = 17;
    input->ProcessEvent(keyDown);
    assert(input->IsKeyDown(17));
    assert(input->WasKeyPressed(17));

    input->ResetFrameState();
    assert(input->IsKeyDown(17));
    assert(!input->WasKeyPressed(17));

    BuildInputEvent keyUp;
    keyUp.type = BuildInputEventType::KeyUp;
    keyUp.scanCode = 17;
    input->ProcessEvent(keyUp);
    assert(!input->IsKeyDown(17));
    assert(input->WasKeyReleased(17));

    input->ProcessEvent(keyDown);
    assert(input->IsKeyDown(17));
    input->ClearState();
    assert(!input->IsKeyDown(17));
}

static void TestConsole(BuildEngine &engine)
{
    BuildConsole *console = engine.GetExports().console;
    assert(console != nullptr);

    std::vector<std::string> receivedArguments;
    assert(console->RegisterCommand("test_command", "Test command", [&receivedArguments](const BuildConsole::Arguments &arguments)
    {
        receivedArguments = arguments;
    }));
    assert(!console->RegisterCommand("TEST_COMMAND", "Duplicate", [](const BuildConsole::Arguments &) {}));
    assert(console->ExecuteLine("test_command \"hello world\" 42"));
    assert(receivedArguments.size() == 2);
    assert(receivedArguments[0] == "hello world");
    assert(receivedArguments[1] == "42");
    assert(!console->ExecuteLine("test_command \"unfinished"));
    assert(!console->ExecuteLine("missing_command"));

    const std::vector<std::string> log = console->GetLogLines();
    assert(std::any_of(log.begin(), log.end(), [](const std::string &line)
    {
        return line.find("Unknown command") != std::string::npos;
    }));
    assert(console->UnregisterCommand("test_command"));
    assert(!console->UnregisterCommand("test_command"));

    // Severity comes from the call or, for plain AddLog, from the wording.
    assert(BuildConsole::ClassifyText("Could not open file") == BuildConsoleSeverity::Error);
    assert(BuildConsole::ClassifyText("WARNING: low memory") == BuildConsoleSeverity::Warning);
    assert(BuildConsole::ClassifyText("all good") == BuildConsoleSeverity::Info);
    assert(BuildConsole::ClassifyText("all good", true) == BuildConsoleSeverity::Warning);
    console->ClearLog();
    const std::uint64_t revision = console->GetLogRevision();
    console->AddLog(BuildConsoleSeverity::Command, "] hello");
    console->AddLog("Failed to load tile");
    console->AddLog("Ready");
    assert(console->GetLogRevision() != revision);
    const std::vector<BuildConsoleEntry> entries = console->GetLogEntries();
    assert(entries.size() == 3);
    assert(entries[0].severity == BuildConsoleSeverity::Command);
    assert(entries[1].severity == BuildConsoleSeverity::Error);
    assert(entries[2].severity == BuildConsoleSeverity::Info);

    // Captured C and C++ stdout/stderr end up in the log and are still forwarded.
    console->ClearLog();
    assert(console->CaptureStandardStreams());
    assert(console->IsCapturingStandardStreams());
    std::cout << "capture check: plain line" << std::endl;
    std::cerr << "capture check: stderr line" << std::endl;
    std::cout << "capture check: error while loading" << std::endl;
    std::fprintf(stdout, "capture check: printf stdout line\n");
    std::fflush(stdout);
    std::fprintf(stderr, "capture check: fprintf stderr line\n");
    std::fflush(stderr);
    const auto findEntry = [console](const char *needle) -> const BuildConsoleEntry *
    {
        static std::vector<BuildConsoleEntry> snapshot;
        snapshot = console->GetLogEntries();
        for (const BuildConsoleEntry &entry : snapshot)
            if (entry.text.find(needle) != std::string::npos) return &entry;
        return nullptr;
    };
    const auto waitFor = [&findEntry](const char *needle)
    {
        for (int attempt = 0; attempt < 200 && !findEntry(needle); ++attempt)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return findEntry(needle);
    };
    const BuildConsoleEntry *plain = waitFor("plain line");
    assert(plain && plain->severity == BuildConsoleSeverity::Info);
    const BuildConsoleEntry *standardError = waitFor("stderr line");
    assert(standardError && standardError->severity == BuildConsoleSeverity::Warning);
    const BuildConsoleEntry *failure = waitFor("error while loading");
    assert(failure && failure->severity == BuildConsoleSeverity::Error);
    assert(waitFor("printf stdout line"));
    const BuildConsoleEntry *nativeError = waitFor("fprintf stderr line");
    assert(nativeError && nativeError->severity == BuildConsoleSeverity::Warning);
    console->ReleaseStandardStreams();
    assert(!console->IsCapturingStandardStreams());
    console->ClearLog();
}

static void TestGameManifest(const std::filesystem::path &directory)
{
    std::filesystem::create_directories(directory);
    const auto manifestPath = directory / "game.json";
    {
        std::ofstream manifest(manifestPath, std::ios::binary | std::ios::trunc);
        manifest << "{\n"
                 << "  \"id\": \"test-game\",\n"
                 << "  \"name\": \"Test Game\",\n"
                 << "  \"version\": \"1.2.3\",\n"
                 << "  \"apiVersion\": " << BuildGameApiVersion << ",\n"
                 << "  \"module\": \"TestGame.dll\",\n"
                 << "  \"contentDirectory\": \"Data\"\n"
                 << "}\n";
        assert(manifest.good());
    }

    BuildGameManifest loader;
    BuildGameManifestData parsed;
    std::string error;
    assert(loader.Load(manifestPath, parsed, &error));
    assert(parsed.id == "test-game");
    assert(parsed.name == "Test Game");
    assert(parsed.version == "1.2.3");
    assert(parsed.apiVersion == BuildGameApiVersion);
    assert(parsed.module == std::filesystem::path("TestGame.dll"));
    assert(parsed.contentDirectory == std::filesystem::path("Data"));
    assert(BuildGameManifestData{}.apiVersion == BuildGameApiVersion);

    const auto oldApiPath = directory / "old-api-game.json";
    {
        std::ofstream manifest(oldApiPath, std::ios::binary | std::ios::trunc);
        manifest << "{ \"id\": \"old\", \"name\": \"Old\", "
                    "\"module\": \"old.dll\", \"apiVersion\": 4 }";
    }
    assert(loader.Load(oldApiPath, parsed, &error));
    assert(parsed.apiVersion == 4);

    const auto invalidPath = directory / "invalid-game.json";
    {
        std::ofstream manifest(invalidPath, std::ios::binary | std::ios::trunc);
        manifest << "{ \"id\": \"bad\", \"name\": \"Bad\", \"module\": \"bad.dll\", \"apiVersion\": 0 }";
    }
    assert(!loader.Load(invalidPath, parsed, &error));
}

static void TestReliableUdpNetwork()
{
    auto networkAOwner = std::make_unique<BuildReliableUdpNetwork>();
    auto networkBOwner = std::make_unique<BuildReliableUdpNetwork>();
    BuildReliableUdpNetwork *networkA = networkAOwner.get();
    BuildReliableUdpNetwork *networkB = networkBOwner.get();

    BuildEngine engineA({}, {}, std::move(networkAOwner));
    BuildEngine engineB({}, {}, std::move(networkBOwner));
    assert(engineA.ConfigureRenderer(nullptr));
    assert(engineB.ConfigureRenderer(nullptr));
    assert(engineA.Initialize());
    assert(engineB.Initialize());

    constexpr std::uint16_t PortA = 46731;
    constexpr std::uint16_t PortB = 46732;
    networkA->ConfigureSession(2, 0);
    networkB->ConfigureSession(2, 1);
    assert(!networkA->SetPeer(2, "127.0.0.1", PortB));
    assert(!networkA->SetPeer(0, "127.0.0.1", PortB));
    networkA->SetTimeouts(std::chrono::milliseconds(40), std::chrono::milliseconds(500));
    networkB->SetTimeouts(std::chrono::milliseconds(40), std::chrono::milliseconds(500));
    assert(networkA->Open(PortA));
    assert(networkB->Open(PortB));
    assert(networkA->SetPeer(1, "127.0.0.1", PortB));
    assert(networkB->SetPeer(0, "127.0.0.1", PortA));

    const std::vector<std::uint8_t> request = { 0, 1, 2, 3, 0xfe, 0xff };
    const std::vector<std::uint8_t> secondRequest = { 5, 4, 3, 2, 1 };
    assert(networkA->Send(1, request));
    assert(networkA->Send(1, secondRequest));

    BuildNetworkPacket received;
    const auto deadlineB = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (!networkB->Receive(received) && std::chrono::steady_clock::now() < deadlineB)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(received.peer == 0);
    assert(received.payload == request);
    const auto secondDeadlineB = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    bool receivedSecond = false;
    while (!receivedSecond && std::chrono::steady_clock::now() < secondDeadlineB)
    {
        if (networkB->Receive(received))
            receivedSecond = received.peer == 0 && received.payload == secondRequest;
        else
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    assert(receivedSecond);

    const std::vector<std::uint8_t> response = { 9, 8, 7, 6 };
    assert(networkB->Send(0, response));
    BuildNetworkPacket returned;
    const auto deadlineA = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (!networkA->Receive(returned) && std::chrono::steady_clock::now() < deadlineA)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(returned.peer == 1);
    assert(returned.payload == response);
    assert(networkA->GetQueuedPacketCount() == 0);

    // The next packet from A carries the cumulative receive sequence back to B,
    // acknowledging B's response without inventing a separate ack-only datagram.
    const std::vector<std::uint8_t> acknowledgementCarrier = { 0xaa };
    assert(networkA->Send(1, acknowledgementCarrier));
    const auto ackDeadlineB = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    bool receivedCarrier = false;
    while (!receivedCarrier && std::chrono::steady_clock::now() < ackDeadlineB)
    {
        if (networkB->Receive(received))
            receivedCarrier = received.peer == 0 && received.payload == acknowledgementCarrier;
        else
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    assert(receivedCarrier);
    assert(networkB->GetQueuedPacketCount() == 0);

    // A configured peer must not be impersonated by an unexpected source address.
    assert(!networkA->IsPeerTimedOut(1));

    engineA.Shutdown();
    engineB.Shutdown();
}

static void TestCaseInsensitiveLookup(BuildEngine &engine, const std::filesystem::path &directory)
{
    const std::filesystem::path root = directory / "case_lookup";
    std::error_code error;
    std::filesystem::remove_all(root, error);
    std::filesystem::create_directories(root / "Data", error);
    {
        std::ofstream file(root / "Data" / "NUKELAND.MAP", std::ios::binary);
        file.write("abc", 3);
    }
    BuildFileSystem *files = engine.GetExports().fileSystem;
    std::vector<std::uint8_t> bytes;
    assert(files->ReadFile(root / "Data" / "NUKELAND.MAP", bytes) && bytes.size() == 3); // exact
    assert(files->ReadFile(root / "data" / "nukeland.map", bytes) && bytes.size() == 3); // any case
    assert(files->ReadFile(root / "DATA" / "NukeLand.Map", bytes) && bytes.size() == 3);
    assert(!files->ReadFile(root / "data" / "missing.map", bytes));
    assert(!files->ReadFile(root / "nodir" / "nukeland.map", bytes));
    {
        std::ofstream file(root / "Data" / "REMOVE.ME", std::ios::binary);
        file.write("test", 4);
    }
    assert(files->DeleteFile(root / "data" / "remove.me"));
    assert(!std::filesystem::exists(root / "Data" / "REMOVE.ME"));
    std::filesystem::remove_all(root, error);
}

static void TestLongStepStaysInsideRoom(BuildEngine &engine)
{
    BuildWorld &world = engine.GetWorld();
    world.sectors = { BuildSector{ 0, 4, -100, 100 }, BuildSector{ 4, 4, -100, 100 } };
    BuildWall w[8];
    const std::int32_t xs[8] = { 0, 10, 10, 0, 10, 20, 20, 10 };
    const std::int32_t ys[8] = { 0, 0, 10, 10, 0, 0, 10, 10 };
    for (int i = 0; i < 8; ++i)
    {
        w[i].x = xs[i];
        w[i].y = ys[i];
        w[i].point2 = static_cast<std::uint16_t>(i < 4 ? (i + 1) % 4 : 4 + (i - 3) % 4);
    }
    w[1].nextSector = 1;
    w[7].nextSector = 0;
    world.walls.assign(w, w + 8);

    BuildGeometry *geometry = engine.GetExports().geometry;
    // One 100-unit step across the open portal and into the far wall used to land outside
    // both sectors. It has to end inside the second sector, clear of its far wall.
    const BuildMoveResult far = geometry->ClipMove({ 5, 5, 0 }, 0, { 100, 0 }, 1, 10, 10, 0u);
    assert(far.sector == 1);
    assert(geometry->FindSector({ far.position.x, far.position.y }, 1) == 1);
    assert(far.position.x < 19.5);
    assert(far.collided);
}

int RunBuildEngineTests()
{
    TestSurfaceTextureMapping();
    TestWallTextureMapping();
    TestPortalWallSpanGeometry();
    auto first = std::make_unique<BuildEngine>();
    auto second = std::make_unique<BuildEngine>();
    assert(first->ConfigureRenderer(nullptr));
    assert(second->ConfigureRenderer(nullptr));
    assert(first->Initialize());
    assert(second->Initialize());
    assert(&first->GetWorld() != &second->GetWorld());

    TestEngineOwnershipAndGeometry(*first);
    TestVoxelAssets(*first);
    TestTimerScheduler(*first);
    TestOverlayAndTileOperations(*first);
    TestInputSystem(*first);
    TestConsole(*first);
    TestReliableUdpNetwork();
    TestGroupArchives(*first, std::filesystem::temp_directory_path() / "build_engine_v2_tests");
    TestCaseInsensitiveLookup(*first, std::filesystem::temp_directory_path() / "build_engine_v2_tests");
    TestLzwBlocksAndRecordStreams();
    TestAnmAnimation();
    TestAnmPlayer(*first, std::filesystem::temp_directory_path() / "build_engine_v2_tests");
    TestGeometryUtilities();
    TestGameManifest(std::filesystem::temp_directory_path() / "build_engine_game_manifest_tests");

    auto collisionEngine = std::make_unique<BuildEngine>();
    assert(collisionEngine->ConfigureRenderer(nullptr));
    assert(collisionEngine->Initialize());
    TestPortalVisibilityAndCollision(*collisionEngine);
    TestLongStepStaysInsideRoom(*collisionEngine);
    collisionEngine->Shutdown();

    const std::filesystem::path directory = std::filesystem::temp_directory_path() / "build_engine_v2_tests";
    std::filesystem::create_directories(directory);
    TestViewRendererIntegration(directory);
    TestArtArchive(*first, directory);
    TestPaletteFiles(*first, directory);
    TestMapRoundTripAndPreservedAssets(*first, directory);

    assert(first->GetExports().cache->Insert("test", std::vector<std::uint8_t>{ 1, 2, 3 }));
    const auto cached = first->GetExports().cache->Find("test");
    assert(cached && cached->size() == 3);

    first->Shutdown();
    assert(!first->IsInitialized());
    assert(first->Initialize());
    std::vector<std::uint8_t> unmountedData;
    assert(!first->GetExports().fileSystem->ReadGroupEntry("ASSET.DAT", unmountedData));
    assert(second->IsInitialized());
    second->Shutdown();
    std::error_code error;
    std::filesystem::remove_all(directory, error);
    std::filesystem::remove_all(std::filesystem::temp_directory_path() / "build_engine_game_manifest_tests", error);
    return 0;
}
