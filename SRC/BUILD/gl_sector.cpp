//
// BUILD/gl_sector.cpp
// Split out of the original BUILD.CPP: gl_sector responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
    static void vertexBuild(long x, long y, long z)
    {
        Vec3 v = buildToGl(x, y, z);
        glVertex3f(v.x, v.y, v.z);
    }

    struct FlatTessVertex
    {
        GLdouble pos[3] = {};
        GLfloat uv[2] = {};
    };

    struct FlatTessContext
    {
        std::vector<std::unique_ptr<FlatTessVertex>> owned;
    };

    static FlatTessContext* g_flatTessContext = nullptr;

    static void CALLBACK flatTessBeginCB(GLenum type)
    {
        glBegin(type);
    }

    static void CALLBACK flatTessEndCB()
    {
        glEnd();
    }

    static void CALLBACK flatTessVertexCB(void* data)
    {
        const FlatTessVertex* v = static_cast<const FlatTessVertex*>(data);
        if (!v) return;
        glTexCoord2f(v->uv[0], v->uv[1]);
        glVertex3dv(v->pos);
    }

    static void CALLBACK flatTessCombineCB(GLdouble coords[3], void* vertexData[4], GLfloat weight[4], void** outData)
    {
        if (!g_flatTessContext || !outData) return;

        std::unique_ptr<FlatTessVertex> v(new FlatTessVertex());
        v->pos[0] = coords[0];
        v->pos[1] = coords[1];
        v->pos[2] = coords[2];
        v->uv[0] = 0.0f;
        v->uv[1] = 0.0f;

        for (int i = 0; i < 4; ++i)
        {
            const FlatTessVertex* in = static_cast<const FlatTessVertex*>(vertexData[i]);
            if (!in) continue;
            v->uv[0] += in->uv[0] * weight[i];
            v->uv[1] += in->uv[1] * weight[i];
        }

        *outData = v.get();
        g_flatTessContext->owned.push_back(std::move(v));
    }

    struct SkySelection
    {
        bool valid = false;
        short pic = 0;
        signed char shade = 0;
        char pal = 0;
        short stat = 0;
        unsigned char xpanning = 0;
        unsigned char ypanning = 0;
        bool fromCeiling = true;
    };

    static bool sectorBitIsCurrentlyVisible(short sectnum)
    {
        if (sectnum < 0 || sectnum >= numsectors) return false;

        bool haveMask = false;
        const int nbytes = (numsectors + 7) >> 3;
        for (int i = 0; i < nbytes; ++i)
        {
            if (gotsector[i] != 0)
            {
                haveMask = true;
                break;
            }
        }

        if (!haveMask) return true;
        return (gotsector[sectnum >> 3] & pow2char[sectnum & 7]) != 0;
    }

    static SkySelection selectParallaxSky()
    {
        auto testSector = [](short si, bool ceiling) -> SkySelection
            {
                SkySelection out;
                if (si < 0 || si >= numsectors || !sectorBitIsCurrentlyVisible(si)) return out;
                const sectortype& sec = sector[si];
                const short stat = ceiling ? sec.ceilingstat : sec.floorstat;
                if ((stat & 1) == 0) return out;

                out.valid = true;
                out.pic = ceiling ? sec.ceilingpicnum : sec.floorpicnum;
                out.shade = ceiling ? sec.ceilingshade : sec.floorshade;
                out.pal = ceiling ? sec.ceilingpal : sec.floorpal;
                out.stat = stat;
                out.xpanning = static_cast<unsigned char>(ceiling ? sec.ceilingxpanning : sec.floorxpanning);
                out.ypanning = static_cast<unsigned char>(ceiling ? sec.ceilingypanning : sec.floorypanning);
                out.fromCeiling = ceiling;
                if ((unsigned short)out.pic >= MAXTILES) out.pic = 0;
                if (picanm[out.pic] & 192)
                    out.pic = static_cast<short>(out.pic + animateoffs(out.pic, si));
                return out;
            };

        // Prefer the player's current sector, then fall back to any visible
        // parallaxed surface. This avoids using an unrelated sky from a sector
        // that was loaded but not reached by scansector().
        SkySelection sky = testSector(globalcursectnum, true);
        if (sky.valid) return sky;
        sky = testSector(globalcursectnum, false);
        if (sky.valid) return sky;

        for (short si = 0; si < numsectors; ++si)
        {
            sky = testSector(si, true);
            if (sky.valid) return sky;
            sky = testSector(si, false);
            if (sky.valid) return sky;
        }
        return SkySelection{};
    }

    static short parallaxSkyTile(const SkySelection& sky, int tileSlot)
    {
        const int skyBits = static_cast<int>(min(max(static_cast<long>(pskybits), 0L), 8L));
        const int tileCount = 1 << skyBits;
        if (tileCount <= 1) tileSlot = 0;
        else tileSlot &= (tileCount - 1);

        short pic = static_cast<short>(sky.pic + pskyoff[tileSlot & (MAXPSKYTILES - 1)]);
        if ((unsigned short)pic >= MAXTILES) pic = sky.pic;
        return pic;
    }

    static double positiveMod(double v, double m)
    {
        if (m <= 0.0) return 0.0;
        v = std::fmod(v, m);
        if (v < 0.0) v += m;
        return v;
    }

    static void emitScreenSpaceSkyColumn(const SkySelection& sky, int x0, int x1,
        float u0, float u1, float v0, float v1, short pic)
    {
        if (x1 <= x0) return;
        (void)pic;

        if (sky.stat & 16)
        {
            u0 = 1.0f - u0;
            u1 = 1.0f - u1;
        }
        if (sky.stat & 32)
        {
            v0 = -v0;
            v1 = -v1;
        }

        glBegin(GL_QUADS);
        glTexCoord2f(u0, v0); glVertex2f(static_cast<float>(x0), 0.0f);
        glTexCoord2f(u1, v0); glVertex2f(static_cast<float>(x1), 0.0f);
        glTexCoord2f(u1, v1); glVertex2f(static_cast<float>(x1), static_cast<float>(max(1, g.h)));
        glTexCoord2f(u0, v1); glVertex2f(static_cast<float>(x0), static_cast<float>(max(1, g.h)));
        glEnd();
    }

    static void renderParallaxSky()
    {
        const SkySelection sky = selectParallaxSky();
        if (!sky.valid) return;

        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_FOG);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_BLEND);
        glEnable(GL_TEXTURE_2D);
        glColorShade(sky.shade, 1.0f);

