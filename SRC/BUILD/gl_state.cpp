//
// BUILD/gl_state.cpp
// Split out of the original BUILD.CPP: gl_state responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

// -----------------------------------------------------------------------------
// OpenGL 1.x renderer backend.
// -----------------------------------------------------------------------------
namespace buildgl
{

#ifndef BUILDGL_XY_SCALE_DIVISOR
#define BUILDGL_XY_SCALE_DIVISOR 1024.0f
#endif
#ifndef BUILDGL_Z_SCALE_DIVISOR
    // BUILD stores Z with finer granularity than X/Y. The previous 8192 divisor
    // made vertical distances about 2x too tall compared with sprites and classic
    // Duke3D room proportions. 16384 keeps a 64px, yrepeat-64 sprite near the same
    // GL height as its BUILD Z extent (64*64*4).
#define BUILDGL_Z_SCALE_DIVISOR 16384.0f
#endif
#ifndef BUILDGL_CLOSE_MAP_UNITS
// Keep the renderer close plane in BUILD map units, then convert it to GL
// units for gluPerspective(). A fixed GL near value of 0.05 clips at about
// 51 BUILD XY units when BUILDGL_XY_SCALE_DIVISOR is 1024.
#define BUILDGL_CLOSE_MAP_UNITS 4.0
#endif
#ifndef BUILDGL_FAR_PLANE
#define BUILDGL_FAR_PLANE 10000.0
#endif
#ifndef BUILDGL_HORIZONTAL_FOV_DEGREES
// gluPerspective() wants vertical FOV. Classic BUILD/Duke-style tuning is much
// closer to a ~90 degree horizontal FOV; using 90 as vertical FOV made the view
// show too much ceiling/floor and exaggerated Z.
#define BUILDGL_HORIZONTAL_FOV_DEGREES 90.0
#endif
#ifndef BUILDGL_VERTICAL_FOV_DEGREES
// Set this > 1.0 to override the horizontal-FOV-derived value directly.
#define BUILDGL_VERTICAL_FOV_DEGREES 0.0
#endif
#ifndef BUILDGL_SKY_SCREENSPACE
// Classic BUILD draws parallax skies as a screen-space angular backdrop.
// Keep this enabled unless you explicitly want the old GL cylinder fallback.
#define BUILDGL_SKY_SCREENSPACE 1
#endif
#ifndef BUILDGL_SKY_VERTICAL_PIXELS
// BUILD's original view is 320x200. Use virtual 200px vertical sky math so
// changing the Win32/OpenGL resolution does not stretch the sky texture.
#define BUILDGL_SKY_VERTICAL_PIXELS 200.0f
#endif
#ifndef BUILDGL_FP_OFF_WIDTH
// Duke3D's classic software frame buffer is 320x200.  Override these at
// compile time if your fork really uses a 320x220 compatibility surface.
#define BUILDGL_FP_OFF_WIDTH 320
#endif
#ifndef BUILDGL_FP_OFF_HEIGHT
#define BUILDGL_FP_OFF_HEIGHT 200
#endif
#ifndef BUILDGL_FP_OFF_POT_BACKING
// Keep the visible FP_OFF surface fixed at BUILDGL_FP_OFF_WIDTH x
// BUILDGL_FP_OFF_HEIGHT.  Set this to 1 only for ancient GL drivers that reject
// non-power-of-two GL_TEXTURE_2D uploads; texture coordinates will still crop
// back to the fixed virtual surface.
#define BUILDGL_FP_OFF_POT_BACKING 0
#endif

    static constexpr int FP_OFF_WIDTH = (BUILDGL_FP_OFF_WIDTH > 0) ? BUILDGL_FP_OFF_WIDTH : 320;
    static constexpr int FP_OFF_HEIGHT = (BUILDGL_FP_OFF_HEIGHT > 0) ? BUILDGL_FP_OFF_HEIGHT : 200;
    static constexpr float Z_SCALE = 1.0f / BUILDGL_Z_SCALE_DIVISOR;


