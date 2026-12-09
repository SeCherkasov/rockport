#include "game/time/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// The session's counters, cleared before a listening socket is made
// (0x0084E981 and 0x0084EAB4). Both callers hand the session in esi, write
// nothing there first, and read neither eax nor any other register the
// original leaves behind -- the next instruction is a push for 0x0084AE70.
// net/listenstart.cpp calls the same address through NFS_PASS_ESI_CDECL_R.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0084BCB0 -- `jmp [0x008900A4]`, the tick count; cdecl, no words. Ours
// (time/tick.cpp).

// 0x0084E160, 59 bytes. +0xC4, +0xC8, +0xA8, +0xAC and +0x9C are cleared,
// +0xB8 is set to -1, and +0xD4 gets the tick count less 5000. The stores go
// in that order. The answer the original leaves in eax is the stored
// deadline; no caller reads it, and it is returned all the same.
unsigned ResetSessionCounters_84e160Body(void* session) {
    At<unsigned>(session, 0xc4) = 0;
    At<unsigned>(session, 0xc8) = 0;
    At<unsigned>(session, 0xb8) = 0xffffffffu;
    At<unsigned>(session, 0xa8) = 0;
    At<unsigned>(session, 0xac) = 0;
    At<unsigned>(session, 0x9c) = 0;
    const unsigned deadline =
        ::nfs::time::TickCount() - 0x1388u;
    At<unsigned>(session, 0xd4) = deadline;
    return deadline;
}

// The session in esi, nothing on the stack, bare `ret`.
NFS_TAKE_ESI_CDECL_R(0, unsigned, ResetSessionCounters_84e160,
                     ([[maybe_unused]] void* session),
                     ResetSessionCounters_84e160Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x0084e160, nfs::net::ResetSessionCounters_84e160);
NFS_DIAGNOSTIC_CODE(0x0084e160, nfs::net::ResetSessionCounters_84e160);
