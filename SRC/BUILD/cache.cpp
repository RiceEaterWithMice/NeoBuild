//
// BUILD/cache.cpp
// Split out of the original BUILD.CPP: cache responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildcache
{
    struct CacheBlock { long* hand = nullptr; long leng = 0; char* lock = nullptr; };
    struct HeapBlock { long* hand = nullptr; void* ptr = nullptr; long leng = 0; char* lock = nullptr; };
    static long cachesize_ = 0;
    static long cachestart_ = 0;
    static long cacnum_ = 0;
    static long agecount_ = 0;
    static long cachecount_ = 0;
    static char zerochar_ = 0;
    static long lockrecip_[200] = {};
    static CacheBlock cac_[BUILDCACHE_MAXOBJECTS];
    static std::unique_ptr<unsigned char[]> ownedCache_;
    static std::vector<HeapBlock> heapBlocks_;

    static void syncPublicCache()
    {
        ::cacnum = cacnum_;
        const long n = (cacnum_ < BUILDCACHE_MAXOBJECTS) ? cacnum_ : BUILDCACHE_MAXOBJECTS;
        for (long i = 0; i < n; ++i)
        {
            ::cac[i].hand = cac_[i].hand;
            ::cac[i].leng = cac_[i].leng;
            ::cac[i].lock = cac_[i].lock;
        }
    }

    static void collapseEmpty(long i)
    {
        if (i > 0 && cac_[i - 1].lock && *cac_[i - 1].lock == 0)
        {
            cac_[i - 1].leng += cac_[i].leng;
            --cacnum_;
            std::memmove(&cac_[i], &cac_[i + 1], static_cast<size_t>(cacnum_ - i) * sizeof(CacheBlock));
            --i;
        }
        if (i >= 0 && i < cacnum_ - 1 && cac_[i + 1].lock && *cac_[i + 1].lock == 0)
        {
            cac_[i].leng += cac_[i + 1].leng;
            --cacnum_;
            std::memmove(&cac_[i + 1], &cac_[i + 2], static_cast<size_t>(cacnum_ - i - 1) * sizeof(CacheBlock));
        }
    }
}

extern "C" void reportandexit(char* errormessage)
{
    std::fprintf(stderr, "BUILDGL fatal error: %s\n", errormessage ? errormessage : "unknown error");
    std::fflush(stderr);
    std::abort();
}

extern "C" void initcache(long dacachestart, long dacachesize)
{
    using namespace buildcache;
    if (dacachesize <= 0) dacachesize = 4L << 20;
    dacachesize = (dacachesize + 15) & ~15L;

    if (dacachestart == 0)
    {
        ownedCache_.reset(new unsigned char[static_cast<size_t>(dacachesize) + 16]);
        uintptr_t p = reinterpret_cast<uintptr_t>(ownedCache_.get());
        p = (p + 15u) & ~static_cast<uintptr_t>(15u);
        dacachestart = BUILDGL_PTR_TO_LONG(reinterpret_cast<void*>(p));
    }
    else ownedCache_.reset();

    for (long i = 1; i < 200; ++i) lockrecip_[i] = (1 << 28) / (200 - i);
    cachestart_ = dacachestart;
    cachesize_ = dacachesize;
    cac_[0].hand = nullptr;
    cac_[0].leng = cachesize_;
    cac_[0].lock = &zerochar_;
    cacnum_ = 1;
    agecount_ = 0;
    syncPublicCache();
}

