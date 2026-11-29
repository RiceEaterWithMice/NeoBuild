//
// BUILD/engine.cpp
// Split out of the original BUILD.CPP: engine responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" int setgamemode(char davidoption, long daxdim, long daydim)
{
    (void)davidoption;
    if (daxdim <= 0) daxdim = 640;
    if (daydim <= 0) daydim = 480;
    xdim = daxdim; ydim = daydim; bytesperline = xdim; imageSize = xdim * ydim;
    qsetmode = 200; vidoption = 1; numpages = 1; activepage = visualpage = 0;
    for (long y = 0, p = 0; y <= ydim && y <= MAXYDIM; ++y, p += bytesperline) ylookup[y] = p;
    setview(0, 0, xdim - 1, ydim - 1);
    if (!buildgl::createWindow(static_cast<int>(xdim), static_cast<int>(ydim), "Duke Nukem 3D")) return -1;
    return 0;
}

extern "C" void initengine()
{
    loadtables();
    loadpalette();
    for (int i = 0; i < MAXPALOOKUPS; ++i) if (!palookup[i]) palookup[i] = nullptr;
    initspritelists();
    pskyoff[0] = 0; pskybits = 0;
    visibility = parallaxvisibility = 512;
    parallaxtype = 2; parallaxyscale = 65536; parallaxyoffs = 0;
    xyaspect = yxaspect = viewingrange = viewingrangerecip = 65536;
    searchit = 0; searchstat = -1;
    if (xdim <= 0 || ydim <= 0) { xdim = 640; ydim = 480; }
}

extern "C" void uninitengine()
{
    if (buildgl::g.ready)
        wglMakeCurrent(buildgl::g.hdc, buildgl::g.hglrc);

    for (int i = 0; i < MAXTILES; ++i)
    {
        for (int pal = 0; pal < MAXPALOOKUPS; ++pal)
        {
            if (buildgl::g.texReady[i][pal])
            {
                GLuint t = buildgl::g.tex[i][pal];
                glDeleteTextures(1, &t);
                buildgl::g.texReady[i][pal] = 0;
            }
            buildgl::g.texDirty[i][pal] = 1;
        }
    }

    if (buildgl::g.fpOffTexReady)
    {
        GLuint t = buildgl::g.fpOffTex;
        glDeleteTextures(1, &t);
        buildgl::g.fpOffTex = 0;
        buildgl::g.fpOffTexReady = false;
        buildgl::g.fpOffTexW = 0;
        buildgl::g.fpOffTexH = 0;
    }
    buildgl::g.fpOffBuffer.clear();
    buildgl::g.fpOffRgba.clear();
    buildgl::g.fpOffSource = nullptr;
    buildgl::g.fpOffDirtyThisFrame = false;

    buildgl::destroy();
    for (int i = 0; i < MAXPALOOKUPS; ++i)
    {
        if (palookup[i]) { std::free(palookup[i]); palookup[i] = nullptr; }
    }
    if (transluc) { std::free(transluc); transluc = nullptr; }
    for (int i = 0; i < MAXTILES; ++i)
    {
        buildgl::g.tileData[i].clear();
        buildgl::g.fallbackTile[i] = 0;
        waloff[i] = 0;
    }
}

extern "C" void drawrooms(long daposx, long daposy, long daposz, short daang, long dahoriz, short dacursectnum)
{
    beforedrawrooms = 0;
    totalarea += (windowx2 + 1 - windowx1) * (windowy2 + 1 - windowy1);

    globalposx = daposx; globalposy = daposy; globalposz = daposz;
    globalang = static_cast<short>(daang & 2047);
    globalhoriz = dahoriz;
    globalcursectnum = dacursectnum;

    cosglobalang = sintable[(globalang + 512) & 2047];
    singlobalang = sintable[globalang & 2047];
    cosviewingrangeglobalang = mulscale16(cosglobalang, viewingrange);
    sinviewingrangeglobalang = mulscale16(singlobalang, viewingrange);

    if (globalcursectnum >= 0) updatesector(globalposx, globalposy, &globalcursectnum);

    std::memset(gotsector, 0, sizeof(gotsector));
    spritesortcnt = 0; maskwallcnt = 0;

    buildgl::begin3D();

    // Keep the old sequence visible to callers: scansector -> drawalls.
    scansector(globalcursectnum);
    drawalls(0);
}

