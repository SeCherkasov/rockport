#include "game/net/transport/socketrecordprefix.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// Taking a peer address into a socket record and asking where the socket is
// bound. The record arrives in esi, which no calling convention says, so the
// entry is a TAKE thunk.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0084FBF0, 120 bytes. From the socket address given, stores the IPv4
// address (bytes 4..7, network order) as a host-order word at +0x74 and the
// port (bytes 2..3) at +0x7A. Then asks the session at +0x80 the `bind`
// question into a 16-byte local address (0x0084B350, its answer unused),
// stores this machine's address (0x0084BB00) at +0x70 and the bound port
// from the local answer at +0x78. The answer is that address, which the
// cookie check leaves in eax. Record in esi, one stack word, cdecl, bare
// `ret`.

unsigned TakePeer_84fbf0Body(void* self, const unsigned char* peer) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned char bound[0x10];
    At<unsigned>(self, 0x74) = (static_cast<unsigned>(peer[4]) << 24) |
                               (static_cast<unsigned>(peer[5]) << 16) |
                               (static_cast<unsigned>(peer[6]) << 8) |
                               peer[7];
    At<unsigned short>(self, 0x7a) = static_cast<unsigned short>(
        (static_cast<unsigned>(peer[2]) << 8) | peer[3]);
    SocketRecordPrefix::Query(static_cast<SocketRecordPrefix*>(At<void*>(self, 0x80)),
                                            0x62696e64u, bound, 0x10);
    const unsigned local = IPv4SocketAddress::LocalInterfaceHost();
    At<unsigned>(self, 0x70) = local;
    At<unsigned short>(self, 0x78) = static_cast<unsigned short>(
        (static_cast<unsigned>(bound[2]) << 8) | bound[3]);
    runtime::StackCookie::Check(cookie);
    return local;
}

}  // namespace

NFS_TAKE_ESI_CDECL_R(1, unsigned, TakePeer_84fbf0, (const unsigned char*),
                     TakePeer_84fbf0Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x0084fbf0, nfs::net::TakePeer_84fbf0);
NFS_DIAGNOSTIC_CODE(0x0084fbf0, nfs::net::TakePeer_84fbf0);
