#include "game/memory/allocation/heap.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/datagramtransportprefix.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
struct __attribute__((packed, may_alias)) LifecycleRecord {
    volatile unsigned length;
    unsigned untouched;
    volatile unsigned kind;
    volatile unsigned handle;
    unsigned char remaining[0x218];
};
static_assert(sizeof(LifecycleRecord) == 0x228);
DatagramTransportPrefix* volatile* HeadCell() {
    return reinterpret_cast<DatagramTransportPrefix* volatile*>(NFS_AT(bss_009C3CFC));
}
void* ListLock() { return reinterpret_cast<void*>(NFS_AT(bss_009C3CD8)); }
}

// 84FDA0: the native record is only partially initialized, with handle first.
int DatagramTransportPrefix::Shutdown() volatile {
    const unsigned cookie = ::nfs::runtime::ReadSecurityCookie();
    if (state_94 == 4) {
        LifecycleRecord record;
        record.handle = handle_98;
        record.length = 0u;
        record.kind = 3u;
        SendRecord(&record);
    }
    handle_98 = 0u;
    state_94 = 5;
    ::nfs::runtime::StackCookie::CheckNative(cookie);
    return 0;
}

// 851020/851100: the send callback may replace the socket before Close.
int DatagramTransportPrefix::Reset() volatile {
    if (state_94 == 3) {
        socket_80 = nullptr;
        socket_mirror_48 = nullptr;
    }
    if (socket_80 != nullptr) {
        Shutdown();
        SocketRecordPrefix::Close(socket_80);
        socket_80 = nullptr;
        socket_mirror_48 = nullptr;
    }
    state_94 = 1;
    return 0;
}

// 850D90: the object is already in the list; a missing node has no fallback.
void DatagramTransportPrefix::Unlink() volatile {
    void* const lock = ListLock();
    SessionLock::Acquire(lock);
    auto* link = HeadCell();
    DatagramTransportPrefix* item = *link;
    while (item != this) {
        link = &item->link_7c;
        item = *link;
    }
    *link = link_7c;
    SessionLock::Release(lock);
    if (*HeadCell() == nullptr) SessionLock::Destroy(lock);
}

// 850DE0: hold the socket for the sharing walk; each later free reloads its field.
void DatagramTransportPrefix::Destroy() volatile {
    Unlink();
    if (state_94 == 4) Shutdown();
    SocketRecordPrefix* const socket = socket_80;
    if (socket != nullptr) {
        auto* other = *HeadCell();
        while (other != nullptr &&
               static_cast<volatile DatagramTransportPrefix*>(other)->socket_80 != socket) {
            other = static_cast<volatile DatagramTransportPrefix*>(other)->link_7c;
        }
        if (other == nullptr) {
            SocketRecordPrefix::Close(socket);
            socket_80 = nullptr;
            socket_mirror_48 = nullptr;
        }
    }
    ::nfs::memory::HeapFree(record_ring_ac);
    ::nfs::memory::HeapFree(send_ring_d4);
    ::nfs::memory::HeapFree(const_cast<DatagramTransportPrefix*>(this));
}
}  // namespace nfs::net
