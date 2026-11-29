//
// BUILD/collision.cpp
// Split out of the original BUILD.CPP: collision responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" int clipinsidebox(long x, long y, short wallnum, long walldist)
{
    if (wallnum < 0 || wallnum >= numwalls) return 0;
    long r = (walldist << 1);
    walltype& w1 = wall[wallnum];
    walltype& w2 = wall[w1.point2];
    long x1 = w1.x + walldist - x, y1 = w1.y + walldist - y;
    long x2 = w2.x + walldist - x, y2 = w2.y + walldist - y;
    if ((x1 < 0 && x2 < 0) || (y1 < 0 && y2 < 0) || (x1 >= r && x2 >= r) || (y1 >= r && y2 >= r)) return 0;
    x2 -= x1; y2 -= y1;
    if (x2 * (walldist - y1) >= y2 * (walldist - x1))
    {
        if (x2 > 0) x2 *= (0 - y1); else x2 *= (r - y1);
        if (y2 > 0) y2 *= (r - x1); else y2 *= (0 - x1);
        return x2 < y2;
    }
    if (x2 > 0) x2 *= (r - y1); else x2 *= (0 - y1);
    if (y2 > 0) y2 *= (0 - x1); else y2 *= (r - x1);
    return (x2 >= y2) << 1;
}

extern "C" int clipinsideboxline(long x, long y, long x1, long y1, long x2, long y2, long walldist)
{
    long r = (walldist << 1);
    x1 += walldist - x; x2 += walldist - x;
    if ((x1 < 0 && x2 < 0) || (x1 >= r && x2 >= r)) return 0;
    y1 += walldist - y; y2 += walldist - y;
    if ((y1 < 0 && y2 < 0) || (y1 >= r && y2 >= r)) return 0;
    x2 -= x1; y2 -= y1;
    if (x2 * (walldist - y1) >= y2 * (walldist - x1))
    {
        if (x2 > 0) x2 *= (0 - y1); else x2 *= (r - y1);
        if (y2 > 0) y2 *= (r - x1); else y2 *= (0 - x1);
        return x2 < y2;
    }
    if (x2 > 0) x2 *= (r - y1); else x2 *= (0 - y1);
    if (y2 > 0) y2 *= (0 - x1); else y2 *= (r - x1);
    return (x2 >= y2) << 1;
}

extern "C" int lintersect(long x1, long y1, long z1, long x2, long y2, long z2, long x3, long y3, long x4, long y4, long* intx, long* inty, long* intz)
{
    // BUILD line-segment intersection. Both segments are half-open at their
    // far endpoint, matching the original engine and avoiding double hits on
    // shared wall points.
    const long x21 = x2 - x1, y21 = y2 - y1;
    const long x34 = x3 - x4, y34 = y3 - y4;
    const long bot = x21 * y34 - y21 * x34;
    if (bot == 0) return 0;

    const long x31 = x3 - x1, y31 = y3 - y1;
    const long topt = x31 * y34 - y31 * x34;
    const long topu = x21 * y31 - y21 * x31;

    if (bot > 0)
    {
        if ((topt < 0) || (topt >= bot) || (topu < 0) || (topu >= bot)) return 0;
    }
    else
    {
        if ((topt > 0) || (topt <= bot) || (topu > 0) || (topu <= bot)) return 0;
    }

    const long t = divscale24(topt, bot);
    if (intx) *intx = x1 + mulscale24(x21, t);
    if (inty) *inty = y1 + mulscale24(y21, t);
    if (intz) *intz = z1 + mulscale24(z2 - z1, t);
    return 1;
}

extern "C" int rintersect(long x1, long y1, long z1, long vx, long vy, long vz, long x3, long y3, long x4, long y4, long* intx, long* inty, long* intz)
{
    // BUILD ray-vs-wall intersection. The ray is open behind the origin and the
    // wall segment is half-open at the far endpoint.
    const long x34 = x3 - x4, y34 = y3 - y4;
    const long bot = vx * y34 - vy * x34;
    if (bot == 0) return 0;

    const long x31 = x3 - x1, y31 = y3 - y1;
    const long topt = x31 * y34 - y31 * x34;
    const long topu = vx * y31 - vy * x31;

    if (bot > 0)
    {
        if ((topt < 0) || (topu < 0) || (topu >= bot)) return 0;
    }
    else
    {
        if ((topt > 0) || (topu > 0) || (topu <= bot)) return 0;
    }

    const long t = divscale16(topt, bot);
    if (intx) *intx = x1 + mulscale16(vx, t);
    if (inty) *inty = y1 + mulscale16(vy, t);
    if (intz) *intz = z1 + mulscale16(vz, t);
    return 1;
}

