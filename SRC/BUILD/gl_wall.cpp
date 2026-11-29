//
// BUILD/gl_wall.cpp
// Split out of the original BUILD.CPP: gl_wall responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
    static void texWall(short tilenum, float uPix, float vPix)
    {
        const float tw = static_cast<float>(max(1L, tilesizx[tilenum]));
        const float th = static_cast<float>(max(1L, tilesizy[tilenum]));
        glTexCoord2f(uPix / tw, vPix / th);
    }

    static void drawWallSpan(const walltype& w, long x1, long y1, long x2, long y2,
        long zTop1, long zTop2, long zBot1, long zBot2,
        short pic, unsigned char palnum, long shade, bool transparent,
        long refTop1, long refTop2, long refBot1, long refBot2)
    {
        if (zBot1 <= zTop1 && zBot2 <= zTop2) return;

        // For masked walls, an invalid overpicnum means "nothing to draw". Do
        // not silently draw tile 0, because that makes failed masks look like
        // random opaque quads.
        if ((unsigned short)pic >= MAXTILES)
        {
            if (transparent) return;
            pic = 0;
        }

        if (picanm[pic] & 192)
            pic = static_cast<short>(pic + animateoffs(pic, static_cast<short>(&w - wall + 16384)));

        if ((unsigned short)pic >= MAXTILES)
        {
            if (transparent) return;
            pic = 0;
        }

        if (!bindTilePal(pic, palnum, !transparent)) return;

        // cstat 16 is a true masked/cutout wall: palette index 255 is
        // transparent. cstat 32 by itself is a one-way wall that uses
        // overpicnum too, but it is solid: index 255 should draw black.
        const bool maskedPass = transparent && ((w.cstat & 16) != 0);

        // BUILD forcefields are usually masked portal overlays: cstat 16 for
        // masked pixels plus cstat 32 for one-way/portal behavior, often without
        // cstat 128. Treat that case as translucent for GL state purposes so it
        // does not write depth over the floor/walls behind the portal.
        const bool forcefieldLikePortal = maskedPass && ((w.cstat & 32) != 0);
        const bool translucent = maskedPass && (((w.cstat & 128) != 0) || forcefieldLikePortal);

        if (maskedPass)
        {
            glEnable(GL_ALPHA_TEST);
            glAlphaFunc(GL_GREATER, 0.05f);
        }
        else
        {
            // Palette index 255 is only transparent for masked walls/sprites.
            // On normal walls/floors it should render as black, so do not leave
            // alpha testing enabled from a previous masked draw.
            glDisable(GL_ALPHA_TEST);
        }

        if (translucent)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            glColorShade(shade, (w.cstat & 512) ? 0.33f : 0.66f);
        }
        else
        {
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
            glColorShade(shade, 1.0f);
        }

        const float xrep = static_cast<float>(std::max<int>(1, w.xrepeat));
        const float yrep = static_cast<float>(std::max<int>(1, w.yrepeat));

        // BUILD's wall U coordinate is driven by xrepeat<<3 across the wall.
        // xpanning is already in U texels for walls, but ypanning is a 0..255
        // fraction of the tile's power-of-two height, like floor/ceiling pan.
        const float xPan = static_cast<float>(w.xpanning);
        const float yPan = panningToTexels(pic, static_cast<unsigned char>(w.ypanning), true);
        float u0 = xPan;
        float u1 = u0 + xrep * 8.0f;
        if (w.cstat & 8) std::swap(u0, u1);

        const float vScale = yrep / 2048.0f;
        float vTop1 = 0.0f, vTop2 = 0.0f, vBot1 = 0.0f, vBot2 = 0.0f;

        if (w.cstat & 4)
        {
            // Bottom-aligned walls stay pinned to the full wall bottom. This is
            // especially important for masked portal walls: only the visible
            // portal opening should be clipped, not stretched.
            vTop1 = yPan - static_cast<float>(refBot1 - zTop1) * vScale;
            vTop2 = yPan - static_cast<float>(refBot2 - zTop2) * vScale;
            vBot1 = yPan - static_cast<float>(refBot1 - zBot1) * vScale;
            vBot2 = yPan - static_cast<float>(refBot2 - zBot2) * vScale;
        }
        else
        {
            vTop1 = yPan + static_cast<float>(zTop1 - refTop1) * vScale;
            vTop2 = yPan + static_cast<float>(zTop2 - refTop2) * vScale;
            vBot1 = yPan + static_cast<float>(zBot1 - refTop1) * vScale;
            vBot2 = yPan + static_cast<float>(zBot2 - refTop2) * vScale;
        }

        if (w.cstat & 256)
        {
            std::swap(vTop1, vBot1);
            std::swap(vTop2, vBot2);
        }

        glBegin(GL_QUADS);
        texWall(pic, u0, vTop1); vertexBuild(x1, y1, zTop1);
        texWall(pic, u1, vTop2); vertexBuild(x2, y2, zTop2);
        texWall(pic, u1, vBot2); vertexBuild(x2, y2, zBot2);
        texWall(pic, u0, vBot1); vertexBuild(x1, y1, zBot1);
        glEnd();

        if (translucent)
        {
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }

    static bool haveScannedSectors()
    {
        const int nbytes = (numsectors + 7) >> 3;
        for (int i = 0; i < nbytes; ++i)
            if (gotsector[i] != 0)
                return true;
        return false;
    }

    static bool sectorScanned(short sectnum)
    {
        if (sectnum < 0 || sectnum >= numsectors)
            return false;

        // Direct helper entry points such as ceilscan()/florscan() can be called
        // outside drawrooms(). In that case there is no scan mask yet, so keep
        // the older permissive behavior instead of drawing nothing.
        if (!haveScannedSectors())
            return true;

        return (gotsector[sectnum >> 3] & pow2char[sectnum & 7]) != 0;
    }

    static std::int64_t wallSideCross(int wallnum, long x, long y)
    {
        if (wallnum < 0 || wallnum >= numwalls)
            return 0;

        const walltype& w = wall[wallnum];
        if (w.point2 < 0 || w.point2 >= numwalls)
            return 0;

        const walltype& w2 = wall[w.point2];
        const std::int64_t dx = static_cast<std::int64_t>(w2.x) - static_cast<std::int64_t>(w.x);
        const std::int64_t dy = static_cast<std::int64_t>(w2.y) - static_cast<std::int64_t>(w.y);
        return dx * static_cast<std::int64_t>(y - w.y) -
            dy * static_cast<std::int64_t>(x - w.x);
    }

    static bool cameraOnWallSectorSide(int wallnum, short wallsect)
    {
        if (wallnum < 0 || wallnum >= numwalls)
            return false;

        const walltype& w = wall[wallnum];

        // Prefer sector membership when available. It removes the ambiguity at
        // exact vertices/edges and picks the correct texture side for normal
        // two-sided masked walls.
        if (wallsect >= 0 && wallsect < numsectors)
        {
            if (globalcursectnum == wallsect) return true;
            if (inside(globalposx, globalposy, wallsect) == 1) return true;
        }

        if (w.nextsector >= 0 && w.nextsector < numsectors)
        {
            if (globalcursectnum == w.nextsector) return false;
            if (inside(globalposx, globalposy, w.nextsector) == 1) return false;
        }

        // Fall back to a full 64-bit side test. dmulscale32() throws away too
        // much precision for short/near walls and randomly flips one-way masks.
        return wallSideCross(wallnum, globalposx, globalposy) >= 0;
    }

    static bool wallFacesCamera(int wallnum)
    {
        return wallSideCross(wallnum, globalposx, globalposy) >= 0;
    }

    static bool hasParallaxCeiling(short sectnum)
    {
        return sectnum >= 0 && sectnum < numsectors && (sector[sectnum].ceilingstat & 1) != 0;
    }

    static bool hasParallaxFloor(short sectnum)
    {
        return sectnum >= 0 && sectnum < numsectors && (sector[sectnum].floorstat & 1) != 0;
    }

    static short ownerSectorOfWall(int wallnum)
    {
        if (wallnum < 0 || wallnum >= numwalls) return -1;
        for (short si = 0; si < numsectors; ++si)
        {
            const int start = sector[si].wallptr;
            const int end = start + sector[si].wallnum;
            if (wallnum >= start && wallnum < end)
                return si;
        }
        return -1;
    }

    static bool validMaskedPic(short pic)
    {
        return tileHasArt(pic);
    }

