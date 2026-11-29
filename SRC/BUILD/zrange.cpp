//
// BUILD/zrange.cpp
// Split out of the original BUILD.CPP: zrange responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" void getzrange(long x, long y, long z, short sectnum, long* ceilz, long* ceilhit, long* florz, long* florhit, long walldist, unsigned long cliptype)
{
    long outceilz = 0x80000000;
    long outceilhit = -1;
    long outflorz = 0x7fffffff;
    long outflorhit = -1;

    auto writeOut = [&]()
        {
            if (ceilz) *ceilz = outceilz;
            if (ceilhit) *ceilhit = outceilhit;
            if (florz) *florz = outflorz;
            if (florhit) *florhit = outflorhit;
        };

    if (sectnum < 0 || sectnum >= numsectors)
    {
        writeOut();
        return;
    }

    const long extra = walldist + MAXCLIPDIST + 1;
    const long xmin = x - extra, ymin = y - extra;
    const long xmax = x + extra, ymax = y + extra;

    getzsofslope(sectnum, x, y, &outceilz, &outflorz);
    outceilhit = sectnum + 16384;
    outflorhit = sectnum + 16384;

    const long dawalclipmask = static_cast<long>(cliptype & 65535UL);
    const long dasprclipmask = static_cast<long>(cliptype >> 16);

    clipsectorlist[0] = sectnum;
    long clipsectcnt = 0;
    clipsectnum = 1;

    do
    {
        const short cursect = clipsectorlist[clipsectcnt];
        if (cursect < 0 || cursect >= numsectors) { ++clipsectcnt; continue; }
        sectortype* sec = &sector[cursect];
        const long startwall = sec->wallptr;
        const long endwall = startwall + sec->wallnum;
        for (long j = startwall; j < endwall; ++j)
        {
            walltype* wal = &wall[j];
            const short k = wal->nextsector;
            if (k < 0 || k >= numsectors) continue;
            walltype* wal2 = &wall[wal->point2];
            long x1 = wal->x, x2 = wal2->x;
            if ((x1 < xmin) && (x2 < xmin)) continue;
            if ((x1 > xmax) && (x2 > xmax)) continue;
            long y1 = wal->y, y2 = wal2->y;
            if ((y1 < ymin) && (y2 < ymin)) continue;
            if ((y1 > ymax) && (y2 > ymax)) continue;

            const long dx = x2 - x1, dy = y2 - y1;
            if (dx * (y - y1) < (x - x1) * dy) continue;
            long dax = (dx > 0) ? dx * (ymin - y1) : dx * (ymax - y1);
            long day = (dy > 0) ? dy * (xmax - x1) : dy * (xmin - x1);
            if (dax >= day) continue;

            if (wal->cstat & dawalclipmask) continue;
            sec = &sector[k];
            if (editstatus == 0)
            {
                if (((sec->ceilingstat & 1) == 0) && (z <= sec->ceilingz + (3 << 8))) continue;
                if (((sec->floorstat & 1) == 0) && (z >= sec->floorz - (3 << 8))) continue;
            }

            long i;
            for (i = clipsectnum - 1; i >= 0; --i)
                if (clipsectorlist[i] == k) break;
            if (i < 0 && clipsectnum < MAXCLIPNUM)
                clipsectorlist[clipsectnum++] = k;

            if ((x1 < xmin + MAXCLIPDIST) && (x2 < xmin + MAXCLIPDIST)) continue;
            if ((x1 > xmax - MAXCLIPDIST) && (x2 > xmax - MAXCLIPDIST)) continue;
            if ((y1 < ymin + MAXCLIPDIST) && (y2 < ymin + MAXCLIPDIST)) continue;
            if ((y1 > ymax - MAXCLIPDIST) && (y2 > ymax - MAXCLIPDIST)) continue;
            if (dx > 0) dax += dx * MAXCLIPDIST; else dax -= dx * MAXCLIPDIST;
            if (dy > 0) day -= dy * MAXCLIPDIST; else day += dy * MAXCLIPDIST;
            if (dax >= day) continue;

            long daz, daz2;
            getzsofslope(k, x, y, &daz, &daz2);
            if (daz > outceilz) { outceilz = daz; outceilhit = k + 16384; }
            if (daz2 < outflorz) { outflorz = daz2; outflorhit = k + 16384; }
        }
        ++clipsectcnt;
    } while (clipsectcnt < clipsectnum);

    for (long i = 0; i < clipsectnum; ++i)
    {
        const short cursect = clipsectorlist[i];
        if (cursect < 0 || cursect >= numsectors) continue;
        for (short j = headspritesect[cursect]; j >= 0; j = nextspritesect[j])
        {
            spritetype* spr = &sprite[j];
            const short cstat = spr->cstat;
            if ((cstat & dasprclipmask) == 0) continue;
            if ((unsigned short)spr->picnum >= MAXTILES) continue;

            long x1 = spr->x, y1 = spr->y;
            long daz = 0, daz2 = 0;
            char clipyou = 0;
            switch (cstat & 48)
            {
            case 0:
            {
                long k = walldist + (spr->clipdist << 2) + 1;
                if ((klabs(x1 - x) <= k) && (klabs(y1 - y) <= k))
                {
                    daz = spr->z;
                    k = (tilesizy[spr->picnum] * spr->yrepeat) << 1;
                    if (cstat & 128) daz += k;
                    if (picanm[spr->picnum] & 0x00ff0000)
                        daz -= (static_cast<long>(static_cast<signed char>((picanm[spr->picnum] >> 16) & 255)) * spr->yrepeat) << 2;
                    daz2 = daz - (k << 1);
                    clipyou = 1;
                }
                break;
            }
            case 16:
            {
                const short tilenum = spr->picnum;
                long xoff = static_cast<long>(static_cast<signed char>((picanm[tilenum] >> 8) & 255)) + spr->xoffset;
                if (cstat & 4) xoff = -xoff;
                long k = spr->ang;
                long l = spr->xrepeat;
                long dax = sintable[k & 2047] * l;
                long day = sintable[(k + 1536) & 2047] * l;
                l = tilesizx[tilenum];
                k = (l >> 1) + xoff;
                x1 -= mulscale16(dax, k);
                const long x2 = x1 + mulscale16(dax, l);
                y1 -= mulscale16(day, k);
                const long y2 = y1 + mulscale16(day, l);
                if (clipinsideboxline(x, y, x1, y1, x2, y2, walldist + 1) != 0)
                {
                    daz = spr->z;
                    k = (tilesizy[spr->picnum] * spr->yrepeat) << 1;
                    if (cstat & 128) daz += k;
                    if (picanm[spr->picnum] & 0x00ff0000)
                        daz -= (static_cast<long>(static_cast<signed char>((picanm[spr->picnum] >> 16) & 255)) * spr->yrepeat) << 2;
                    daz2 = daz - (k << 1);
                    clipyou = 1;
                }
                break;
            }
            case 32:
            {
                daz = spr->z;
                daz2 = daz;
                if ((cstat & 64) != 0)
                    if ((z > daz) == ((cstat & 8) == 0)) continue;

                const short tilenum = spr->picnum;
                long xoff = static_cast<long>(static_cast<signed char>((picanm[tilenum] >> 8) & 255)) + spr->xoffset;
                long yoff = static_cast<long>(static_cast<signed char>((picanm[tilenum] >> 16) & 255)) + spr->yoffset;
                if (cstat & 4) xoff = -xoff;
                if (cstat & 8) yoff = -yoff;

                const long ang = spr->ang;
                const long cosang = sintable[(ang + 512) & 2047];
                const long sinang = sintable[ang & 2047];
                const long xspan = tilesizx[tilenum], xrepeat = spr->xrepeat;
                const long yspan = tilesizy[tilenum], yrepeat = spr->yrepeat;

                long dax = ((xspan >> 1) + xoff) * xrepeat;
                long day = ((yspan >> 1) + yoff) * yrepeat;
                x1 += dmulscale16(sinang, dax, cosang, day) - x;
                y1 += dmulscale16(sinang, day, -cosang, dax) - y;
                long l = xspan * xrepeat;
                long x2 = x1 - mulscale16(sinang, l);
                long y2 = y1 + mulscale16(cosang, l);
                l = yspan * yrepeat;
                long k = -mulscale16(cosang, l); long x3 = x2 + k, x4 = x1 + k;
                k = -mulscale16(sinang, l); long y3 = y2 + k, y4 = y1 + k;

                dax = mulscale14(sintable[(spr->ang - 256 + 512) & 2047], walldist + 4);
                day = mulscale14(sintable[(spr->ang - 256) & 2047], walldist + 4);
                x1 += dax; x2 -= day; x3 -= dax; x4 += day;
                y1 += day; y2 += dax; y3 -= day; y4 -= dax;

                if ((y1 ^ y2) < 0)
                {
                    if ((x1 ^ x2) < 0) clipyou ^= (x1 * y2 < x2 * y1) ^ (y1 < y2);
                    else if (x1 >= 0) clipyou ^= 1;
                }
                if ((y2 ^ y3) < 0)
                {
                    if ((x2 ^ x3) < 0) clipyou ^= (x2 * y3 < x3 * y2) ^ (y2 < y3);
                    else if (x2 >= 0) clipyou ^= 1;
                }
                if ((y3 ^ y4) < 0)
                {
                    if ((x3 ^ x4) < 0) clipyou ^= (x3 * y4 < x4 * y3) ^ (y3 < y4);
                    else if (x3 >= 0) clipyou ^= 1;
                }
                if ((y4 ^ y1) < 0)
                {
                    if ((x4 ^ x1) < 0) clipyou ^= (x4 * y1 < x1 * y4) ^ (y4 < y1);
                    else if (x4 >= 0) clipyou ^= 1;
                }
                break;
            }
            }

            if (clipyou != 0)
            {
                if ((z > daz) && (daz > outceilz)) { outceilz = daz; outceilhit = j + 49152; }
                if ((z < daz2) && (daz2 < outflorz)) { outflorz = daz2; outflorhit = j + 49152; }
            }
        }
    }

    writeOut();
}


extern "C" short nextsectorneighborz(short sectnum, long thez, short topbottom, short direction)
{
    if (sectnum < 0 || sectnum >= numsectors) return -1;
    long best = direction ? 0x7fffffff : static_cast<long>(0x80000000);
    short bests = -1;
    int start = sector[sectnum].wallptr, end = start + sector[sectnum].wallnum;
    for (int wi = start; wi < end; ++wi)
    {
        short ns = wall[wi].nextsector;
        if (ns < 0) continue;
        long z = topbottom ? sector[ns].floorz : sector[ns].ceilingz;
        if (direction ? (z > thez && z < best) : (z < thez && z > best))
        {
            best = z; bests = ns;
        }
    }
    return bests;
}

// -----------------------------------------------------------------------------
// 2D/HUD/text compatibility.
// -----------------------------------------------------------------------------