extern "C" void scansector(short sectnum)
{
    if (sectnum < 0 || sectnum >= numsectors) return;

    show2dsector[sectnum >> 3] |= pow2char[sectnum & 7];
    std::memset(gotsector, 0, sizeof(gotsector));
    spritesortcnt = 0;
    maskwallcnt = 0;

    struct SectorMostNode
    {
        short sect = -1;
        buildgl::MostState most;
    };

    std::deque<SectorMostNode> queue;
    std::vector<int> bestOpen(static_cast<size_t>(max<long>(numsectors, 0L)), -1);

    SectorMostNode first;
    first.sect = sectnum;
    buildgl::mostInitFullScreen(first.most);
    bestOpen[static_cast<size_t>(sectnum)] = buildgl::mostCountOpenColumns(first.most);
    queue.push_back(first);

    int guard = 0;
    const int guardLimit = max<int>(MAXSECTORS * 8, 1024);

    while (!queue.empty() && guard++ < guardLimit)
    {
        SectorMostNode node = queue.front();
        queue.pop_front();

        short s = node.sect;
        if (s < 0 || s >= numsectors) continue;

        buildgl::mostLoadState(node.most);

        const bool firstVisit = (gotsector[s >> 3] & pow2char[s & 7]) == 0;
        if (firstVisit)
        {
            gotsector[s >> 3] |= pow2char[s & 7];
            show2dsector[s >> 3] |= pow2char[s & 7];

            for (short spr = headspritesect[s]; spr >= 0; spr = nextspritesect[spr])
            {
                if (spritesortcnt < MAXSPRITESONSCREEN &&
                    sprite[spr].xrepeat > 0 && sprite[spr].yrepeat > 0 &&
                    (((sprite[spr].cstat & 0x8000) == 0) || showinvisibility))
                {
                    tsprite[spritesortcnt] = sprite[spr];
                    tsprite[spritesortcnt].owner = spr;
                    ++spritesortcnt;
                }
            }
        }

        int start = sector[s].wallptr;
        int end = start + sector[s].wallnum;
        if (start < 0 || end > numwalls) continue;

        for (int wi = start; wi < end && wi < numwalls; ++wi)
        {
            walltype& w = wall[wi];

            if (firstVisit && (w.cstat & 48) && maskwallcnt < MAXWALLSB)
                maskwall[maskwallcnt++] = static_cast<short>(wi);

            const short ns = w.nextsector;

            // cstat 32 by itself is a one-way/blocking portal for visibility,
            // but cstat 16|32 is the common BUILD masked/forcefield case. Some
            // maps put the masked bit on the opposite red-wall side, so check
            // the pair rather than only this wall.
            const bool maskedPortal = buildgl::mostWallIsMaskedPortalPair(wi);
            const bool oneWayBlockingPortal = ((w.cstat & 32) != 0) && !maskedPortal;

            if (ns >= 0 && ns < numsectors && !oneWayBlockingPortal)
            {
                SectorMostNode child;
                child.sect = ns;

                if (buildgl::mostPortalIsCloseToView(wi))
                {
                    // Polymost floods very-close nextsectors because their
                    // projected x-span is numerically unstable. Do the same, but
                    // keep the inherited most state path-local.
                    buildgl::mostCopyState(node.most, child.most);
                }
                else
                {
                    buildgl::BuildMostSpan span;
                    if (!buildgl::mostProjectPortal(s, wi, span))
                        continue;

                    if (!buildgl::mostRangeStillVisible(node.most, span))
                        continue;

                    if (!buildgl::mostBuildChildThroughPortal(node.most, span, child.most))
                        continue;
                }

                const int openCount = buildgl::mostCountOpenColumns(child.most);
                if (openCount <= 0)
                    continue;

                int& best = bestOpen[static_cast<size_t>(ns)];
                if (openCount > best + 2 && static_cast<int>(queue.size()) < guardLimit)
                {
                    best = openCount;
                    queue.push_back(child);
                }
            }
            else
            {
                // Actual solid wall occlusion is handled by the 3D depth pass.
                // Closing solid spans in this pre-scan would make visibility
                // depend on wall order, which Polymost avoids by drawing sorted
                // bunches and mutating its VSP during drawing.
            }
        }
    }
}

