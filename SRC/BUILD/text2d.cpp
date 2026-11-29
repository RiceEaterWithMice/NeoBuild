//
// BUILD/text2d.cpp
// Split out of the original BUILD.CPP: text2d responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" void printext256(long xpos, long ypos, short col, short backcol, char name[82], char fontsize)
{
    (void)backcol;
    if (!name) return;
    buildgl::begin2D();
    glDisable(GL_TEXTURE_2D);
    unsigned char c = static_cast<unsigned char>(col);
    glColor3ub(palette[c * 3 + 0] << 2, palette[c * 3 + 1] << 2, palette[c * 3 + 2] << 2);
    float x = static_cast<float>(xpos);
    float y = static_cast<float>(ypos);
    float cw = fontsize ? 4.0f : 8.0f;
    for (int i = 0; name[i]; ++i)
    {
        unsigned char ch = static_cast<unsigned char>(name[i]);
        unsigned char* glyph = reinterpret_cast<unsigned char*>((fontsize ? smalltextfont : textfont) + ch * 8);
        for (int gy = 0; gy < 8; ++gy)
        {
            unsigned char bits = glyph[gy];
            for (int gx = 0; gx < static_cast<int>(cw); ++gx)
            {
                if (bits & pow2char[7 - gx])
                {
                    glBegin(GL_QUADS);
                    glVertex2f(x + gx, y + gy); glVertex2f(x + gx + 1, y + gy);
                    glVertex2f(x + gx + 1, y + gy + 1); glVertex2f(x + gx, y + gy + 1);
                    glEnd();
                }
            }
        }
        x += cw;
    }
    glEnable(GL_TEXTURE_2D);
    buildgl::end2D();
}

extern "C" void printext16(long xpos, long ypos, short col, short backcol, char name[82], char fontsize)
{
    printext256(xpos, ypos, col, backcol, name, fontsize);
}

extern "C" void clear2dscreen() { clearallviews(0); }
extern "C" void draw2dgrid(long, long, short, long, short) {}
