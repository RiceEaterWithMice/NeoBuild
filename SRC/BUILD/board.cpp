//
// BUILD/board.cpp
// Split out of the original BUILD.CPP: board responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" int loadboard(char* filename, long* daposx, long* daposy, long* daposz, short* daang, short* dacursectnum)
{
    if (!filename) return -1;
    char searchfirst = 0;
    size_t namelen = std::strlen(filename);
    if (namelen > 0 && static_cast<unsigned char>(filename[namelen - 1]) == 255)
    {
        filename[namelen - 1] = 0;
        searchfirst = 1;
    }
    short fil = kopen4load(filename, searchfirst);
    if (fil < 0) { mapversion = 7; return -1; }

    kread(fil, &mapversion, 4);
    if (mapversion != 7) { kclose(fil); return -1; }

    initspritelists();
    std::memset(show2dsector, 0, sizeof(show2dsector));
    std::memset(show2dwall, 0, sizeof(show2dwall));
    std::memset(show2dsprite, 0, sizeof(show2dsprite));

    kread(fil, daposx, 4);
    kread(fil, daposy, 4);
    kread(fil, daposz, 4);
    kread(fil, daang, 2);
    kread(fil, dacursectnum, 2);

    kread(fil, &numsectors, 2);
    if (numsectors < 0 || numsectors > MAXSECTORS) { kclose(fil); return -1; }
    kread(fil, sector, sizeof(sectortype) * numsectors);

    kread(fil, &numwalls, 2);
    if (numwalls < 0 || numwalls > MAXWALLS) { kclose(fil); return -1; }
    kread(fil, wall, sizeof(walltype) * numwalls);

    short numsprites = 0;
    kread(fil, &numsprites, 2);
    if (numsprites < 0 || numsprites > MAXSPRITES) { kclose(fil); return -1; }
    for (short i = 0; i < numsprites; ++i)
    {
        kread(fil, &sprite[i], sizeof(spritetype));
        short s = insertsprite(sprite[i].sectnum, sprite[i].statnum);
        if (s >= 0 && s != i) sprite[s] = sprite[i];
    }

    if (dacursectnum) updatesector(*daposx, *daposy, dacursectnum);
    kclose(fil);
    return 0;
}

extern "C" int saveboard(char* filename, long* daposx, long* daposy, long* daposz, short* daang, short* dacursectnum)
{
    if (!filename) return -1;
    FILE* f = std::fopen(filename, "wb");
    if (!f) return -1;
    mapversion = 7;
    std::fwrite(&mapversion, 4, 1, f);
    std::fwrite(daposx, 4, 1, f);
    std::fwrite(daposy, 4, 1, f);
    std::fwrite(daposz, 4, 1, f);
    std::fwrite(daang, 2, 1, f);
    std::fwrite(dacursectnum, 2, 1, f);
    std::fwrite(&numsectors, 2, 1, f);
    std::fwrite(sector, sizeof(sectortype), numsectors, f);
    std::fwrite(&numwalls, 2, 1, f);
    std::fwrite(wall, sizeof(walltype), numwalls, f);

    short numsprites = 0;
    for (int st = 0; st < MAXSTATUS; ++st)
        for (short i = headspritestat[st]; i >= 0; i = nextspritestat[i]) ++numsprites;
    std::fwrite(&numsprites, 2, 1, f);
    for (int st = 0; st < MAXSTATUS; ++st)
        for (short i = headspritestat[st]; i >= 0; i = nextspritestat[i])
            std::fwrite(&sprite[i], sizeof(spritetype), 1, f);
    std::fclose(f);
    return 0;
}

// -----------------------------------------------------------------------------
// Rendering entry points: original names, OpenGL-injected bodies.
// -----------------------------------------------------------------------------
#ifdef FP_OFF
#undef FP_OFF
#endif
extern "C" long FP_OFF(void* source)
{
    return buildgl::fpOffCompatibility(source);
}

extern "C" long BUILDGL_FP_OFF_BUFFER()
{
    return buildgl::fpOffCompatibility(nullptr);
}
