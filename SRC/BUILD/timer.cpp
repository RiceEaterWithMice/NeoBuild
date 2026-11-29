//
// BUILD/timer.cpp
// Split out of the original BUILD.CPP: timer responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildtimer
{
    static bool initialized = false;
    static std::chrono::steady_clock::time_point start;
    static long startClock = 0;
}

extern "C" void inittimerhandler()
{
    buildtimer::initialized = true;
    buildtimer::start = std::chrono::steady_clock::now();
    buildtimer::startClock = totalclock;
    lockclock = totalclock;
}

extern "C" void uninittimerhandler() {}

void _faketimerhandler(void);
void faketimerhandler()
{
    //if (!buildtimer::initialized) inittimerhandler();
    //const auto now = std::chrono::steady_clock::now();
    //const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - buildtimer::start).count();
    //long ticks = buildtimer::startClock + static_cast<long>((ms * 120) / 1000);
    //if (ticks > totalclock) totalclock = ticks;
    lockclock = totalclock;
    buildgl::pump();

    _faketimerhandler();
}
