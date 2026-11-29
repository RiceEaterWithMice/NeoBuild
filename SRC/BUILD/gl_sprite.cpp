//
// BUILD/gl_sprite.cpp
// Split out of the original BUILD.CPP: gl_sprite responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
    static void drawSpriteQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, bool xflip, bool yflip)
    {
        const float u0 = xflip ? 1.0f : 0.0f;
        const float u1 = xflip ? 0.0f : 1.0f;
        const float v0 = yflip ? 1.0f : 0.0f;
        const float v1 = yflip ? 0.0f : 1.0f;
        glBegin(GL_QUADS);
        glTexCoord2f(u0, v0); glVertex3f(a.x, a.y, a.z);
        glTexCoord2f(u1, v0); glVertex3f(b.x, b.y, b.z);
        glTexCoord2f(u1, v1); glVertex3f(c.x, c.y, c.z);
        glTexCoord2f(u0, v1); glVertex3f(d.x, d.y, d.z);
        glEnd();
    }

#ifndef BUILDGL_FLOOR_SPRITE_DEPTH_BIAS
    // Floor-aligned sprites are often placed exactly on a floor/ceiling plane. A
    // tiny upward bias prevents coplanar z fighting and keeps effects such as fire
    // decals from disappearing into the surface while remaining visually invisible.
