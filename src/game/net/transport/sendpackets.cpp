#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL Tick_83f200(void* self);
}  // namespace nfs::net



// Handing a run of packets to a connection under its lock (+0x1A0); each
// goes out through 0x0083EDB0 (net/postnote.cpp) unless it is of kind 3.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0084BD60 / 0x0084BDF0 take and give back a lock: cdecl, one word.
// The driver at +0x00 holds a function pointer at +0x1C: cdecl, the driver
// pushed (`push eax; call [eax+0x1c]` at 0x0083F608).
using Flush83f5d0Fn = void(void* driver);
// 0x0083F200, the connection's tick: the connection in ecx, bare `ret`
// (net/tickpointhost.cpp).
using Tick83f5d0Fn = void NFS_THISCALL(void* self);

// 0x0083EDB0 posts one packet: the packet in eax, the connection in esi,
// no stack words, bare `ret`, an int answer; its first use of ecx is a
// write (`mov ecx,[esi+0x10]` at 0x0083EE07).
NFS_PASS_EAX_ESI_CDECL_R(int, PostNote_83f5d0,
                         ([[maybe_unused]] void* packet,
                          [[maybe_unused]] void* connection),
                         0x0083edb0u)

}  // namespace

// 0x0083F5D0, 144 bytes. Under the lock at +0x1A0, walks the packets while
// `bytes` stays positive: a packet of kind 3 (byte +0x06) has the driver's
// +0x1C called instead of being posted, any other is posted and a failed
// post (answer not above 0) ends the walk. Each handled packet's size --
// its length (+0x04, half-word) plus 0x1B, masked with 0x7FFC -- is added
// to the answer and stored to its first word; a `bytes` of exactly 1
// means a single packet, otherwise the size is taken off it and the next
// packet follows. After the walk a connection with +0x1C4 above 0 is
// ticked (0x0083F200), then the lock given back. The original keeps the
// lock's address in its own first argument slot (`mov [esp+0x14],eax` at
// 0x0083F5E0). cdecl, three words, bare `ret`, the answer the bytes sent.
int SendPackets_83f5d0(void* connection, unsigned char* packets,
                       int bytes) {
    void* const lock = &At<unsigned char>(connection, 0x1a0);
    ::nfs::net::SessionLock::Acquire(lock);
    int sent = 0;
    int left = bytes;
    unsigned char* packet = packets;
    while (left > 0) {
        if (packet[6] == 3) {
            void* const driver = At<void*>(connection, 0x00);
            At<Flush83f5d0Fn*>(driver, 0x1c)(driver);
        } else if (PostNote_83f5d0(packet, connection) <= 0) {
            break;
        }
        const unsigned size =
            (static_cast<unsigned>(At<unsigned short>(packet, 0x04)) +
             0x1bu) & 0x7ffcu;
        sent += static_cast<int>(size);
        At<unsigned>(packet, 0x00) = size;
        if (left == 1) {
            break;
        }
        left -= static_cast<int>(size);
        packet += size;
    }
    if (At<int>(connection, 0x1c4) > 0) {
        ::nfs::Named<Tick83f5d0Fn>(&::nfs::net::Tick_83f200)(connection);
    }
    ::nfs::net::SessionLock::Release(lock);
    return sent;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083f5d0, nfs::net::SendPackets_83f5d0);
NFS_DIAGNOSTIC_CODE(0x0083f5d0, nfs::net::SendPackets_83f5d0);
