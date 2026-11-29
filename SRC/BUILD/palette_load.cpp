//
// BUILD/palette_load.cpp
// Split out of the original BUILD.CPP: palette_load responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" void loadpalette()
{
    if (paletteloaded) return;

    buildgl::resetLookupPalettes();

    // Fallback palette. Keep it in basepalette so brightness never compounds.
    for (int i = 0; i < 256; ++i)
    {
        basepalette[i * 3 + 0] = static_cast<unsigned char>((i >> 0) & 63);
        basepalette[i * 3 + 1] = static_cast<unsigned char>((i >> 1) & 63);
        basepalette[i * 3 + 2] = static_cast<unsigned char>((i >> 2) & 63);
    }

    std::memcpy(palette, basepalette, sizeof(palette));
    basepalettevalid = true;
    bool loadedPaletteDat = false;

    short fil = kopen4load((char*)"palette.dat", 0);
    if (fil >= 0)
    {
        unsigned char shadeCountLE[2] = {};

        if (kread(fil, basepalette, 768) == 768 &&
            kread(fil, shadeCountLE, 2) == 2)
        {
            std::memcpy(palette, basepalette, sizeof(palette));
            basepalettevalid = true;
            loadedPaletteDat = true;

            numpalookups = static_cast<short>(buildgl_read_u16le(shadeCountLE));
            numpalookups = static_cast<short>(
                min(max(static_cast<long>(numpalookups), 1L), static_cast<long>(MAXPALOOKUPS))
                );

            if (!palookup[0])
                palookup[0] = static_cast<char*>(std::malloc(static_cast<size_t>(numpalookups) << 8));

            if (palookup[0])
            {
                const long want = static_cast<long>(numpalookups) << 8;
                if (kread(fil, palookup[0], want) != want)
                    buildgl_make_identity_palookup(palookup[0], numpalookups);
            }

            if (!transluc)
                transluc = static_cast<char*>(std::malloc(65536));

            if (transluc)
            {
                if (kread(fil, transluc, 65536) != 65536)
                    std::memset(transluc, 0, 65536);
            }
        }

        kclose(fil);
    }

    if (!loadedPaletteDat)
        numpalookups = 32;

    if (!palookup[0])
        palookup[0] = static_cast<char*>(std::malloc(static_cast<size_t>(numpalookups) << 8));

    if (palookup[0] && !loadedPaletteDat)
        buildgl_make_identity_palookup(palookup[0], numpalookups);

    if (!transluc)
        transluc = static_cast<char*>(std::malloc(65536));

    if (transluc && !loadedPaletteDat)
        std::memset(transluc, 0, 65536);

    buildgl::loadLookupDatPalettes();
    buildgl::markAllTexturesDirty();
    paletteloaded = 1;
}

extern "C" int loadpics(char* filename)
{
    if (filename && filename[0]) std::strncpy(artfilename, filename, sizeof(artfilename) - 1);
    else std::strncpy(artfilename, "tiles000.art", sizeof(artfilename) - 1);

    for (int i = 0; i < MAXTILES; ++i)
    {
        tilesizx[i] = tilesizy[i] = picanm[i] = tilefileoffs[i] = 0;
        tilefilenum[i] = 0;
        picsiz[i] = 0;
        waloff[i] = 0;
        walock[i] = 0;
        buildgl::g.tileData[i].clear();
        buildgl::g.fallbackTile[i] = 0;
        buildgl::markTileDirty(static_cast<short>(i));
    }

    numtilefiles = 0;
    artsize = 0;
    for (int fnum = 0; fnum < 256; ++fnum)
    {
        std::string name = buildgl::makeArtName(fnum);
        short fil = kopen4load(const_cast<char*>(name.c_str()), 0);
        if (fil < 0)
        {
            if (fnum == 0)
            {
                // Also try caller-provided name for the first file.
                fil = kopen4load(artfilename, 0);
            }
        }
        if (fil < 0) break;

        long localNumTiles = 0, localStart = 0, localEnd = -1;
        kread(fil, &artversion, 4);
        if (artversion != 1) { kclose(fil); return -1; }
        kread(fil, &localNumTiles, 4);
        kread(fil, &localStart, 4);
        kread(fil, &localEnd, 4);
        if (localStart < 0 || localEnd < localStart || localEnd >= MAXTILES) { kclose(fil); return -1; }

        int count = static_cast<int>(localEnd - localStart + 1);
        std::vector<short> xs(count), ys(count);
        std::vector<long> anim(count);
        kread(fil, xs.data(), count * 2);
        kread(fil, ys.data(), count * 2);
        kread(fil, anim.data(), count * 4);

        long offs = 16 + count * 8;
        for (int i = 0; i < count; ++i)
        {
            int tile = static_cast<int>(localStart) + i;
            tilesizx[tile] = xs[i];
            tilesizy[tile] = ys[i];
            picanm[tile] = anim[i];
            tilefilenum[tile] = static_cast<char>(fnum);
            tilefileoffs[tile] = offs;
            long sz = static_cast<long>(xs[i]) * static_cast<long>(ys[i]);
            offs += sz;
            artsize += ((sz + 15) & ~15);
            int px = 0; while ((1 << px) < max(1L, tilesizx[tile]) && px < 15) ++px;
            int py = 0; while ((1 << py) < max(1L, tilesizy[tile]) && py < 15) ++py;
            picsiz[tile] = static_cast<char>(px | (py << 4));
        }
        kclose(fil);
        ++numtilefiles;
    }

    if (numtilefiles == 0) buildgl::ensureFallbackTile(0);
    return 0;
}

extern "C" void loadtile(short tilenume)
{
    if ((unsigned short)tilenume >= MAXTILES) return;
    long sz = tilesizx[tilenume] * tilesizy[tilenume];
    if (sz <= 0) return;
    if (waloff[tilenume]) return;

    int fnum = static_cast<unsigned char>(tilefilenum[tilenume]);
    std::string name = buildgl::makeArtName(fnum);
    short fil = kopen4load(const_cast<char*>(name.c_str()), 0);
    if (fil < 0 && fnum == 0) fil = kopen4load(artfilename, 0);
    if (fil < 0) return;

    buildgl::g.tileData[tilenume].resize(static_cast<size_t>(sz));
    klseek(fil, tilefileoffs[tilenume], SEEK_SET);
    kread(fil, buildgl::g.tileData[tilenume].data(), sz);
    kclose(fil);

    waloff[tilenume] = BUILDGL_PTR_TO_LONG(buildgl::g.tileData[tilenume].data());
    buildgl::g.fallbackTile[tilenume] = 0;
    walock[tilenume] = 199;
    buildgl::markTileDirty(tilenume);
}

extern "C" long allocatepermanenttile(short tilenume, long xsiz, long ysiz)
{
    if ((unsigned short)tilenume >= MAXTILES || xsiz <= 0 || ysiz <= 0) return 0;
    buildgl::g.tileData[tilenume].assign(static_cast<size_t>(xsiz * ysiz), 255);
    waloff[tilenume] = BUILDGL_PTR_TO_LONG(buildgl::g.tileData[tilenume].data());
    buildgl::g.fallbackTile[tilenume] = 0;
    walock[tilenume] = 255;
    tilesizx[tilenume] = xsiz;
    tilesizy[tilenume] = ysiz;
    picanm[tilenume] = 0;
    int px = 0; while ((1 << px) < xsiz && px < 15) ++px;
    int py = 0; while ((1 << py) < ysiz && py < 15) ++py;
    picsiz[tilenume] = static_cast<char>(px | (py << 4));
    buildgl::markTileDirty(tilenume);
    return waloff[tilenume];
}
