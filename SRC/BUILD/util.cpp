//
// BUILD/util.cpp
// Split out of the original BUILD.CPP: util responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl_shutdown
{
    static std::vector<void (*)()> funcs;
    static bool installed = false;
    static void run()
    {
        for (auto it = funcs.rbegin(); it != funcs.rend(); ++it)
            if (*it) (*it)();
    }
}

extern "C" void RegisterShutdownFunction(void (*fn)())
{
    if (!buildgl_shutdown::installed)
    {
        std::atexit(buildgl_shutdown::run);
        buildgl_shutdown::installed = true;
    }
    if (fn) buildgl_shutdown::funcs.push_back(fn);
}

extern "C" void Error(const char* fmt, ...)
{
    std::fprintf(stderr, "ERROR: ");
    if (fmt)
    {
        va_list ap;
        va_start(ap, fmt);
        std::vfprintf(stderr, fmt, ap);
        va_end(ap);
    }
    std::fprintf(stderr, "\n");
    std::fflush(stderr);
    std::exit(1);
}

extern "C" int SafeFileExists(const char* filename)
{
    if (!filename || !filename[0]) return 0;

    int fd = buildfile::tryOpenDiskReadHandle(filename);
    if (fd >= 0)
    {
        buildfile::osCloseHandle(fd);
        return 1;
    }

    return buildfile::groupEntryExists(filename) ? 1 : 0;
}

extern "C" void* SafeMalloc(unsigned long size)
{
    void* p = std::malloc(static_cast<size_t>(size ? size : 1));
    if (!p) Error("SafeMalloc failed for %lu bytes", size);
    return p;
}

extern "C" void* SafeRealloc(void* ptr, unsigned long size)
{
    void* p = std::realloc(ptr, static_cast<size_t>(size ? size : 1));
    if (!p) Error("SafeRealloc failed for %lu bytes", size);
    return p;
}

extern "C" void SafeFree(void* ptr)
{
    std::free(ptr);
}

extern "C" int SafeOpenRead(const char* filename)
{
    if (!filename || !filename[0]) Error("SafeOpenRead called with empty filename");

    // File I/O compatibility path: return a normal OS/CRT file descriptor.
    // Loose files are opened first. If a mounted GRP contains the file, the
    // entry is copied to an auto-deleted temporary file so old code that calls
    // lseek(), filelength(), read(), SafeRead(), or close() on the handle still
    // behaves like it was reading a regular disk file.
    int h = buildfile::tryOpenDiskReadHandle(filename);
    if (h >= 0) return h;

    h = buildfile::openGroupAsDiskCompatibleHandle(filename);
    if (h >= 0) return h;

    Error("Could not open %s for reading", filename ? filename : "<null>");
    return -1;
}

extern "C" int SafeOpenWrite(const char* filename)
{
    if (!filename || !filename[0]) Error("SafeOpenWrite called with empty filename");
    int h = buildfile::osOpenWritePath(filename);
    if (h < 0) Error("Could not open %s for writing", filename ? filename : "<null>");
    return h;
}

extern "C" int SafeOpenAppend(const char* filename)
{
    if (!filename || !filename[0]) Error("SafeOpenAppend called with empty filename");
    int h = buildfile::osOpenAppendPath(filename);
    if (h < 0) Error("Could not open %s for appending", filename ? filename : "<null>");
    return h;
}

extern "C" void SafeRead(int handle, void* buffer, long count)
{
    if (count <= 0) return;
    if (!buffer) Error("SafeRead called with null buffer");
    long done = 0;
    while (done < count)
    {
        int got = buildfile::osReadHandle(handle, static_cast<char*>(buffer) + done, count - done);
        if (got <= 0) Error("SafeRead failed");
        done += got;
    }
}

extern "C" void SafeWrite(int handle, const void* buffer, long count)
{
    if (count <= 0) return;
    if (!buffer) Error("SafeWrite called with null buffer");
    long done = 0;
    while (done < count)
    {
        int did = buildfile::osWriteHandle(handle, static_cast<const char*>(buffer) + done, count - done);
        if (did <= 0) Error("SafeWrite failed");
        done += did;
    }
}

extern "C" long SafeFileLength(int handle)
{
    long cur = buildfile::osSeekHandle(handle, 0, SEEK_CUR);
    if (cur < 0) return -1;
    long end = buildfile::osSeekHandle(handle, 0, SEEK_END);
    buildfile::osSeekHandle(handle, cur, SEEK_SET);
    return end;
}

extern "C" void SafeClose(int handle)
{
    if (handle >= 0) buildfile::osCloseHandle(handle);
}

extern "C" long IntelLong(long value)
{
    return value;
}

extern "C" int CheckParm(const char* check)
{
    if (!check || !check[0]) return 0;
#ifndef BUILDGL_NO_CRT_ARGV_STUBS
    int argcLocal = _argc;
    char** argvLocal = _argv;
#else
    int argcLocal = 0;
    char** argvLocal = nullptr;
#endif
    if (!argvLocal || argcLocal <= 0) return 0;
    for (int i = 1; i < argcLocal; ++i)
        if (argvLocal[i] && _stricmp(argvLocal[i], check) == 0) return i;
    return 0;
}

//extern "C" int MOUSE_GetButtons()
//{
//#if defined(_WIN32)
//    int buttons = 0;
//    if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) buttons |= 1;
//    if (GetAsyncKeyState(VK_RBUTTON) & 0x8000) buttons |= 2;
//    if (GetAsyncKeyState(VK_MBUTTON) & 0x8000) buttons |= 4;
//    return buttons;
//#else
//    return 0;
//#endif
//}
extern "C" void inittimerhandler();
void TestCallBack(unsigned long) { faketimerhandler(); }
//void inittimer() { inittimerhandler(); }
//void uninittimer() { uninittimerhandler(); }

// -----------------------------------------------------------------------------
// Misc original entry points retained/stubbed for compatibility.
// -----------------------------------------------------------------------------
extern "C" void flushperms() {}
extern "C" int clippoly4(long, long, long, long) { return 0; }
extern "C" int clippoly(long npoints, long) { return static_cast<int>(npoints); }
extern "C" void fillpolygon(long) {}