#define BUILDGL_FLOOR_SPRITE_DEPTH_BIAS 0.0015f
#endif

    static void renderSprites()
    {
        struct Item
        {
            spritetype s;
            int listIndex = 0;
            double dist2 = 0.0;
        };

        std::vector<Item> items;
        items.reserve(MAXSPRITESONSCREEN);

        const bool frameHasScanMask = haveScannedSectors();
        const bool useTspriteList = frameHasScanMask || (spritesortcnt > 0);

        auto addSprite = [&](const spritetype& s, int listIndex)
            {
                if (s.sectnum < 0 || s.sectnum >= numsectors) return;
                if (!sectorScanned(s.sectnum)) return;
                if (s.xrepeat == 0 || s.yrepeat == 0) return;
                if ((s.cstat & 0x8000) && !showinvisibility) return;

                const double dx = static_cast<double>(s.x - globalposx);
                const double dy = static_cast<double>(s.y - globalposy);
                items.push_back(Item{ s, listIndex, dx * dx + dy * dy });
            };

        if (useTspriteList)
        {
            const long n = min<long>(spritesortcnt, MAXSPRITESONSCREEN);
            for (long i = 0; i < n; ++i)
                addSprite(tsprite[i], static_cast<int>(i));
        }
        else
        {
            // Direct compatibility entry points can call drawsprite()/drawmasks()
            // without scansector() having populated tsprite[]. In that case only,
            // fall back to raw map sprites.
            for (int i = 0; i < MAXSPRITES; ++i)
            {
                if (sprite[i].sectnum < 0 || sprite[i].sectnum >= numsectors) continue;
                spritetype raw = sprite[i];
                raw.owner = static_cast<short>(i);
                addSprite(raw, i);
            }
        }

        std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.dist2 > b.dist2; });

        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER, 0.05f);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        for (const Item& it : items)
        {
            const spritetype& s = it.s;
            short pic = s.picnum;
            if ((unsigned short)pic >= MAXTILES) pic = 0;
            const short ownerForAnim = (s.owner >= 0) ? s.owner : static_cast<short>(it.listIndex);
            if (picanm[pic] & 192)
                pic = static_cast<short>(pic + animateoffs(pic, static_cast<short>(ownerForAnim + 32768)));
            if ((unsigned short)pic >= MAXTILES) pic = 0;
            if (!bindTilePal(pic, static_cast<unsigned char>(s.pal), false))
                continue;

            const float tw = static_cast<float>(max(1L, tilesizx[pic]));
            const float th = static_cast<float>(max(1L, tilesizy[pic]));
            const float width = tw * static_cast<float>(s.xrepeat) / 4096.0f;
            const float height = th * static_cast<float>(s.yrepeat) / 4096.0f;

            const bool xflip = (s.cstat & 4) != 0;
            const bool yflip = (s.cstat & 8) != 0;
            const float xoff = (static_cast<float>(s.xoffset) + static_cast<float>(signedPicanmByte(pic, 8))) *
                static_cast<float>(s.xrepeat) / 4096.0f * (xflip ? -1.0f : 1.0f);
            const float yoff = (static_cast<float>(s.yoffset) + static_cast<float>(signedPicanmByte(pic, 16))) *
                static_cast<float>(s.yrepeat) / 4096.0f * (yflip ? -1.0f : 1.0f);

            const bool trans = (s.cstat & 2) != 0;
            applySectorFog(s.sectnum);
            glColorShade(s.shade, trans ? 0.55f : 1.0f);

            Vec3 c = buildToGl(s.x, s.y, s.z);
            int mode = s.cstat & 48;

            if (mode == 0)
            {
                const double a = radFromBuildAngle(globalang);
                const Vec3 right{ static_cast<float>(-std::sin(a)), 0.0f, static_cast<float>(std::cos(a)) };
                if ((s.cstat & 128) == 0) c.y += height * 0.5f;
                c.x += right.x * xoff;
                c.z += right.z * xoff;
                // BUILD yoffset/picanm y-center is subtracted from the sprite's
                // Z in map space. Since GL Y is -Z, the visual offset must be
                // added here. The old sign pushed positive-offset effects down
                // into floors, which is why some fire sprites looked buried or
                // disappeared.
                c.y += yoff;

                const float hw = width * 0.5f, hh = height * 0.5f;
                Vec3 p0{ c.x - right.x * hw, c.y + hh, c.z - right.z * hw };
                Vec3 p1{ c.x + right.x * hw, c.y + hh, c.z + right.z * hw };
                Vec3 p2{ c.x + right.x * hw, c.y - hh, c.z + right.z * hw };
                Vec3 p3{ c.x - right.x * hw, c.y - hh, c.z - right.z * hw };
                drawSpriteQuad(p0, p1, p2, p3, xflip, yflip);
            }
            else if (mode == 16)
            {
                const double a = radFromBuildAngle(s.ang);
                // BUILD wall sprites use the angle as the facing/normal; the
                // textured span is perpendicular to that normal. The previous
                // GL path used the normal as the horizontal span, rotating wall
                // sprites 90 degrees in maps.
                const Vec3 right{ static_cast<float>(-std::sin(a)), 0.0f, static_cast<float>(std::cos(a)) };
                if ((s.cstat & 128) == 0) c.y += height * 0.5f;
                c.x += right.x * xoff;
                c.z += right.z * xoff;
                // BUILD yoffset/picanm y-center is subtracted from the sprite's
                // Z in map space. Since GL Y is -Z, the visual offset must be
                // added here. The old sign pushed positive-offset effects down
                // into floors, which is why some fire sprites looked buried or
                // disappeared.
                c.y += yoff;

                const float hw = width * 0.5f, hh = height * 0.5f;
                Vec3 p0{ c.x - right.x * hw, c.y + hh, c.z - right.z * hw };
                Vec3 p1{ c.x + right.x * hw, c.y + hh, c.z + right.z * hw };
                Vec3 p2{ c.x + right.x * hw, c.y - hh, c.z + right.z * hw };
                Vec3 p3{ c.x - right.x * hw, c.y - hh, c.z - right.z * hw };
                drawSpriteQuad(p0, p1, p2, p3, xflip, yflip);
            }
            else if (mode == 32)
            {
                const double a = radFromBuildAngle(s.ang);
                const Vec3 right{ static_cast<float>(std::cos(a)), 0.0f, static_cast<float>(std::sin(a)) };
                const Vec3 forward{ static_cast<float>(-std::sin(a)), 0.0f, static_cast<float>(std::cos(a)) };
                c.x += right.x * xoff + forward.x * yoff;
                c.z += right.z * xoff + forward.z * yoff;
                c.y += BUILDGL_FLOOR_SPRITE_DEPTH_BIAS;

                const float hw = width * 0.5f, hd = height * 0.5f;
                Vec3 p0{ c.x - right.x * hw - forward.x * hd, c.y, c.z - right.z * hw - forward.z * hd };
                Vec3 p1{ c.x + right.x * hw - forward.x * hd, c.y, c.z + right.z * hw - forward.z * hd };
                Vec3 p2{ c.x + right.x * hw + forward.x * hd, c.y, c.z + right.z * hw + forward.z * hd };
                Vec3 p3{ c.x - right.x * hw + forward.x * hd, c.y, c.z - right.z * hw + forward.z * hd };
                drawSpriteQuad(p0, p1, p2, p3, xflip, yflip);
            }
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

} // namespace buildgl
