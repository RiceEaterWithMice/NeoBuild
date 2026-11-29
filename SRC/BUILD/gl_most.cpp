//
// BUILD/gl_most.cpp
// Split out of the original BUILD.CPP: gl_most responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
#ifndef BUILDGL_CLOSE_PORTAL_MAP_UNITS
    // Polymost has a "Scan close sectors" escape hatch so walls/portals right
    // next to the camera do not collapse to a bogus projected span. This value
    // is in BUILD map units. Raise slightly if very-close door/subway portals
    // still drop their neighbor sector; lower it if it admits too much overdraw.
#define BUILDGL_CLOSE_PORTAL_MAP_UNITS 64.0
#endif

    static int mostActiveWidth()
    {
        return min<int>(static_cast<int>(max(1L, xdim)), MAXXDIM);
    }

    static int mostClampY(double y)
    {
        if (y < 0.0) return 0;
        const int maxY = static_cast<int>(max(1L, ydim) - 1);
        if (y > static_cast<double>(maxY)) return maxY;
        return static_cast<int>(std::lround(y));
    }

    static int mostLerpInt(int a, int b, int x, int x0, int x1)
    {
        if (x1 == x0) return a;
        return a + static_cast<int>((static_cast<long long>(b - a) * static_cast<long long>(x - x0)) / static_cast<long long>(x1 - x0));
    }

    static bool mostProjectWallBase(short sectnum, int wi, BuildMostSpan& out)
    {
        if (sectnum < 0 || sectnum >= numsectors || wi < 0 || wi >= numwalls)
            return false;

        const walltype& w = wall[wi];
        if (w.point2 < 0 || w.point2 >= numwalls)
            return false;

        const walltype& w2 = wall[w.point2];

        const double ca = static_cast<double>(cosglobalang) / 16384.0;
        const double sa = static_cast<double>(singlobalang) / 16384.0;

        auto toView = [&](double x, double y, double& vx, double& vy)
            {
                const double dx = x - static_cast<double>(globalposx);
                const double dy = y - static_cast<double>(globalposy);
                vx = dy * ca - dx * sa;
                vy = dx * ca + dy * sa;
            };

        double mx0 = static_cast<double>(w.x);
        double my0 = static_cast<double>(w.y);
        double mx1 = static_cast<double>(w2.x);
        double my1 = static_cast<double>(w2.y);

        double vx0 = 0.0, vy0 = 0.0, vx1 = 0.0, vy1 = 0.0;
        toView(mx0, my0, vx0, vy0);
        toView(mx1, my1, vx1, vy1);

        const double nearPlane = max(1.0, static_cast<double>(BUILDGL_CLOSE_MAP_UNITS));
        if (vy0 <= nearPlane && vy1 <= nearPlane)
            return false;

        if (vy0 <= nearPlane)
        {
            const double t = (nearPlane - vy0) / (vy1 - vy0);
            vx0 += (vx1 - vx0) * t;
            vy0 = nearPlane;
            mx0 += (mx1 - mx0) * t;
            my0 += (my1 - my0) * t;
        }
        if (vy1 <= nearPlane)
        {
            const double t = (nearPlane - vy1) / (vy0 - vy1);
            vx1 += (vx0 - vx1) * t;
            vy1 = nearPlane;
            mx1 += (mx0 - mx1) * t;
            my1 += (my0 - my1) * t;
        }

        const double halfW = static_cast<double>(halfxdimen > 0 ? halfxdimen : (xdim >> 1));
        const double screenScale = halfW * (static_cast<double>(viewingrange) / 65536.0);
        const double sx0 = halfW + (vx0 * screenScale) / max(1.0, vy0);
        const double sx1 = halfW + (vx1 * screenScale) / max(1.0, vy1);

        if (sx1 <= sx0)
            return false;

        const int ix0 = static_cast<int>(std::floor(sx0));
        const int ix1 = static_cast<int>(std::ceil(sx1));
        const int width = mostActiveWidth();
        if (ix1 < 0 || ix0 >= width || ix1 <= ix0)
            return false;

        auto screenY = [&](long z, double depth) -> int
            {
                const double relz = static_cast<double>(z - globalposz);
                const double y = static_cast<double>(globalhoriz) + (relz * (static_cast<double>(yxaspect) / 65536.0)) / max(1.0, depth);
                return mostClampY(y * (static_cast<double>(ydim) / 200.0));
            };

        const long smx0 = static_cast<long>(std::llround(mx0));
        const long smy0 = static_cast<long>(std::llround(my0));
        const long smx1 = static_cast<long>(std::llround(mx1));
        const long smy1 = static_cast<long>(std::llround(my1));

        out.valid = true;
        // Keep unclamped screen X endpoints. The per-column loops clamp to the
        // framebuffer, but the y interpolation must still use the true projected
        // wall endpoints; otherwise off-screen portals get the wrong umost/dmost.
        out.x0 = ix0;
        out.x1 = ix1;
        out.mx0 = mx0;
        out.my0 = my0;
        out.mx1 = mx1;
        out.my1 = my1;
        out.depth0 = max(1.0, vy0);
        out.depth1 = max(1.0, vy1);
        out.cy0 = screenY(slopeZ(sectnum, smx0, smy0, true), out.depth0);
        out.cy1 = screenY(slopeZ(sectnum, smx1, smy1, true), out.depth1);
        out.fy0 = screenY(slopeZ(sectnum, smx0, smy0, false), out.depth0);
        out.fy1 = screenY(slopeZ(sectnum, smx1, smy1, false), out.depth1);
        out.ncy0 = out.cy0;
        out.ncy1 = out.cy1;
        out.nfy0 = out.fy0;
        out.nfy1 = out.fy1;
        return true;
    }

    static bool mostProjectPortal(short sectnum, int wi, BuildMostSpan& out)
    {
        if (!mostProjectWallBase(sectnum, wi, out))
            return false;

        const walltype& w = wall[wi];
        const short nextsect = w.nextsector;
        if (nextsect < 0 || nextsect >= numsectors)
            return false;

        auto screenY = [&](long z, double depth) -> int
            {
                const double relz = static_cast<double>(z - globalposz);
                const double y = static_cast<double>(globalhoriz) + (relz * (static_cast<double>(yxaspect) / 65536.0)) / max(1.0, depth);
                return mostClampY(y * (static_cast<double>(ydim) / 200.0));
            };

        const long mx0 = static_cast<long>(std::llround(out.mx0));
        const long my0 = static_cast<long>(std::llround(out.my0));
        const long mx1 = static_cast<long>(std::llround(out.mx1));
        const long my1 = static_cast<long>(std::llround(out.my1));

        out.ncy0 = screenY(slopeZ(nextsect, mx0, my0, true), out.depth0);
        out.ncy1 = screenY(slopeZ(nextsect, mx1, my1, true), out.depth1);
        out.nfy0 = screenY(slopeZ(nextsect, mx0, my0, false), out.depth0);
        out.nfy1 = screenY(slopeZ(nextsect, mx1, my1, false), out.depth1);
        return true;
    }

    static void mostLoadState(const MostState& state)
    {
        const int width = mostActiveWidth();
        for (int x = 0; x < width; ++x)
        {
            umost[x] = state.u[x];
            dmost[x] = state.d[x];
        }
    }

    static int mostCountOpenColumns(const MostState& state)
    {
        int count = 0;
        const int width = mostActiveWidth();
        for (int x = 0; x < width; ++x)
            if (state.u[x] < state.d[x])
                ++count;
        return count;
    }

    static bool mostRangeStillVisible(const MostState& state, const BuildMostSpan& span)
    {
        if (!span.valid)
            return false;

        const int width = mostActiveWidth();
        const int x0 = max(0, span.x0);
        const int x1 = min(width - 1, span.x1);
        if (x1 < x0)
            return false;

        for (int x = x0; x <= x1; ++x)
        {
            if (state.u[x] >= state.d[x])
                continue;

            const int cy = mostLerpInt(span.cy0, span.cy1, x, span.x0, span.x1);
            const int fy = mostLerpInt(span.fy0, span.fy1, x, span.x0, span.x1);
            const int ncy = mostLerpInt(span.ncy0, span.ncy1, x, span.x0, span.x1);
            const int nfy = mostLerpInt(span.nfy0, span.nfy1, x, span.x0, span.x1);

            const int openTop = max<int>(state.u[x], max(cy, ncy));
            const int openBot = min<int>(state.d[x], min(fy, nfy));
            if (openTop < openBot)
                return true;
        }
        return false;
    }

    static bool mostBuildChildThroughPortal(const MostState& parent, const BuildMostSpan& span, MostState& child)
    {
        const int width = mostActiveWidth();
        for (int x = 0; x < width; ++x)
        {
            child.u[x] = 0;
            child.d[x] = 0;
        }

        if (!span.valid)
            return false;

        const int x0 = max(0, span.x0);
        const int x1 = min(width - 1, span.x1);
        if (x1 < x0)
            return false;

        bool any = false;
        for (int x = x0; x <= x1; ++x)
        {
            if (parent.u[x] >= parent.d[x])
                continue;

            const int cy = mostLerpInt(span.cy0, span.cy1, x, span.x0, span.x1);
            const int fy = mostLerpInt(span.fy0, span.fy1, x, span.x0, span.x1);
            const int ncy = mostLerpInt(span.ncy0, span.ncy1, x, span.x0, span.x1);
            const int nfy = mostLerpInt(span.nfy0, span.nfy1, x, span.x0, span.x1);

            // The child sector is only visible through the overlap of the
            // parent's current span and this portal's ceiling/floor opening.
            // Closing every column outside the portal is the missing bit in the
            // original drop-in scan; otherwise a sector reached through a tiny
            // subway doorway can continue scanning/drawing as if it were visible
            // full-screen.
            const int openTop = max<int>(parent.u[x], max(cy, ncy));
            const int openBot = min<int>(parent.d[x], min(fy, nfy));

            if (openTop < openBot)
            {
                child.u[x] = static_cast<short>(openTop);
                child.d[x] = static_cast<short>(openBot);
                any = true;
            }
        }

        return any;
    }

    static void mostCopyState(const MostState& src, MostState& dst)
    {
        const int width = mostActiveWidth();
        for (int x = 0; x < width; ++x)
        {
            dst.u[x] = src.u[x];
            dst.d[x] = src.d[x];
        }
    }

    static bool mostPortalIsCloseToView(int wi)
    {
        if (wi < 0 || wi >= numwalls)
            return false;

        const walltype& w = wall[wi];
        if (w.point2 < 0 || w.point2 >= numwalls)
            return false;

        const walltype& w2 = wall[w.point2];
        const double x0 = static_cast<double>(w.x - globalposx);
        const double y0 = static_cast<double>(w.y - globalposy);
        const double x1 = static_cast<double>(w2.x - globalposx);
        const double y1 = static_cast<double>(w2.y - globalposy);
        const double dx = x1 - x0;
        const double dy = y1 - y0;
        const double len2 = dx * dx + dy * dy;
        if (len2 <= 1.0)
            return false;

        const double t = -((x0 * dx + y0 * dy) / len2);
        if (t < -0.25 || t > 1.25)
            return false;

        const double cross = x0 * y1 - x1 * y0;
        const double closeDist = static_cast<double>(BUILDGL_CLOSE_PORTAL_MAP_UNITS);
        return (cross * cross) <= (len2 * closeDist * closeDist);
    }

    static bool mostWallIsMaskedPortalPair(int wi)
    {
        if (wi < 0 || wi >= numwalls)
            return false;

        short combined = wall[wi].cstat;
        if (wall[wi].nextwall >= 0 && wall[wi].nextwall < numwalls)
            combined = static_cast<short>(combined | wall[wall[wi].nextwall].cstat);

        return (combined & 16) != 0;
    }

    static void mostClipToPortalOpening(const BuildMostSpan& span)
    {
        if (!span.valid)
            return;

        const int width = mostActiveWidth();
        const int x0 = max(0, span.x0);
        const int x1 = min(width - 1, span.x1);
        for (int x = x0; x <= x1; ++x)
        {
            const int cy = mostLerpInt(span.cy0, span.cy1, x, span.x0, span.x1);
            const int fy = mostLerpInt(span.fy0, span.fy1, x, span.x0, span.x1);
            const int ncy = mostLerpInt(span.ncy0, span.ncy1, x, span.x0, span.x1);
            const int nfy = mostLerpInt(span.nfy0, span.nfy1, x, span.x0, span.x1);
            const int openTop = max(cy, ncy);
            const int openBot = min(fy, nfy);

            if (openTop >= openBot)
            {
                umost[x] = dmost[x];
                continue;
            }

            umost[x] = static_cast<short>(max<int>(umost[x], min<int>(openTop, dmost[x])));
            dmost[x] = static_cast<short>(min<int>(dmost[x], max<int>(openBot, umost[x])));
        }
    }

    static void mostCloseSolidWall(short sectnum, int wi)
    {
        BuildMostSpan span;
        if (!mostProjectWallBase(sectnum, wi, span))
            return;

        const int width = mostActiveWidth();
        const int x0 = max(0, span.x0);
        const int x1 = min(width - 1, span.x1);
        for (int x = x0; x <= x1; ++x)
            umost[x] = dmost[x];
    }

    static void mostInitFullScreen(MostState& state)
    {
        const int width = mostActiveWidth();
        const short bottom = static_cast<short>(max(0L, ydim - 1));
        for (int x = 0; x < width; ++x)
        {
            state.u[x] = 0;
            state.d[x] = bottom;
            umost[x] = state.u[x];
            dmost[x] = state.d[x];
            startumost[x] = umost[x];
            startdmost[x] = dmost[x];
        }
    }

    static void mostInitFullScreen()
    {
        MostState state;
        mostInitFullScreen(state);
    }

} // namespace buildgl
