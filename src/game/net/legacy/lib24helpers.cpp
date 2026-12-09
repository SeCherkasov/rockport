#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/session_lock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep49 {
void* Place_8440a0(void* block, int size);
}  // namespace nfs::sweep49



// Bodies of EA library unit 24 that have no file of their own yet.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0083F4F0, 67 bytes. Tears a session down: slot +0x20 of its flat table
// (the table itself first, then 0), slot +0x4 of the same table when +4 is
// set, then frees the block at +0x194, deletes the section at +0x1A0 and
// frees the session itself. cdecl, ret.
using Close83f4f0Fn = void(void* table, int flag);
using Release83f4f0Fn = void(void* table);

void Destroy_83f4f0(void* self) {
    void* const table = At<void*>(self, 0x0);
    At<Close83f4f0Fn*>(table, 0x20)(table, 0);
    if (At<void*>(self, 0x4) != nullptr) {
        void* const again = At<void*>(self, 0x0);
        At<Release83f4f0Fn*>(again, 0x4)(again);
    }
    ::nfs::memory::HeapFree(At<void*>(self, 0x194));
    ::nfs::net::SessionLock::Destroy(
        static_cast<unsigned char*>(self) + 0x1a0);
    ::nfs::memory::HeapFree(self);
}

}  // namespace nfs::net

namespace nfs::net {
// 0x00844120, 43 bytes. Creates a web offer document: allocates the object
// plus the requested buffer (0x1240 more bytes, 0x0078AF30, cdecl), places
// the object in the block (0x008440A0, cdecl: block and size) and, when
// that succeeds, records the block at +0x108. Answers the placed object.
// add esp,0xC at 0x0084413B clears both calls. cdecl, ret.
using Place844120Fn = void*(void* block, int size);

void* Create_844120(unsigned size) {
    const unsigned total = size + 0x1240u;
    void* const block = ::nfs::memory::AllocateNetworkBlock(total);
    void* const placed =
        ::nfs::Named<Place844120Fn>(&::nfs::sweep49::Place_8440a0)(block, static_cast<int>(total));
    if (placed != nullptr) {
        At<void*>(placed, 0x108) = block;
    }
    return placed;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083f4f0, nfs::net::Destroy_83f4f0);
NFS_DIAGNOSTIC_CODE(0x0083f4f0, nfs::net::Destroy_83f4f0);
NFS_BIND_CODE(0x00844120, nfs::net::Create_844120);
NFS_DIAGNOSTIC_CODE(0x00844120, nfs::net::Create_844120);