extern "C" int cansee(long x1, long y1, long z1, short sect1, long x2, long y2, long z2, short sect2)
{
    if (sect1 < 0 || sect1 >= numsectors || sect2 < 0 || sect2 >= numsectors) return 0;
    if ((x1 == x2) && (y1 == y2)) return (sect1 == sect2);

    const long x21 = x2 - x1, y21 = y2 - y1, z21 = z2 - z1;

    clipsectorlist[0] = sect1;
    long danum = 1;
    for (long dacnt = 0; dacnt < danum && dacnt < MAXCLIPNUM; ++dacnt)
    {
        const short dasectnum = clipsectorlist[dacnt];
        if (dasectnum < 0 || dasectnum >= numsectors) continue;
        const sectortype* sec = &sector[dasectnum];

        for (long cnt = sec->wallnum, wi = sec->wallptr; cnt > 0; --cnt, ++wi)
        {
            if (wi < 0 || wi >= numwalls) continue;
            walltype* wal = &wall[wi];
            if (wal->point2 < 0 || wal->point2 >= numwalls) continue;
            walltype* wal2 = &wall[wal->point2];

            const long x31 = wal->x - x1;
            const long y31 = wal->y - y1;
            const long x34 = wal->x - wal2->x;
            const long y34 = wal->y - wal2->y;

            const long bot = y21 * x34 - x21 * y34;
            if (bot <= 0) continue;

            long t = y21 * x31 - x21 * y31;
            if (static_cast<unsigned long>(t) >= static_cast<unsigned long>(bot)) continue;
            t = y31 * x34 - x31 * y34;
            if (static_cast<unsigned long>(t) >= static_cast<unsigned long>(bot)) continue;

            const short nexts = wal->nextsector;
            if ((nexts < 0) || (nexts >= numsectors) || (wal->cstat & 32)) return 0;

            t = divscale24(t, bot);
            const long x = x1 + mulscale24(x21, t);
            const long y = y1 + mulscale24(y21, t);
            const long z = z1 + mulscale24(z21, t);

            long cz, fz;
            getzsofslope(dasectnum, x, y, &cz, &fz);
            if ((z <= cz) || (z >= fz)) return 0;
            getzsofslope(nexts, x, y, &cz, &fz);
            if ((z <= cz) || (z >= fz)) return 0;

            long i;
            for (i = danum - 1; i >= 0; --i)
                if (clipsectorlist[i] == nexts) break;
            if (i < 0 && danum < MAXCLIPNUM)
                clipsectorlist[danum++] = nexts;
        }
    }

    for (long i = danum - 1; i >= 0; --i)
        if (clipsectorlist[i] == sect2) return 1;
    return 0;
}