    struct GLState
    {
        HWND hwnd = nullptr;
        HDC hdc = nullptr;
        HGLRC hglrc = nullptr;
        int w = 640, h = 480;
        bool ready = false;
        bool quit = false;
        bool frameActive = false;
        bool opaqueDrawn = false;
        bool maskedDrawn = false;
        // Textures are cached per BUILD lookup palette. A tile's source ART
        // data is still loaded once, but palette remaps such as access-card
        // colors, enemy variants, sector tints, and HUD palettes need distinct
        // GL textures because this fixed-function path uploads true RGBA.
        std::array<std::array<GLuint, MAXPALOOKUPS>, MAXTILES> tex{};
        std::array<std::array<unsigned char, MAXPALOOKUPS>, MAXTILES> texReady{};
        std::array<std::array<unsigned char, MAXPALOOKUPS>, MAXTILES> texDirty{};
        std::array<unsigned char, MAXTILES> fallbackTile{};
        std::vector<unsigned char> tileData[MAXTILES];

        // Compatibility path for old code that asks for Duke3D's classic
        // 320x200 linear 8-bit framebuffer through FP_OFF().  When FP_OFF() is
        // called, that fixed virtual surface is considered dirty for this frame,
        // converted through the current BUILD palette, uploaded, and drawn as
        // the last full-screen pass immediately before SwapBuffers().
        std::vector<unsigned char> fpOffBuffer;
        std::vector<unsigned char> fpOffRgba;
        unsigned char* fpOffSource = nullptr;
        GLuint fpOffTex = 0;
        bool fpOffTexReady = false;
        bool fpOffDirtyThisFrame = false;
        int fpOffTexW = 0;
        int fpOffTexH = 0;
    } g;

    void syncClientSize(int width, int height, bool resetView)
    {
        g.w = max(1, width);
        g.h = max(1, height);

        xdim = g.w;
        ydim = g.h;
        bytesperline = xdim;
        imageSize = xdim * ydim;

        for (long y = 0, p = 0; y <= ydim && y <= MAXYDIM; ++y, p += bytesperline)
            ylookup[y] = p;

        if (resetView)
            ::setview(0, 0, xdim - 1, ydim - 1);
    }

    Vec3 buildToGl(long x, long y, long z)
    {
        return Vec3{ static_cast<float>(x) * XY_SCALE, static_cast<float>(-z) * Z_SCALE, static_cast<float>(y) * XY_SCALE };
    }
    double radFromBuildAngle(short ang)
    {
        return (static_cast<double>(ang & 2047) * 2.0 * PI) / 2048.0;
    }
    float shadeFactor(long shade)
    {
        float f = 1.0f - static_cast<float>(shade) / 64.0f;
        if (f < 0.18f) f = 0.18f;
        if (f > 1.25f) f = 1.25f;
        return f;
    }
    void glColorShade(long shade, float alpha = 1.0f)
    {
        const float f = shadeFactor(shade);
        glColor4f(f, f, f, alpha);
    }

    double clampDouble(double v, double lo, double hi)
    {
        return (v < lo) ? lo : ((v > hi) ? hi : v);
    }

    double computeVerticalFovDegrees(double aspect)
    {
        aspect = clampDouble(aspect, 0.10, 10.0);

        const double directVerticalFov = static_cast<double>(BUILDGL_VERTICAL_FOV_DEGREES);
        if (directVerticalFov > 1.0)
            return clampDouble(directVerticalFov, 30.0, 120.0);

        const double horizontalFov = clampDouble(static_cast<double>(BUILDGL_HORIZONTAL_FOV_DEGREES), 45.0, 140.0) * PI / 180.0;
        const double verticalFov = 2.0 * std::atan(std::tan(horizontalFov * 0.5) / aspect);
        return clampDouble(verticalFov * 180.0 / PI, 30.0, 120.0);
    }

    double horizToPitchSlope(long horiz, double verticalFovDegrees)
    {
        // globalhoriz is centered on 100 in the classic 320x200 view. Convert it
        // to a view slope using the actual vertical FOV instead of assuming a
        // 90-degree vertical lens.
        const double halfFovSlope = std::tan((verticalFovDegrees * PI / 180.0) * 0.5);
        return (100.0 - static_cast<double>(horiz)) * (halfFovSlope / 100.0);
    }

    float clampFloat(float v, float lo, float hi)
    {
        return (v < lo) ? lo : ((v > hi) ? hi : v);
    }

