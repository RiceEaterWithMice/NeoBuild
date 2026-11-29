//
// BUILD/view2d.cpp
// Split out of the original BUILD.CPP: view2d responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" void setview(long x1, long y1, long x2, long y2)
{
    windowx1 = max(0L, min(x1, xdim - 1));
    windowy1 = max(0L, min(y1, ydim - 1));
    windowx2 = max(windowx1, min(x2, xdim - 1));
    windowy2 = max(windowy1, min(y2, ydim - 1));
    xdimen = windowx2 - windowx1 + 1;
    ydimen = windowy2 - windowy1 + 1;
    halfxdimen = xdimen >> 1;
    xdimenrecip = divscale32(1, max(1L, xdimen));
    wx1 = windowx1 << 12; wy1 = windowy1 << 12;
    wx2 = (windowx2 + 1) << 12; wy2 = (windowy2 + 1) << 12;
    for (long i = 0; i < xdim && i < MAXXDIM; ++i)
    {
        if (i < windowx1 || i > windowx2) { startumost[i] = 1; startdmost[i] = 0; }
        else { startumost[i] = static_cast<short>(windowy1); startdmost[i] = static_cast<short>(windowy2 + 1); }
    }
    setaspect(65536L, divscale16(ydim * 320L, max(1L, xdim * 200L)));
}

extern "C" void setaspect(long daxrange, long daaspect)
{
    viewingrange = max(1L, daxrange);
    viewingrangerecip = divscale32(1, viewingrange);
    yxaspect = max(1L, daaspect);
    xyaspect = divscale32(1, yxaspect);
    xdimenscale = scale(xdimen, yxaspect, 320);
    xdimscale = scale(320, xyaspect, max(1L, xdimen));
}
extern "C" void dosetaspect() {}

extern "C" void setactivepage(long dapage) { activepage = dapage; }
extern "C" void setvisualpage(long dapage) { visualpage = dapage; }
extern "C" int setvesa(long daxdim, long daydim) { return setgamemode(1, daxdim, daydim); }
extern "C" void uninitvesa() {}
extern "C" void setvmode(int) {}
extern "C" void limitrate() { faketimerhandler(); }
extern "C" void getvalidvesamodes() { validmodecnt = 1; }
extern "C" unsigned char readpixel(long) { return 0; }
extern "C" void drawpixel(long, unsigned char) {}
extern "C" void koutp(long, long) {}
extern "C" void koutpw(long, long) {}
extern "C" long kinp(long) { return 0; }
extern "C" long kinpw(long) { return 0; }

