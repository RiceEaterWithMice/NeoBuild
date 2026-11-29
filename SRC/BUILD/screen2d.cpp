//
// BUILD/screen2d.cpp
// Split out of the original BUILD.CPP: screen2d responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" void draw2dscreen(long posxe, long posye, short ange, long zoome, short gride)
{
    (void)gride;

    const long cx = buildgl::g.w >> 1;
    const long cy = buildgl::g.h >> 1;

    bool useShow2DWallMask = false;
    if (editstatus == 0 && automapping == 0)
    {
        const int nbytes = (numwalls + 7) >> 3;
        for (int i = 0; i < nbytes; ++i)
        {
            if (show2dwall[i] != 0)
            {
                useShow2DWallMask = true;
                break;
            }
        }
    }

    for (int i = 0; i < numwalls; ++i)
    {
        walltype& w = wall[i];
        if (w.point2 < 0 || w.point2 >= numwalls)
            continue;

        // Avoid drawing both halves of a two-sided portal line. This keeps the
        // map from looking like duplicate phantom walls while preserving editor
        // visibility when show2dwall[] has not been populated yet.
        if (w.nextwall >= 0 && w.nextwall < numwalls && i > w.nextwall)
            continue;

        if (useShow2DWallMask && (show2dwall[i >> 3] & pow2char[i & 7]) == 0)
            continue;

        walltype& w2 = wall[w.point2];

        const long dx1 = mulscale14(w.x - posxe, zoome);
        const long dy1 = mulscale14(w.y - posye, zoome);
        const long dx2 = mulscale14(w2.x - posxe, zoome);
        const long dy2 = mulscale14(w2.y - posye, zoome);

        // The old BUILD automap math is effectively in a 320x200 virtual
        // screen space. The GL line renderer uses real client pixels, so scale
        // only these map deltas. This keeps the 3D viewport/projection untouched.
        long x1 = cx + buildgl::scaleAutomapDeltaX(dx1);
        long y1 = cy + buildgl::scaleAutomapDeltaY(dy1);
        long x2 = cx + buildgl::scaleAutomapDeltaX(dx2);
        long y2 = cy + buildgl::scaleAutomapDeltaY(dy2);

        drawline16(x1, y1, x2, y2, w.nextsector >= 0 ? 4 : 7);
    }

    long ax = cx + buildgl::scaleAutomapDeltaX(sintable[(ange + 512) & 2047] >> 7);
    long ay = cy + buildgl::scaleAutomapDeltaY(sintable[ange & 2047] >> 7);
    drawline16(cx, cy, ax, ay, 15);
}


extern "C" void drawmapview(long dax, long day, long zoome, short ang)
{
    draw2dscreen(dax, day, ang, zoome, 0);
}

extern "C" void qsetmode640350() { qsetmode = 350; }
extern "C" void qsetmode640480() { qsetmode = 480; }

// -----------------------------------------------------------------------------
// Tile/palette utility functions.
// -----------------------------------------------------------------------------
extern "C" void copytilepiece(long tilenume1, long sx1, long sy1, long xsiz, long ysiz, long tilenume2, long sx2, long sy2)
{
    if ((unsigned long)tilenume1 >= MAXTILES || (unsigned long)tilenume2 >= MAXTILES) return;
    if (!waloff[tilenume1]) loadtile(static_cast<short>(tilenume1));
    if (!waloff[tilenume2]) loadtile(static_cast<short>(tilenume2));
    if (!waloff[tilenume1] || !waloff[tilenume2]) return;
    unsigned char* src = reinterpret_cast<unsigned char*>(waloff[tilenume1]);
    unsigned char* dst = reinterpret_cast<unsigned char*>(waloff[tilenume2]);
    long xs1 = tilesizx[tilenume1], ys1 = tilesizy[tilenume1];
    long xs2 = tilesizx[tilenume2], ys2 = tilesizy[tilenume2];
    for (long x = 0; x < xsiz; ++x)
        for (long y = 0; y < ysiz; ++y)
        {
            long ax = (sx1 + x) % xs1, ay = (sy1 + y) % ys1;
            long bx = sx2 + x, by = sy2 + y;
            if (bx >= 0 && by >= 0 && bx < xs2 && by < ys2)
            {
                unsigned char v = src[ax * ys1 + ay];
                if (v != 255) dst[bx * ys2 + by] = v;
            }
        }
    buildgl::markTileDirty(static_cast<short>(tilenume2));
}

extern "C" void squarerotatetile(short tilenume)
{
    if ((unsigned short)tilenume >= MAXTILES || !waloff[tilenume]) return;
    long xs = tilesizx[tilenume], ys = tilesizy[tilenume];
    if (xs != ys || xs <= 0) return;
    unsigned char* p = reinterpret_cast<unsigned char*>(waloff[tilenume]);
    std::vector<unsigned char> tmp(static_cast<size_t>(xs * ys));
    for (long x = 0; x < xs; ++x)
        for (long y = 0; y < ys; ++y)
            tmp[(xs - 1 - y) * ys + x] = p[x * ys + y];
    std::memcpy(p, tmp.data(), tmp.size());
    buildgl::markTileDirty(tilenume);
}

extern "C" int getclosestcol(long r, long g, long b)
{
    const unsigned char* srcpal = basepalettevalid ? basepalette : palette;

    int best = 0;
    long bestd = 0x7fffffff;

    for (int i = 0; i < 256; ++i)
    {
        long dr = static_cast<long>(srcpal[i * 3 + 0]) - r;
        long dg = static_cast<long>(srcpal[i * 3 + 1]) - g;
        long db = static_cast<long>(srcpal[i * 3 + 2]) - b;
        long d = dr * dr + dg * dg + db * db;

        if (d < bestd)
        {
            bestd = d;
            best = i;
        }
    }

    return best;
}

extern "C" void initfastcolorlookup(long, long, long) {}
