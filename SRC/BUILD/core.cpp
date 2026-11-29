//
// BUILD/core.cpp
// Split out of the original BUILD.CPP: core responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

short numsectors = 0, numwalls = 0;
long numtiles = MAXTILES;
sectortype sector[MAXSECTORS] = {};
walltype wall[MAXWALLS] = {};
spritetype sprite[MAXSPRITES] = {};
spritetype tsprite[MAXSPRITESONSCREEN] = {};

short headspritesect[MAXSECTORS + 1] = {};
short prevspritesect[MAXSPRITES] = {};
short nextspritesect[MAXSPRITES] = {};
short headspritestat[MAXSTATUS + 1] = {};
short prevspritestat[MAXSPRITES] = {};
short nextspritestat[MAXSPRITES] = {};

long xdim = 640, ydim = 480, bytesperline = 640, imageSize = 640 * 480;
long windowx1 = 0, windowy1 = 0, windowx2 = 639, windowy2 = 479;
short startumost[MAXXDIM] = {}, startdmost[MAXXDIM] = {};
long ylookup[MAXYDIM + 1] = {};
long frameplace = 0, pageoffset = 0, qsetmode = 0;
char vidoption = 1;
long numpages = 1, maxpages = 1;
long activepage = 0, visualpage = 0, numframes = 0;
volatile long totalclock = 0;
long randomseed = 17;
long beforedrawrooms = 1, totalarea = 0, transarea = 0;
char automapping = 0, showinvisibility = 0;
long visibility = 512, parallaxvisibility = 512;
char parallaxtype = 2;
long parallaxyoffs = 0, parallaxyscale = 65536;
short pskyoff[MAXPSKYTILES] = {};
short pskybits = 0;

short tilesizx[MAXTILES] = {}, tilesizy[MAXTILES] = {};
long picanm[MAXTILES] = {};
long waloff[MAXTILES] = {};
char walock[MAXTILES] = {};
char gotpic[(MAXTILES + 7) >> 3] = {};
char picsiz[MAXTILES] = {};
char tilefilenum[MAXTILES] = {};
long tilefileoffs[MAXTILES] = {};
long artversion = 1, mapversion = 7, artsize = 0, cachesize = 0;

unsigned char palette[768] = {};
unsigned char basepalette[768] = {};
bool basepalettevalid = false;
char* palookup[MAXPALOOKUPS] = {};
short numpalookups = 32;
char* transluc = nullptr;
char paletteloaded = 0;
unsigned char britable[16][64] = {};
char textfont[1024] = {};
char smalltextfont[1024] = {};

short sintable[2048] = {};
short radarang[1280 * 2] = { };
char show2dsector[(MAXSECTORS + 7) >> 3] = {};
char show2dwall[(MAXWALLS + 7) >> 3] = {};
char show2dsprite[(MAXSPRITES + 7) >> 3] = {};
char gotsector[(MAXSECTORS + 7) >> 3] = {};
long spritesortcnt = 0;

short searchit = 0;
long searchx = -1, searchy = 0;
short searchsector = -1, searchwall = -1, searchstat = -1;

long globalposx = 0, globalposy = 0, globalposz = 0, globalhoriz = 100;
short globalang = 0, globalcursectnum = 0;
long cosglobalang = 0, singlobalang = 0;
long cosviewingrangeglobalang = 0, sinviewingrangeglobalang = 0;
long xyaspect = 65536, yxaspect = 65536, viewingrange = 65536, viewingrangerecip = 65536;
long xdimen = 640, ydimen = 480, halfxdimen = 320, xdimenrecip = 0, xdimenscale = 65536, xdimscale = 65536;
long globalpicnum = 0, globalpal = 0, globalshade = 0, globalorientation = 0;
long globalxpanning = 0, globalypanning = 0, globalyscale = 0, globalzd = 0, globalshiftval = 0;
long globvis = 0, globalvisibility = 512, globalhisibility = 512, globalpisibility = 512, globalcisibility = 512;
long wx1 = 0, wy1 = 0, wx2 = 0, wy2 = 0, viewoffset = 0;

long stereowidth = 23040, stereopixelwidth = 28, ostereopixelwidth = -1;
volatile long stereomode = 0, whiteband = 0, blackband = 0;
volatile char oa1 = 0, o3c2 = 0, ortca = 0, ortcb = 0, overtbits = 0, laststereoint = 0;
long voxoff[MAXVOXELS][MAXVOXMIPS] = {};
long voxlock[MAXVOXELS][MAXVOXMIPS] = {};

// Extra Duke3D/game-side globals that older modules often expect from the
// engine/platform layer.
char numenvsnds = 0;
char inputloc = 0;
char vgacompatible = 1;
char cachedebug = 0;


