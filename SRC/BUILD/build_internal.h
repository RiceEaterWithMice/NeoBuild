#pragma once
//
// build_internal.h
// Internal declarations shared between the BUILD engine translation units.
// Nothing here is part of the public BUILD.H API.
//

#include "build_common.h"

// Engine globals that live in core.cpp but are shared across modules.
    extern unsigned char basepalette[768];
    extern bool basepalettevalid;
    extern short umost[MAXXDIM];
    extern short maskwall[MAXWALLSB];
    extern long maskwallcnt;
    extern linetype clipit[MAXCLIPNUM];
    extern short clipobjectval[MAXCLIPNUM];
    extern short clipsectorlist[MAXCLIPNUM];
    extern short clipnum, clipsectnum;
    extern short hitwalls[4];
    extern long hitscangoalx, hitscangoaly;
    extern long curbrightness;
    extern long lastageclock;
    extern char artfilename[260];
    extern long numtilefiles;
    extern long inpreparemirror, mirrorsx1, mirrorsx2, mirrorsy1, mirrorsy2;
    extern long pointhighlight, linehighlight, highlightcnt, editstatus;
    extern long permanentupdate, buffermode, origbuffermode, validmodecnt;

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

    // Renderer entry points shared across the renderer modules.
    void syncClientSize(int width, int height, bool resetView);
    Vec3 buildToGl(long x, long y, long z);
    double radFromBuildAngle(short ang);
    float shadeFactor(long shade);
    void glColorShade(long shade, float alpha );
    double clampDouble(double v, double lo, double hi);
    double computeVerticalFovDegrees(double aspect);
    double horizToPitchSlope(long horiz, double verticalFovDegrees);
    float clampFloat(float v, float lo, float hi);
    signed char signedPicanmByte(short pic, int shift);
    void applySectorFog(short sectnum);
    long scaleAutomapDeltaX(long x);
    long scaleAutomapDeltaY(long y);
    bool createWindow(int width, int height, const char* title);
    void destroy();
    void pump();
    long slopeZ(short sectnum, long x, long y, bool ceiling);
    std::vector<std::vector<int>> collectLoops(short sectnum);
    double area2(const std::vector<Vec2>& p);
    double cross(const Vec2& a, const Vec2& b, const Vec2& c);
    std::vector<int> triangulate(const std::vector<Vec2>& points);
    std::string makeArtName(int fileNum);
    void markTileDirty(short tilenum);
    void markAllTexturesDirty();
    void purgeTextureCache();
    void resetLookupPalettes();
    void installLookupPalette(unsigned char palnum, const unsigned char* table);
    void installIdentityLookupPalette(long palnum);
    void loadLookupDatPalettes();
    bool tileHasArt(short tilenum);
    void ensureFallbackTile(short tilenum);
    bool bindTilePal(short tilenum, unsigned char palnum, bool allowFallback );
    float panningToTexels(short tilenum, unsigned char pan, bool yAxis);
    void calcFloorTex(short tilenum, const sectortype& sec, bool ceiling, long x, long y, float& u, float& v);
    void texFloor(short tilenum, const sectortype& sec, bool ceiling, long x, long y);
    void vertexBuild(long x, long y, long z);
    void renderParallaxSky();
    void renderSectorSurface(short sectnum, bool ceiling);
    bool haveScannedSectors();
    bool sectorScanned(short sectnum);
    void renderWalls(bool transparent);
    void renderSprites();
    void begin3D();
    void renderOpaque();
    void renderMasks();
    void begin2D();
    void end2D();
    long fpOffCompatibility(void* source);
    void drawFpOffOverlayIfDirty();
    void draw2DLine(long x1, long y1, long x2, long y2, unsigned char col);
    bool mostProjectPortal(short sectnum, int wi, BuildMostSpan& out);
    void mostLoadState(const MostState& state);
    int mostCountOpenColumns(const MostState& state);
    bool mostRangeStillVisible(const MostState& state, const BuildMostSpan& span);
    bool mostBuildChildThroughPortal(const MostState& parent, const BuildMostSpan& span, MostState& child);
    void mostCopyState(const MostState& src, MostState& dst);
    bool mostPortalIsCloseToView(int wi);
    bool mostWallIsMaskedPortalPair(int wi);
    void mostInitFullScreen(MostState& state);
    void mostInitFullScreen();
}

namespace buildfile
{
    int osOpenWritePath(const char* path);
    int osOpenAppendPath(const char* path);
    int osReadHandle(int fd, void* buf, long len);
    int osWriteHandle(int fd, const void* buf, long len);
    long osSeekHandle(int fd, long off, int whence);
    int osCloseHandle(int fd);
    int tryOpenDiskReadHandle(const char* filename);
    bool groupEntryExists(const char* filename);
    int openGroupAsDiskCompatibleHandle(const char* filename);
}