#if BUILDGL_SKY_SCREENSPACE
        // BUILD parallax skies are effectively screen-space: each column samples
        // the sky strip from its viewing angle. A 3D cylinder produces visible UV
        // warping and gives multi-tile psky skies the wrong apparent width.
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        glOrtho(0.0, static_cast<double>(max(1, g.w)), static_cast<double>(max(1, g.h)), 0.0, -1.0, 1.0);

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();

        const int screenW = max(1, g.w);
        const int screenH = max(1, g.h);
        const double aspect = static_cast<double>(screenW) / static_cast<double>(screenH);
        (void)aspect;
        const double horizontalFov = clampDouble(static_cast<double>(BUILDGL_HORIZONTAL_FOV_DEGREES), 45.0, 140.0) * PI / 180.0;
        const double tanHalfFov = std::tan(horizontalFov * 0.5);
        const double yaw = radFromBuildAngle(globalang);

        const int skyBits = static_cast<int>(min(max(static_cast<long>(pskybits), 0L), 8L));
        const int tileCount = 1 << skyBits;

        short firstPic = parallaxSkyTile(sky, 0);
        bindTilePal(firstPic, static_cast<unsigned char>(sky.pal));
        const float firstTileW = static_cast<float>(max(1L, tilesizx[firstPic]));
        const float firstTileH = static_cast<float>(max(1L, tilesizy[firstPic]));

        // Horizontal panning is in texels. The sky position below is measured in
        // whole-sky tiles, so convert texels to a fractional tile offset.
        const double xPanTiles = static_cast<double>(sky.xpanning) / static_cast<double>(max(1.0f, firstTileW));

        auto skyPosForX = [&](double sx) -> double
            {
                const double ndc = (sx / static_cast<double>(screenW)) * 2.0 - 1.0;
                const double colAngle = yaw + std::atan(ndc * tanHalfFov);
                return positiveMod((colAngle / (2.0 * PI)) * static_cast<double>(tileCount) + xPanTiles,
                    static_cast<double>(tileCount));
            };

        const float virtualScaleY = BUILDGL_SKY_VERTICAL_PIXELS / static_cast<float>(screenH);
        const float yScale = clampFloat(static_cast<float>(parallaxyscale) / 65536.0f, 0.125f, 8.0f);
        const float horizonY = static_cast<float>(globalhoriz) * static_cast<float>(screenH) / BUILDGL_SKY_VERTICAL_PIXELS;
        const float yPanPix = static_cast<float>(sky.ypanning) + static_cast<float>(parallaxyoffs) / 65536.0f * firstTileH;
        const float v0 = (((0.0f - horizonY) * virtualScaleY) * yScale + firstTileH * 0.5f + yPanPix) / firstTileH;
        const float v1 = (((static_cast<float>(screenH) - horizonY) * virtualScaleY) * yScale + firstTileH * 0.5f + yPanPix) / firstTileH;

        // One-pixel columns avoid smearing across psky tile boundaries. The cost
        // is tiny for this immediate-mode renderer and matches the old column
        // renderer more closely than a curved sky cylinder.
        short boundSkyPic = -1;
        for (int x = 0; x < screenW; ++x)
        {
            const double p0 = skyPosForX(static_cast<double>(x));
            const double p1 = skyPosForX(static_cast<double>(x + 1));
            const double pm = skyPosForX(static_cast<double>(x) + 0.5);
            const int baseTile = static_cast<int>(std::floor(pm));
            const int tileSlot = (tileCount > 1) ? (baseTile & (tileCount - 1)) : 0;
            short pic = parallaxSkyTile(sky, tileSlot);
            if (pic != boundSkyPic)
            {
                bindTilePal(pic, static_cast<unsigned char>(sky.pal));
                boundSkyPic = pic;
            }

            float u0 = static_cast<float>(p0 - static_cast<double>(baseTile));
            float u1 = static_cast<float>(p1 - static_cast<double>(baseTile));

            // If this 1px strip crosses a tile seam, clamp to the seam instead
            // of letting GL_REPEAT interpolate through the wrong psky tile.
            if (u0 < 0.0f) u0 = 0.0f;
            if (u0 > 1.0f) u0 = 1.0f;
            if (u1 < 0.0f) u1 = 0.0f;
            if (u1 > 1.0f) u1 = 1.0f;

            emitScreenSpaceSkyColumn(sky, x, x + 1, u0, u1, v0, v1, pic);
        }

        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(GL_MODELVIEW);
