#include "game/net/transport/broadcast_registry.h"
#include "game/memory/allocation/heap.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ReleaseSession, EA library unit 26.

namespace nfs::net {
namespace {

template <class T>
inline T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline T ReadAt(unsigned address) {
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

}  // namespace

// 0x0084D340. Lets go of the session, and tears it down when the count at
// 0x009C3874 says this was the last hold on it.
//
// The count is not in the object. It is a single global, and the early return
// is the whole of the reference counting: above one it comes down by one and
// nothing else happens; at one or below the count and its neighbour at
// 0x009C3878 are both zeroed and the object goes.
//
// The chain at +0x24 is drained rather than walked. The field is read again at
// the top of every turn and again at the bottom, and the two calls inside are
// what shorten it -- so the loop ends when the field reaches zero, and nothing
// here holds a pointer into the chain across those calls. Written as a walk
// with a saved `next`, it would keep a pointer that 0x0084C630 has already
// given back.
//
// The handle at +0x38 is taken out and the field cleared while the object is
// still held by 0x0084BD60, and only released afterwards, once 0x0084BDF0 has
// let go. That order is the original's and is the point of the pair: anybody
// else looking at +0x38 between the two sees zero rather than a handle that is
// about to close.
//
// Both frees go to 0x0078AF60, which is a five-byte jump into 0x004655F0 --
// the general heap. The block at +0x28 and the object itself came from there
// and go back there, and nothing here decides that: it is the address the
// original names.
void ReleaseSession_84d340(void* session) {
    if (session == nullptr) {
        return;
    }

    const int held = ReadAt<int>(NFS_AT(bss_009C3874));
    if (held > 1) {
        ::nfs::StoreWordAt(NFS_AT(bss_009C3874), held - 1);
        return;
    }

    ::nfs::StoreWordAt(NFS_AT(bss_009C3878), 0);
    ::nfs::StoreWordAt(NFS_AT(bss_009C3874), 0);

    while (Read<unsigned char*>(session, 0x24) != nullptr) {
        unsigned char* const entry = Read<unsigned char*>(session, 0x24);
        BroadcastRegistry::ClearEntry(static_cast<BroadcastRegistry*>(session),
                                      reinterpret_cast<const char*>(entry + 8),
                                      reinterpret_cast<const char*>(entry + 0x28));
        ::nfs::CodeAt<void(void*, int, void*)>(0x0084c630u)(
            Read<void*>(session, 0x38), 0, session);
    }

    ::nfs::net::SessionLock::Acquire(session);
    void* const handle = Read<void*>(session, 0x38);
    ::nfs::StoreWord(session, 0x38, 0u);
    ::nfs::net::SessionLock::Release(session);

    SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(handle));
    ::nfs::net::SessionLock::Destroy(session);
    ::nfs::memory::HeapFree(Read<void*>(session, 0x28));
    ::nfs::memory::HeapFree(session);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084d340, nfs::net::ReleaseSession_84d340);
NFS_DIAGNOSTIC_CODE(0x0084d340, nfs::net::ReleaseSession_84d340);
