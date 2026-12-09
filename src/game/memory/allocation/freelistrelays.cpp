#include "core/hook.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Unreferenced relays into the freelist allocator that CreateSingleton_48d540
// (car/createsingleton.cpp) builds with the table 0x00895568 and keeps at
// 0x009117F4. Each reads the pointer again, reads its table and calls a fixed
// slot; the slot bodies are the freelist ones (0x0049D120 releases the pool,
// 0x0049CF10 the bytes in use, 0x0049D1C0 a block back to its size class,
// 0x0049D020 clears the tables), so the file sits with memory.

namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(*static_cast<unsigned char**>(object) +
                                   offset);
}

}  // namespace

// Slot 0x08 (0x0049D120) -- releases the pool. Thiscall, `ret`.
using Release48d5b0Fn = void NFS_THISCALL(void* self);

// 0x0048D5B0, 11 bytes. Slot 0x08 of the freelist at 0x009117F4, a tail
// jump. Cdecl, no arguments, `ret` (the slot's).
void ReleasePool_48d5b0() {
    void* const pool = ::nfs::anim::CurrentAnimationChannelManager();
    Slot<Release48d5b0Fn>(pool, 0x8)(pool);
}

// Slot 0x20 (0x0049D1C0) -- a block back to its size class. Thiscall, two
// words, `ret 0x8`.
using Free48d630Fn = void NFS_THISCALL(void* self, unsigned sizeClass,
                                       void* block);

// 0x0048D630, 22 bytes. Slot 0x20 of the freelist at 0x009117F4 with the
// two stack words in their order. Cdecl, `ret`.
void FreeToClass_48d630(unsigned sizeClass, void* block) {
    void* const pool = ::nfs::anim::CurrentAnimationChannelManager();
    Slot<Free48d630Fn>(pool, 0x20)(pool, sizeClass, block);
}

// Slot 0x0C (0x0049CF10) -- the bytes in use. Thiscall, `ret`.
using Used4a05f0Fn = unsigned NFS_THISCALL(void* self);

// 0x004A05F0, 11 bytes. Slot 0x0C of the freelist at 0x009117F4, a tail
// jump whose eax goes back. Cdecl, no arguments, `ret` (the slot's).
unsigned UsedBytes_4a05f0() {
    void* const pool = ::nfs::anim::CurrentAnimationChannelManager();
    return Slot<Used4a05f0Fn>(pool, 0xc)(pool);
}

// Slot 0x34 (0x0049D020) -- clears the size-class tables. Thiscall, `ret`.
using Clear4a0600Fn = unsigned NFS_THISCALL(void* self);

// 0x004A0600, 11 bytes. Slot 0x34 of the freelist at 0x009117F4, a tail
// jump whose eax goes back. Cdecl, no arguments, `ret` (the slot's).
unsigned ClearTables_4a0600() {
    void* const pool = ::nfs::anim::CurrentAnimationChannelManager();
    return Slot<Clear4a0600Fn>(pool, 0x34)(pool);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x0048d5b0, nfs::memory::ReleasePool_48d5b0);
NFS_DIAGNOSTIC_CODE(0x0048d5b0, nfs::memory::ReleasePool_48d5b0);
NFS_BIND_CODE(0x0048d630, nfs::memory::FreeToClass_48d630);
NFS_DIAGNOSTIC_CODE(0x0048d630, nfs::memory::FreeToClass_48d630);
NFS_BIND_CODE(0x004a05f0, nfs::memory::UsedBytes_4a05f0);
NFS_DIAGNOSTIC_CODE(0x004a05f0, nfs::memory::UsedBytes_4a05f0);
NFS_BIND_CODE(0x004a0600, nfs::memory::ClearTables_4a0600);
NFS_DIAGNOSTIC_CODE(0x004a0600, nfs::memory::ClearTables_4a0600);
