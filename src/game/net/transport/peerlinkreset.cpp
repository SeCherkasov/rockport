#include "game/time/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// The peer's link state, reset as a peer is set up by 0x00850EC0 and
// 0x00851080 (net/edpeerbind.cpp reaches the second). Both hand the peer in
// esi at 0x00850F06 and 0x008510AD having written the register long before,
// and both overwrite eax, ecx and edx right after the call.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0084BCB0 -- `jmp [0x008900A4]`, the tick count; cdecl, no words. Ours
// (time/tick.cpp).

// 0x0084FCC0, 105 bytes. Stores in the original's order: +0xC8, +0xCC,
// +0xD0 cleared, +0xD8 = 0x100, +0xDC = 0x80, +0xA4, +0xA8 cleared,
// +0xB0 = 0x100, +0xB4 = 0x80, +0xBC cleared; then two deadlines, each the
// tick count less 5000 taken on its own, into +0xE4 and +0xE8. The answer
// left in eax is the second deadline; no caller reads it.
unsigned ResetPeerLink_84fcc0Body(void* peer) {
    At<unsigned>(peer, 0xc8) = 0;
    At<unsigned>(peer, 0xcc) = 0;
    At<unsigned>(peer, 0xd0) = 0;
    At<unsigned>(peer, 0xd8) = 0x100u;
    At<unsigned>(peer, 0xdc) = 0x80u;
    At<unsigned>(peer, 0xa4) = 0;
    At<unsigned>(peer, 0xa8) = 0;
    At<unsigned>(peer, 0xb0) = 0x100u;
    At<unsigned>(peer, 0xb4) = 0x80u;
    At<unsigned>(peer, 0xbc) = 0;
    At<unsigned>(peer, 0xe4) =
        ::nfs::time::TickCount() - 0x1388u;
    const unsigned second =
        ::nfs::time::TickCount() - 0x1388u;
    At<unsigned>(peer, 0xe8) = second;
    return second;
}

// The peer in esi, nothing on the stack; cdecl, bare `ret`.
NFS_TAKE_ESI_CDECL_R(0, unsigned, ResetPeerLink_84fcc0,
                     ([[maybe_unused]] void* peer), ResetPeerLink_84fcc0Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x0084fcc0, nfs::net::ResetPeerLink_84fcc0);
NFS_DIAGNOSTIC_CODE(0x0084fcc0, nfs::net::ResetPeerLink_84fcc0);
