#include "game/net/accounts/persona_record_cache.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::net {
void NFS_THISCALL DrainList_793b50(void* self);
}  // namespace nfs::net
namespace nfs::straight {
void NFS_THISCALL ZeroHeader_78e7d0(void* self);
}  // namespace nfs::straight



// The lobby chat object (the one 0x00796D30 answers): its reset.
// The lobby teardown 0x0079F450 (net/teardownlobby.cpp)
// inlines the reset's steps in the same order.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00793B50 (drains the ring at +0x0) and 0x0078E7D0 (clears a line
// block): thiscall, bare `ret`.
using Reset793b90Fn = void NFS_THISCALL(void* self);
// 0x004655F0, Heap_Free: cdecl, one word.
using Free793b90Fn = void(void* block);

// 0x00793B90, 69 bytes. The ring is drained (0x00793B50), the byte at
// +0x8 and the word at +0x228 cleared, the blocks at +0x18 and +0x178
// cleared (0x0078E7D0), the byte at +0x22C cleared, the block at +0x230
// given back to the general heap (0x004655F0) and the pointer cleared.
// thiscall, bare `ret`.
void NFS_THISCALL Reset_793b90(void* self) {
    unsigned char* const chat = static_cast<unsigned char*>(self);
    ::nfs::Named<Reset793b90Fn>(&::nfs::net::DrainList_793b50)(chat);
    static_cast<PersonaRecordCache::Storage*>(static_cast<void*>(chat))->field_08 = 0;
    static_cast<PersonaRecordCache::Storage*>(static_cast<void*>(chat))->field_228 = 0;
    ::nfs::Named<Reset793b90Fn>(&::nfs::straight::ZeroHeader_78e7d0)(&static_cast<PersonaRecordCache::Storage*>(static_cast<void*>(chat))->member_08.field_10);
    ::nfs::Named<Reset793b90Fn>(&::nfs::straight::ZeroHeader_78e7d0)(&static_cast<PersonaRecordCache::Storage*>(static_cast<void*>(chat))->member_08.field_170);
    static_cast<PersonaRecordCache::Storage*>(static_cast<void*>(chat))->field_22c = 0;
    ::nfs::Named<Free793b90Fn>(&::nfs::memory::HeapFree)(static_cast<PersonaRecordCache::Storage*>(static_cast<void*>(chat))->field_230);
    static_cast<PersonaRecordCache::Storage*>(static_cast<void*>(chat))->field_230 = nullptr;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00793b90, nfs::net::Reset_793b90);
NFS_DIAGNOSTIC_CODE(0x00793b90, nfs::net::Reset_793b90);
