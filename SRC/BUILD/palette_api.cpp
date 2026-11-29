//
// BUILD/palette_api.cpp
// Split out of the original BUILD.CPP: palette_api responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" int VBE_setPalette(long start, long num, char* dapal)
{
    if (!dapal || start < 0 || num <= 0 || start >= 256) return 0;
    if (start + num > 256) num = 256 - start;

    const unsigned char* srcBase = reinterpret_cast<const unsigned char*>(dapal);

    for (long i = 0; i < num; ++i)
    {
        const long idx = start + i;
        const unsigned char* src = srcBase + (i << 2);

        // RGBQUAD/BGRx layout: byte 0 = blue, byte 1 = green,
        // byte 2 = red, byte 3 = unused.
        palette[idx * 3 + 0] = buildgl_to_build6(src[2]);
        palette[idx * 3 + 1] = buildgl_to_build6(src[1]);
        palette[idx * 3 + 2] = buildgl_to_build6(src[0]);
    }

    paletteloaded = 1;
    buildgl::purgeTextureCache();
    return 1;
}

extern "C" int VBE_getPalette(long start, long num, char* dapal)
{
    if (!dapal || start < 0 || num <= 0 || start >= 256) return 0;
    if (start + num > 256) num = 256 - start;

    unsigned char* dstBase = reinterpret_cast<unsigned char*>(dapal);

    for (long i = 0; i < num; ++i)
    {
        const long idx = start + i;
        unsigned char* dst = dstBase + (i << 2);

        // Return BGRx, matching VBE_setPalette input.
        dst[0] = static_cast<unsigned char>(palette[idx * 3 + 2]);
        dst[1] = static_cast<unsigned char>(palette[idx * 3 + 1]);
        dst[2] = static_cast<unsigned char>(palette[idx * 3 + 0]);
        dst[3] = 0;
    }

    return 1;
}

extern "C" void makepalookup(long palnum, char* remapbuf, signed char r, signed char g, signed char b, char dastat)
{
    if (palnum < 0 || palnum >= MAXPALOOKUPS) return;
    if (!palookup[palnum]) palookup[palnum] = static_cast<char*>(std::malloc(static_cast<size_t>(numpalookups) << 8));
    if (!palookup[palnum]) return;
    if (!remapbuf || dastat == 0)
    {
        if (palookup[0]) std::memcpy(palookup[palnum], palookup[0], static_cast<size_t>(numpalookups) << 8);
        buildgl::installIdentityLookupPalette(palnum);
        return;
    }
    const unsigned char* srcpal = basepalettevalid ? basepalette : palette;

    for (long s = 0; s < numpalookups; ++s)
        for (int i = 0; i < 256; ++i)
        {
            const unsigned char remapped = static_cast<unsigned char>(remapbuf[i]);
            int ri = static_cast<unsigned char>(srcpal[remapped * 3 + 0]);
            int gi = static_cast<unsigned char>(srcpal[remapped * 3 + 1]);
            int bi = static_cast<unsigned char>(srcpal[remapped * 3 + 2]);
            if (r | g | b)
            {
                ri = ri + ((r - ri) * s) / max(1L, numpalookups);
                gi = gi + ((g - gi) * s) / max(1L, numpalookups);
                bi = bi + ((b - bi) * s) / max(1L, numpalookups);
                palookup[palnum][(s << 8) + i] = static_cast<char>(getclosestcol(ri, gi, bi));
            }
            else palookup[palnum][(s << 8) + i] = remapbuf[i];
        }
    unsigned char remapRow[256];
    for (int i = 0; i < 256; ++i)
        remapRow[i] = static_cast<unsigned char>(palookup[palnum][i]);
    buildgl::installLookupPalette(static_cast<unsigned char>(palnum), remapRow);
}

