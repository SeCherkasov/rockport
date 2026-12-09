#pragma once

#include "platform/legacy_abi.h"

namespace nfs::platform {

// Captured callbacks preserve the original import snapshot and call ABI.
using PerformanceCounterFunction = int NFS_PLATFORM_CALL(void* value);
using MillisecondClockFunction = unsigned NFS_PLATFORM_CALL();
PerformanceCounterFunction* CapturePerformanceCounter();
MillisecondClockFunction* CaptureMultimediaTicks();

// Counter outputs and calendar structures retain the native binary layout.
int QueryPerformanceCounter(void* value);
int QueryPerformanceFrequency(void* value);
unsigned long long ProcessorCounter();
unsigned MillisecondTicks();
unsigned MultimediaTicks();
unsigned BeginTimerPeriod(unsigned period);
unsigned EndTimerPeriod(unsigned period);
void SleepMilliseconds(unsigned milliseconds);
void ReadSystemTime(void* value);
int SystemTimeToFileTime(const void* system, void* file);

using SleepMillisecondsCallback = void NFS_PLATFORM_CALL(unsigned);
SleepMillisecondsCallback* CaptureSleepMilliseconds();

}  // namespace nfs::platform
