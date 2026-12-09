#pragma once

#include "core/original.h"

// Legacy entry signatures retained by the platform service adapters.
namespace nfs::time {

unsigned TickCount();

unsigned NFS_THISCALL TicksSinceEpoch(void* /*self*/);

unsigned long long ReadCycles_6bf9d0();

long long bGetTicker();

// Game timers retain the low word of the calibrated performance counter.
inline unsigned ReadTicker() {
    return static_cast<unsigned>(bGetTicker());
}

void bInitTicker(float span);
// Native default calibration entry preserves the full reply and pop-ECX word.
unsigned __attribute__((naked, noipa)) InitializeDefaultTicker();
long double TickerDifference_45ce70(unsigned start, unsigned end);

unsigned NFS_STDCALL QueryFrequency_7c3f52(void* frequency);

unsigned NFS_STDCALL QueryCounter_7c3f58(void* counter);

void NFS_STDCALL Sleep_7c3fac(unsigned milliseconds);

}  // namespace nfs::time