extern "C" int hitscan(long xs, long ys, long zs, short sectnum, long vx, long vy, long vz, short* hitsect, short* hitwall, short* hitsprite, long* hitx, long* hity, long* hitz, unsigned long cliptype)
{
    short outsect = -1, outwall = -1, outsprite = -1;
    long outx = hitscangoalx, outy = hitscangoaly, outz = zs;

    auto commitHit = [&](short hs, short hw, short hsp, long hx, long hy, long hz)
        {
            outsect = hs;
            outwall = hw;
            outsprite = hsp;
            outx = hx;
            outy = hy;
            outz = hz;
        };

    if (sectnum < 0 || sectnum >= numsectors)
    {
        if (hitsect) *hitsect = outsect;
        if (hitwall) *hitwall = outwall;
        if (hitsprite) *hitsprite = outsprite;
        if (hitx) *hitx = outx;
        if (hity) *hity = outy;
        if (hitz) *hitz = outz;
        return -1;
    }

    const long dawalclipmask = static_cast<long>(cliptype & 65535UL);
    const long dasprclipmask = static_cast<long>(cliptype >> 16);

    clipsectorlist[0] = sectnum;
    short tempshortcnt = 0, tempshortnum = 1;
    do
    {
        const short dasector = clipsectorlist[tempshortcnt];
        if (dasector < 0 || dasector >= numsectors) { ++tempshortcnt; continue; }
        sectortype* sec = &sector[dasector];

        long x1 = 0x7fffffff, y1 = 0, z1 = 0;
        if (sec->ceilingstat & 2)
        {
            walltype* wal = &wall[sec->wallptr];
            walltype* wal2 = &wall[wal->point2];
            long dax = wal2->x - wal->x;
            long day = wal2->y - wal->y;
            long i = ksqrt(dax * dax + day * day);
            if (i != 0)
            {
                i = divscale15(sec->ceilingheinum, i);
                dax *= i;
                day *= i;

                const long j = (vz << 8) - dmulscale15(dax, vy, -day, vx);
                if (j != 0)
                {
                    i = ((sec->ceilingz - zs) << 8) + dmulscale15(dax, ys - wal->y, -day, xs - wal->x);
                    if (((i ^ j) >= 0) && ((klabs(i) >> 1) < klabs(j)))
                    {
                        i = divscale30(i, j);
                        x1 = xs + mulscale30(vx, i);
                        y1 = ys + mulscale30(vy, i);
                        z1 = zs + mulscale30(vz, i);
                    }
                }
            }
        }
        else if ((vz < 0) && (zs >= sec->ceilingz))
        {
            z1 = sec->ceilingz;
            long i = z1 - zs;
            if ((klabs(i) >> 1) < -vz)
            {
                i = divscale30(i, vz);
                x1 = xs + mulscale30(vx, i);
                y1 = ys + mulscale30(vy, i);
            }
        }
        if ((x1 != 0x7fffffff) && (klabs(x1 - xs) + klabs(y1 - ys) < klabs(outx - xs) + klabs(outy - ys)))
            if (inside(x1, y1, dasector) != 0)
                commitHit(dasector, -1, -1, x1, y1, z1);

        x1 = 0x7fffffff;
        if (sec->floorstat & 2)
        {
            walltype* wal = &wall[sec->wallptr];
            walltype* wal2 = &wall[wal->point2];
            long dax = wal2->x - wal->x;
            long day = wal2->y - wal->y;
            long i = ksqrt(dax * dax + day * day);
            if (i != 0)
            {
                i = divscale15(sec->floorheinum, i);
                dax *= i;
                day *= i;

                const long j = (vz << 8) - dmulscale15(dax, vy, -day, vx);
                if (j != 0)
                {
                    i = ((sec->floorz - zs) << 8) + dmulscale15(dax, ys - wal->y, -day, xs - wal->x);
                    if (((i ^ j) >= 0) && ((klabs(i) >> 1) < klabs(j)))
                    {
                        i = divscale30(i, j);
                        x1 = xs + mulscale30(vx, i);
                        y1 = ys + mulscale30(vy, i);
                        z1 = zs + mulscale30(vz, i);
                    }
                }
            }
        }
        else if ((vz > 0) && (zs <= sec->floorz))
        {
            z1 = sec->floorz;
            long i = z1 - zs;
            if ((klabs(i) >> 1) < vz)
            {
                i = divscale30(i, vz);
                x1 = xs + mulscale30(vx, i);
                y1 = ys + mulscale30(vy, i);
            }
        }
        if ((x1 != 0x7fffffff) && (klabs(x1 - xs) + klabs(y1 - ys) < klabs(outx - xs) + klabs(outy - ys)))
            if (inside(x1, y1, dasector) != 0)
                commitHit(dasector, -1, -1, x1, y1, z1);

        const short startwall = sec->wallptr;
        const short endwall = static_cast<short>(startwall + sec->wallnum);
        for (short z = startwall; z < endwall; ++z)
        {
            walltype* wal = &wall[z];
            if (wal->point2 < 0 || wal->point2 >= numwalls) continue;
            walltype* wal2 = &wall[wal->point2];
            x1 = wal->x; y1 = wal->y;
            const long x2 = wal2->x, y2 = wal2->y;

            if ((x1 - xs) * (y2 - ys) < (x2 - xs) * (y1 - ys)) continue;

            long intx, inty, intz;
            if (rintersect(xs, ys, zs, vx, vy, vz, x1, y1, x2, y2, &intx, &inty, &intz) == 0) continue;
            if (klabs(intx - xs) + klabs(inty - ys) >= klabs(outx - xs) + klabs(outy - ys)) continue;

            const short nextsector = wal->nextsector;
            if ((nextsector < 0) || (nextsector >= numsectors) || (wal->cstat & dawalclipmask))
            {
                commitHit(dasector, z, -1, intx, inty, intz);
                continue;
            }

            long daz, daz2;
            getzsofslope(nextsector, intx, inty, &daz, &daz2);
            if ((intz <= daz) || (intz >= daz2))
            {
                commitHit(dasector, z, -1, intx, inty, intz);
                continue;
            }

            short zz;
            for (zz = tempshortnum - 1; zz >= 0; --zz)
                if (clipsectorlist[zz] == nextsector) break;
            if (zz < 0 && tempshortnum < MAXCLIPNUM)
                clipsectorlist[tempshortnum++] = nextsector;
        }

        for (short z = headspritesect[dasector]; z >= 0; z = nextspritesect[z])
        {
            spritetype* spr = &sprite[z];
            const long cstat = spr->cstat;
            if ((cstat & dasprclipmask) == 0) continue;
            if ((unsigned short)spr->picnum >= MAXTILES) continue;

            x1 = spr->x; y1 = spr->y; z1 = spr->z;
            switch (cstat & 48)
            {
            case 0:
            {
                long topt = vx * (x1 - xs) + vy * (y1 - ys);
                if (topt <= 0) continue;
                const long bot = vx * vx + vy * vy;
                if (bot == 0) continue;

                long intz = zs + scale(vz, topt, bot);

                long i = (tilesizy[spr->picnum] * spr->yrepeat) << 2;
                if (cstat & 128) z1 += (i >> 1);
                if (picanm[spr->picnum] & 0x00ff0000)
                    z1 -= (static_cast<long>(static_cast<signed char>((picanm[spr->picnum] >> 16) & 255)) * spr->yrepeat) << 2;
                if ((intz > z1) || (intz < z1 - i)) continue;

                const long topu = vx * (y1 - ys) - vy * (x1 - xs);
                const long offx = scale(vx, topu, bot);
                const long offy = scale(vy, topu, bot);
                const long dist = offx * offx + offy * offy;
                i = tilesizx[spr->picnum] * spr->xrepeat;
                i *= i;
                if (dist > (i >> 7)) continue;

                const long intx = xs + scale(vx, topt, bot);
                const long inty = ys + scale(vy, topt, bot);
                if (klabs(intx - xs) + klabs(inty - ys) > klabs(outx - xs) + klabs(outy - ys)) continue;
                commitHit(dasector, -1, z, intx, inty, intz);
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

                if ((cstat & 64) != 0)
                    if ((x1 - xs) * (y2 - ys) < (x2 - xs) * (y1 - ys)) continue;

                long intx, inty, intz;
                if (rintersect(xs, ys, zs, vx, vy, vz, x1, y1, x2, y2, &intx, &inty, &intz) == 0) continue;
                if (klabs(intx - xs) + klabs(inty - ys) > klabs(outx - xs) + klabs(outy - ys)) continue;

                k = (tilesizy[spr->picnum] * spr->yrepeat) << 2;
                long daz = (cstat & 128) ? spr->z + (k >> 1) : spr->z;
                if (picanm[spr->picnum] & 0x00ff0000)
                    daz -= (static_cast<long>(static_cast<signed char>((picanm[spr->picnum] >> 16) & 255)) * spr->yrepeat) << 2;
                if ((intz < daz) && (intz > daz - k))
                    commitHit(dasector, -1, z, intx, inty, intz);
                break;
            }
            case 32:
            {
                if (vz == 0) continue;
                long intz = z1;
                if (((intz - zs) ^ vz) < 0) continue;
                if ((cstat & 64) != 0)
                    if ((zs > intz) == ((cstat & 8) == 0)) continue;

                const long intx = xs + scale(intz - zs, vx, vz);
                const long inty = ys + scale(intz - zs, vy, vz);
                if (klabs(intx - xs) + klabs(inty - ys) > klabs(outx - xs) + klabs(outy - ys)) continue;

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
                x1 += dmulscale16(sinang, dax, cosang, day) - intx;
                y1 += dmulscale16(sinang, day, -cosang, dax) - inty;
                long l = xspan * xrepeat;
                const long x2 = x1 - mulscale16(sinang, l);
                const long y2 = y1 + mulscale16(cosang, l);
                l = yspan * yrepeat;
                long k = -mulscale16(cosang, l);
                const long x3 = x2 + k;
                const long x4 = x1 + k;
                k = -mulscale16(sinang, l);
                const long y3 = y2 + k;
                const long y4 = y1 + k;

                char clipyou = 0;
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

                if (clipyou != 0)
                    commitHit(dasector, -1, z, intx, inty, intz);
                break;
            }
            }
        }

        ++tempshortcnt;
    } while (tempshortcnt < tempshortnum);

    if (hitsect) *hitsect = outsect;
    if (hitwall) *hitwall = outwall;
    if (hitsprite) *hitsprite = outsprite;
    if (hitx) *hitx = outx;
    if (hity) *hity = outy;
    if (hitz) *hitz = outz;
    return 0;
}

