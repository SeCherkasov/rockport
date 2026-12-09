#include "game/file/archives/resource_file.h"
#include "game/world/roads/trackstreamer.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/canimscene.h"
#include "game/anim/legacy/worldaniminstancedirectory.h"
#include "game/anim/resources/fixed_animation_kinds.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"

namespace nfs::memory {
int bCountFreeSlots(const void* self);;
using bCountFreeSlotsFn = int(const void* self);;
}  // namespace nfs::memory
// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
unsigned short* NFS_THISCALL ReadTag_48ec00(void* self, unsigned short* out);
}  // namespace nfs::anim
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// Seven bodies of the animation scene directory, spread between 0x00445530 and
// 0x004A1000 and held together by one data shape rather than by their
// addresses: the intrusive doubly linked list MSVC inlined everywhere in this
// subsystem.
//
// The list is written as a pair of slots inside the owner -- a head at +0x00 of
// the pair and a "where the next link goes" pointer at +0x04 -- and every node
// carries the same two words at its own +0x00 and +0x04. Two of the four places
// below hang the node off the block the allocator handed back; the third hangs
// it off `block + 4`, which is why the walk at 0x0044AE10 subtracts four from
// every link it reads before it looks at a field. That subtraction is the only
// thing that says which of the two shapes a given list is, and it is quoted
// here rather than hidden behind a node type.
//
// Two of them share a second habit worth naming. The original re-reads a global
// counter out of memory after the call that may have moved it, and increments
// what it read back rather than the value it already had in a register. That is
// kept verbatim: the calls in between are still the game's.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using FreeSlotFn = void(void* pool, void* item);
using PoolWordFn = int(void* pool);
using DropPoolFn = void* (void* pool);
using ReleaseFn = void* (void* block);
using HeapFreeFn = void(void* block);
using InitDirectoryFn = void NFS_THISCALL(void* self);
using KindOfFn = unsigned short* NFS_THISCALL(void* entry, unsigned short* out);

}  // namespace

// 0x00445530. cdecl, one stack argument, bare `ret`.
//
// Give one item back to the pool behind 0x0090D9B0, and let the pool itself go
// when the item was the last one out: 0x0045F160 answers the pool's high water
// mark and 0x0045F150 the same mark less what is still handed out, so the two
// agree exactly when nothing is.
//
// The pool pointer is read out of the global afresh before each of the four
// calls, as the original reads it.
void ReleaseScenePool_445530(void* item) {
    ::nfs::CodeAt<FreeSlotFn>(0x00463ca0u)(NFS_OBJ(data_0090D9B0), item);

    const int mark = ::nfs::CodeAt<PoolWordFn>(0x0045f160u)(
        NFS_OBJ(data_0090D9B0));
    const int spare = ::nfs::Named<::nfs::memory::bCountFreeSlotsFn>(&::nfs::memory::bCountFreeSlots)(
        NFS_OBJ(data_0090D9B0));
    if (spare != mark) return;

    ::nfs::memory::SlotPoolManager::DestroyCurrent(NFS_OBJ(data_0090D9B0));
    NFS_OBJ(data_0090D9B0) = nullptr;
    Global<unsigned char>(NFS_AT(data_0090D9B4)) = 0;
}

// 0x0044E250. cdecl, no arguments, bare `ret`.
//
// Empty the list whose sentinel is the pair of words at 0x0090DAE0. Each entry
// names a subject at +0x08 and a kind at +0x10; the subject is detached, then
// the block at subject+0x3C is given back -- to the world scene at 0x009AA9D0
// when the kind is one, and to the heap otherwise. The `2` case and the default
// case of the original are the same three instructions written twice; they are
// one branch here.
//
// The successor is read into edi before anything else happens, because the
// entry itself is freed at the end of the turn.
void DrainSceneList_44e250() {
    void* entry = NFS_OBJ(data_0090DAE0, .field_00);
    if (entry == reinterpret_cast<void*>(NFS_AT(data_0090DAE0))) return;

    do {
        void* const next = At<void*>(entry, 0x00);

        ::nfs::file::ResourceFile::Unload(
            static_cast<::nfs::file::ResourceFile*>(At<void*>(entry, 0x08)));

        if (At<int>(entry, 0x10) == 1) {
            ::nfs::world::ReleaseTrackUserMemory(
                &::nfs::world::TrackStreamer::Current(),
                At<void*>(At<void*>(entry, 0x08), 0x3c));
        } else {
            ::nfs::Named<HeapFreeFn>(&::nfs::memory::HeapFree)(
                At<void*>(At<void*>(entry, 0x08), 0x3c));
        }

        void* const forward = At<void*>(entry, 0x00);
        void* const back = At<void*>(entry, 0x04);
        At<void*>(back, 0x00) = forward;
        At<void*>(forward, 0x04) = back;

        ::nfs::memory::runtime::Release(entry);

        entry = next;
    } while (entry != reinterpret_cast<void*>(NFS_AT(data_0090DAE0)));
}

// 0x004A1000. thiscall, one stack argument, `ret 4`.
//
// Look a kind code up in the table the object carries: a count at self+0x00 and
// twelve-byte entries from self+0x04. The code of an entry is the halfword at
// its +0x0A, which 0x0048EC00 copies into a slot the caller hands it and then
// answers the slot; the original hands it its own argument slot, which `ret 4`
// throws away, so a local of our own is the same slot with a shorter life.
//
// The fixed FPS entry takes priority over the object's entries.
void* NFS_THISCALL FindKindEntry_4a1000(void* self, unsigned short key) {
    if (auto* const fixed = FixedAnimationKinds::At(key)) {
        return fixed;
    }

    const int count = At<int>(self, 0x00);
    unsigned char* entry = static_cast<unsigned char*>(self) + 4;
    for (int index = 0; index < count; ++index) {
        unsigned short probe;
        if (*::nfs::Named<KindOfFn>(&::nfs::anim::ReadTag_48ec00)(entry, &probe) == key)
            return static_cast<unsigned char*>(self) + 4 + index * 12;
        entry += 12;
    }
    return nullptr;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00445530, nfs::anim::ReleaseScenePool_445530);
NFS_DIAGNOSTIC_CODE(0x00445530, nfs::anim::ReleaseScenePool_445530);
NFS_BIND_CODE(0x0044e250, nfs::anim::DrainSceneList_44e250);
NFS_DIAGNOSTIC_CODE(0x0044e250, nfs::anim::DrainSceneList_44e250);
NFS_BIND_CODE(0x004a1000, nfs::anim::FindKindEntry_4a1000);
NFS_DIAGNOSTIC_CODE(0x004a1000, nfs::anim::FindKindEntry_4a1000);
