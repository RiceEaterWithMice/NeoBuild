#pragma once
// Build.cpp
//

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#endif
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include <chrono>
#include <deque>
#include <limits>
#include <memory>
#include <string>
#include <vector>
#if !defined(_WIN32)
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#endif

#if !defined(_WIN32)
#define _stricmp strcasecmp
#endif

template <class A, class B>
static inline auto min(A a, B b) -> decltype((a < b) ? a : b) { return (a < b) ? a : b; }
template <class A, class B>
static inline auto max(A a, B b) -> decltype((a > b) ? a : b) { return (a > b) ? a : b; }

#ifndef MAXXDIM
#define MAXXDIM 2048
#endif
#ifndef MAXYDIM
#define MAXYDIM 1536
#endif
#ifndef MAXSECTORS
#define MAXSECTORS 1024
#endif
#ifndef MAXWALLS
#define MAXWALLS 8192
#endif
#ifndef MAXSPRITES
#define MAXSPRITES 4096
#endif
#ifndef MAXSTATUS
#define MAXSTATUS 1024
#endif
#ifndef MAXTILES
#define MAXTILES 4096
#endif
#ifndef MAXPALOOKUPS
#define MAXPALOOKUPS 256
#endif
#ifndef MAXSPRITESONSCREEN
#define MAXSPRITESONSCREEN 4096
#endif
#ifndef MAXPSKYTILES
#define MAXPSKYTILES 256
#endif

#ifndef MAXVOXELS
#define MAXVOXELS 512
#endif
#ifndef MAXVOXMIPS
#define MAXVOXMIPS 5
#endif

#define MAXCLIPNUM 512
#define MAXPERMS 512
#define MAXWALLSB 2048
#define MAXCLIPDIST 1024

static_assert(sizeof(long) == 4, "This classic BUILD drop-in assumes 32-bit long.");
#if INTPTR_MAX > INT32_MAX
#pragma message("Warning: classic BUILD drop-in mode is intended for Win32/x86. x64 requires changing old external waloff/frameplace pointer ABI.")
#endif


#include "BUILD.H"

static_assert(sizeof(sectortype) == 40, "sectortype must match BUILD v7 map layout");
static_assert(sizeof(walltype) == 32, "walltype must match BUILD v7 map layout");
static_assert(sizeof(spritetype) == 44, "spritetype must match BUILD v7 map layout");


#if INTPTR_MAX > INT32_MAX
#define BUILDGL_PTR_TO_LONG(p) static_cast<long>(reinterpret_cast<std::intptr_t>(p) & 0xffffffff)
#else
#define BUILDGL_PTR_TO_LONG(p) reinterpret_cast<long>(p)
#endif

// -----------------------------------------------------------------------------
// Public BUILD globals.
// -----------------------------------------------------------------------------
// These intentionally use normal C++ linkage to match the classic Duke/BUILD
// Visual Studio projects, whose .CPP files include BUILD.H without extern "C".