extern "C" void keepaway(long* x, long* y, long w);
extern "C" long raytrace(long x3, long y3, long* x4, long* y4);

extern "C" int clipmove(long* x, long* y, long* z, short* sectnum, long xvect, long yvect, long walldist, long ceildist, long flordist, unsigned long cliptype)
{
    if (!x || !y || !z || !sectnum) return 0;
    if (((xvect | yvect) == 0) || (*sectnum < 0) || (*sectnum >= numsectors)) return 0;

    long retval = 0;
    const long oxvect = xvect;
    const long oyvect = yvect;
    long goalx = (*x) + (xvect >> 14);
    long goaly = (*y) + (yvect >> 14);

    clipnum = 0;
    auto addclipline = [&](long dax1, long day1, long dax2, long day2, long daoval)
        {
            if (clipnum >= MAXCLIPNUM) return;
            clipit[clipnum].x1 = dax1;
            clipit[clipnum].y1 = day1;
            clipit[clipnum].x2 = dax2;
            clipit[clipnum].y2 = day2;
            clipobjectval[clipnum] = static_cast<short>(daoval);
            ++clipnum;
        };

    const long cx = (((*x) + goalx) >> 1);
    const long cy = (((*y) + goaly) >> 1);
    const long gx = goalx - (*x);
    const long gy = goaly - (*y);
    const long rad = ksqrt(gx * gx + gy * gy) + MAXCLIPDIST + walldist + 8;
    const long xmin = cx - rad, ymin = cy - rad;
    const long xmax = cx + rad, ymax = cy + rad;

    const long dawalclipmask = static_cast<long>(cliptype & 65535UL);
    const long dasprclipmask = static_cast<long>(cliptype >> 16);

    clipsectorlist[0] = *sectnum;
    long clipsectcnt = 0;
    clipsectnum = 1;
    do
    {
        const short dasect = clipsectorlist[clipsectcnt++];
        if (dasect < 0 || dasect >= numsectors) continue;
        sectortype* sec = &sector[dasect];
        const long startwall = sec->wallptr;
        const long endwall = startwall + sec->wallnum;

        for (long j = startwall; j < endwall; ++j)
        {
            walltype* wal = &wall[j];
            if (wal->point2 < 0 || wal->point2 >= numwalls) continue;
            walltype* wal2 = &wall[wal->point2];
            if ((wal->x < xmin) && (wal2->x < xmin)) continue;
            if ((wal->x > xmax) && (wal2->x > xmax)) continue;
            if ((wal->y < ymin) && (wal2->y < ymin)) continue;
            if ((wal->y > ymax) && (wal2->y > ymax)) continue;

            const long x1 = wal->x, y1 = wal->y, x2 = wal2->x, y2 = wal2->y;
            const long dx = x2 - x1, dy = y2 - y1;
            if (dx * ((*y) - y1) < ((*x) - x1) * dy) continue;

            long dax = (dx > 0) ? dx * (ymin - y1) : dx * (ymax - y1);
            long day = (dy > 0) ? dy * (xmax - x1) : dy * (xmin - x1);
            if (dax >= day) continue;

            bool clipyou = false;
            if ((wal->nextsector < 0) || (wal->nextsector >= numsectors) || (wal->cstat & dawalclipmask))
                clipyou = true;
            else if (editstatus == 0)
            {
                if (rintersect(*x, *y, 0, gx, gy, 0, x1, y1, x2, y2, &dax, &day, nullptr) == 0)
                    dax = *x, day = *y;

                long daz = getflorzofslope(dasect, dax, day);
                long daz2 = getflorzofslope(wal->nextsector, dax, day);
                sectortype* sec2 = &sector[wal->nextsector];
                if (daz2 < daz - (1 << 8))
                    if ((sec2->floorstat & 1) == 0)
                        if ((*z) >= daz2 - (flordist - 1)) clipyou = true;

                if (!clipyou)
                {
                    daz = getceilzofslope(dasect, dax, day);
                    daz2 = getceilzofslope(wal->nextsector, dax, day);
                    if (daz2 > daz + (1 << 8))
                        if ((sec2->ceilingstat & 1) == 0)
                            if ((*z) <= daz2 + (ceildist - 1)) clipyou = true;
                }
            }

            if (clipyou)
            {
                long bsz = walldist; if (gx < 0) bsz = -bsz;
                addclipline(x1 - bsz, y1 - bsz, x1 - bsz, y1 + bsz, j + 32768);
                addclipline(x2 - bsz, y2 - bsz, x2 - bsz, y2 + bsz, j + 32768);
                bsz = walldist; if (gy < 0) bsz = -bsz;
                addclipline(x1 + bsz, y1 - bsz, x1 - bsz, y1 - bsz, j + 32768);
                addclipline(x2 + bsz, y2 - bsz, x2 - bsz, y2 - bsz, j + 32768);

                dax = walldist; if (dy > 0) dax = -dax;
                day = walldist; if (dx < 0) day = -day;
                addclipline(x1 + dax, y1 + day, x2 + dax, y2 + day, j + 32768);
            }
            else
            {
                long i;
                for (i = clipsectnum - 1; i >= 0; --i)
                    if (wal->nextsector == clipsectorlist[i]) break;
                if (i < 0 && clipsectnum < MAXCLIPNUM)
                    clipsectorlist[clipsectnum++] = wal->nextsector;
            }
        }

        for (short j = headspritesect[dasect]; j >= 0; j = nextspritesect[j])
        {
            spritetype* spr = &sprite[j];
            const long cstat = spr->cstat;
            if ((cstat & dasprclipmask) == 0) continue;
            if ((unsigned short)spr->picnum >= MAXTILES) continue;

            long x1 = spr->x, y1 = spr->y, x2 = 0, y2 = 0;
            switch (cstat & 48)
            {
            case 0:
                if ((x1 >= xmin) && (x1 <= xmax) && (y1 >= ymin) && (y1 <= ymax))
                {
                    long k = (tilesizy[spr->picnum] * spr->yrepeat) << 2;
                    long daz = (cstat & 128) ? spr->z + (k >> 1) : spr->z;
                    if (picanm[spr->picnum] & 0x00ff0000)
                        daz -= (static_cast<long>(static_cast<signed char>((picanm[spr->picnum] >> 16) & 255)) * spr->yrepeat) << 2;
                    if (((*z) < daz + ceildist) && ((*z) > daz - k - flordist))
                    {
                        long bsz = (spr->clipdist << 2) + walldist; if (gx < 0) bsz = -bsz;
                        addclipline(x1 - bsz, y1 - bsz, x1 - bsz, y1 + bsz, j + 49152);
                        bsz = (spr->clipdist << 2) + walldist; if (gy < 0) bsz = -bsz;
                        addclipline(x1 + bsz, y1 - bsz, x1 - bsz, y1 - bsz, j + 49152);
                    }
                }
                break;

            case 16:
            {
                long k = (tilesizy[spr->picnum] * spr->yrepeat) << 2;
                long daz = (cstat & 128) ? spr->z + (k >> 1) : spr->z;
                if (picanm[spr->picnum] & 0x00ff0000)
                    daz -= (static_cast<long>(static_cast<signed char>((picanm[spr->picnum] >> 16) & 255)) * spr->yrepeat) << 2;
                long daz2 = daz - k;
                daz += ceildist; daz2 -= flordist;
                if (((*z) < daz) && ((*z) > daz2))
                {
                    const short tilenum = spr->picnum;
                    long xoff = static_cast<long>(static_cast<signed char>((picanm[tilenum] >> 8) & 255)) + spr->xoffset;
                    if (cstat & 4) xoff = -xoff;
                    k = spr->ang;
                    long l = spr->xrepeat;
                    long dax = sintable[k & 2047] * l;
                    long day = sintable[(k + 1536) & 2047] * l;
                    l = tilesizx[tilenum];
                    k = (l >> 1) + xoff;
                    x1 -= mulscale16(dax, k); x2 = x1 + mulscale16(dax, l);
                    y1 -= mulscale16(day, k); y2 = y1 + mulscale16(day, l);
                    if (clipinsideboxline(cx, cy, x1, y1, x2, y2, rad) != 0)
                    {
                        dax = mulscale14(sintable[(spr->ang + 256 + 512) & 2047], walldist);
                        day = mulscale14(sintable[(spr->ang + 256) & 2047], walldist);

                        if ((x1 - (*x)) * (y2 - (*y)) >= (x2 - (*x)) * (y1 - (*y)))
                            addclipline(x1 + dax, y1 + day, x2 + day, y2 - dax, j + 49152);
                        else
                        {
                            if ((cstat & 64) != 0) continue;
                            addclipline(x2 - dax, y2 - day, x1 - day, y1 + dax, j + 49152);
                        }

                        if ((x2 - x1) * ((*x) - x1) + (y2 - y1) * ((*y) - y1) < 0)
                            addclipline(x1 - day, y1 + dax, x1 + dax, y1 + day, j + 49152);
                        else if ((x1 - x2) * ((*x) - x2) + (y1 - y2) * ((*y) - y2) < 0)
                            addclipline(x2 + day, y2 - dax, x2 - dax, y2 - day, j + 49152);
                    }
                }
                break;
            }

            case 32:
            {
                long daz = spr->z + ceildist;
                long daz2 = spr->z - flordist;
                if (((*z) < daz) && ((*z) > daz2))
                {
                    if ((cstat & 64) != 0)
                        if (((*z) > spr->z) == ((cstat & 8) == 0)) continue;

                    const short tilenum = spr->picnum;
                    long xoff = static_cast<long>(static_cast<signed char>((picanm[tilenum] >> 8) & 255)) + spr->xoffset;
                    long yoff = static_cast<long>(static_cast<signed char>((picanm[tilenum] >> 16) & 255)) + spr->yoffset;
                    if (cstat & 4) xoff = -xoff;
                    if (cstat & 8) yoff = -yoff;

                    const long kangle = spr->ang;
                    const long cosang = sintable[(kangle + 512) & 2047];
                    const long sinang = sintable[kangle & 2047];
                    const long xspan = tilesizx[tilenum], xrepeat = spr->xrepeat;
                    const long yspan = tilesizy[tilenum], yrepeat = spr->yrepeat;

                    long dax = ((xspan >> 1) + xoff) * xrepeat;
                    long day = ((yspan >> 1) + yoff) * yrepeat;
                    long rxi0 = x1 + dmulscale16(sinang, dax, cosang, day);
                    long ryi0 = y1 + dmulscale16(sinang, day, -cosang, dax);
                    long l = xspan * xrepeat;
                    long rxi1 = rxi0 - mulscale16(sinang, l);
                    long ryi1 = ryi0 + mulscale16(cosang, l);
                    l = yspan * yrepeat;
                    long kk = -mulscale16(cosang, l);
                    long rxi2 = rxi1 + kk, rxi3 = rxi0 + kk;
                    kk = -mulscale16(sinang, l);
                    long ryi2 = ryi1 + kk, ryi3 = ryi0 + kk;

                    dax = mulscale14(sintable[(spr->ang - 256 + 512) & 2047], walldist);
                    day = mulscale14(sintable[(spr->ang - 256) & 2047], walldist);

                    if ((rxi0 - (*x)) * (ryi1 - (*y)) < (rxi1 - (*x)) * (ryi0 - (*y)))
                    {
                        if (clipinsideboxline(cx, cy, rxi1, ryi1, rxi0, ryi0, rad) != 0)
                            addclipline(rxi1 - day, ryi1 + dax, rxi0 + dax, ryi0 + day, j + 49152);
                    }
                    else if ((rxi2 - (*x)) * (ryi3 - (*y)) < (rxi3 - (*x)) * (ryi2 - (*y)))
                    {
                        if (clipinsideboxline(cx, cy, rxi3, ryi3, rxi2, ryi2, rad) != 0)
                            addclipline(rxi3 + day, ryi3 - dax, rxi2 - dax, ryi2 - day, j + 49152);
                    }

                    if ((rxi1 - (*x)) * (ryi2 - (*y)) < (rxi2 - (*x)) * (ryi1 - (*y)))
                    {
                        if (clipinsideboxline(cx, cy, rxi2, ryi2, rxi1, ryi1, rad) != 0)
                            addclipline(rxi2 - dax, ryi2 - day, rxi1 - day, ryi1 + dax, j + 49152);
                    }
                    else if ((rxi3 - (*x)) * (ryi0 - (*y)) < (rxi0 - (*x)) * (ryi3 - (*y)))
                    {
                        if (clipinsideboxline(cx, cy, rxi0, ryi0, rxi3, ryi3, rad) != 0)
                            addclipline(rxi0 + dax, ryi0 + day, rxi3 + day, ryi3 - dax, j + 49152);
                    }
                }
                break;
            }
            }
        }
    } while (clipsectcnt < clipsectnum);

    const long tracenum = min(max(clipmoveboxtracenum, 1L), 3L);
    long hitwall = 0;
    long cnt = tracenum;
    do
    {
        long intx = goalx, inty = goaly;
        hitwall = raytrace(*x, *y, &intx, &inty);
        if (hitwall >= 0)
        {
            const long lx = clipit[hitwall].x2 - clipit[hitwall].x1;
            const long ly = clipit[hitwall].y2 - clipit[hitwall].y1;
            const long len2 = lx * lx + ly * ly;
            if (len2 > 0)
            {
                const long dot = (goalx - intx) * lx + (goaly - inty) * ly;
                long i;
                if ((klabs(dot) >> 11) < len2) i = divscale20(dot, len2);
                else i = 0;
                goalx = mulscale20(lx, i) + intx;
                goaly = mulscale20(ly, i) + inty;
            }

            const long hitproj = dmulscale6(lx, oxvect, ly, oyvect);
            for (long i = cnt + 1; i <= tracenum; ++i)
            {
                const long j = hitwalls[i];
                const long oldproj = dmulscale6(clipit[j].x2 - clipit[j].x1, oxvect, clipit[j].y2 - clipit[j].y1, oyvect);
                if ((hitproj ^ oldproj) < 0)
                {
                    updatesector(*x, *y, sectnum);
                    return static_cast<int>(retval);
                }
            }

            keepaway(&goalx, &goaly, hitwall);
            xvect = ((goalx - intx) << 14);
            yvect = ((goaly - inty) << 14);

            if (cnt == tracenum) retval = clipobjectval[hitwall];
            hitwalls[cnt] = static_cast<short>(hitwall);
        }
        --cnt;
        *x = intx;
        *y = inty;
    } while (((xvect | yvect) != 0) && (hitwall >= 0) && (cnt > 0));

    for (long j = 0; j < clipsectnum; ++j)
        if (inside(*x, *y, clipsectorlist[j]) == 1)
        {
            *sectnum = clipsectorlist[j];
            return static_cast<int>(retval);
        }

    *sectnum = -1;
    long bestdist = 0x7fffffff;
    for (long j = numsectors - 1; j >= 0; --j)
        if (inside(*x, *y, static_cast<short>(j)) == 1)
        {
            long dist;
            if (sector[j].ceilingstat & 2) dist = getceilzofslope(static_cast<short>(j), *x, *y) - (*z);
            else dist = sector[j].ceilingz - (*z);

            if (dist > 0)
            {
                if (dist < bestdist) { *sectnum = static_cast<short>(j); bestdist = dist; }
            }
            else
            {
                if (sector[j].floorstat & 2) dist = (*z) - getflorzofslope(static_cast<short>(j), *x, *y);
                else dist = (*z) - sector[j].floorz;

                if (dist <= 0)
                {
                    *sectnum = static_cast<short>(j);
                    return static_cast<int>(retval);
                }
                if (dist < bestdist) { *sectnum = static_cast<short>(j); bestdist = dist; }
            }
        }

    return static_cast<int>(retval);
}

