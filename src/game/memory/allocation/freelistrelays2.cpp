#include "core/hook.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// More unreferenced relays into the freelist allocator kept at 0x009117F4
// (table 0x00895568), the copies of those in memory/freelistrelays.cpp
// (belongs next to it). Each reads the pointer again, reads its table and
// tail-jumps through a fixed slot with ecx the pool.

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

// Slot 0x34 (0x0049D020) -- clears the size-class tables. Thiscall, `ret`.
using ClearTablesAtFn = unsigned NFS_THISCALL(void* self);

// 0x00445320 and 0x004462D0, 11 bytes each, byte for byte the copy of
// ClearTables_4a0600: slot 0x34, a tail jump whose eax goes back. The
// address is the template parameter only so that each copy is its own
// body. Cdecl, no arguments, `ret` (the slot's).
template <unsigned Address>
unsigned ClearTablesAt() {
    void* const pool = ::nfs::anim::CurrentAnimationChannelManager();
    return Slot<ClearTablesAtFn>(pool, 0x34)(pool);
}

// Slot 0x0C (0x0049CF10) -- the bytes in use. Thiscall, `ret`.
using Used48d5c0Fn = unsigned NFS_THISCALL(void* self);

// 0x0048D5C0, 11 bytes. The copy of UsedBytes_4a05f0: slot 0x0C, a tail
// jump whose eax goes back. Cdecl, no arguments, `ret` (the slot's).
unsigned UsedBytes_48d5c0() {
    void* const pool = ::nfs::anim::CurrentAnimationChannelManager();
    return Slot<Used48d5c0Fn>(pool, 0xc)(pool);
}

// Slot 0x24 (0x0049D140, AdoptIntoOwner_49d140 in
// anim/turnplanarpointinplace.cpp): one stack word, `ret 0x4`, answers the
// owner; it never reads ecx, so the pool riding there is harmless.
using Adopt445330Fn = void* NFS_THISCALL(void* self, void* item);

// 0x00445330, 11 bytes. Slot 0x24, a tail jump: the item word stays on
// the stack and the slot's `ret 0x4` takes it off, so this relay is
// stdcall with one word. The eax of the slot goes back.
void* NFS_STDCALL Adopt_445330(void* item) {
    void* const pool = ::nfs::anim::CurrentAnimationChannelManager();
    return Slot<Adopt445330Fn>(pool, 0x24)(pool, item);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00445320, nfs::memory::ClearTablesAt<0x00445320u>);
NFS_DIAGNOSTIC_CODE(0x00445320, nfs::memory::ClearTablesAt<0x00445320u>);
NFS_BIND_CODE(0x004462d0, nfs::memory::ClearTablesAt<0x004462d0u>);
NFS_DIAGNOSTIC_CODE(0x004462d0, nfs::memory::ClearTablesAt<0x004462d0u>);
NFS_BIND_CODE(0x0048d5c0, nfs::memory::UsedBytes_48d5c0);
NFS_DIAGNOSTIC_CODE(0x0048d5c0, nfs::memory::UsedBytes_48d5c0);
NFS_BIND_CODE(0x00445330, nfs::memory::Adopt_445330);
NFS_DIAGNOSTIC_CODE(0x00445330, nfs::memory::Adopt_445330);
