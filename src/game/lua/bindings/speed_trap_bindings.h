#pragma once
#if defined(__x86_64__)
#include "game/lua/bindings/native_speed_trap.h"
#else

#include "core/original.h"

namespace nfs::lua {
// Script-facing speed-trap eligibility, result recording and notifications.
class ScriptSpeedTrap final {
public:
    static bool IsActive(void* trap);
    static bool IsActiveIncoming(const volatile unsigned* arguments);
    static void Notify(void* subject, void* definition, void* racer, float speed);
    static void NotifyIncoming(volatile unsigned* arguments);
    // The collection output is shared by the other race notification builders.
    static void* NFS_THISCALL StoreCollection(unsigned* output, void* instance);
};
} // namespace nfs::lua

#endif
