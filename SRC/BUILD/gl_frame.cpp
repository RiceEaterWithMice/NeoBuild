//
// BUILD/gl_frame.cpp
// Split out of the original BUILD.CPP: gl_frame responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
    static void begin3D()
    {
        if (!g.ready) createWindow(static_cast<int>(xdim), static_cast<int>(ydim), "Duke Nukem 3D");
        pump();
        wglMakeCurrent(g.hdc, g.hglrc);

        if (g.w <= 0 || g.h <= 0)
            syncClientSize(static_cast<int>(max(1L, xdim)), static_cast<int>(max(1L, ydim)), true);

        int vx = static_cast<int>(windowx1);
        int vy = static_cast<int>(g.h - (windowy1 + max(1L, windowy2 - windowy1 + 1)));
        int vw = static_cast<int>(max(1L, windowx2 - windowx1 + 1));
        int vh = static_cast<int>(max(1L, windowy2 - windowy1 + 1));


        glViewport(static_cast<GLint>(vx), static_cast<GLint>(vy), vw, vh);
        glClearColor(0.02f, 0.025f, 0.035f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        const double aspect = static_cast<double>(vw) / static_cast<double>(max(1, vh));
        const double verticalFov = computeVerticalFovDegrees(aspect);
        const double glNearPlane = max(0.0005, static_cast<double>(BUILDGL_CLOSE_MAP_UNITS) * static_cast<double>(XY_SCALE));
        gluPerspective(verticalFov, aspect, glNearPlane, static_cast<double>(BUILDGL_FAR_PLANE));

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        Vec3 eye = buildToGl(globalposx, globalposy, globalposz);
        double yaw = radFromBuildAngle(globalang);
        double pitch = horizToPitchSlope(globalhoriz, verticalFov);
        Vec3 dir{ static_cast<float>(std::cos(yaw)), static_cast<float>(pitch), static_cast<float>(std::sin(yaw)) };
        gluLookAt(eye.x, eye.y, eye.z,
            eye.x + dir.x, eye.y + dir.y, eye.z + dir.z,
            0.0, 1.0, 0.0);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_TEXTURE_2D);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_FOG);
        glDepthMask(GL_TRUE);
        g.frameActive = true;
        g.opaqueDrawn = false;
        g.maskedDrawn = false;
    }

    static void renderOpaque()
    {
        if (!g.frameActive || g.opaqueDrawn) return;

        renderParallaxSky();

        for (short si = 0; si < numsectors; ++si)
            if (sectorScanned(si))
                renderSectorSurface(si, true);

        for (short si = 0; si < numsectors; ++si)
            if (sectorScanned(si))
                renderSectorSurface(si, false);

        renderWalls(false);
        g.opaqueDrawn = true;
    }

    static void renderMasks()
    {
        if (!g.frameActive || g.maskedDrawn) return;
        renderWalls(true);
        renderSprites();
        g.maskedDrawn = true;
    }

    static void begin2D()
    {
        if (!g.ready) createWindow(static_cast<int>(xdim), static_cast<int>(ydim), "Duke Nukem 3D");
        wglMakeCurrent(g.hdc, g.hglrc);

        glPushAttrib(GL_VIEWPORT_BIT | GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT |
            GL_COLOR_BUFFER_BIT | GL_SCISSOR_BIT);
        glViewport(0, 0, max(1, g.w), max(1, g.h));

        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        glOrtho(0.0, static_cast<double>(g.w), static_cast<double>(g.h), 0.0, -1.0, 1.0);

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();

        glDisable(GL_DEPTH_TEST);
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_ALPHA_TEST);
    }
    static void end2D()
    {
        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();

        glMatrixMode(GL_PROJECTION);
        glPopMatrix();

        glPopAttrib();
    }

} // namespace buildgl
