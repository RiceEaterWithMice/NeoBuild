#pragma once
//
// build_internal.h
// Internal declarations shared between the BUILD engine translation units.
// Nothing here is part of the public BUILD.H API.
//

#include "build_common.h"

// Engine globals that live in core.cpp but are shared across modules.
    extern bool bool basepalettevalid;
    extern long long maskwallcnt;
    extern short short clipnum, clipsectnum;
    extern long long hitscangoalx, hitscangoaly;
    extern long long curbrightness;
    extern long long lastageclock;
    extern char char artfilename[260];
    extern long long numtilefiles;
    extern long long inpreparemirror, mirrorsx1, mirrorsx2, mirrorsy1, mirrorsy2;
    extern long long pointhighlight, linehighlight, highlightcnt, editstatus;
    extern long long permanentupdate, buffermode, origbuffermode, validmodecnt;
extern long clipmoveboxtracenum;
#define BUILDCACHE_MAXOBJECTS 9216
struct cactype { long* hand; long leng; char* lock; };
extern long cacnum;
extern cactype cac[BUILDCACHE_MAXOBJECTS];

namespace buildgl
{
    // Geometry types shared by renderer modules.
        struct Vec2 { double x, y; };
        struct Vec3 { float x, y, z; };
        struct BuildMostSpan
        {
            bool valid = false;
            int x0 = 0;
            int x1 = 0;
            int cy0 = 0;
            int cy1 = 0;
            int fy0 = 0;
            int fy1 = 0;
            int ncy0 = 0;
            int ncy1 = 0;
            int nfy0 = 0;
            int nfy1 = 0;
    
            // Map-space endpoints after clipping the wall to the renderer close
            // plane. Polymost samples getzsofslope() at these clipped n0/n1
            // positions. Sampling at the original wall endpoints makes the portal
            // opening wrong when a wall crosses the near plane.
            double mx0 = 0.0;
            double my0 = 0.0;
            double mx1 = 0.0;
            double my1 = 0.0;
            double depth0 = 1.0;
            double depth1 = 1.0;
        };
        struct MostState
        {
            std::array<short, MAXXDIM> u{};
            std::array<short, MAXXDIM> d{};
        };
    // Shared renderer constants.
    inline constexpr double PI = 3.1415926535897932384626433832795;
    inline constexpr float XY_SCALE = 1.0f / BUILDGL_XY_SCALE_DIVISOR;
    inline constexpr int FP_OFF_WIDTH = (BUILDGL_FP_OFF_WIDTH > 0) ? BUILDGL_FP_OFF_WIDTH : 320;
    inline constexpr int FP_OFF_HEIGHT = (BUILDGL_FP_OFF_HEIGHT > 0) ? BUILDGL_FP_OFF_HEIGHT : 200;
}

