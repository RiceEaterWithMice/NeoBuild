//
// BUILD/gl_texture.cpp
// Split out of the original BUILD.CPP: gl_texture responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
    static std::string makeArtName(int fileNum)
    {
        std::string path = artfilename[0] ? artfilename : "tiles000.art";

        char digits[4];
        std::snprintf(digits, sizeof(digits), "%03d", fileNum % 1000);

        // Match the original BUILD convention while also supporting callers
        // that pass a directory-qualified ART path. The old code always edited
        // buf[5..7], which only works for exactly "tiles000.art" and makes
        // higher ART files fail to load when the name is "C:\...\tiles000.art".
        const size_t slash = path.find_last_of("/\\");
        const size_t nameStart = (slash == std::string::npos) ? 0 : slash + 1;
        size_t dot = path.find_last_of('.');
        if (dot == std::string::npos || dot < nameStart) dot = path.size();

        size_t digitRun = std::string::npos;
        if (dot >= nameStart + 3)
        {
            for (size_t i = dot; i-- > nameStart + 2; )
            {
                if (std::isdigit(static_cast<unsigned char>(path[i])) &&
                    std::isdigit(static_cast<unsigned char>(path[i - 1])) &&
                    std::isdigit(static_cast<unsigned char>(path[i - 2])))
                {
                    digitRun = i - 2;
                    break;
                }
            }
        }

        if (digitRun != std::string::npos)
        {
            path[digitRun + 0] = digits[0];
            path[digitRun + 1] = digits[1];
            path[digitRun + 2] = digits[2];
            return path;
        }

        const std::string dir = (nameStart == 0) ? std::string() : path.substr(0, nameStart);
        char leaf[32];
        std::snprintf(leaf, sizeof(leaf), "tiles%03d.art", fileNum % 1000);
        return dir + leaf;
    }

    static void markTileDirty(short tilenum)
    {
        if ((unsigned short)tilenum >= MAXTILES) return;
        for (int pal = 0; pal < MAXPALOOKUPS; ++pal)
            g.texDirty[tilenum][pal] = 1;
    }

    static void markPaletteDirty(long palnum)
    {
        if (palnum < 0 || palnum >= MAXPALOOKUPS)
        {
            for (short tile = 0; tile < MAXTILES; ++tile)
                markTileDirty(tile);
            return;
        }

        for (int tile = 0; tile < MAXTILES; ++tile)
            g.texDirty[tile][palnum] = 1;
    }

    static void markAllTexturesDirty()
    {
        for (short tile = 0; tile < MAXTILES; ++tile)
            markTileDirty(tile);
    }

    static void purgeTextureCache()
    {
        if (g.ready && g.hdc && g.hglrc)
            wglMakeCurrent(g.hdc, g.hglrc);

        for (int tile = 0; tile < MAXTILES; ++tile)
        {
            for (int pal = 0; pal < MAXPALOOKUPS; ++pal)
            {
                if (g.texReady[tile][pal])
                {
                    GLuint t = g.tex[tile][pal];
                    if (g.ready && t != 0) glDeleteTextures(1, &t);
                    g.tex[tile][pal] = 0;
                    g.texReady[tile][pal] = 0;
                }
                g.texDirty[tile][pal] = 1;
            }
        }

        if (g.fpOffTexReady)
        {
            GLuint t = g.fpOffTex;
            if (g.ready && t != 0) glDeleteTextures(1, &t);
            g.fpOffTex = 0;
            g.fpOffTexReady = false;
            g.fpOffTexW = 0;
            g.fpOffTexH = 0;
        }
    }

    // Duke3D palette swaps live in LOOKUP.DAT, not in PALETTE.DAT's shade
    // ramps. Keep the renderer's true-color texture cache keyed by these 256
    // entry remap tables so sprite/wall/sector pal values pick the intended
    // color variant instead of accidentally indexing a darkness table.
    static std::array<std::array<unsigned char, 256>, MAXPALOOKUPS> lookupPal{};
    static std::array<unsigned char, MAXPALOOKUPS> lookupPalReady{};

    static void resetLookupPalettes()
    {
        for (int pal = 0; pal < MAXPALOOKUPS; ++pal)
        {
            for (int i = 0; i < 256; ++i)
                lookupPal[pal][i] = static_cast<unsigned char>(i);
            lookupPalReady[pal] = (pal == 0) ? 1 : 0;
        }
    }

    static void installLookupPalette(unsigned char palnum, const unsigned char* table)
    {
        const int pal = static_cast<int>(palnum);
        if (pal < 0 || pal >= MAXPALOOKUPS || !table) return;
        for (int i = 0; i < 256; ++i)
            lookupPal[pal][i] = table[i];
        lookupPalReady[pal] = 1;
        markPaletteDirty(pal);
    }

    static void installIdentityLookupPalette(long palnum)
    {
        if (palnum < 0 || palnum >= MAXPALOOKUPS) return;
        for (int i = 0; i < 256; ++i)
            lookupPal[palnum][i] = static_cast<unsigned char>(i);
        lookupPalReady[palnum] = (palnum == 0) ? 1 : 0;
        markPaletteDirty(palnum);
    }

    static void loadLookupDatPalettes()
    {
        short fil = ::kopen4load((char*)"lookup.dat", 0);
        if (fil < 0) fil = ::kopen4load((char*)"LOOKUP.DAT", 0);
        if (fil < 0) return;

        unsigned char count = 0;
        if (::kread(fil, &count, 1) != 1)
        {
            ::kclose(fil);
            return;
        }

        for (int n = 0; n < static_cast<int>(count); ++n)
        {
            unsigned char palnum = 0;
            unsigned char table[256] = {};
            if (::kread(fil, &palnum, 1) != 1) break;
            if (::kread(fil, table, 256) != 256) break;
            installLookupPalette(palnum, table);
        }
        ::kclose(fil);
    }

    static unsigned char remapPaletteIndex(unsigned char idx, unsigned char palnum)
    {
        if (idx == 255) return idx;

        const int palSlot = static_cast<int>(palnum);
        if (palSlot > 0 && palSlot < MAXPALOOKUPS && lookupPalReady[palSlot])
            return lookupPal[palSlot][idx];

        // makepalookup() can create runtime remaps after LOOKUP.DAT has been
        // read. Use row 0 of those generated tables as a last-resort remap, but
        // do not fall back to palookup[0]: PALETTE.DAT palookup[0] is a shade
        // ramp, not a sprite palette swap.
        if (palSlot > 0 && palSlot < MAXPALOOKUPS && palookup[palSlot])
            return static_cast<unsigned char>(palookup[palSlot][idx]);

        return idx;
    }

    static bool tileHasArt(short tilenum)
    {
        return (unsigned short)tilenum < MAXTILES &&
            tilesizx[tilenum] > 0 && tilesizy[tilenum] > 0;
    }

    static void ensureFallbackTile(short tilenum)
    {
        if (tilenum < 0 || tilenum >= MAXTILES) return;
        if (tilesizx[tilenum] > 0 && tilesizy[tilenum] > 0 && waloff[tilenum]) return;
        tilesizx[tilenum] = 64; tilesizy[tilenum] = 64;
        g.tileData[tilenum].resize(64 * 64);
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x)
                g.tileData[tilenum][x * 64 + y] = static_cast<unsigned char>(((x >> 3) ^ (y >> 3)) & 1 ? 180 : 96);
        waloff[tilenum] = BUILDGL_PTR_TO_LONG(g.tileData[tilenum].data());
        g.fallbackTile[tilenum] = 1;
        picsiz[tilenum] = (6 | (6 << 4));
        markTileDirty(tilenum);
    }

    static void uploadTexture(short tilenum, unsigned char palnum)
    {
        if (tilenum < 0 || tilenum >= MAXTILES) tilenum = 0;
        const int palSlot = static_cast<int>(palnum) & (MAXPALOOKUPS - 1);

        if (!waloff[tilenum]) ensureFallbackTile(tilenum);
        if (g.texReady[tilenum][palSlot] && !g.texDirty[tilenum][palSlot]) return;

        const int w = max(1L, tilesizx[tilenum]);
        const int h = max(1L, tilesizy[tilenum]);
        const unsigned char* src = reinterpret_cast<const unsigned char*>(waloff[tilenum]);
        std::vector<unsigned char> rgba(static_cast<size_t>(w) * h * 4);

        for (int y = 0; y < h; ++y)
        {
            for (int x = 0; x < w; ++x)
            {
                unsigned char idx = src[x * h + y]; // ART is column-major.
                unsigned char* d = &rgba[(static_cast<size_t>(y) * w + x) * 4];
                if (idx == 255)
                {
                    d[0] = d[1] = d[2] = 0; d[3] = 0;
                }
                else
                {
                    idx = remapPaletteIndex(idx, static_cast<unsigned char>(palSlot));
                    d[0] = static_cast<unsigned char>(static_cast<unsigned char>(palette[idx * 3 + 0]) << 2);
                    d[1] = static_cast<unsigned char>(static_cast<unsigned char>(palette[idx * 3 + 1]) << 2);
                    d[2] = static_cast<unsigned char>(static_cast<unsigned char>(palette[idx * 3 + 2]) << 2);
                    d[3] = 255;
                }
            }
        }

        if (!g.texReady[tilenum][palSlot])
        {
            glGenTextures(1, &g.tex[tilenum][palSlot]);
            g.texReady[tilenum][palSlot] = 1;
        }
        glBindTexture(GL_TEXTURE_2D, g.tex[tilenum][palSlot]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        g.texDirty[tilenum][palSlot] = 0;
    }

    static bool bindTilePal(short tilenum, unsigned char palnum, bool allowFallback = true)
    {
        if (tilenum < 0 || tilenum >= MAXTILES)
        {
            if (!allowFallback) return false;
            tilenum = 0;
        }

        if (!allowFallback && g.fallbackTile[tilenum]) return false;

        const int palSlot = static_cast<int>(palnum) & (MAXPALOOKUPS - 1);
        if (!waloff[tilenum]) loadtile(tilenum);
        if (!waloff[tilenum])
        {
            if (!allowFallback) return false;
            ensureFallbackTile(tilenum);
        }

        if (!allowFallback && g.fallbackTile[tilenum]) return false;
        if (!waloff[tilenum] || tilesizx[tilenum] <= 0 || tilesizy[tilenum] <= 0)
            return false;

        uploadTexture(tilenum, static_cast<unsigned char>(palSlot));
        glBindTexture(GL_TEXTURE_2D, g.tex[tilenum][palSlot]);
        return true;
    }

    static bool bindTile(short tilenum, bool allowFallback = true)
    {
        return bindTilePal(tilenum, 0, allowFallback);
    }

    static float tilePanningScale(short tilenum, bool yAxis)
    {
        if ((unsigned short)tilenum >= MAXTILES) return 1.0f;
        const int shift = yAxis ? ((picsiz[tilenum] >> 4) & 15) : (picsiz[tilenum] & 15);
        long powSize = 1L << min(max(shift, 0), 15);
        const long actual = yAxis ? tilesizy[tilenum] : tilesizx[tilenum];

        // BUILD stores panning in 0..255 over the power-of-two tile span used
        // by the software renderer, not in raw texels. For 64px art, one pan
        // unit is 64/256 = 0.25 texels. Using the raw byte made offsets 4x too
        // large on common Duke3D textures and looked randomly wrong whenever a
        // map relied on panning instead of a zero offset.
        if (powSize < max(1L, actual)) powSize <<= 1;
        return static_cast<float>(max(1L, powSize));
    }

    static float panningToTexels(short tilenum, unsigned char pan, bool yAxis)
    {
        return static_cast<float>(pan) * tilePanningScale(tilenum, yAxis) / 256.0f;
    }

    static void calcFloorTex(short tilenum, const sectortype& sec, bool ceiling, long x, long y, float& u, float& v)
    {
        const float tw = static_cast<float>(max(1L, tilesizx[tilenum]));
        const float th = static_cast<float>(max(1L, tilesizy[tilenum]));
        const short stat = ceiling ? sec.ceilingstat : sec.floorstat;

        // BUILD floors/ceilings use roughly one texture pixel per 16 map units
        // by default. Bit 3 ("E" / texture expansion) doubles that texel rate.
        const float mapToTexel = (stat & 8) ? (1.0f / 8.0f) : (1.0f / 16.0f);

        float uPix = 0.0f;
        float vPix = 0.0f;

        if ((stat & 64) && sec.wallptr >= 0 && sec.wallptr < numwalls)
        {
            const walltype& w0 = wall[sec.wallptr];
            if (w0.point2 >= 0 && w0.point2 < numwalls)
            {
                const walltype& w1 = wall[w0.point2];
                const double dx = static_cast<double>(w1.x - w0.x);
                const double dy = static_cast<double>(w1.y - w0.y);
                double len = std::sqrt(dx * dx + dy * dy);
                if (len < 1.0) len = 1.0;

                const double rx = static_cast<double>(x - w0.x);
                const double ry = static_cast<double>(y - w0.y);

                // Relative floor/ceiling alignment follows the sector's first
                // wall. This is critical for nested sectors such as bins,
                // ledges, and moving platforms whose flats should not inherit
                // nearby wall-looking coordinates.
                uPix = static_cast<float>((rx * dx + ry * dy) / len) * mapToTexel;
                vPix = static_cast<float>((ry * dx - rx * dy) / len) * mapToTexel;
            }
        }
        else
        {
            uPix = static_cast<float>(x) * mapToTexel;
            vPix = static_cast<float>(ceiling ? -y : y) * mapToTexel;
        }

        if (stat & 4) std::swap(uPix, vPix);
        if (stat & 16) uPix = -uPix;
        if (stat & 32) vPix = -vPix;

        uPix += panningToTexels(tilenum, static_cast<unsigned char>(ceiling ? sec.ceilingxpanning : sec.floorxpanning), false);
        vPix += panningToTexels(tilenum, static_cast<unsigned char>(ceiling ? sec.ceilingypanning : sec.floorypanning), true);

        u = uPix / tw;
        v = vPix / th;
    }

    static void texFloor(short tilenum, const sectortype& sec, bool ceiling, long x, long y)
    {
        float u = 0.0f, v = 0.0f;
        calcFloorTex(tilenum, sec, ceiling, x, y, u, v);
        glTexCoord2f(u, v);
    }

} // namespace buildgl
