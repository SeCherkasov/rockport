#include "game/net/platform/network_clock.h"
#include "game/time/clock.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// The network library's clock.

namespace nfs::net {

// 0x00852430, 5 bytes. `jmp 0x0084BCB0`: the tick count (cdecl, no words,
// itself a jump through the slot 0x008900A4).

unsigned Tick_852430() {
    return ::nfs::time::TickCount();
}

// Tail transfer keeps the caller-owned endpoint word and the full clock reply.
__attribute__((naked, noipa)) unsigned ReadEndpointClock(unsigned) {
    asm volatile("jmp %P[clock]" :: [clock] "i" (&Tick_852430));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00852430, nfs::net::Tick_852430);
NFS_DIAGNOSTIC_CODE(0x00852430, nfs::net::Tick_852430);