extern "C" void keepaway(long* x, long* y, long w)
{
    if (!x || !y || w < 0 || w >= clipnum) return;
    const long x1 = clipit[w].x1;
    const long y1 = clipit[w].y1;
    const long dx = clipit[w].x2 - x1;
    const long dy = clipit[w].y2 - y1;
    const long ox = ksgn(-dy);
    const long oy = ksgn(dx);
    char first = static_cast<char>(klabs(dx) <= klabs(dy));
    while (1)
    {
        if (dx * (*y - y1) > (*x - x1) * dy) return;
        if (first == 0) *x += ox; else *y += oy;
        first ^= 1;
    }
}

extern "C" long raytrace(long x3, long y3, long* x4, long* y4)
{
    if (!x4 || !y4) return -1;
    long hitwall = -1;
    for (long z = clipnum - 1; z >= 0; --z)
    {
        const long x1 = clipit[z].x1;
        const long y1 = clipit[z].y1;
        const long x2 = clipit[z].x2;
        const long y2 = clipit[z].y2;
        const long x21 = x2 - x1;
        const long y21 = y2 - y1;

        long topu = x21 * (y3 - y1) - (x3 - x1) * y21;
        if (topu <= 0) continue;
        if (x21 * (*y4 - y1) > (*x4 - x1) * y21) continue;
        const long x43 = *x4 - x3;
        const long y43 = *y4 - y3;
        if (x43 * (y1 - y3) > (x1 - x3) * y43) continue;
        if (x43 * (y2 - y3) <= (x2 - x3) * y43) continue;
        const long bot = x43 * y21 - x21 * y43;
        if (bot == 0) continue;

        long nintx = x3, ninty = y3;
        long cnt = 256;
        do
        {
            --cnt;
            if (cnt < 0)
            {
                *x4 = x3;
                *y4 = y3;
                return z;
            }
            nintx = x3 + scale(x43, topu, bot);
            ninty = y3 + scale(y43, topu, bot);
            --topu;
        } while (x21 * (ninty - y1) <= (nintx - x1) * y21);

        if (klabs(x3 - nintx) + klabs(y3 - ninty) < klabs(x3 - *x4) + klabs(y3 - *y4))
        {
            *x4 = nintx;
            *y4 = ninty;
            hitwall = z;
        }
    }
    return hitwall;
}