extern "C" int wallfront(long l1, long l2)
{
    if (l1 < 0 || l1 >= numwalls || l2 < 0 || l2 >= numwalls) return -1;
    walltype& a = wall[l1]; walltype& ap = wall[a.point2];
    walltype& b = wall[l2]; walltype& bp = wall[b.point2];
    long dx = ap.x - a.x, dy = ap.y - a.y;
    long t1 = dmulscale2(b.x - a.x, dy, -dx, b.y - a.y);
    long t2 = dmulscale2(bp.x - a.x, dy, -dx, bp.y - a.y);
    if (t1 == 0) t1 = t2;
    if (t2 == 0) t2 = t1;
    if ((t1 ^ t2) >= 0)
    {
        long tp = dmulscale2(globalposx - a.x, dy, -dx, globalposy - a.y);
        return ((tp ^ t1) >= 0);
    }
    return -2;
}

extern "C" int spritewallfront(spritetype* s, long w)
{
    if (!s || w < 0 || w >= numwalls) return 0;
    walltype& wal = wall[w];
    walltype& wal2 = wall[wal.point2];
    return (dmulscale32(wal2.x - wal.x, s->y - wal.y, -(s->x - wal.x), wal2.y - wal.y) >= 0);
}

extern "C" int bunchfront(long, long) { return -1; }

extern "C" void drawalls(long /*bunch*/)
{
    buildgl::renderOpaque();
}

extern "C" void drawmasks()
{
    buildgl::renderMasks();
}

extern "C" void nextpage()
{
    faketimerhandler();
    if (!buildgl::g.ready) return;
    if (buildgl::g.frameActive && !buildgl::g.maskedDrawn) buildgl::renderMasks();
    buildgl::drawFpOffOverlayIfDirty();
    SwapBuffers(buildgl::g.hdc);
    buildgl::g.frameActive = false;
    if ((totalclock >= lastageclock + 8) || (totalclock < lastageclock))
    {
        lastageclock = totalclock;
        agecache();
    }
    beforedrawrooms = 1;
    ++numframes;
}

extern "C" void prepwall(long, walltype*) {}
extern "C" void ceilscan(long, long, long sectnum) { buildgl::renderSectorSurface(static_cast<short>(sectnum), true); }
extern "C" void florscan(long, long, long sectnum) { buildgl::renderSectorSurface(static_cast<short>(sectnum), false); }
extern "C" void wallscan(long, long, short*, short*, long*, long*) { buildgl::renderWalls(false); }
extern "C" void maskwallscan(long, long, short*, short*, long*, long*) { buildgl::renderWalls(true); }
extern "C" void transmaskvline(long) {}
extern "C" void transmaskvline2(long) {}
extern "C" void transmaskwallscan(long, long) { buildgl::renderWalls(true); }
extern "C" void drawmaskwall(short) { buildgl::renderWalls(true); }
extern "C" void drawsprite(long) { buildgl::renderSprites(); }
extern "C" void hline(long, long) {}
extern "C" void slowhline(long, long) {}
extern "C" void grouscan(long, long, long sectnum, char dastat) { buildgl::renderSectorSurface(static_cast<short>(sectnum), dastat == 0); }
extern "C" void parascan(long, long, long sectnum, char dastat, long) { buildgl::renderSectorSurface(static_cast<short>(sectnum), dastat == 0); }

// -----------------------------------------------------------------------------
// Sprites, geometry, collision helpers.
// -----------------------------------------------------------------------------
