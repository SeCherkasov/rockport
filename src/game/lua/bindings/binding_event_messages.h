#pragma once
#include "core/original.h"

namespace nfs::lua {

// Messages emitted by the speed-trap, race-placement and cop-control bindings.
// The native entries borrow their payload words until the kind callback ends.
class BindingEventMessages final {
public:
    // Collection output can remain aliased through the kind callback.
    static void* FinishedBorrowed(void* message, const volatile unsigned* collection);
    static void* RacePlacementBorrowed(void* message, const volatile unsigned* words);
    static void* NFS_THISCALL SpeedTrap(void* message, unsigned collection,
                                      unsigned racer, unsigned speedBits);
    static void* NFS_THISCALL RacePlacement(void* message, unsigned collection,
                                          unsigned racer, unsigned place);
    static void* NFS_THISCALL CopsEnabled(void* message, unsigned enabled);

private:
    struct Payload;
    static void* __attribute__((noipa)) InitializeSpeedTrap(void*, const Payload*);
    static void* __attribute__((noipa)) InitializeRacePlacement(void*, const Payload*);
    static void* __attribute__((noipa)) InitializeCopsEnabled(void*, const Payload*);
};

} // namespace nfs::lua
