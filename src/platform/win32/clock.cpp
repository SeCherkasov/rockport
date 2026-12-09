#include "platform/clock.h"
#include "platform/imports.h"

#include "core/original.h"

namespace nfs::platform {
namespace {

template <class Fn>
Fn* NativeImport(unsigned address) {
    Fn* function;
    __builtin_memcpy(&function, reinterpret_cast<const void*>(address), sizeof function);
    return function;
}


}  // namespace

PerformanceCounterFunction* CapturePerformanceCounter() {
    return NativeImport<PerformanceCounterFunction>(NFS_IMPORT_AT(QueryPerformanceCounter));
}

MillisecondClockFunction* CaptureMultimediaTicks() {
    return NativeImport<MillisecondClockFunction>(NFS_IMPORT_AT(timeGetTime));
}

int QueryPerformanceCounter(void* value) {
    using NativeFn = int NFS_STDCALL(void* value);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(QueryPerformanceCounter))(value);
}

int QueryPerformanceFrequency(void* value) {
    using NativeFn = int NFS_STDCALL(void* value);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(QueryPerformanceFrequency))(value);
}

unsigned long long ProcessorCounter() {
    return __builtin_ia32_rdtsc();
}

unsigned MillisecondTicks() {
    using NativeFn = unsigned NFS_STDCALL();
    return NativeImport<NativeFn>(NFS_IMPORT_AT(GetTickCount))();
}

unsigned MultimediaTicks() {
    using NativeFn = unsigned NFS_STDCALL();
    return NativeImport<NativeFn>(NFS_IMPORT_AT(timeGetTime))();
}

unsigned BeginTimerPeriod(unsigned period) {
    using NativeFn = unsigned NFS_STDCALL(unsigned period);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(timeBeginPeriod))(period);
}

unsigned EndTimerPeriod(unsigned period) {
    using NativeFn = unsigned NFS_STDCALL(unsigned period);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(timeEndPeriod))(period);
}

void SleepMilliseconds(unsigned milliseconds) {
    using NativeFn = void NFS_STDCALL(unsigned milliseconds);
    NativeImport<NativeFn>(NFS_IMPORT_AT(Sleep))(milliseconds);
}

void ReadSystemTime(void* value) {
    using NativeFn = void NFS_STDCALL(void* value);
    NativeImport<NativeFn>(NFS_IMPORT_AT(GetSystemTime))(value);
}

int SystemTimeToFileTime(const void* system, void* file) {
    using NativeFn = int NFS_STDCALL(const void* system, void* file);
    return NativeImport<NativeFn>(NFS_IMPORT_AT(SystemTimeToFileTime))(system, file);
}

SleepMillisecondsCallback* CaptureSleepMilliseconds() {
    return *reinterpret_cast<SleepMillisecondsCallback**>(NFS_IMPORT_AT(Sleep));
}

}  // namespace nfs::platform