#else
        const Vec3 eye = buildToGl(globalposx, globalposy, globalposz);
        const float radius = 7000.0f;
        const float yTop = eye.y + 3500.0f;
        const float yBot = eye.y - 3500.0f;
        const int skyBits = static_cast<int>(min(max(static_cast<long>(pskybits), 0L), 8L));
        const int tileCount = 1 << skyBits;
        const int segmentsPerTile = 4;

        const float baseVScale = clampFloat(static_cast<float>(parallaxyscale) / 65536.0f, 0.25f, 4.0f);
        const float vPan = static_cast<float>(parallaxyoffs) / 65536.0f +
            static_cast<float>(globalhoriz - 100) * 0.006f;
        const float v0 = vPan - 0.25f * baseVScale;
        const float v1 = vPan + 1.25f * baseVScale;

        for (int t = 0; t < tileCount; ++t)
        {
            short pic = parallaxSkyTile(sky, t);
            bindTilePal(pic, static_cast<unsigned char>(sky.pal));

            glBegin(GL_QUADS);
            for (int s = 0; s < segmentsPerTile; ++s)
            {
                const double f0 = static_cast<double>(t * segmentsPerTile + s) / static_cast<double>(tileCount * segmentsPerTile);
                const double f1 = static_cast<double>(t * segmentsPerTile + s + 1) / static_cast<double>(tileCount * segmentsPerTile);
                const double a0 = f0 * 2.0 * PI;
                const double a1 = f1 * 2.0 * PI;
                const float u0 = static_cast<float>(s) / static_cast<float>(segmentsPerTile);
                const float u1 = static_cast<float>(s + 1) / static_cast<float>(segmentsPerTile);

                const float x0 = eye.x + static_cast<float>(std::cos(a0)) * radius;
                const float z0 = eye.z + static_cast<float>(std::sin(a0)) * radius;
                const float x1 = eye.x + static_cast<float>(std::cos(a1)) * radius;
                const float z1 = eye.z + static_cast<float>(std::sin(a1)) * radius;

                glTexCoord2f(u0, v0); glVertex3f(x0, yTop, z0);
                glTexCoord2f(u1, v0); glVertex3f(x1, yTop, z1);
                glTexCoord2f(u1, v1); glVertex3f(x1, yBot, z1);
                glTexCoord2f(u0, v1); glVertex3f(x0, yBot, z0);
            }
            glEnd();
        }