extern "C" int pushmove(long* x, long* y, long* z, short* sectnum, long walldist, long ceildist, long flordist, unsigned long cliptype)
{
    if (!x || !y || !z || !sectnum || (*sectnum < 0) || (*sectnum >= numsectors)) return -1;

    const long dawalclipmask = static_cast<long>(cliptype & 65535UL);
    const long dasprclipmask = static_cast<long>(cliptype >> 16);
    (void)dasprclipmask; // Face-sprite push was commented out in the original BUILD code.

    long k = 32;
    long dir = 1;
    long bad;
    do
    {
        bad = 0;
        clipsectorlist[0] = *sectnum;
        long clipsectcnt = 0;
        clipsectnum = 1;
        do
        {
            const short cursect = clipsectorlist[clipsectcnt];
            if (cursect < 0 || cursect >= numsectors) { ++clipsectcnt; continue; }
            sectortype* sec = &sector[cursect];

            long startwall, endwall;
            if (dir > 0)
            {
                startwall = sec->wallptr;
                endwall = startwall + sec->wallnum;
            }
            else
            {
                startwall = sec->wallptr + sec->wallnum - 1;
                endwall = sec->wallptr - 1;
            }

            for (long i = startwall; i != endwall; i += dir)
            {
                walltype* wal = &wall[i];
                if (clipinsidebox(*x, *y, static_cast<short>(i), walldist - 4) != 1) continue;

                long j = 0;
                if (wal->nextsector < 0 || wal->nextsector >= numsectors) j = 1;
                if (wal->cstat & dawalclipmask) j = 1;
                if (j == 0)
                {
                    sectortype* sec2 = &sector[wal->nextsector];

                    long dax = wall[wal->point2].x - wal->x;
                    long day = wall[wal->point2].y - wal->y;
                    long daz = dax * ((*x) - wal->x) + day * ((*y) - wal->y);
                    long t;
                    if (daz <= 0) t = 0;
                    else
                    {
                        long daz2 = dax * dax + day * day;
                        if (daz >= daz2) t = (1 << 30); else t = divscale30(daz, daz2);
                    }
                    dax = wal->x + mulscale30(dax, t);
                    day = wal->y + mulscale30(day, t);

                    daz = getflorzofslope(cursect, dax, day);
                    long daz2 = getflorzofslope(wal->nextsector, dax, day);
                    if ((daz2 < daz - (1 << 8)) && ((sec2->floorstat & 1) == 0))
                        if (*z >= daz2 - (flordist - 1)) j = 1;

                    daz = getceilzofslope(cursect, dax, day);
                    daz2 = getceilzofslope(wal->nextsector, dax, day);
                    if ((daz2 > daz + (1 << 8)) && ((sec2->ceilingstat & 1) == 0))
                        if (*z <= daz2 + (ceildist - 1)) j = 1;
                }

                if (j != 0)
                {
                    j = getangle(wall[wal->point2].x - wal->x, wall[wal->point2].y - wal->y);
                    const long dx = sintable[(j + 1024) & 2047] >> 11;
                    const long dy = sintable[(j + 512) & 2047] >> 11;
                    char bad2 = 16;
                    do
                    {
                        *x += dx;
                        *y += dy;
                        --bad2;
                        if (bad2 == 0) break;
                    } while (clipinsidebox(*x, *y, static_cast<short>(i), walldist - 4) != 0);
                    bad = -1;
                    --k;
                    if (k <= 0) return static_cast<int>(bad);
                    updatesector(*x, *y, sectnum);
                }
                else
                {
                    for (j = clipsectnum - 1; j >= 0; --j)
                        if (wal->nextsector == clipsectorlist[j]) break;
                    if (j < 0 && clipsectnum < MAXCLIPNUM)
                        clipsectorlist[clipsectnum++] = wal->nextsector;
                }
            }
            ++clipsectcnt;
        } while (clipsectcnt < clipsectnum);
        dir = -dir;
    } while (bad != 0);

    return static_cast<int>(bad);
}

