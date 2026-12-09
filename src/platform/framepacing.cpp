#include "platform/framepacing.h"
#include "platform/clock.h"
#include "platform/resolutions.h"
#include "core/config.h"
#include "core/log.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <ctime>
#endif

namespace nfs::platform {
namespace {
void SleepCounterTicks(long long ticks, long long frequency) {
#ifdef _WIN32
    struct Timer {
        HANDLE handle = CreateWaitableTimerExA(nullptr, nullptr, 0x2u, TIMER_ALL_ACCESS);
        Timer() { if (!handle) handle = CreateWaitableTimerA(nullptr, FALSE, nullptr); }
        ~Timer() { if (handle) CloseHandle(handle); }
    };
    static Timer timer;
    LARGE_INTEGER due{};
    due.QuadPart = -(ticks * 10000000 / frequency);
    if (due.QuadPart && timer.handle &&
        SetWaitableTimer(timer.handle, &due, 0, nullptr, nullptr, FALSE)) {
        WaitForSingleObject(timer.handle, INFINITE);
        return;
    }
    SleepMilliseconds(ticks * 1000 / frequency > 1 ? 1 : 0);
#else
    const long long ns = ticks * 1000000000 / frequency;
    timespec delay{static_cast<time_t>(ns / 1000000000), static_cast<long>(ns % 1000000000)};
    while (nanosleep(&delay, &delay) != 0 && errno == EINTR) {}
#endif
}
unsigned ActiveMonitorRate(long long now,long long frequency) {
    static long long lastCheck=0;
    static unsigned rate=60;
    if(!lastCheck || now-lastCheck>=frequency) {
        rate=resolutions::MonitorRefresh();
        lastCheck=now;
    }
    return rate;
}
}  // namespace

unsigned SelectedSimulationRate() {
    const int setting=ConfiguredFpsLimit();
    if(setting>0)return static_cast<unsigned>(setting);
    long long now=0,frequency=0;
    if(!QueryPerformanceFrequency(&frequency)||frequency<=0||!QueryPerformanceCounter(&now))
        return resolutions::MonitorRefresh();
    return ActiveMonitorRate(now,frequency);
}

void PacePresentation() {
    static long long frequency = 0;
    static FrameDeadline deadline;
    if (!frequency && !QueryPerformanceFrequency(&frequency)) return;
    long long now = 0;
    if (frequency <= 0 || !QueryPerformanceCounter(&now)) return;
    const int setting = ConfiguredFpsLimit();
    const unsigned rate = setting == -1 ? ActiveMonitorRate(now, frequency) : static_cast<unsigned>(setting);
    if (!rate) { deadline.rate = 0; return; }
    if (rate != deadline.rate) {
        deadline.Reset(now, frequency, rate);
        LogInfo("Presentation limit: %u FPS (%s)", rate,
                setting == -1 ? "monitor" : "manual");
        return;
    }
    const long long target = deadline.Advance(now);
    while (now < target) {
        SleepCounterTicks(target - now, frequency);
        if (!QueryPerformanceCounter(&now)) break;
    }
}
}  // namespace nfs::platform
