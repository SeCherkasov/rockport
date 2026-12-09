#pragma once

#include "core/original.h"

namespace nfs::race { struct RacerInfo; }

namespace nfs::lua {
// Script-facing race timers share the existing racer and master-timer storage.
class RaceTiming final {
public:
    static long double NFS_THISCALL LapElapsed(race::RacerInfo* racer);
    static long double NFS_THISCALL CheckpointElapsed(race::RacerInfo* racer);
    static bool SetNamedTimer(const char* name, unsigned periodBits);
    static unsigned KillNamedTimer(const char* name);
    static void StartAll();
    static long double Elapsed(unsigned racerHandle);
    static void Stop(unsigned racerHandle);

private:
    static race::RacerInfo* FindRacer(unsigned racerHandle);
};
} // namespace nfs::lua