// Forward declarations for original engine entry points used before their bodies.
extern "C" {
    void loadtile(short tilenume);
    int animateoffs(short tilenum, short fakevar);
    void initspritelists();
    short insertsprite(short sectnum, short statnum);
    short insertspritesect(short sectnum);
    short insertspritestat(short statnum);
    int deletesprite(short spritenum);
    int deletespritesect(short deleteme);
    int deletespritestat(short deleteme);
    void updatesector(long x, long y, short* sectnum);
    int inside(long x, long y, short sectnum);
    void setview(long x1, long y1, long x2, long y2);
    void setaspect(long daxrange, long daaspect);
    void scansector(short sectnum);
    void drawalls(long bunch);
    void drawmasks();
    void nextpage();
    long getceilzofslope(short sectnum, long dax, long day);
    long getflorzofslope(short sectnum, long dax, long day);
    void getzsofslope(short sectnum, long dax, long day, long* ceilz, long* florz);
    int getangle(long xvect, long yvect);
    void dorotatesprite(long sx, long sy, long z, short a, short picnum, signed char dashade, char dapalnum, char dastat, long cx1, long cy1, long cx2, long cy2);
    int lintersect(long x1, long y1, long z1, long x2, long y2, long z2, long x3, long y3, long x4, long y4, long* intx, long* inty, long* intz);
    int rintersect(long x1, long y1, long z1, long vx, long vy, long vz, long x3, long y3, long x4, long y4, long* intx, long* inty, long* intz);
    int clipinsidebox(long x, long y, short wallnum, long walldist);
    void agecache();
}
void faketimerhandler();

// Internal renderer globals retained from the original names where useful.
short umost[MAXXDIM] = {}, dmost[MAXXDIM] = {};
static short uplc[MAXXDIM] = {}, dplc[MAXXDIM] = {};
static short uwall[MAXXDIM] = {}, dwall[MAXXDIM] = {};
static long swall[MAXXDIM] = {}, lwall[MAXXDIM + 4] = {};
short maskwall[MAXWALLSB] = {};
long maskwallcnt = 0;
static spritetype* tspriteptr[MAXSPRITESONSCREEN] = {};
static long spritesx[MAXSPRITESONSCREEN] = {}, spritesy[MAXSPRITESONSCREEN + 1] = {}, spritesz[MAXSPRITESONSCREEN] = {};
static short sectorborder[256] = {};
static short sectorbordercnt = 0;
linetype clipit[MAXCLIPNUM] = {};
short clipobjectval[MAXCLIPNUM] = {};
short clipsectorlist[MAXCLIPNUM] = {};
short clipnum = 0, clipsectnum = 0;
short hitwalls[4] = {};
long clipmoveboxtracenum = 3;
long hitscangoalx = (1 << 29) - 1, hitscangoaly = (1 << 29) - 1;
long curbrightness = 0;
long lastageclock = 0;
static long capturecount = 0;
static bool g_mouseInit = false;
static POINT g_lastMousePoint = { 0, 0 };
char artfilename[260] = "tiles000.art";
long numtilefiles = 0;
static short artfil = -1;
long inpreparemirror = 0, mirrorsx1 = 0, mirrorsx2 = 0, mirrorsy1 = 0, mirrorsy2 = 0;
long pointhighlight = -1, linehighlight = -1, highlightcnt = 0, editstatus = 0;
long permanentupdate = 0, buffermode = 0, origbuffermode = 0, validmodecnt = 0;

// -----------------------------------------------------------------------------
// Fixed-point and utility replacements for old pragmas/Watcom asm.
// -----------------------------------------------------------------------------
static inline long klabs(long v) { return v < 0 ? -v : v; }
static inline long ksgn(long v) { return (v > 0) - (v < 0); }