extern "C" void allocache(long* newhandle, long newbytes, char* newlockptr)
{
    using namespace buildcache;
    if (!newhandle) return;
    newbytes = ((newbytes + 15) & ~15L);
    if (newbytes <= 0) newbytes = 16;

    if (!newlockptr || *newlockptr == 0)
        reportandexit((char*)"ALLOCACHE CALLED WITH LOCK OF 0!");

    if (cachesize_ <= 0 || cachestart_ == 0)
    {
        void* p = std::malloc(static_cast<size_t>(newbytes));
        if (!p) reportandexit((char*)"OUT OF MEMORY IN ALLOCACHE!");
        *newhandle = BUILDGL_PTR_TO_LONG(p);
        heapBlocks_.push_back(HeapBlock{ newhandle, p, newbytes, newlockptr });
        if (*newlockptr < 200) *newlockptr = 199;
        ++cachecount_;
        syncPublicCache();
        return;
    }

    if (static_cast<unsigned long>(newbytes) > static_cast<unsigned long>(cachesize_))
        reportandexit((char*)"BUFFER TOO BIG TO FIT IN CACHE!");

    long bestval = 0x7fffffff, besto = 0, bestz = 0, o1 = cachesize_;
    for (long z = cacnum_ - 1; z >= 0; --z)
    {
        o1 -= cac_[z].leng;
        long o2 = o1 + newbytes;
        if (o2 > cachesize_) continue;

        long daval = 0;
        long zz = z;
        for (long i = o1; i < o2 && zz < cacnum_; i += cac_[zz++].leng)
        {
            if (!cac_[zz].lock || *cac_[zz].lock == 0) continue;
            if (static_cast<unsigned char>(*cac_[zz].lock) >= 200) { daval = 0x7fffffff; break; }
            daval += mulscale32(cac_[zz].leng + 65536, lockrecip_[static_cast<unsigned char>(*cac_[zz].lock)]);
            if (daval >= bestval) break;
        }
        if (daval < bestval)
        {
            bestval = daval;
            besto = o1;
            bestz = z;
            if (bestval == 0) break;
        }
    }

    if (bestval == 0x7fffffff) reportandexit((char*)"CACHE SPACE ALL LOCKED UP!");

    long sucklen = -newbytes;
    long suckz = bestz;
    while (sucklen < 0 && suckz < cacnum_)
    {
        if (cac_[suckz].lock && *cac_[suckz].lock && cac_[suckz].hand) *cac_[suckz].hand = 0;
        sucklen += cac_[suckz].leng;
        ++suckz;
    }

    long removeCount = suckz - (bestz + 1);
    cacnum_ -= removeCount;
    if (removeCount > 0)
        std::memmove(&cac_[bestz + 1], &cac_[bestz + 1 + removeCount], static_cast<size_t>(cacnum_ - bestz - 1) * sizeof(CacheBlock));

    cac_[bestz].hand = newhandle;
    *newhandle = cachestart_ + besto;
    cac_[bestz].leng = newbytes;
    cac_[bestz].lock = newlockptr;
    if (*newlockptr < 200) *newlockptr = 199;
    ++cachecount_;

    if (sucklen <= 0) { syncPublicCache(); return; }

    long insertAt = bestz + 1;
    if (insertAt == cacnum_)
    {
        if (cacnum_ >= BUILDCACHE_MAXOBJECTS) reportandexit((char*)"Too many objects in cache!");
        cac_[insertAt].hand = nullptr;
        cac_[insertAt].leng = sucklen;
        cac_[insertAt].lock = &zerochar_;
        ++cacnum_;
        syncPublicCache();
        return;
    }

    if (cac_[insertAt].lock && *cac_[insertAt].lock == 0)
    {
        cac_[insertAt].leng += sucklen;
        syncPublicCache();
        return;
    }

    if (cacnum_ >= BUILDCACHE_MAXOBJECTS) reportandexit((char*)"Too many objects in cache!");
    std::memmove(&cac_[insertAt + 1], &cac_[insertAt], static_cast<size_t>(cacnum_ - insertAt) * sizeof(CacheBlock));
    cac_[insertAt].hand = nullptr;
    cac_[insertAt].leng = sucklen;
    cac_[insertAt].lock = &zerochar_;
    ++cacnum_;
    syncPublicCache();
}

extern "C" void suckcache(long* suckptr)
{
    using namespace buildcache;
    if (!suckptr) return;

    for (auto it = heapBlocks_.begin(); it != heapBlocks_.end(); )
    {
        bool match = (it->hand == suckptr) || (it->hand && *it->hand == BUILDGL_PTR_TO_LONG(suckptr));
        if (match)
        {
            if (it->hand) *it->hand = 0;
            std::free(it->ptr);
            it = heapBlocks_.erase(it);
        }
        else ++it;
    }

    for (long i = 0; i < cacnum_; ++i)
    {
        if (!cac_[i].hand) continue;
        if ((*cac_[i].hand == BUILDGL_PTR_TO_LONG(suckptr)) || (cac_[i].hand == suckptr))
        {
            if (cac_[i].lock && *cac_[i].lock) *cac_[i].hand = 0;
            cac_[i].hand = nullptr;
            cac_[i].lock = &zerochar_;
            collapseEmpty(i);
            syncPublicCache();
            return;
        }
    }
    syncPublicCache();
}

extern "C" void agecache()
{
    using namespace buildcache;
    if (cacnum_ <= 0) return;
    if (agecount_ >= cacnum_) agecount_ = cacnum_ - 1;
    for (long cnt = (cacnum_ >> 4); cnt >= 0; --cnt)
    {
        if (cac_[agecount_].lock)
        {
            unsigned char ch = static_cast<unsigned char>(*cac_[agecount_].lock);
            if (((ch - 2) & 255) < 198) *cac_[agecount_].lock = static_cast<char>(ch - 1);
        }
        --agecount_;
        if (agecount_ < 0) agecount_ = cacnum_ - 1;
    }
    syncPublicCache();
}

extern "C" void uninitcache(long all)
{
    using namespace buildcache;
    for (long i = 0; i < cacnum_; ++i)
    {
        if (cac_[i].lock && (all || *cac_[i].lock != 0))
        {
            if (cac_[i].hand) *cac_[i].hand = 0;
            cac_[i].hand = nullptr;
            cac_[i].lock = &zerochar_;
        }
    }
    for (auto it = heapBlocks_.begin(); it != heapBlocks_.end(); )
    {
        if (all || (it->lock && *it->lock != 0))
        {
            if (it->hand) *it->hand = 0;
            std::free(it->ptr);
            it = heapBlocks_.erase(it);
        }
        else ++it;
    }
    for (long i = 0; i < cacnum_; ++i) collapseEmpty(i);
    syncPublicCache();
}

extern "C" long getcachecount() { return buildcache::cachecount_; }
