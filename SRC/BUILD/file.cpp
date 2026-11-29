//
// BUILD/file.cpp
// Split out of the original BUILD.CPP: file responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

// palette.dat, tables.dat, ART files, and maps be loaded from a GRP.
namespace buildfile
{
    struct GroupEntry
    {
        std::string name;
        long offset = 0;
        long size = 0;
    };
    struct GroupFile
    {
        FILE* fp = nullptr;
        std::string path;
        std::vector<GroupEntry> entries;
    };
    struct KFile
    {
        FILE* fp = nullptr;
        bool fromGroup = false;
        long base = 0;
        long length = 0;
        long pos = 0;
    };

    static std::vector<GroupFile> g_groups;
    static KFile g_kfiles[256];

    static std::string basenameOnly(const char* filename)
    {
        if (!filename) return {};
        std::string s(filename);
        size_t p = s.find_last_of("/\\");
        if (p != std::string::npos) s = s.substr(p + 1);
        return s;
    }
    static std::string normalizeName(const char* filename)
    {
        std::string s = basenameOnly(filename);
        while (!s.empty() && (s.back() == '\0' || s.back() == ' ')) s.pop_back();
        for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return s;
    }
    static FILE* tryOpenDisk(const char* filename)
    {
        if (!filename || !filename[0]) return nullptr;
        FILE* f = std::fopen(filename, "rb");
        if (f) return f;

        std::string upper(filename);
        for (char& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        f = std::fopen(upper.c_str(), "rb");
        if (f) return f;

        std::string lower(filename);
        for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return std::fopen(lower.c_str(), "rb");
    }


#if defined(_WIN32)
    static int osOpenReadPath(const char* path)
    {
        return _open(path, _O_RDONLY | _O_BINARY);
    }
    static int osOpenWritePath(const char* path)
    {
        return _open(path, _O_CREAT | _O_TRUNC | _O_WRONLY | _O_BINARY, _S_IREAD | _S_IWRITE);
    }
    static int osOpenAppendPath(const char* path)
    {
        return _open(path, _O_CREAT | _O_APPEND | _O_WRONLY | _O_BINARY, _S_IREAD | _S_IWRITE);
    }
    static int osReadHandle(int fd, void* buf, long len)
    {
        return _read(fd, buf, static_cast<unsigned int>(len));
    }
    static int osWriteHandle(int fd, const void* buf, long len)
    {
        return _write(fd, buf, static_cast<unsigned int>(len));
    }
    static long osSeekHandle(int fd, long off, int whence)
    {
        return static_cast<long>(_lseek(fd, off, whence));
    }
    static int osCloseHandle(int fd)
    {
        return _close(fd);
    }
#else
    static int osOpenReadPath(const char* path)
    {
        return open(path, O_RDONLY);
    }
    static int osOpenWritePath(const char* path)
    {
        return open(path, O_CREAT | O_TRUNC | O_WRONLY, 0644);
    }
    static int osOpenAppendPath(const char* path)
    {
        return open(path, O_CREAT | O_APPEND | O_WRONLY, 0644);
    }
    static int osReadHandle(int fd, void* buf, long len)
    {
        return static_cast<int>(read(fd, buf, static_cast<size_t>(len)));
    }
    static int osWriteHandle(int fd, const void* buf, long len)
    {
        return static_cast<int>(write(fd, buf, static_cast<size_t>(len)));
    }
    static long osSeekHandle(int fd, long off, int whence)
    {
        return static_cast<long>(lseek(fd, off, whence));
    }
    static int osCloseHandle(int fd)
    {
        return close(fd);
    }
#endif

    static int tryOpenDiskReadHandle(const char* filename)
    {
        if (!filename || !filename[0]) return -1;

        int fd = osOpenReadPath(filename);
        if (fd >= 0) return fd;

        std::string upper(filename);
        for (char& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        fd = osOpenReadPath(upper.c_str());
        if (fd >= 0) return fd;

        std::string lower(filename);
        for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return osOpenReadPath(lower.c_str());
    }

    static bool groupEntryExists(const char* filename)
    {
        const std::string want = normalizeName(filename);
        if (want.empty()) return false;

        for (auto git = g_groups.rbegin(); git != g_groups.rend(); ++git)
            for (const GroupEntry& e : git->entries)
                if (e.name == want) return true;
        return false;
    }

    static int createTempHandleForGroupEntry(GroupFile& grp, const GroupEntry& entry)
    {
#if defined(_WIN32)
        char tempDir[MAX_PATH + 1] = {};
        char tempPath[MAX_PATH + 1] = {};
        DWORD n = GetTempPathA(MAX_PATH, tempDir);
        if (n == 0 || n > MAX_PATH) std::strcpy(tempDir, ".\\");
        if (!GetTempFileNameA(tempDir, "bgl", 0, tempPath)) return -1;
        int fd = _open(tempPath, _O_CREAT | _O_TRUNC | _O_RDWR | _O_BINARY | _O_TEMPORARY, _S_IREAD | _S_IWRITE);
#else
        char tempPath[] = "/tmp/buildgl_grp_XXXXXX";
        int fd = mkstemp(tempPath);
        if (fd >= 0) unlink(tempPath);
#endif
        if (fd < 0) return -1;

        std::fseek(grp.fp, entry.offset, SEEK_SET);
        long remaining = entry.size;
        unsigned char buffer[16384];
        while (remaining > 0)
        {
            const long want = min<long>(remaining, static_cast<long>(sizeof(buffer)));
            const long got = static_cast<long>(std::fread(buffer, 1, static_cast<size_t>(want), grp.fp));
            if (got <= 0)
            {
                osCloseHandle(fd);
                return -1;
            }
            long written = 0;
            while (written < got)
            {
                int did = osWriteHandle(fd, buffer + written, got - written);
                if (did <= 0)
                {
                    osCloseHandle(fd);
                    return -1;
                }
                written += did;
            }
            remaining -= got;
        }

        osSeekHandle(fd, 0, SEEK_SET);
        return fd;
    }

    static int openGroupAsDiskCompatibleHandle(const char* filename)
    {
        const std::string want = normalizeName(filename);
        if (want.empty()) return -1;

        for (auto git = g_groups.rbegin(); git != g_groups.rend(); ++git)
        {
            GroupFile& grp = *git;
            for (const GroupEntry& e : grp.entries)
                if (e.name == want)
                    return createTempHandleForGroupEntry(grp, e);
        }
        return -1;
    }
    static short allocHandle()
    {
        for (int i = 1; i < 256; ++i)
            if (!g_kfiles[i].fp) return static_cast<short>(i);
        return -1;
    }
    static short openDiskHandle(const char* filename)
    {
        FILE* f = tryOpenDisk(filename);
        if (!f) return -1;
        short h = allocHandle();
        if (h < 0) { std::fclose(f); return -1; }
        std::fseek(f, 0, SEEK_END);
        long len = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        g_kfiles[h] = KFile{};
        g_kfiles[h].fp = f;
        g_kfiles[h].length = len;
        return h;
    }
    static short openGroupHandle(const char* filename)
    {
        std::string want = normalizeName(filename);
        if (want.empty()) return -1;

        for (auto git = g_groups.rbegin(); git != g_groups.rend(); ++git)
        {
            GroupFile& grp = *git;
            for (const GroupEntry& e : grp.entries)
            {
                if (e.name != want) continue;
                short h = allocHandle();
                if (h < 0) return -1;
                g_kfiles[h] = KFile{};
                g_kfiles[h].fp = grp.fp;
                g_kfiles[h].fromGroup = true;
                g_kfiles[h].base = e.offset;
                g_kfiles[h].length = e.size;
                g_kfiles[h].pos = 0;
                return h;
            }
        }
        return -1;
    }
}

extern "C" long initgroupfile(char* filename)
{
    FILE* f = buildfile::tryOpenDisk(filename);
    if (!f) return -1;

    char magic[12] = {};
    long count = 0;
    if (std::fread(magic, 1, 12, f) != 12 || std::memcmp(magic, "KenSilverman", 12) != 0 ||
        std::fread(&count, 4, 1, f) != 1 || count < 0 || count > 65536)
    {
        std::fclose(f);
        return -1;
    }

    buildfile::GroupFile grp;
    grp.fp = f;
    grp.path = filename ? filename : "";
    grp.entries.reserve(static_cast<size_t>(count));

    long dataOffset = 16 + count * 16;
    for (long i = 0; i < count; ++i)
    {
        char rawname[13] = {};
        long size = 0;
        if (std::fread(rawname, 1, 12, f) != 12 || std::fread(&size, 4, 1, f) != 1 || size < 0)
        {
            std::fclose(f);
            return -1;
        }
        buildfile::GroupEntry e;
        e.name = buildfile::normalizeName(rawname);
        e.offset = dataOffset;
        e.size = size;
        dataOffset += size;
        grp.entries.push_back(e);
    }

    buildfile::g_groups.push_back(std::move(grp));
    return count;
}

extern "C" void uninitgroupfile()
{
    for (auto& kf : buildfile::g_kfiles)
    {
        if (kf.fp && !kf.fromGroup) std::fclose(kf.fp);
        kf = buildfile::KFile{};
    }
    for (auto& grp : buildfile::g_groups)
        if (grp.fp) std::fclose(grp.fp);
    buildfile::g_groups.clear();
}

extern "C" short kopen4load(char* filename, char searchfirst)
{
    // BUILD's searchfirst flag is used by loadboard() to force archive lookup
    // for names ending with 255. 0 = loose-file first, nonzero = GRP first.
    short h = -1;
    if (searchfirst == 0)
    {
        h = buildfile::openDiskHandle(filename);
        if (h >= 0) return h;
        return buildfile::openGroupHandle(filename);
    }
    h = buildfile::openGroupHandle(filename);
    if (h >= 0) return h;
    return buildfile::openDiskHandle(filename);
}

extern "C" short kopen4loadfrommod(char* filename, char searchfirst)
{
    return kopen4load(filename, searchfirst);
}

extern "C" long kread(short fil, void* buf, long len)
{
    if (fil <= 0 || fil >= 256 || !buildfile::g_kfiles[fil].fp || !buf || len < 0) return -1;
    buildfile::KFile& kf = buildfile::g_kfiles[fil];
    if (kf.fromGroup)
    {
        long avail = max(0L, kf.length - kf.pos);
        long todo = min(len, avail);
        std::fseek(kf.fp, kf.base + kf.pos, SEEK_SET);
        long got = static_cast<long>(std::fread(buf, 1, static_cast<size_t>(todo), kf.fp));
        kf.pos += got;
        return got;
    }
    long got = static_cast<long>(std::fread(buf, 1, static_cast<size_t>(len), kf.fp));
    kf.pos = std::ftell(kf.fp);
    return got;
}

extern "C" long uncompress(char* lzwinbuf, long compleng, char* lzwoutbuf);
extern "C" long compress(char* lzwinbuf, long uncompleng, char* lzwoutbuf);

namespace buildlzw
{
    static constexpr long LZWSIZE = 16384;
    static constexpr long LZWBUFSIZE = LZWSIZE + (LZWSIZE >> 4) + 16;
    static std::vector<unsigned char> lzwbuf1;
    static std::vector<short> lzwbuf2;
    static std::vector<short> lzwbuf3;
    static std::vector<unsigned char> lzwbuf4;
    static std::vector<unsigned char> lzwbuf5;

    static void ensure()
    {
        if (lzwbuf1.empty()) lzwbuf1.assign(static_cast<size_t>(LZWBUFSIZE), 0);
        if (lzwbuf2.empty()) lzwbuf2.assign(static_cast<size_t>(LZWBUFSIZE), 0);
        if (lzwbuf3.empty()) lzwbuf3.assign(static_cast<size_t>(LZWBUFSIZE), 0);
        if (lzwbuf4.empty()) lzwbuf4.assign(static_cast<size_t>(LZWBUFSIZE), 0);
        if (lzwbuf5.empty()) lzwbuf5.assign(static_cast<size_t>(LZWBUFSIZE), 0);
    }
    static unsigned short read16le(const void* p)
    {
        const auto* b = static_cast<const unsigned char*>(p);
        return static_cast<unsigned short>(b[0] | (b[1] << 8));
    }
    static void write16le(void* p, long v)
    {
        auto* b = static_cast<unsigned char*>(p);
        b[0] = static_cast<unsigned char>(v & 255);
        b[1] = static_cast<unsigned char>((v >> 8) & 255);
    }
    static long getbits(const unsigned char* in, long compleng, long bitcnt, long numbits)
    {
        unsigned long v = 0;
        for (long b = 0; b < numbits; ++b)
        {
            long bit = bitcnt + b;
            long byteIndex = bit >> 3;
            if (byteIndex >= compleng) break;
            if (in[byteIndex] & (1u << (bit & 7))) v |= (1UL << b);
        }
        return static_cast<long>(v);
    }
    static bool readBlockK(short fil, long& outLen)
    {
        unsigned char lenbuf[2] = {};
        if (kread(fil, lenbuf, 2) != 2) return false;
        long clen = static_cast<long>(read16le(lenbuf));
        if (clen < 0 || clen > LZWBUFSIZE) return false;
        if (kread(fil, lzwbuf5.data(), clen) != clen) return false;
        outLen = ::uncompress(reinterpret_cast<char*>(lzwbuf5.data()), clen, reinterpret_cast<char*>(lzwbuf4.data()));
        if (outLen < 0 || outLen > LZWSIZE) return false;
        return true;
    }
    static bool readBlockFile(FILE* fil, long& outLen)
    {
        unsigned char lenbuf[2] = {};
        if (!fil || std::fread(lenbuf, 1, 2, fil) != 2) return false;
        long clen = static_cast<long>(read16le(lenbuf));
        if (clen < 0 || clen > LZWBUFSIZE) return false;
        if (std::fread(lzwbuf5.data(), 1, static_cast<size_t>(clen), fil) != static_cast<size_t>(clen)) return false;
        outLen = ::uncompress(reinterpret_cast<char*>(lzwbuf5.data()), clen, reinterpret_cast<char*>(lzwbuf4.data()));
        if (outLen < 0 || outLen > LZWSIZE) return false;
        return true;
    }
}

extern "C" long uncompress(char* lzwinbuf, long compleng, char* lzwoutbuf)
{
    buildlzw::ensure();
    if (!lzwinbuf || !lzwoutbuf || compleng < 4) return 0;

    const auto* in = reinterpret_cast<const unsigned char*>(lzwinbuf);
    auto* out = reinterpret_cast<unsigned char*>(lzwoutbuf);
    long uncompleng = static_cast<long>(buildlzw::read16le(in));
    long strtot = static_cast<long>(buildlzw::read16le(in + 2));
    if (uncompleng < 0 || uncompleng > buildlzw::LZWSIZE) return 0;

    if (strtot == 0)
    {
        long n = min(uncompleng, max(0L, compleng - 4));
        if (n > 0) std::memcpy(out, in + 4, static_cast<size_t>(n));
        if (n < uncompleng) std::memset(out + n, 0, static_cast<size_t>(uncompleng - n));
        return uncompleng;
    }

    for (long i = 255; i >= 0; --i)
    {
        buildlzw::lzwbuf2[static_cast<size_t>(i)] = static_cast<short>(i);
        buildlzw::lzwbuf3[static_cast<size_t>(i)] = static_cast<short>(i);
    }

    long currstr = 256;
    long bitcnt = 32;
    long outbytecnt = 0;
    long numbits = 8;
    long oneupnumbits = 256;

    if (strtot > buildlzw::LZWBUFSIZE) strtot = buildlzw::LZWBUFSIZE;
    while (currstr < strtot && outbytecnt < uncompleng)
    {
        long dat = buildlzw::getbits(in, compleng, bitcnt, numbits) & (oneupnumbits - 1);
        bitcnt += numbits;
        if ((dat & ((oneupnumbits >> 1) - 1)) > ((currstr - 1) & ((oneupnumbits >> 1) - 1)))
        {
            dat &= ((oneupnumbits >> 1) - 1);
            bitcnt--;
        }

        buildlzw::lzwbuf3[static_cast<size_t>(currstr)] = static_cast<short>(dat);

        long leng = 0;
        long walk = dat;
        while (walk >= 256 && walk < currstr && leng < buildlzw::LZWBUFSIZE)
        {
            buildlzw::lzwbuf1[static_cast<size_t>(leng++)] = static_cast<unsigned char>(buildlzw::lzwbuf2[static_cast<size_t>(walk)] & 255);
            walk = buildlzw::lzwbuf3[static_cast<size_t>(walk)];
        }
        if (walk < 0 || walk > 255) walk = 0;

        out[outbytecnt++] = static_cast<unsigned char>(walk);
        for (long i = leng - 1; i >= 0 && outbytecnt < uncompleng; --i)
            out[outbytecnt++] = buildlzw::lzwbuf1[static_cast<size_t>(i)];

        buildlzw::lzwbuf2[static_cast<size_t>(currstr - 1)] = static_cast<short>(walk);
        buildlzw::lzwbuf2[static_cast<size_t>(currstr)] = static_cast<short>(walk);
        currstr++;
        if (currstr > oneupnumbits)
        {
            numbits++;
            oneupnumbits <<= 1;
            if (numbits > 15) numbits = 15;
        }
    }

    if (outbytecnt < uncompleng) std::memset(out + outbytecnt, 0, static_cast<size_t>(uncompleng - outbytecnt));
    return uncompleng;
}

extern "C" long compress(char* lzwinbuf, long uncompleng, char* lzwoutbuf)
{
    // Valid BUILD LZW block in the uncompressed fallback form. This is smaller-code,
    // deterministic, and remains readable by the original uncompress() path.
    if (!lzwinbuf || !lzwoutbuf || uncompleng < 0) return 0;
    if (uncompleng > buildlzw::LZWSIZE) uncompleng = buildlzw::LZWSIZE;
    buildlzw::write16le(lzwoutbuf, uncompleng);
    buildlzw::write16le(lzwoutbuf + 2, 0);
    if (uncompleng > 0) std::memcpy(lzwoutbuf + 4, lzwinbuf, static_cast<size_t>(uncompleng));
    return uncompleng + 4;
}

extern "C" long kdfread(void* buffer, long dasizeof, long count, short fil)
{
    buildlzw::ensure();
    if (!buffer || dasizeof <= 0 || count <= 0) return 0;
    if (dasizeof > buildlzw::LZWSIZE) { count *= dasizeof; dasizeof = 1; }

    auto* ptr = static_cast<unsigned char*>(buffer);
    long k = 0, kgoal = 0;
    if (!buildlzw::readBlockK(fil, kgoal)) return -1;
    if (dasizeof > kgoal) return -1;

    std::memcpy(ptr, buildlzw::lzwbuf4.data(), static_cast<size_t>(dasizeof));
    k += dasizeof;

    for (long i = 1; i < count; ++i)
    {
        if (k >= kgoal)
        {
            if (!buildlzw::readBlockK(fil, kgoal)) return -1;
            k = 0;
        }
        for (long j = 0; j < dasizeof; ++j)
        {
            unsigned char delta = (k + j < kgoal) ? buildlzw::lzwbuf4[static_cast<size_t>(k + j)] : 0;
            ptr[j + dasizeof] = static_cast<unsigned char>((ptr[j] + delta) & 255);
        }
        k += dasizeof;
        ptr += dasizeof;
    }
    return count;
}

extern "C" long dfread(void* buffer, long dasizeof, long count, FILE* fil)
{
    buildlzw::ensure();
    if (!buffer || !fil || dasizeof <= 0 || count <= 0) return 0;
    if (dasizeof > buildlzw::LZWSIZE) { count *= dasizeof; dasizeof = 1; }

    auto* ptr = static_cast<unsigned char*>(buffer);
    long k = 0, kgoal = 0;
    if (!buildlzw::readBlockFile(fil, kgoal)) return -1;
    if (dasizeof > kgoal) return -1;

    std::memcpy(ptr, buildlzw::lzwbuf4.data(), static_cast<size_t>(dasizeof));
    k += dasizeof;

    for (long i = 1; i < count; ++i)
    {
        if (k >= kgoal)
        {
            if (!buildlzw::readBlockFile(fil, kgoal)) return -1;
            k = 0;
        }
        for (long j = 0; j < dasizeof; ++j)
        {
            unsigned char delta = (k + j < kgoal) ? buildlzw::lzwbuf4[static_cast<size_t>(k + j)] : 0;
            ptr[j + dasizeof] = static_cast<unsigned char>((ptr[j] + delta) & 255);
        }
        k += dasizeof;
        ptr += dasizeof;
    }
    return count;
}

extern "C" long dfwrite(void* buffer, long dasizeof, long count, FILE* fil)
{
    buildlzw::ensure();
    if (!buffer || !fil || dasizeof <= 0 || count <= 0) return 0;
    if (dasizeof > buildlzw::LZWSIZE) { count *= dasizeof; dasizeof = 1; }

    auto* ptr = static_cast<unsigned char*>(buffer);
    long k = 0;
    std::memcpy(buildlzw::lzwbuf4.data(), ptr, static_cast<size_t>(dasizeof));
    k = dasizeof;

    auto flushBlock = [&](long bytes) -> bool
        {
            long clen = ::compress(reinterpret_cast<char*>(buildlzw::lzwbuf4.data()), bytes, reinterpret_cast<char*>(buildlzw::lzwbuf5.data()));
            unsigned char lenbuf[2];
            buildlzw::write16le(lenbuf, clen);
            return std::fwrite(lenbuf, 1, 2, fil) == 2 &&
                std::fwrite(buildlzw::lzwbuf5.data(), 1, static_cast<size_t>(clen), fil) == static_cast<size_t>(clen);
        };

    if (k > buildlzw::LZWSIZE - dasizeof)
    {
        if (!flushBlock(k)) return -1;
        k = 0;
    }

    for (long i = 1; i < count; ++i)
    {
        for (long j = 0; j < dasizeof; ++j)
            buildlzw::lzwbuf4[static_cast<size_t>(k + j)] = static_cast<unsigned char>((ptr[j + dasizeof] - ptr[j]) & 255);
        k += dasizeof;
        if (k > buildlzw::LZWSIZE - dasizeof)
        {
            if (!flushBlock(k)) return -1;
            k = 0;
        }
        ptr += dasizeof;
    }

    if (k > 0 && !flushBlock(k)) return -1;
    return count;
}


extern "C" void kclose(short fil)
{
    if (fil > 0 && fil < 256 && buildfile::g_kfiles[fil].fp)
    {
        if (!buildfile::g_kfiles[fil].fromGroup) std::fclose(buildfile::g_kfiles[fil].fp);
        buildfile::g_kfiles[fil] = buildfile::KFile{};
    }
}

extern "C" long klseek(short fil, long offset, long whence)
{
    if (fil <= 0 || fil >= 256 || !buildfile::g_kfiles[fil].fp) return -1;
    buildfile::KFile& kf = buildfile::g_kfiles[fil];
    if (kf.fromGroup)
    {
        long newpos = 0;
        if (whence == SEEK_SET) newpos = offset;
        else if (whence == SEEK_CUR) newpos = kf.pos + offset;
        else if (whence == SEEK_END) newpos = kf.length + offset;
        else return -1;
        kf.pos = min(max(newpos, 0L), kf.length);
        return kf.pos;
    }
    if (std::fseek(kf.fp, offset, whence) != 0) return -1;
    kf.pos = std::ftell(kf.fp);
    return kf.pos;
}

extern "C" long kfilelength(short fil)
{
    if (fil <= 0 || fil >= 256 || !buildfile::g_kfiles[fil].fp) return -1;
    buildfile::KFile& kf = buildfile::g_kfiles[fil];
    if (kf.fromGroup) return kf.length;
    long cur = std::ftell(kf.fp);
    std::fseek(kf.fp, 0, SEEK_END);
    long len = std::ftell(kf.fp);
    std::fseek(kf.fp, cur, SEEK_SET);
    return len;
}

extern "C" long ksqrt(long num)
{
    if (num <= 0) return 0;
    return static_cast<long>(std::sqrt(static_cast<double>(num)));
}
extern "C" long krecip(long num)
{
    if (num == 0) return 0x7fffffff;
    return divscale30(1, num);
}
