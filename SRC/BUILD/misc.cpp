//
// BUILD/misc.cpp
// Split out of the original BUILD.CPP: misc responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" int owallmost(short* mostbuf, long, long)
{
    if (mostbuf) std::fill(mostbuf, mostbuf + std::min<long>(xdimen, MAXXDIM), 0);
    return 0;
}
extern "C" int wallmost(short* mostbuf, long, long, char)
{
    if (mostbuf) std::fill(mostbuf, mostbuf + std::min<long>(xdimen, MAXXDIM), 0);
    return 0;
}
extern "C" int initmouse() { return 0; }
extern "C" void getmousevalues(short* mousx, short* mousy, short* bstatus)
{
    if (mousx) *mousx = 0; if (mousy) *mousy = 0; if (bstatus) *bstatus = 0;
}
extern "C" void printscreeninterrupt() {}
extern "C" int krand()
{
    randomseed = randomseed * 27584621 + 1;
    return static_cast<int>((static_cast<unsigned long>(randomseed)) >> 16);
}
extern "C" void stereonextpage() {}
extern "C" void setstereo(long dastereomode) { stereomode = dastereomode ? 0 : 0; }
extern "C" int qloadkvx(long, char*) { return 0; }
extern "C" void drawvox(long, long, long, long, long, long, char, signed char, char, long*, long*) {}
extern "C" void ceilspritescan(long, long) {}
extern "C" void ceilspritehline(long, long) {}
extern "C" void setgotpic(long tilenume)
{
    if ((unsigned long)tilenume >= MAXTILES) return;
    gotpic[tilenume >> 3] |= pow2char[tilenume & 7];
    if (walock[tilenume] < 200) walock[tilenume] = 199;
}

// Full cache1d-compatible cache, timer, and multiplayer/network compatibility.
long cacnum = 0;
cactype cac[BUILDCACHE_MAXOBJECTS] = {};
