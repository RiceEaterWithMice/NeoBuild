//
// BUILD/tables.cpp
// Split out of the original BUILD.CPP: tables responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

// -----------------------------------------------------------------------------
// Engine initialization, file/data loading.
// -----------------------------------------------------------------------------
static unsigned char buildgl_to_build6(unsigned char v)
{
    // BUILD palettes are normally 0..63. Accept 0..255 input too.
    return static_cast<unsigned char>((v > 63) ? (v >> 2) : v);
}

static unsigned short buildgl_read_u16le(const unsigned char b[2])
{
    return static_cast<unsigned short>(b[0] | (static_cast<unsigned short>(b[1]) << 8));
}

static void buildgl_make_identity_palookup(char* table, long shades)
{
    if (!table || shades <= 0) return;

    for (long s = 0; s < shades; ++s)
        for (int i = 0; i < 256; ++i)
            table[(s << 8) + i] = static_cast<char>(i);
}

// -----------------------------------------------------------------------------
extern "C" void initksqrt()
{
    for (int i = 0; i < 2048; ++i)
        sintable[i] = static_cast<short>(std::lround(std::sin((i * 2.0 * buildgl::PI) / 2048.0) * 16384.0));

    //    for (int b = 0; b < 16; ++b)
    //        for (int i = 0; i < 64; ++i)
    //            britable[b][i] = static_cast<char>(min(63, (i * (b + 1)) / 16));
}

extern "C" void loadtables()
{
    initksqrt();
    short fil = kopen4load((char*)"tables.dat", 0);
    if (fil >= 0)
    {
        kread(fil, sintable, 2048 * 2);

        kread(fil, radarang, 1280);

        kread(fil, textfont, 1024);
        kread(fil, smalltextfont, 1024);
        kread(fil, britable, 16 * 64);
        kclose(fil);
    }
}