extern "C" int neartag(long xs, long ys, long zs, short sectnum, short ange, short* neartagsector, short* neartagwall, short* neartagsprite, long* neartaghitdist, long neartagrange, char tagsearch)
{
    if (neartagsector) *neartagsector = -1;
    if (neartagwall) *neartagwall = -1;
    if (neartagsprite) *neartagsprite = -1;
    if (neartaghitdist) *neartaghitdist = 0;
    if (sectnum < 0) return 0;

    // Keep the compatibility shim simple: use the now-correct hitscan path for
    // near-tag selection. The collision-critical behavior is in hitscan/clipmove.
    const long vx = mulscale14(sintable[(ange + 512) & 2047], neartagrange);
    const long vy = mulscale14(sintable[ange & 2047], neartagrange);
    short hs, hw, hsp;
    long hx, hy, hz;
    hitscan(xs, ys, zs, sectnum, vx, vy, 0, &hs, &hw, &hsp, &hx, &hy, &hz, 0xffffffffUL);
    if (hs >= 0)
    {
        if (neartagsector) *neartagsector = hs;
        if (neartagwall) *neartagwall = hw;
        if (neartagsprite) *neartagsprite = hsp;
        if (neartaghitdist) *neartaghitdist = klabs(hx - xs) + klabs(hy - ys);
    }
    (void)tagsearch;
    return 0;
}