#endif

        glDepthMask(GL_TRUE);
        glPopAttrib();
    }

    struct TessLoop
    {
        std::vector<int> walls;
        std::vector<Vec2> pts;
        double area = 0.0;
        bool hole = false;
    };

    static bool samePoint2(const Vec2& a, const Vec2& b)
    {
        return std::fabs(a.x - b.x) < 0.5 && std::fabs(a.y - b.y) < 0.5;
    }

    static bool pointInPoly2D(const Vec2& p, const std::vector<Vec2>& poly)
    {
        bool inside = false;
        const size_t n = poly.size();
        if (n < 3) return false;
        for (size_t i = 0, j = n - 1; i < n; j = i++)
        {
            const Vec2& a = poly[i];
            const Vec2& b = poly[j];
            const bool crosses = ((a.y > p.y) != (b.y > p.y));
            if (!crosses) continue;
            const double xAtY = (b.x - a.x) * (p.y - a.y) / ((b.y - a.y) + 1e-30) + a.x;
            if (p.x < xAtY) inside = !inside;
        }
        return inside;
    }

    static Vec2 loopCentroidApprox(const std::vector<Vec2>& pts)
    {
        Vec2 c{ 0.0, 0.0 };
        if (pts.empty()) return c;
        for (const Vec2& p : pts)
        {
            c.x += p.x;
            c.y += p.y;
        }
        c.x /= static_cast<double>(pts.size());
        c.y /= static_cast<double>(pts.size());
        return c;
    }

    static std::vector<TessLoop> prepareTessLoops(const std::vector<std::vector<int>>& rawLoops)
    {
        std::vector<TessLoop> out;
        out.reserve(rawLoops.size());

        for (const auto& raw : rawLoops)
        {
            TessLoop loop;
            loop.walls.reserve(raw.size());
            loop.pts.reserve(raw.size());

            for (int wi : raw)
            {
                if (wi < 0 || wi >= numwalls) continue;
                Vec2 p{ static_cast<double>(wall[wi].x), static_cast<double>(wall[wi].y) };
                if (!loop.pts.empty() && samePoint2(loop.pts.back(), p))
                    continue;
                loop.walls.push_back(wi);
                loop.pts.push_back(p);
            }

            if (loop.pts.size() >= 2 && samePoint2(loop.pts.front(), loop.pts.back()))
            {
                loop.pts.pop_back();
                loop.walls.pop_back();
            }

            // Drop exactly/near collinear vertices. GLU accepts them most of the
            // time, but the classic E1L1 bathroom has tiny degenerate corners
            // that can make one triangle disappear on some GLU builds.
            bool changed = true;
            while (changed && loop.pts.size() > 3)
            {
                changed = false;
                for (size_t i = 0; i < loop.pts.size(); ++i)
                {
                    const Vec2& a = loop.pts[(i + loop.pts.size() - 1) % loop.pts.size()];
                    const Vec2& b = loop.pts[i];
                    const Vec2& c = loop.pts[(i + 1) % loop.pts.size()];
                    const double cr = cross(a, b, c);
                    const double dot = (b.x - a.x) * (c.x - b.x) + (b.y - a.y) * (c.y - b.y);
                    if (std::fabs(cr) <= 0.01 && dot >= 0.0)
                    {
                        loop.pts.erase(loop.pts.begin() + static_cast<std::ptrdiff_t>(i));
                        loop.walls.erase(loop.walls.begin() + static_cast<std::ptrdiff_t>(i));
                        changed = true;
                        break;
                    }
                }
            }

            if (loop.pts.size() < 3) continue;
            loop.area = area2(loop.pts);
            if (std::fabs(loop.area) < 1.0) continue;
            out.push_back(std::move(loop));
        }

        for (size_t i = 0; i < out.size(); ++i)
        {
            const Vec2 c = loopCentroidApprox(out[i].pts);
            int depth = 0;
            for (size_t j = 0; j < out.size(); ++j)
            {
                if (i == j) continue;
                if (std::fabs(out[j].area) <= std::fabs(out[i].area)) continue;
                if (pointInPoly2D(c, out[j].pts)) ++depth;
            }

            out[i].hole = (depth & 1) != 0;
            const bool wantsPositiveWinding = !out[i].hole;
            const bool hasPositiveWinding = out[i].area > 0.0;
            if (wantsPositiveWinding != hasPositiveWinding)
            {
                std::reverse(out[i].pts.begin(), out[i].pts.end());
                std::reverse(out[i].walls.begin(), out[i].walls.end());
                out[i].area = -out[i].area;
            }
        }

        return out;
    }

    static void renderSectorSurface(short sectnum, bool ceiling)
    {
        if (sectnum < 0 || sectnum >= numsectors) return;
        sectortype& sec = sector[sectnum];
        const short stat = ceiling ? sec.ceilingstat : sec.floorstat;
        if (stat & 1) return; // Parallaxed sky is drawn once as an infinite backdrop.
        applySectorFog(sectnum);

        short pic = ceiling ? sec.ceilingpicnum : sec.floorpicnum;
        if ((unsigned short)pic >= MAXTILES) pic = 0;
        if (picanm[pic] & 192) pic = static_cast<short>(pic + animateoffs(pic, sectnum));
        if ((unsigned short)pic >= MAXTILES) pic = 0;

        const unsigned char palnum = static_cast<unsigned char>(ceiling ? sec.ceilingpal : sec.floorpal);
        bindTilePal(pic, palnum);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        glColorShade((ceiling ? sec.ceilingshade : sec.floorshade));

        auto loops = prepareTessLoops(collectLoops(sectnum));
        if (loops.empty()) return;

        if (loops.size() == 1 && !loops[0].hole)
        {
            // No holes are present, so avoid GLU's occasional dropped triangle
            // behavior on tiny concave/near-collinear BUILD sectors. Ear
            // clipping is deterministic for the common single-loop case; GLU is
            // kept below for true nested-loop sectors where holes matter.
            const std::vector<Vec2>& pts = loops[0].pts;
            std::vector<int> tris = triangulate(pts);
            if (tris.empty())
            {
                for (int i = 1; i + 1 < static_cast<int>(pts.size()); ++i)
                {
                    tris.push_back(0);
                    tris.push_back(i);
                    tris.push_back(i + 1);
                }
            }

            glBegin(GL_TRIANGLES);
            for (size_t i = 0; i + 2 < tris.size(); i += 3)
            {
                int order[3] = { tris[i], tris[i + (ceiling ? 2 : 1)], tris[i + (ceiling ? 1 : 2)] };
                for (int k = 0; k < 3; ++k)
                {
                    int pi = order[k];
                    long x = static_cast<long>(std::llround(pts[pi].x));
                    long y = static_cast<long>(std::llround(pts[pi].y));
                    texFloor(pic, sec, ceiling, x, y);
                    vertexBuild(x, y, slopeZ(sectnum, x, y, ceiling));
                }
            }
            glEnd();
            return;
        }

        GLUtesselator* tess = gluNewTess();
        if (!tess)
        {
            // Conservative fallback: keep the old per-loop ear clipping if GLU
            // tessellation is not available. The normal path below is what fixes
            // nested-loop sectors/holes such as trash bins and counters.
            for (const auto& loop : loops)
            {
                if (loop.hole) continue;
                const std::vector<Vec2>& pts = loop.pts;
                std::vector<int> tris = triangulate(pts);
                if (tris.empty())
                {
                    for (int i = 1; i + 1 < static_cast<int>(pts.size()); ++i)
                    {
                        tris.push_back(0); tris.push_back(i); tris.push_back(i + 1);
                    }
                }

                glBegin(GL_TRIANGLES);
                for (size_t i = 0; i + 2 < tris.size(); i += 3)
                {
                    int order[3] = { tris[i], tris[i + (ceiling ? 2 : 1)], tris[i + (ceiling ? 1 : 2)] };
                    for (int k = 0; k < 3; ++k)
                    {
                        int pi = order[k];
                        long x = static_cast<long>(std::llround(pts[pi].x));
                        long y = static_cast<long>(std::llround(pts[pi].y));
                        texFloor(pic, sec, ceiling, x, y);
                        vertexBuild(x, y, slopeZ(sectnum, x, y, ceiling));
                    }
                }
                glEnd();
            }
            return;
        }

        FlatTessContext ctx;
        ctx.owned.reserve(256);
        g_flatTessContext = &ctx;

        gluTessProperty(tess, GLU_TESS_WINDING_RULE, GLU_TESS_WINDING_ODD);
        // Project tessellation onto the map footprint (X/Z in GL space). BUILD
        // slopes are still represented in vertex Y after tessellation.
        gluTessNormal(tess, 0.0, 1.0, 0.0);
        gluTessCallback(tess, GLU_TESS_BEGIN, reinterpret_cast<void (CALLBACK*)()>(flatTessBeginCB));
        gluTessCallback(tess, GLU_TESS_VERTEX, reinterpret_cast<void (CALLBACK*)()>(flatTessVertexCB));
        gluTessCallback(tess, GLU_TESS_END, reinterpret_cast<void (CALLBACK*)()>(flatTessEndCB));
        gluTessCallback(tess, GLU_TESS_COMBINE, reinterpret_cast<void (CALLBACK*)()>(flatTessCombineCB));

        gluTessBeginPolygon(tess, nullptr);
        for (const auto& loop : loops)
        {
            if (loop.walls.size() < 3) continue;
            gluTessBeginContour(tess);
            for (int wi : loop.walls)
            {
                if (wi < 0 || wi >= numwalls) continue;
                const long x = wall[wi].x;
                const long y = wall[wi].y;
                const long z = slopeZ(sectnum, x, y, ceiling);
                const Vec3 gv = buildToGl(x, y, z);

                std::unique_ptr<FlatTessVertex> tv(new FlatTessVertex());
                tv->pos[0] = static_cast<GLdouble>(gv.x);
                tv->pos[1] = static_cast<GLdouble>(gv.y);
                tv->pos[2] = static_cast<GLdouble>(gv.z);
                calcFloorTex(pic, sec, ceiling, x, y, tv->uv[0], tv->uv[1]);

                FlatTessVertex* raw = tv.get();
                ctx.owned.push_back(std::move(tv));
                gluTessVertex(tess, raw->pos, raw);
            }
            gluTessEndContour(tess);
        }
        gluTessEndPolygon(tess);

        g_flatTessContext = nullptr;
        gluDeleteTess(tess);
    }

} // namespace buildgl