    signed char signedPicanmByte(short pic, int shift)
    {
        if ((unsigned short)pic >= MAXTILES) return 0;
        return static_cast<signed char>((picanm[pic] >> shift) & 255);
    }

#ifndef BUILDGL_FOG_DENSITY_DIVISOR
    // The renderer scales BUILD X/Y map units down by 1024 before OpenGL sees them.
    // Fog therefore needs a much stronger world-space density than the previous
    // 262144 divisor. 65536 makes sector visibility changes visible at normal
    // Duke-sized room distances without instantly blanketing default sectors.
#define BUILDGL_FOG_DENSITY_DIVISOR 65536.0f
#endif
#ifndef BUILDGL_FOG_STRENGTH
// Extra user-facing multiplier for quick tuning. Raise to 1.5f/2.0f if you
// want heavier fog globally, or lower it if stock maps become too hazy.
#define BUILDGL_FOG_STRENGTH 1.0f
#endif
#ifndef BUILDGL_FOG_MAX_DENSITY
#define BUILDGL_FOG_MAX_DENSITY 0.45f
#endif
#ifndef BUILDGL_FOG_MODE
// GL_EXP gives visible room-scale falloff; GL_EXP2 was too weak up close with
// this port's scaled coordinates.
#define BUILDGL_FOG_MODE GL_EXP
#endif

    static long combinedVisibilityForSector(short sectnum)
    {
        // sector[].visibility is an 8-bit BUILD visibility modifier, not an
        // absolute fog-density override. A sector value of 0 means normal
        // visibility because the classic factor is (visibility + 16).
        const long baseVisibility = max(0L, visibility);
        unsigned char sectorFactor = 16;

        if (sectnum >= 0 && sectnum < numsectors)
        {
            const int sectorVis = static_cast<signed char>(sector[sectnum].visibility);
            sectorFactor = static_cast<unsigned char>(sectorVis + 16);
        }

        return baseVisibility * static_cast<long>(sectorFactor);
    }

    static float fogDensityForSector(short sectnum)
    {
        const long combinedVisibility = combinedVisibilityForSector(sectnum);
        if (combinedVisibility <= 0) return 0.0f;

        // BUILD map coordinates are scaled down before reaching OpenGL, so the
        // old palette-lookup visibility value must be converted to GL-world
        // density. This default keeps normal Duke visibility visible at room
        // distance while letting sector visibility values noticeably thicken or
        // clear the fog.
        const float density = (static_cast<float>(combinedVisibility) / BUILDGL_FOG_DENSITY_DIVISOR) *
            BUILDGL_FOG_STRENGTH;
        return clampFloat(density, 0.0f, BUILDGL_FOG_MAX_DENSITY);
    }

    void applySectorFog(short sectnum)
    {
        const float density = fogDensityForSector(sectnum);
        if (density <= 0.0f)
        {
            glDisable(GL_FOG);
            return;
        }

        const GLfloat fogColor[4] =
        {
            static_cast<GLfloat>((static_cast<unsigned char>(palette[0]) << 2) / 255.0f),
            static_cast<GLfloat>((static_cast<unsigned char>(palette[1]) << 2) / 255.0f),
            static_cast<GLfloat>((static_cast<unsigned char>(palette[2]) << 2) / 255.0f),
            1.0f
        };
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, BUILDGL_FOG_MODE);
        glFogfv(GL_FOG_COLOR, fogColor);
        glFogf(GL_FOG_DENSITY, density);
        glHint(GL_FOG_HINT, GL_DONT_CARE);
    }

#ifndef BUILDGL_AUTOMAP_VIRTUAL_WIDTH
#define BUILDGL_AUTOMAP_VIRTUAL_WIDTH 320.0
#endif
#ifndef BUILDGL_AUTOMAP_VIRTUAL_HEIGHT
#define BUILDGL_AUTOMAP_VIRTUAL_HEIGHT 200.0
#endif

    long scaleAutomapDeltaX(long x)
    {
        return static_cast<long>(std::lround(
            static_cast<double>(x) * static_cast<double>(max(1, g.w)) / BUILDGL_AUTOMAP_VIRTUAL_WIDTH));
    }

    long scaleAutomapDeltaY(long y)
    {
        return static_cast<long>(std::lround(
            static_cast<double>(y) * static_cast<double>(max(1, g.h)) / BUILDGL_AUTOMAP_VIRTUAL_HEIGHT));
    }




} // namespace buildgl