extern "C" void clearview(long dacol)
{
    if (!buildgl::g.ready) return;
    unsigned char c = static_cast<unsigned char>(dacol & 255);
    glClearColor((palette[c * 3 + 0] << 2) / 255.0f, (palette[c * 3 + 1] << 2) / 255.0f, (palette[c * 3 + 2] << 2) / 255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
extern "C" void clearallviews(long dacol) { clearview(dacol); }

extern "C" void plotpixel(long x, long y, char col)
{
    buildgl::begin2D();
    glDisable(GL_TEXTURE_2D);
    unsigned char c = static_cast<unsigned char>(col);
    glColor3ub(palette[c * 3 + 0] << 2, palette[c * 3 + 1] << 2, palette[c * 3 + 2] << 2);
    glBegin(GL_POINTS); glVertex2f(static_cast<float>(x), static_cast<float>(y)); glEnd();
    glEnable(GL_TEXTURE_2D);
    buildgl::end2D();
}
extern "C" char getpixel(long, long) { return 0; }

extern "C" void drawline256(long x1, long y1, long x2, long y2, char col)
{
    buildgl::draw2DLine(x1 >> 12, y1 >> 12, x2 >> 12, y2 >> 12, static_cast<unsigned char>(col));
}
extern "C" void drawline16(long x1, long y1, long x2, long y2, char col)
{
    buildgl::draw2DLine(x1, y1, x2, y2, static_cast<unsigned char>(col));
}
extern "C" long readpixel16(long) { return 0; }
extern "C" int screencapture(char*, char) { return -1; }

extern "C" void rotatesprite(long sx, long sy, long z, short a, short picnum, signed char dashade, char dapalnum, char dastat, long cx1, long cy1, long cx2, long cy2)
{
    (void)dapalnum;
    dorotatesprite(sx, sy, z, a, picnum, dashade, dapalnum, dastat, cx1, cy1, cx2, cy2);
}

extern "C" void dorotatesprite(long sx, long sy, long z, short a, short picnum,
    signed char dashade, char dapalnum, char dastat,
    long cx1, long cy1, long cx2, long cy2)
{
    if ((unsigned short)picnum >= MAXTILES || z <= 16) return;

    if (picanm[picnum] & 192)
        picnum = static_cast<short>(picnum + animateoffs(picnum, static_cast<short>(0xc000)));

    if ((unsigned short)picnum >= MAXTILES) return;
    if (tilesizx[picnum] <= 0 || tilesizy[picnum] <= 0) return;
    if (!buildgl::bindTilePal(picnum, static_cast<unsigned char>(dapalnum), false)) return;

    const long xsiz = tilesizx[picnum];
    const long ysiz = tilesizy[picnum];

    long xoff = 0;
    long yoff = 0;

    // Build does not simply center every rotatesprite tile.
    // It uses picanm x/y offsets unless dastat&16 says sx/sy is top-left.
    if ((dastat & 16) == 0)
    {
        xoff = static_cast<long>(static_cast<signed char>((picanm[picnum] >> 8) & 255)) + (xsiz >> 1);
        yoff = static_cast<long>(static_cast<signed char>((picanm[picnum] >> 16) & 255)) + (ysiz >> 1);
    }

    // Build y-flip changes the anchor too, not just the texture coordinates.
    if (dastat & 4)
        yoff = ysiz - yoff;

    long cosang = sintable[(a + 512) & 2047];
    long sinang = sintable[a & 2047];

    // Build auto-scale mode.
    // This is the part that fixes crosshair movement with + / - screen size.
    if (dastat & 2)
    {
        long xscale;

        if ((dastat & 8) == 0)
        {
            // Clip/window-relative mode: center around cx/cy, not full screen.
            xscale = xdimenscale;
            if (stereomode)
                xscale = scale(windowx2 - windowx1 + 1, yxaspect, 320);

            sx = ((cx1 + cx2 + 2) << 15) + scale(sx - (320 << 15), xdimen, 320);
            sy = ((cy1 + cy2 + 2) << 15) + mulscale16(sy - (200 << 15), xscale);
        }
        else
        {
            // Full-screen autoscale mode.
            xscale = scale(xdim, yxaspect, 320);
            sx = (xdim << 15) + 32768 + scale(sx - (320 << 15), xdim, 320);
            sy = (ydim << 15) + 32768 + mulscale16(sy - (200 << 15), xscale);
        }

        z = mulscale16(z, xscale);
    }

    long xv = mulscale14(cosang, z);
    long yv = mulscale14(sinang, z);
    long xv2 = xv;
    long yv2 = yv;

    // Match Build's aspect correction for autoscaled or view-clipped sprites.
    if ((dastat & 2) || ((dastat & 8) == 0))
    {
        xv2 = mulscale16(xv, xyaspect);
        yv2 = mulscale16(yv, xyaspect);
    }

    long rx[4], ry[4];

    rx[0] = sx - (xv2 * xoff - yv2 * yoff);
    ry[0] = sy - (yv * xoff + xv * yoff);

    rx[1] = rx[0] + xv2 * xsiz;
    ry[1] = ry[0] + yv * xsiz;

    rx[3] = rx[0] - yv2 * ysiz;
    ry[3] = ry[0] + xv * ysiz;

    rx[2] = rx[1] + rx[3] - rx[0];
    ry[2] = ry[1] + ry[3] - ry[0];

    auto fp16 = [](long v) -> float
        {
            return static_cast<float>(v) / 65536.0f;
        };

    buildgl::begin2D();

    // Clip to the cx/cy rectangle. This is not a full startumost/startdmost
    // clone, but it fixes most HUD/crosshair clipping behavior.
    const bool doScissor = (cx1 <= cx2 && cy1 <= cy2);
    if (doScissor)
    {
        const int scx0 = static_cast<int>(max(0L, min(cx1, xdim - 1)));
        const int scy0 = static_cast<int>(max(0L, min(cy1, ydim - 1)));
        const int scx1 = static_cast<int>(max(0L, min(cx2, xdim - 1)));
        const int scy1 = static_cast<int>(max(0L, min(cy2, ydim - 1)));

        const int scw = max(0, scx1 - scx0 + 1);
        const int sch = max(0, scy1 - scy0 + 1);

        glEnable(GL_SCISSOR_TEST);
        glScissor(scx0, max(0, buildgl::g.h - (scy1 + 1)), scw, sch);
    }

    if (dastat & 64)
        glDisable(GL_ALPHA_TEST);     // non-masked
    else
        glEnable(GL_ALPHA_TEST);      // masked, palette index 255 transparent

    if (dastat & 1)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    else
    {
        glDisable(GL_BLEND);
    }

    const float shade = buildgl::shadeFactor(dashade);
    glColor4f(shade, shade, shade, (dastat & 1) ? 0.65f : 1.0f);

    const bool yflip = (dastat & 4) != 0;
    const float u0 = 0.0f, u1 = 1.0f;
    const float v0 = yflip ? 1.0f : 0.0f;
    const float v1 = yflip ? 0.0f : 1.0f;

    glBegin(GL_QUADS);
    glTexCoord2f(u0, v0); glVertex2f(fp16(rx[0]), fp16(ry[0]));
    glTexCoord2f(u1, v0); glVertex2f(fp16(rx[1]), fp16(ry[1]));
    glTexCoord2f(u1, v1); glVertex2f(fp16(rx[2]), fp16(ry[2]));
    glTexCoord2f(u0, v1); glVertex2f(fp16(rx[3]), fp16(ry[3]));
    glEnd();

    if (doScissor)
        glDisable(GL_SCISSOR_TEST);

    if (dastat & 1)
        glDisable(GL_BLEND);

    buildgl::end2D();
}