static inline long scale(long a, long b, long c)
{
    if (c == 0) return 0;
    return static_cast<long>((static_cast<std::int64_t>(a) * static_cast<std::int64_t>(b)) / c);
}
static inline long mulscale(long a, long b, long shift)
{
    return static_cast<long>((static_cast<std::int64_t>(a) * static_cast<std::int64_t>(b)) >> shift);
}
static inline long divscale(long a, long b, long shift)
{
    if (b == 0) return 0;
    return static_cast<long>((static_cast<std::int64_t>(a) << shift) / b);
}
#define DEF_MULSCALE(N) static inline long mulscale##N(long a, long b){ return static_cast<long>((static_cast<std::int64_t>(a)*static_cast<std::int64_t>(b)) >> (N)); }
#define DEF_DMULSCALE(N) static inline long dmulscale##N(long a,long b,long c,long d){ return static_cast<long>(((static_cast<std::int64_t>(a)*b)+(static_cast<std::int64_t>(c)*d)) >> (N)); }
#define DEF_DIVSCALE(N) static inline long divscale##N(long a,long b){ if(!b) return 0; return static_cast<long>((static_cast<std::int64_t>(a) << (N)) / b); }
DEF_MULSCALE(1) DEF_MULSCALE(2) DEF_MULSCALE(3) DEF_MULSCALE(4) DEF_MULSCALE(5) DEF_MULSCALE(6) DEF_MULSCALE(7) DEF_MULSCALE(8)
DEF_MULSCALE(9) DEF_MULSCALE(10) DEF_MULSCALE(11) DEF_MULSCALE(12) DEF_MULSCALE(13) DEF_MULSCALE(14) DEF_MULSCALE(15) DEF_MULSCALE(16)
DEF_MULSCALE(17) DEF_MULSCALE(18) DEF_MULSCALE(19) DEF_MULSCALE(20) DEF_MULSCALE(21) DEF_MULSCALE(22) DEF_MULSCALE(23) DEF_MULSCALE(24)
DEF_MULSCALE(25) DEF_MULSCALE(26) DEF_MULSCALE(27) DEF_MULSCALE(28) DEF_MULSCALE(29) DEF_MULSCALE(30) DEF_MULSCALE(31) DEF_MULSCALE(32)
DEF_DMULSCALE(2) DEF_DMULSCALE(3) DEF_DMULSCALE(4) DEF_DMULSCALE(5) DEF_DMULSCALE(6) DEF_DMULSCALE(8) DEF_DMULSCALE(9) DEF_DMULSCALE(10)
DEF_DMULSCALE(12) DEF_DMULSCALE(14) DEF_DMULSCALE(15) DEF_DMULSCALE(16) DEF_DMULSCALE(17) DEF_DMULSCALE(24) DEF_DMULSCALE(25) DEF_DMULSCALE(28) DEF_DMULSCALE(32)
DEF_DIVSCALE(12) DEF_DIVSCALE(14) DEF_DIVSCALE(15) DEF_DIVSCALE(16) DEF_DIVSCALE(18) DEF_DIVSCALE(19) DEF_DIVSCALE(20) DEF_DIVSCALE(24) DEF_DIVSCALE(28) DEF_DIVSCALE(30) DEF_DIVSCALE(32)
#undef DEF_MULSCALE
#undef DEF_DMULSCALE
#undef DEF_DIVSCALE

char pow2char[8] = { 1,2,4,8,16,32,64,128 };
long pow2long[32] =
{
    1L,2L,4L,8L,16L,32L,64L,128L,256L,512L,1024L,2048L,4096L,8192L,16384L,32768L,
    65536L,131072L,262144L,524288L,1048576L,2097152L,4194304L,8388608L,
    16777216L,33554432L,67108864L,134217728L,268435456L,536870912L,1073741824L,2147483647L
};

static void buildgl_clearbufbyte(void* dst, long count, long value)
{
    if (!dst || count <= 0) return;
    std::memset(dst, static_cast<unsigned char>(value & 255), static_cast<size_t>(count));
}
static void buildgl_clearbuf(void* dst, long count, long value)
{
    if (!dst || count <= 0) return;
    auto* p = static_cast<long*>(dst);
    for (long i = 0; i < count; ++i) p[i] = value;
}
static void buildgl_copybufbyte(const void* src, void* dst, long count)
{
    if (!src || !dst || count <= 0) return;
    std::memcpy(dst, src, static_cast<size_t>(count));
}
static void buildgl_copybuf(const void* src, void* dst, long count)
{
    if (!src || !dst || count <= 0) return;
    std::memcpy(dst, src, static_cast<size_t>(count) * sizeof(long));
}

extern "C" void clearbufbyte(long dst, long count, long value)
{
    buildgl_clearbufbyte(reinterpret_cast<void*>(static_cast<std::intptr_t>(dst)), count, value);
}
extern "C" void clearbuf(long dst, long count, long value)
{
    buildgl_clearbuf(reinterpret_cast<void*>(static_cast<std::intptr_t>(dst)), count, value);
}
extern "C" void copybufbyte(long src, long dst, long count)
{
    buildgl_copybufbyte(reinterpret_cast<const void*>(static_cast<std::intptr_t>(src)),
        reinterpret_cast<void*>(static_cast<std::intptr_t>(dst)), count);
}
extern "C" void copybuf(long src, long dst, long count)
{
    buildgl_copybuf(reinterpret_cast<const void*>(static_cast<std::intptr_t>(src)),
        reinterpret_cast<void*>(static_cast<std::intptr_t>(dst)), count);
}
static void swaplong(long* a, long* b) { long t = *a; *a = *b; *b = t; }
static void swapshort(short* a, short* b) { short t = *a; *a = *b; *b = t; }

extern "C" void* kmalloc(size_t size) { return std::malloc(size); }
extern "C" void kfree(void* buffer) { std::free(buffer); }
extern "C" void* kkmalloc(size_t size) { return std::malloc(size); }
extern "C" void kkfree(void* buffer) { std::free(buffer); }

// GRP-aware file table compatible with old kopen/kread style calls.
//
// BUILD GRP archives use this layout:
//   12 bytes: "KenSilverman"
//    4 bytes: little-endian number of files
//   repeated directory entries: 12-byte filename + 4-byte size
//   then each file payload concatenated in directory order.
//
// kopen4load() searches loose files first, then all mounted GRP files from newest
// to oldest. This makes local files override packaged assets while still letting