#ifndef BUILDGL_CULL_ONE_WAY_MASKED_BACKFACES
#define BUILDGL_CULL_ONE_WAY_MASKED_BACKFACES 0
#endif

    static void renderSingleMaskedWall(int drawWi, short drawSect)
    {
        if (drawWi < 0 || drawWi >= numwalls) return;
        if (drawSect < 0 || drawSect >= numsectors) drawSect = ownerSectorOfWall(drawWi);
        if (drawSect < 0 || drawSect >= numsectors) return;
        if (!sectorScanned(drawSect)) return;

        walltype& mw = wall[drawWi];
        if ((mw.cstat & 48) == 0) return;
        if (mw.point2 < 0 || mw.point2 >= numwalls) return;
        if (mw.nextsector < 0 || mw.nextsector >= numsectors) return;

        // Bit 32 by itself is a one-way overpicnum wall. Keep backface culling
        // configurable; default to drawing it because missing one-way/masked
        // walls are more damaging in this GL shim than an occasional visible
        // backside.
#if BUILDGL_CULL_ONE_WAY_MASKED_BACKFACES
        if ((mw.cstat & 32) && !cameraOnWallSectorSide(drawWi, drawSect))
            return;
#endif

        walltype& mw2 = wall[mw.point2];
        const short nextSect = mw.nextsector;

        const long c1 = slopeZ(drawSect, mw.x, mw.y, true);
        const long c2 = slopeZ(drawSect, mw2.x, mw2.y, true);
        const long f1 = slopeZ(drawSect, mw.x, mw.y, false);
        const long f2 = slopeZ(drawSect, mw2.x, mw2.y, false);
        const long nc1 = slopeZ(nextSect, mw.x, mw.y, true);
        const long nc2 = slopeZ(nextSect, mw2.x, mw2.y, true);
        const long nf1 = slopeZ(nextSect, mw.x, mw.y, false);
        const long nf2 = slopeZ(nextSect, mw2.x, mw2.y, false);

        const long top1 = max(c1, nc1);
        const long top2 = max(c2, nc2);
        const long bot1 = min(f1, nf1);
        const long bot2 = min(f2, nf2);
        if (bot1 <= top1 && bot2 <= top2) return;

        const walltype* maskTexWall = &mw;
        short maskPic = mw.overpicnum;
        unsigned char maskPal = static_cast<unsigned char>(mw.pal);

        short pairedCstat = mw.cstat;

        if (mw.nextwall >= 0 && mw.nextwall < numwalls)
        {
            const walltype& other = wall[mw.nextwall];
            pairedCstat |= other.cstat;

            if ((other.cstat & 48) && validMaskedPic(other.overpicnum) &&
                (!validMaskedPic(maskPic) || (maskPic == 0 && other.overpicnum != 0)))
            {
                maskTexWall = &other;
                maskPic = other.overpicnum;
                maskPal = static_cast<unsigned char>(other.pal);
            }
        }

        if (!validMaskedPic(maskPic))
            return;

        walltype maskDrawWall = *maskTexWall;
        maskDrawWall.cstat = static_cast<short>(maskDrawWall.cstat | (pairedCstat & (16 | 32 | 128 | 512)));

        applySectorFog(drawSect);
        const long maskShade = static_cast<long>(sector[drawSect].floorshade) + static_cast<long>(maskTexWall->shade);

        drawWallSpan(maskDrawWall, mw.x, mw.y, mw2.x, mw2.y,
            top1, top2, bot1, bot2,
            maskPic, maskPal, maskShade, true,
            c1, c2, f1, f2);
    }

    static void renderMaskedWalls()
    {
        std::vector<unsigned char> done(static_cast<size_t>(max<long>(numwalls, 0L)), 0);

        auto considerWall = [&](int wi)
            {
                if (wi < 0 || wi >= numwalls) return;
                if (!done.empty() && done[static_cast<size_t>(wi)]) return;

                walltype& w = wall[wi];
                if ((w.cstat & 48) == 0) return;
                if (w.nextsector < 0 || w.nextsector >= numsectors) return;

                short sect = ownerSectorOfWall(wi);
                if (sect < 0 || sect >= numsectors || !sectorScanned(sect)) return;

                int drawWi = wi;
                short drawSect = sect;

                const bool pairedMasked = (w.nextwall >= 0 && w.nextwall < numwalls &&
                    (wall[w.nextwall].cstat & 48) != 0);

                if (pairedMasked)
                {
                    if (!done.empty())
                    {
                        done[static_cast<size_t>(wi)] = 1;
                        done[static_cast<size_t>(w.nextwall)] = 1;
                    }

                    const short otherSect = ownerSectorOfWall(w.nextwall);
                    const bool thisSide = cameraOnWallSectorSide(wi, sect);
                    const bool otherSide = cameraOnWallSectorSide(w.nextwall, otherSect);

                    if (!thisSide && otherSide)
                    {
                        drawWi = w.nextwall;
                        drawSect = otherSect;
                    }
                    else if (thisSide == otherSide && w.nextwall < wi)
                    {
                        // Degenerate/on-line camera case: draw one copy only.
                        drawWi = w.nextwall;
                        drawSect = otherSect;
                    }
                }
                else if (!done.empty())
                {
                    done[static_cast<size_t>(wi)] = 1;
                }

                renderSingleMaskedWall(drawWi, drawSect);
            };

        if (maskwallcnt > 0)
        {
            for (long i = 0; i < maskwallcnt; ++i)
                considerWall(maskwall[i]);
        }
        else
        {
            // Compatibility for direct maskwallscan()/drawmaskwall() calls made
            // outside drawrooms(), before scansector() populated maskwall[].
            for (short si = 0; si < numsectors; ++si)
            {
                if (!sectorScanned(si)) continue;
                const int start = sector[si].wallptr;
                const int end = start + sector[si].wallnum;
                for (int wi = start; wi < end && wi < numwalls; ++wi)
                    considerWall(wi);
            }
        }
    }

    static void renderWalls(bool transparent)
    {
        if (transparent)
        {
            renderMaskedWalls();
            return;
        }


        for (short si = 0; si < numsectors; ++si)
        {
            if (!sectorScanned(si))
                continue;

            sectortype& sec = sector[si];
            int start = sec.wallptr;
            int end = start + sec.wallnum;
            if (start < 0 || end > numwalls) continue;

            applySectorFog(si);

            for (int wi = start; wi < end; ++wi)
            {
                walltype& w = wall[wi];
                if (w.point2 < 0 || w.point2 >= numwalls) continue;
                walltype& w2 = wall[w.point2];

                const bool hasNext = (w.nextsector >= 0 && w.nextsector < numsectors);
                const long c1 = slopeZ(si, w.x, w.y, true);
                const long c2 = slopeZ(si, w2.x, w2.y, true);
                const long f1 = slopeZ(si, w.x, w.y, false);
                const long f2 = slopeZ(si, w2.x, w2.y, false);
                const long shade = static_cast<long>(sec.floorshade) + static_cast<long>(w.shade);

                // A wall with no nextsector is a true solid wall. Red-line
                // cstat-32 one-way walls use overpicnum and are drawn in the
                // masked/overlay pass, not as normal wall.picnum geometry here.
                if (!hasNext)
                {
                    drawWallSpan(w, w.x, w.y, w2.x, w2.y, c1, c2, f1, f2, w.picnum, static_cast<unsigned char>(w.pal), shade, false, c1, c2, f1, f2);
                    continue;
                }

                short n = w.nextsector;
                long nc1 = slopeZ(n, w.x, w.y, true);
                long nc2 = slopeZ(n, w2.x, w2.y, true);
                long nf1 = slopeZ(n, w.x, w.y, false);
                long nf2 = slopeZ(n, w2.x, w2.y, false);

                // BUILD z grows down. Draw only the visible upper/lower portal
                // bands between this sector and the neighboring sector. When
                // both adjacent sectors have parallaxed skies, classic Duke3D
                // does not draw the vertical divider between those sky planes;
                // the sky is allowed to continue through the portal.
                const bool skyCeilingPortal = hasParallaxCeiling(si) && hasParallaxCeiling(n);
                const bool skyFloorPortal = hasParallaxFloor(si) && hasParallaxFloor(n);

                if (!skyCeilingPortal && (nc1 > c1 || nc2 > c2))
                    drawWallSpan(w, w.x, w.y, w2.x, w2.y, c1, c2, nc1, nc2, w.picnum, static_cast<unsigned char>(w.pal), shade, false, c1, c2, f1, f2);

                if (!skyFloorPortal && (nf1 < f1 || nf2 < f2))
                {
                    walltype lowerMapWall = w;
                    const walltype* lowerPicWall = &w;
                    short bottomPic = w.picnum;
                    unsigned char bottomPal = static_cast<unsigned char>(w.pal);
                    long bottomShade = shade;

                    if ((w.cstat & 2) && w.nextwall >= 0 && w.nextwall < numwalls)
                    {
                        // Bottom-swap uses the neighbor side's picture/palette,
                        // y-panning, bottom-align, and y-flip, but keeps this
                        // side's xrepeat/yrepeat and x-flip mapping. Passing
                        // nextwall wholesale made only bottom-swapped bands use
                        // the wrong repeat/orientation, which is why UVs looked
                        // fine most of the time and then broke on specific
                        // portal lower walls.
                        lowerPicWall = &wall[w.nextwall];
                        bottomPic = lowerPicWall->picnum;
                        bottomPal = static_cast<unsigned char>(lowerPicWall->pal);
                        bottomShade = static_cast<long>(sec.floorshade) + static_cast<long>(lowerPicWall->shade);
                        lowerMapWall.xpanning = lowerPicWall->xpanning;
                        lowerMapWall.ypanning = lowerPicWall->ypanning;
                        lowerMapWall.cstat = static_cast<short>((w.cstat & 8) | (lowerPicWall->cstat & (4 | 256)));
                    }

                    drawWallSpan(lowerMapWall, w.x, w.y, w2.x, w2.y, nf1, nf2, f1, f2,
                        bottomPic, bottomPal, bottomShade, false, c1, c2, f1, f2);
                }
            }
        }
    }

} // namespace buildgl