extern "C" void setbrightness(char dabrightness, unsigned char* dapal)
{
    curbrightness = min(max(static_cast<long>(dabrightness), 0L), 15L);

    // Classic callers often pass palette itself. Do NOT read from palette[]
    // while also overwriting it, or brightness changes compound permanently.
    const unsigned char* src = dapal;
    if (!src || src == palette)
        src = basepalettevalid ? basepalette : palette;

    for (int i = 0; i < 256; ++i)
    {
        const unsigned char r = buildgl_to_build6(src[i * 3 + 0]);
        const unsigned char g = buildgl_to_build6(src[i * 3 + 1]);
        const unsigned char b = buildgl_to_build6(src[i * 3 + 2]);

        palette[i * 3 + 0] = britable[curbrightness][r];
        palette[i * 3 + 1] = britable[curbrightness][g];
        palette[i * 3 + 2] = britable[curbrightness][b];
    }

    paletteloaded = 1;
    buildgl::purgeTextureCache();
}

extern "C" long getpalookup(long davis, long dashade)
{
    return min(max(dashade + (davis >> 8), 0L), numpalookups - 1);
}

// -----------------------------------------------------------------------------
// View-to-tile and mirror hooks.
// -----------------------------------------------------------------------------
static long setviewcnt = 0;
static long bakwindowx1[8], bakwindowy1[8], bakwindowx2[8], bakwindowy2[8];
extern "C" void setviewtotile(short tilenume, long xsiz, long ysiz)
{
    if (setviewcnt < 8)
    {
        bakwindowx1[setviewcnt] = windowx1; bakwindowy1[setviewcnt] = windowy1;
        bakwindowx2[setviewcnt] = windowx2; bakwindowy2[setviewcnt] = windowy2;
        ++setviewcnt;
    }
    allocatepermanenttile(tilenume, xsiz, ysiz);

    // The OpenGL drop-in does not actually render into the software tile
    // framebuffer. Shrinking the global BUILD view here makes later on-screen
    // 3D/2D rendering appear in a tiny tile-sized rectangle if a caller forgets
    // to restore it before the next GL frame. Keep the saved-view stack behavior
    // for compatibility, but leave the real on-screen view unchanged.
#if defined(BUILDGL_SET_VIEW_TO_TILE_SHRINKS_SCREEN) && BUILDGL_SET_VIEW_TO_TILE_SHRINKS_SCREEN
    setview(0, 0, ysiz - 1, xsiz - 1);
#else
    (void)xsiz;
    (void)ysiz;
#endif
}
extern "C" void setviewback()
{
    if (setviewcnt <= 0) return;
    --setviewcnt;
    setview(bakwindowx1[setviewcnt], bakwindowy1[setviewcnt], bakwindowx2[setviewcnt], bakwindowy2[setviewcnt]);
}
extern "C" void preparemirror(long dax, long day, long daz, short daang, long dahoriz, short dawall, short dasector, long* tposx, long* tposy, short* tang)
{
    (void)daz; (void)dahoriz; (void)dasector;
    if (dawall < 0 || dawall >= numwalls) return;
    walltype& w = wall[dawall]; walltype& w2 = wall[w.point2];
    long dx = w2.x - w.x, dy = w2.y - w.y;
    long j = dx * dx + dy * dy; if (j == 0) return;
    long i = (((dax - w.x) * dx + (day - w.y) * dy) << 1);
    if (tposx) *tposx = (w.x << 1) + scale(dx, i, j) - dax;
    if (tposy) *tposy = (w.y << 1) + scale(dy, i, j) - day;
    if (tang) *tang = static_cast<short>(((getangle(dx, dy) << 1) - daang) & 2047);
    inpreparemirror = 1;
}
extern "C" void completemirror() { inpreparemirror = 0; }


// -----------------------------------------------------------------------------
// Duke/RTS/CONFIG compatibility shims expected by older Visual Studio projects.
// -----------------------------------------------------------------------------
#ifndef BUILDGL_NO_CRT_ARGV_STUBS
extern "C" int _argc = 0;
extern "C" char** _argv = nullptr;
#endif
