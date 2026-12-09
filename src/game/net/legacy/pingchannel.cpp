#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/session_lock.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// The channel the latency sweep (net/pingsweep.cpp) probes its peers
// through; opened from 0x00844340.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00856250, 225 bytes. Opens a socket (0x0084AE70 with 2, 3, 1) and
// answers null when that fails. Binds it (0x0084AFB0, answer unused) to a
// 0x10-byte address: family 2, port bytes 0 and 1, the rest zero. A
// 0x3C-byte record (0x0078AF30) is zeroed word by word (`rep stosd`, 15),
// given the socket at +0x0, 1 at +0x4, 8 at +0x34 and 0x40 at +0x38, its
// +0xC initialised (0x0084BCC0) and the socket told to call 0x00855F10 with
// the record (0x0084B560 with 2 and 5000). Answers the record, or null when
// the allocation fails (the socket then stays open). The /GS cookie
// (0x00906980, check 0x007D6CB0) guards only the original's frame. Cdecl,
// `ret`.
using Open856250BindFn = int(void* socket, void* address, int size);

void* Open_856250() {
    void* const socket = SocketRecordPrefix::Open(2, 3, 1);
    if (socket == nullptr) {
        return nullptr;
    }
    unsigned char address[0x10];
    At<unsigned short>(address, 0x0) = 2;
    address[2] = 0;
    address[3] = 1;
    At<unsigned>(address, 0x4) = 0;
    At<unsigned>(address, 0x8) = 0;
    At<unsigned>(address, 0xc) = 0;
    SocketRecordPrefix::BindLocal(static_cast<SocketRecordPrefix*>(socket), address, 0x10);
    void* const record = ::nfs::memory::AllocateNetworkBlock(0x3c);
    if (record == nullptr) {
        return nullptr;
    }
    FillWords(record, 0, 0xf);
    At<void*>(record, 0x0) = socket;
    At<unsigned>(record, 0x4) = 1;
    At<unsigned>(record, 0x34) = 8;
    At<unsigned>(record, 0x38) = 0x40;
    ::nfs::net::SessionLock::Initialize(
        static_cast<unsigned char*>(record) + 0xc);
    SocketRecordPrefix::ConfigureNotifications(
        static_cast<SocketRecordPrefix*>(At<void*>(record, 0x0)), 2u, 0x1388u,
        record, CodeAddress<NfsCodePtr>(0x00855f10u));
    return record;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00856250, nfs::net::Open_856250);
NFS_DIAGNOSTIC_CODE(0x00856250, nfs::net::Open_856250);
