//
// BUILD/sector.cpp
// Split out of the original BUILD.CPP: sector responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" int inside(long x, long y, short sectnum)
{
    if (sectnum < 0 || sectnum >= numsectors) return -1;
    unsigned long cnt = 0;
    walltype* wal = &wall[sector[sectnum].wallptr];
    int i = sector[sectnum].wallnum;
    while (i-- > 0)
    {
        long y1 = wal->y - y;
        long y2 = wall[wal->point2].y - y;
        if ((y1 ^ y2) < 0)
        {
            long x1 = wal->x - x;
            long x2 = wall[wal->point2].x - x;
            if ((x1 ^ x2) >= 0) cnt ^= x1;
            else cnt ^= (x1 * y2 - x2 * y1) ^ y2;
        }
        ++wal;
    }
    return static_cast<int>(cnt >> 31);
}

extern "C" void updatesector(long x, long y, short* sectnum)
{
    if (!sectnum) return;
    if (*sectnum >= 0 && *sectnum < numsectors && inside(x, y, *sectnum) == 1) return;
    if (*sectnum >= 0 && *sectnum < numsectors)
    {
        int start = sector[*sectnum].wallptr, end = start + sector[*sectnum].wallnum;
        for (int i = start; i < end; ++i)
        {
            short ns = wall[i].nextsector;
            if (ns >= 0 && ns < numsectors && inside(x, y, ns) == 1) { *sectnum = ns; return; }
        }
    }
    for (short i = 0; i < numsectors; ++i)
        if (inside(x, y, i) == 1) { *sectnum = i; return; }
    *sectnum = -1;
}

extern "C" long getceilzofslope(short sectnum, long dax, long day) { return buildgl::slopeZ(sectnum, dax, day, true); }
extern "C" long getflorzofslope(short sectnum, long dax, long day) { return buildgl::slopeZ(sectnum, dax, day, false); }
extern "C" void getzsofslope(short sectnum, long dax, long day, long* ceilz, long* florz)
{
    if (ceilz) *ceilz = getceilzofslope(sectnum, dax, day);
    if (florz) *florz = getflorzofslope(sectnum, dax, day);
}

extern "C" int getangle(long xvect, long yvect)
{
    if ((xvect | yvect) == 0) return 0;
    double a = std::atan2(static_cast<double>(yvect), static_cast<double>(xvect));
    int v = static_cast<int>(std::lround(a * 2048.0 / (2.0 * buildgl::PI))) & 2047;
    return v;
}

extern "C" int animateoffs(short tilenum, short fakevar)
{
    (void)fakevar;
    if ((unsigned short)tilenum >= MAXTILES) return 0;
    long anim = picanm[tilenum];
    int count = anim & 63;
    if (count <= 0) return 0;
    long i = totalclock >> ((anim >> 24) & 15);
    switch (anim & 192)
    {
    case 64:
    {
        long k = i % (count << 1);
        return static_cast<int>(k < count ? k : ((count << 1) - k));
    }
    case 128: return static_cast<int>(i % (count + 1));
    case 192: return -static_cast<int>(i % (count + 1));
    default: return 0;
    }
}

extern "C" void rotatepoint(long xpivot, long ypivot, long x, long y, short daang, long* x2, long* y2)
{
    long dacos = sintable[(daang + 512) & 2047];
    long dasin = sintable[daang & 2047];
    x -= xpivot; y -= ypivot;
    if (x2) *x2 = dmulscale14(x, dacos, -y, dasin) + xpivot;
    if (y2) *y2 = dmulscale14(y, dacos, x, dasin) + ypivot;
}

extern "C" short lastwall(short point)
{
    if (point > 0 && wall[point - 1].point2 == point) return point - 1;
    short i = point;
    for (int cnt = MAXWALLS; cnt > 0; --cnt)
    {
        short j = wall[i].point2;
        if (j == point) return i;
        i = j;
    }
    return point;
}

extern "C" void dragpoint(short pointhighlight_, long dax, long day)
{
    if (pointhighlight_ < 0 || pointhighlight_ >= numwalls) return;
    wall[pointhighlight_].x = dax;
    wall[pointhighlight_].y = day;
    short p = pointhighlight_;
    for (int cnt = MAXWALLS; cnt > 0; --cnt)
    {
        if (wall[p].nextwall < 0) break;
        p = wall[wall[p].nextwall].point2;
        if (p == pointhighlight_) break;
        wall[p].x = dax; wall[p].y = day;
    }
}

extern "C" short sectorofwall(short theline)
{
    if (theline < 0 || theline >= numwalls) return -1;
    if (wall[theline].nextwall >= 0) return wall[wall[theline].nextwall].nextsector;
    for (short s = 0; s < numsectors; ++s)
        if (theline >= sector[s].wallptr && theline < sector[s].wallptr + sector[s].wallnum) return s;
    return -1;
}

extern "C" void alignceilslope(short dasect, long x, long y, long z)
{
    if (dasect < 0 || dasect >= numsectors) return;
    walltype& wal = wall[sector[dasect].wallptr];
    long dax = wall[wal.point2].x - wal.x;
    long day = wall[wal.point2].y - wal.y;
    long i = (y - wal.y) * dax - (x - wal.x) * day;
    if (i == 0) return;
    sector[dasect].ceilingheinum = static_cast<short>(scale((z - sector[dasect].ceilingz) << 8, ksqrt(dax * dax + day * day), i));
    if (sector[dasect].ceilingheinum == 0) sector[dasect].ceilingstat &= ~2; else sector[dasect].ceilingstat |= 2;
}
extern "C" void alignflorslope(short dasect, long x, long y, long z)
{
    if (dasect < 0 || dasect >= numsectors) return;
    walltype& wal = wall[sector[dasect].wallptr];
    long dax = wall[wal.point2].x - wal.x;
    long day = wall[wal.point2].y - wal.y;
    long i = (y - wal.y) * dax - (x - wal.x) * day;
    if (i == 0) return;
    sector[dasect].floorheinum = static_cast<short>(scale((z - sector[dasect].floorz) << 8, ksqrt(dax * dax + day * day), i));
    if (sector[dasect].floorheinum == 0) sector[dasect].floorstat &= ~2; else sector[dasect].floorstat |= 2;
}
