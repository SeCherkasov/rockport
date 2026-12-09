#if defined(__x86_64__)
#include "platform/clock.h"
#if defined(_WIN32)
#include <windows.h>
#else
#include <chrono>
#include <thread>
#endif

namespace nfs::platform {
int QueryPerformanceCounter(void* output) {
#if defined(_WIN32)
    return ::QueryPerformanceCounter(static_cast<LARGE_INTEGER*>(output));
#else
    *static_cast<long long*>(output) = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    return 1;
#endif
}
int QueryPerformanceFrequency(void* output) {
#if defined(_WIN32)
    return ::QueryPerformanceFrequency(static_cast<LARGE_INTEGER*>(output));
#else
    *static_cast<long long*>(output) = 1000000000;
    return 1;
#endif
}
void SleepMilliseconds(unsigned milliseconds) {
#if defined(_WIN32)
    ::Sleep(milliseconds);
#else
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
#endif
}
} // namespace nfs::platform
#endif
