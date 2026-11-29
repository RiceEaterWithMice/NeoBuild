//
// BUILD/gl_2d.cpp
// Split out of the original BUILD.CPP: gl_2d responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
    static int nextPowerOfTwo(int v)
    {
        int p = 1;
        v = max(1, v);
        while (p < v && p < 16384) p <<= 1;
        return p;
    }

    static int fpOffTextureWidth()
    {
#if BUILDGL_FP_OFF_POT_BACKING
        return nextPowerOfTwo(FP_OFF_WIDTH);
#else
        return FP_OFF_WIDTH;
#endif
    }

    static int fpOffTextureHeight()
    {
#if BUILDGL_FP_OFF_POT_BACKING
        return nextPowerOfTwo(FP_OFF_HEIGHT);
#else
        return FP_OFF_HEIGHT;
#endif
    }

    static unsigned char* ensureFpOffBuffer()
    {
        const size_t bytes = static_cast<size_t>(FP_OFF_WIDTH) * static_cast<size_t>(FP_OFF_HEIGHT);

        unsigned char* oldOwned = g.fpOffBuffer.empty() ? nullptr : g.fpOffBuffer.data();
        if (g.fpOffBuffer.size() != bytes)
            g.fpOffBuffer.assign(bytes, 0);

        if (!g.fpOffSource || g.fpOffSource == oldOwned)
            g.fpOffSource = g.fpOffBuffer.data();

        return g.fpOffBuffer.data();
    }

    static long fpOffCompatibility(void* source)
    {
        unsigned char* owned = ensureFpOffBuffer();
        g.fpOffDirtyThisFrame = true;

        // Keep normal FP_OFF(ptr) semantics for callers that already own a
        // 320x200 Duke-style framebuffer, while FP_OFF(NULL) returns this
        // port's owned 320x200 compatibility framebuffer. The upload pass
        // samples FP_OFF_WIDTH bytes per row.
        if (source)
        {
            g.fpOffSource = static_cast<unsigned char*>(source);
            return BUILDGL_PTR_TO_LONG(source);
        }

        g.fpOffSource = owned;
        return BUILDGL_PTR_TO_LONG(owned);
    }

    static void uploadFpOffOverlayTexture()
    {
        if (!g.fpOffDirtyThisFrame) return;

        const int sw = FP_OFF_WIDTH;
        const int sh = FP_OFF_HEIGHT;
        const int tw = fpOffTextureWidth();
        const int th = fpOffTextureHeight();
        const size_t texPixels = static_cast<size_t>(tw) * static_cast<size_t>(th);
        const unsigned char* src = g.fpOffSource ? g.fpOffSource : ensureFpOffBuffer();

        if (g.fpOffRgba.size() != texPixels * 4)
            g.fpOffRgba.assign(texPixels * 4, 0);
        else
            std::memset(g.fpOffRgba.data(), 0, g.fpOffRgba.size());

        for (int y = 0; y < sh; ++y)
        {
            const unsigned char* srow = src + static_cast<size_t>(y) * static_cast<size_t>(sw);
            unsigned char* drow = g.fpOffRgba.data() + (static_cast<size_t>(y) * static_cast<size_t>(tw) * 4);
            for (int x = 0; x < sw; ++x)
            {
                const unsigned char idx = srow[x];
                unsigned char* d = drow + static_cast<size_t>(x) * 4;
                d[0] = static_cast<unsigned char>(static_cast<unsigned char>(palette[idx * 3 + 0]) << 2);
                d[1] = static_cast<unsigned char>(static_cast<unsigned char>(palette[idx * 3 + 1]) << 2);
                d[2] = static_cast<unsigned char>(static_cast<unsigned char>(palette[idx * 3 + 2]) << 2);
                d[3] = 255;
            }
        }

        if (!g.fpOffTexReady)
        {
            glGenTextures(1, &g.fpOffTex);
            g.fpOffTexReady = true;
            g.fpOffTexW = 0;
            g.fpOffTexH = 0;
        }

        glBindTexture(GL_TEXTURE_2D, g.fpOffTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

        if (g.fpOffTexW != tw || g.fpOffTexH != th)
        {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, g.fpOffRgba.data());
            g.fpOffTexW = tw;
            g.fpOffTexH = th;
        }
        else
        {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tw, th, GL_RGBA, GL_UNSIGNED_BYTE, g.fpOffRgba.data());
        }
    }

    static void drawFpOffOverlayIfDirty()
    {
        if (!g.fpOffDirtyThisFrame || !g.ready) return;

        wglMakeCurrent(g.hdc, g.hglrc);
        uploadFpOffOverlayTexture();
        if (!g.fpOffTexReady)
        {
            g.fpOffDirtyThisFrame = false;
            return;
        }

        const float umax = static_cast<float>(FP_OFF_WIDTH) / static_cast<float>(max(1, g.fpOffTexW));
        const float vmax = static_cast<float>(FP_OFF_HEIGHT) / static_cast<float>(max(1, g.fpOffTexH));

        begin2D();
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_FOG);
        glDepthMask(GL_FALSE);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, g.fpOffTex);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

        glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 0.0f);
        glTexCoord2f(umax, 0.0f); glVertex2f(static_cast<float>(max(1, g.w)), 0.0f);
        glTexCoord2f(umax, vmax); glVertex2f(static_cast<float>(max(1, g.w)), static_cast<float>(max(1, g.h)));
        glTexCoord2f(0.0f, vmax); glVertex2f(0.0f, static_cast<float>(max(1, g.h)));
        glEnd();

        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glDepthMask(GL_TRUE);
        end2D();

        g.fpOffDirtyThisFrame = false;
    }

    static void draw2DLine(long x1, long y1, long x2, long y2, unsigned char col)
    {
        begin2D();
        glDisable(GL_TEXTURE_2D);
        glColor3ub(static_cast<GLubyte>(palette[col * 3 + 0] << 2),
            static_cast<GLubyte>(palette[col * 3 + 1] << 2),
            static_cast<GLubyte>(palette[col * 3 + 2] << 2));
        glBegin(GL_LINES);
        glVertex2f(static_cast<float>(x1), static_cast<float>(y1));
        glVertex2f(static_cast<float>(x2), static_cast<float>(y2));
        glEnd();
        glEnable(GL_TEXTURE_2D);
        end2D();
    }



    // -------------------------------------------------------------------------
    // BUILD-style per-column sector visibility clipping.
    //
    // The original software renderer and Polymost do not decide visibility by a
    // plain flood-fill over every nextsector. They keep an upper/lower visible
    // screen span for every column (umost/dmost, or Polymost's VSP equivalent),
    // update those spans as solid wall pieces occlude them, and only recurse
    // through a portal if that portal still has at least one open column.
    // -------------------------------------------------------------------------


} // namespace buildgl
