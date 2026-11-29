//
// BUILD/sprites.cpp
// Split out of the original BUILD.CPP: sprites responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

extern "C" void initspritelists()
{
    for (int i = 0; i < MAXSECTORS; ++i) headspritesect[i] = -1;
    headspritesect[MAXSECTORS] = 0;
    for (int i = 0; i < MAXSPRITES; ++i)
    {
        prevspritesect[i] = static_cast<short>(i - 1);
        nextspritesect[i] = static_cast<short>(i + 1);
        sprite[i].sectnum = MAXSECTORS;
    }
    prevspritesect[0] = -1; nextspritesect[MAXSPRITES - 1] = -1;

    for (int i = 0; i < MAXSTATUS; ++i) headspritestat[i] = -1;
    headspritestat[MAXSTATUS] = 0;
    for (int i = 0; i < MAXSPRITES; ++i)
    {
        prevspritestat[i] = static_cast<short>(i - 1);
        nextspritestat[i] = static_cast<short>(i + 1);
        sprite[i].statnum = MAXSTATUS;
    }
    prevspritestat[0] = -1; nextspritestat[MAXSPRITES - 1] = -1;
}

extern "C" short insertspritesect(short sectnum)
{
    if (sectnum < 0 || sectnum >= MAXSECTORS || headspritesect[MAXSECTORS] < 0) return -1;
    short blank = headspritesect[MAXSECTORS];
    headspritesect[MAXSECTORS] = nextspritesect[blank];
    if (headspritesect[MAXSECTORS] >= 0) prevspritesect[headspritesect[MAXSECTORS]] = -1;
    prevspritesect[blank] = -1;
    nextspritesect[blank] = headspritesect[sectnum];
    if (headspritesect[sectnum] >= 0) prevspritesect[headspritesect[sectnum]] = blank;
    headspritesect[sectnum] = blank;
    sprite[blank].sectnum = sectnum;
    return blank;
}

extern "C" short insertspritestat(short statnum)
{
    if (statnum < 0 || statnum >= MAXSTATUS || headspritestat[MAXSTATUS] < 0) return -1;
    short blank = headspritestat[MAXSTATUS];
    headspritestat[MAXSTATUS] = nextspritestat[blank];
    if (headspritestat[MAXSTATUS] >= 0) prevspritestat[headspritestat[MAXSTATUS]] = -1;
    prevspritestat[blank] = -1;
    nextspritestat[blank] = headspritestat[statnum];
    if (headspritestat[statnum] >= 0) prevspritestat[headspritestat[statnum]] = blank;
    headspritestat[statnum] = blank;
    sprite[blank].statnum = statnum;
    return blank;
}

extern "C" short insertsprite(short sectnum, short statnum)
{
    // Preserve the original BUILD assumption: sector and status free lists are
    // kept in lock-step, so both insertions consume the same sprite slot.
    short st = insertspritestat(statnum);
    short ss = insertspritesect(sectnum);
    if (st < 0 || ss < 0) return -1;
    return ss;
}

extern "C" int deletespritesect(short deleteme)
{
    if (deleteme < 0 || deleteme >= MAXSPRITES || sprite[deleteme].sectnum == MAXSECTORS) return -1;
    short sectnum = sprite[deleteme].sectnum;
    if (headspritesect[sectnum] == deleteme) headspritesect[sectnum] = nextspritesect[deleteme];
    if (prevspritesect[deleteme] >= 0) nextspritesect[prevspritesect[deleteme]] = nextspritesect[deleteme];
    if (nextspritesect[deleteme] >= 0) prevspritesect[nextspritesect[deleteme]] = prevspritesect[deleteme];
    if (headspritesect[MAXSECTORS] >= 0) prevspritesect[headspritesect[MAXSECTORS]] = deleteme;
    prevspritesect[deleteme] = -1;
    nextspritesect[deleteme] = headspritesect[MAXSECTORS];
    headspritesect[MAXSECTORS] = deleteme;
    sprite[deleteme].sectnum = MAXSECTORS;
    return 0;
}

extern "C" int deletespritestat(short deleteme)
{
    if (deleteme < 0 || deleteme >= MAXSPRITES || sprite[deleteme].statnum == MAXSTATUS) return -1;
    short statnum = sprite[deleteme].statnum;
    if (headspritestat[statnum] == deleteme) headspritestat[statnum] = nextspritestat[deleteme];
    if (prevspritestat[deleteme] >= 0) nextspritestat[prevspritestat[deleteme]] = nextspritestat[deleteme];
    if (nextspritestat[deleteme] >= 0) prevspritestat[nextspritestat[deleteme]] = prevspritestat[deleteme];
    if (headspritestat[MAXSTATUS] >= 0) prevspritestat[headspritestat[MAXSTATUS]] = deleteme;
    prevspritestat[deleteme] = -1;
    nextspritestat[deleteme] = headspritestat[MAXSTATUS];
    headspritestat[MAXSTATUS] = deleteme;
    sprite[deleteme].statnum = MAXSTATUS;
    return 0;
}

extern "C" int deletesprite(short spritenum)
{
    deletespritestat(spritenum);
    return deletespritesect(spritenum);
}

extern "C" int changespritesect(short spritenum, short newsectnum)
{
    if (spritenum < 0 || spritenum >= MAXSPRITES || newsectnum < 0 || newsectnum > MAXSECTORS) return -1;
    if (sprite[spritenum].sectnum == newsectnum) return 0;
    if (sprite[spritenum].sectnum == MAXSECTORS) return -1;
    deletespritesect(spritenum);
    short oldstat = sprite[spritenum].statnum;
    short ns = insertspritesect(newsectnum);
    if (ns != spritenum && ns >= 0)
    {
        sprite[ns] = sprite[spritenum];
        sprite[ns].sectnum = newsectnum;
        sprite[ns].statnum = oldstat;
    }
    return 0;
}

extern "C" int changespritestat(short spritenum, short newstatnum)
{
    if (spritenum < 0 || spritenum >= MAXSPRITES || newstatnum < 0 || newstatnum > MAXSTATUS) return -1;
    if (sprite[spritenum].statnum == newstatnum) return 0;
    if (sprite[spritenum].statnum == MAXSTATUS) return -1;
    deletespritestat(spritenum);
    insertspritestat(newstatnum);
    return 0;
}

extern "C" int setsprite(short spritenum, long newx, long newy, long newz)
{
    if (spritenum < 0 || spritenum >= MAXSPRITES) return -1;
    sprite[spritenum].x = newx; sprite[spritenum].y = newy; sprite[spritenum].z = newz;
    short s = sprite[spritenum].sectnum;
    updatesector(newx, newy, &s);
    if (s < 0) return -1;
    if (s != sprite[spritenum].sectnum) changespritesect(spritenum, s);
    return 0;
}
