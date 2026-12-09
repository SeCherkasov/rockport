#include "game/render/geometry/render_pools.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/race/objects/gameplay_object.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/sim/object_index_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/race/activities/activity_record_cursor.h"
#include "core/original_data/dead/objects.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/containers/ordered_tree_sentinels.h"
#include <bit>
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/frontend/screens/screen_layer_records.h"
#include "game/memory/runtime_memory.h"
#include "game/containers/key_heap_ordering.h"
#include "game/sim/interface_index.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The same three arguments the wrapper took, with the first of them used as the
// object the call is made on.
template <unsigned Target>
unsigned CallAsMethodFirst(void* self, void* a, void* b) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*, void*)>(Target)(
        self, a, b);
}

// A ring is walked and one virtual is called on every item in it. The head is
// read again on each turn, as in the original.
template <unsigned Head, unsigned Slot>
void NFS_THISCALL ForEachVirtual(void* self, void* arg) {
    void* node = *static_cast<void**>(At<void*>(self, Head));
    while (node != At<void*>(self, Head)) {
        void* item = At<void*>(node, 8);
        void** vtable = *reinterpret_cast<void***>(item);
        reinterpret_cast<void NFS_THISCALL (*)(void*, void*)>(
            vtable[Slot / 4u])(item, arg);
        node = *static_cast<void**>(node);
    }
}

// Every pointer in the range is handed to the function, which is also what the
// original leaves behind in eax -- on both paths.
inline void* ForEachDeref(void** begin, void** end, void (*apply)(void*)) {
    while (begin != end) {
        apply(*begin);
        ++begin;
    }
    return reinterpret_cast<void*>(apply);
}

// The object eight bytes back, handed to the same call once per index. A null
// object stays null instead of becoming minus eight.
template <auto Object, unsigned Target, unsigned Count>
void NFS_THISCALL RepeatIndexed(void* self) {
    void* item = self != nullptr
                     ? static_cast<void*>(static_cast<unsigned char*>(self) - 8)
                     : nullptr;
    for (unsigned i = 0; i < Count; ++i) {
        if constexpr (Target == 0x006f41e0u || Target == 0x006f4260u) {
            sim::InterfaceIndex::At(reinterpret_cast<void*>(Object.Address()), i)
                .Remove(reinterpret_cast<unsigned>(item));
        } else {
            CodeAt<void NFS_THISCALL(void*, void*, unsigned)>(Target)(
                reinterpret_cast<void*>(Object.Address()), item, i);
        }
    }
}

// One global object is made once, under a name and two sizes
template <auto Slot, auto Name, unsigned Second, unsigned First>
void CreateGlobal() {
    *reinterpret_cast<void**>(Slot.Address()) =
        ::nfs::CodeAt<void*(unsigned, unsigned, unsigned, unsigned)>(0x004662e0u)(
            First, Second, Name.Address(), 0u);
}

// The argument goes on with a constant beside it, and the object goes on with
// them: the original never touches ecx, and its target reads it as `this`.
// Written as stdcall this shape dropped the object on the floor, and `make
// livein` said so for all seven copies at once -- which is what it is for.
template <unsigned Target, unsigned Second>
unsigned NFS_THISCALL ForwardWithConst(void* self, void* a) {
    return CodeAt<unsigned NFS_THISCALL(void*, void*, unsigned)>(Target)(
        self, a, Second);
}

// The object in the field is released through its first virtual and the
// field is cleared. Two spellings of it are in the image: in half the
// copies the test jumps over the clearing store, in the other half it jumps
// onto it. Both leave the field zero, because that is what it already holds
// on that path; the clearing is written unconditionally here.
template <unsigned Field>
void NFS_THISCALL ReleaseSlot(void* self) {
    void* held = At<void*>(self, Field);
    if (held != nullptr) {
        void** vtable = *reinterpret_cast<void***>(held);
        reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned)>(vtable[0])(
            held, 1u);
    }
    At<void*>(self, Field) = nullptr;
}

// True only while the world is up, its field is filled, and the state is this
// one exactly.
template <unsigned Value>
unsigned StateIsExactly() {
    void* world = *reinterpret_cast<void**>(static_cast<int>(::nfs::race::PublishedRaceStatus::Address()));
    if (world == nullptr) {
        return 0u;
    }
    void* state = At<void*>(world, 0x1968);
    if (state == nullptr) {
        return 0u;
    }
    // The field is not only tested, it is the object the answer is asked of:
    // the original puts it in ecx and 0x5faa20 reads it as `this`.
    return static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(state)->RaceType()) == Value
               ? 1u : 0u;
}

// The call is made on a member of the object rather than on the object
//
// The maximum-level target has a proved two-word/full-EAX packet and calls
// its subject owner directly. Other targets retain their existing raw profile.
//
// The answer stays `unsigned` on purpose. 0x00677FE0 sets only `al`
// (`mov al,bl` at 0x00678135) and leaves junk in the top three bytes, but the
// original wrapper at 0x007A56A0 passes eax straight out -- `call 0x677fe0;
// add esp,0x8; ret 0x4' -- so a narrower type would have GCC mask what the
// original hands over whole.
template <unsigned Offset, unsigned Target>
unsigned NFS_THISCALL CallOnFieldBase(void* self, void* arg) {
    if constexpr (Target == 0x00672e80u) {
        // The existing two-word packet carries kind as a full pointer word.
        return std::bit_cast<unsigned>(::nfs::attrib::JunkmanSlotOperations::ReadMaxLevel(
            static_cast<unsigned char*>(self) + Offset,
            std::bit_cast<int>(reinterpret_cast<unsigned>(arg))));
    } else {
        return ::nfs::CodeAt<unsigned(void*, void*)>(Target)(
            static_cast<unsigned char*>(self) + Offset, arg);
    }
}

// The object in the global is released through its first virtual and the
// global is cleared. Two spellings of it are in the image: in five copies
// the test jumps onto the clearing store, in two it jumps over it to the
// return. Both leave the global zero, because that is what it already holds
// on that path; the clearing is written unconditionally here.
template <auto Slot>
void ReleaseGlobalSlot() {
    void* held = *reinterpret_cast<void**>(Slot.Address());
    if (held != nullptr) {
        void** vtable = *reinterpret_cast<void***>(held);
        reinterpret_cast<void NFS_THISCALL (*)(void*, unsigned)>(vtable[0])(
            held, 1u);
    }
    *reinterpret_cast<unsigned*>(Slot.Address()) = 0u;
}
// The object behind a global answers through one of its virtuals, and the only
// argument is handed on unchanged.
template <auto Global, unsigned Slot>
unsigned CallGlobalVirtual(void* arg) {
    void* self = *reinterpret_cast<void**>(Global.Address());
    void** vtable = *reinterpret_cast<void***>(self);
    return reinterpret_cast<unsigned (NFS_THISCALL *)(void*, void*)>(
        vtable[Slot / 4])(self, arg);
}

// The tail of a scalar deleting destructor: the low bit of the flag says the
// block belongs to the caller of new, and the size is known at the call site
// because the type is.
template <unsigned Size>
void* NFS_THISCALL FreeIfFlagSized(void* self, unsigned flags) {
    if ((flags & 1u) != 0 && self != nullptr) {
        nfs::memory::PoolFree(self, Size, nullptr);
    }
    return self;
}

// The same tail, with the block returned to the general heap by name instead of
// to the pool by size.
template <unsigned Free>
void* NFS_THISCALL FreeIfFlag(void* self, unsigned flags) {
    if ((flags & 1u) != 0) {
        CodeAt<void(void*)>(Free)(self);
    }
    return self;
}

// A pair is looked up in a global array of eight-byte entries and its second
// word is the answer. The search answers with a null on a miss, not with the
// end of the range, which is why the test is against zero.
template <auto Count, auto Base>
void* LookupPair(void* key) {
    if (key == nullptr) {
        return nullptr;
    }
    unsigned count = *reinterpret_cast<unsigned*>(Count.Address());
    unsigned char* base = *reinterpret_cast<unsigned char**>(Base.Address());
    void** hit = ::nfs::CodeAt<void**(void*, void*, void*)>(0x005d51f0u)(
        base, base + count * 8u, key);
    return hit == nullptr ? nullptr : hit[1];
}

// Whole blocks are moved front to back, and the words inside one block go front
// to back too, which is what `rep movsd` does.
template <unsigned Words>
void CopyBlocksForward(unsigned char* first, unsigned char* last,
                       unsigned char* result) {
    while (first != last) {
        for (unsigned i = 0; i < Words; ++i) {
            reinterpret_cast<unsigned*>(result)[i] =
                reinterpret_cast<const unsigned*>(first)[i];
        }
        first += Words * 4u;
        result += Words * 4u;
    }
}

// The head of a tree: a node is taken, marked, and made its own parent, left
// and right, and the size is set to zero.
template <void* (*Allocate)()>
void* NFS_THISCALL BuildTreeHead(void* self) {
    unsigned char* node =
        static_cast<unsigned char*>(Allocate());
    At<unsigned char*>(self, 4) = node;
    node[0xf] = 1;
    // The original re-reads the field before each of the three stores; keeping
    // that is free and it is what the bytes say.
    unsigned char* head = At<unsigned char*>(self, 4);
    *reinterpret_cast<unsigned char**>(head + 4) = head;
    head = At<unsigned char*>(self, 4);
    *reinterpret_cast<unsigned char**>(head) = head;
    head = At<unsigned char*>(self, 4);
    *reinterpret_cast<unsigned char**>(head + 8) = head;
    At<unsigned>(self, 8) = 0u;
    return self;
}

// Two floats are asked for through pointers to the caller's own stack and only
// the first of them is the answer. The original leaves it on the x87 stack,
// which is where a float return goes.
template <unsigned Target>
float ComputePair(void* arg) {
    float out[2];
    // `CodeAt`, not `OriginalAt`: the original makes a plain `call Target`
    // here, and some of the targets are addresses we have since replaced.
    CodeAt<void(void*, float*, float*)>(Target)(arg, &out[1], &out[0]);
    return out[0];
}

// count * 5 << Shift bytes back to the small-block pool, and nothing at all for
// a null block. The tag is a name the pool keeps for its own accounting.
template <unsigned Shift, unsigned Tag>
void NFS_STDCALL FreeFiveScaled(void* block, unsigned count) {
    if (block == nullptr) {
        return;
    }
    nfs::memory::PoolFree(block, (count * 5u) << Shift,
                          reinterpret_cast<const char*>([]() -> unsigned {
                              if constexpr (Tag == 0x00890f10u) {
                                  return NFS_AT(stlPoolTag);
                              } else {
                                  static_assert(Tag == 0x00000000u);
                                  return Tag;
                              }
                          }()));
}

// A held object is let go through a call on a sub-object, the owner is told it
// no longer has us, and the field that pointed back is cleared. Each of the
// three steps stands on its own test.
template <unsigned Flag, unsigned Sub, unsigned Owner, unsigned Field,
          unsigned Target>
void NFS_THISCALL DetachOwned(void* self) {
    if (At<void*>(self, Flag) != nullptr) {
        CodeAt<void NFS_THISCALL(void*, unsigned)>(Target)(
            static_cast<unsigned char*>(self) + Sub, 0u);
    }
    void* owner = At<void*>(self, Owner);
    if (owner != nullptr) {
        At<unsigned>(owner, 0x94) = 0u;
    }
    At<unsigned>(self, Field) = 0u;
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x0043f0b0, nfs::shape4::BuildTreeHead<&::nfs::containers::AllocateSentinel_41c8a0>);
NFS_DIAGNOSTIC_CODE(0x0043f0b0, nfs::shape4::BuildTreeHead<&::nfs::containers::AllocateSentinel_41c8a0>);
NFS_BIND_CODE(0x00445360, nfs::shape4::CallGlobalVirtual<NFS_COPY_LOCATION(bss_009117F4), 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00445360, nfs::shape4::CallGlobalVirtual<NFS_COPY_LOCATION(bss_009117F4), 0x2cu>);
NFS_BIND_CODE(0x00466350, nfs::shape4::CallAsMethodFirst<0x465fd0u>);
NFS_DIAGNOSTIC_CODE(0x00466350, nfs::shape4::CallAsMethodFirst<0x465fd0u>);
NFS_BIND_CODE(0x0046a7d0, nfs::shape4::DetachOwned<0x30u, 0x2cu, 0x28u, 0x44u, 0x7869c0u>);
NFS_DIAGNOSTIC_CODE(0x0046a7d0, nfs::shape4::DetachOwned<0x30u, 0x2cu, 0x28u, 0x44u, 0x7869c0u>);
NFS_BIND_CODE(0x004c0ff0, nfs::shape4::CopyBlocksForward<0xbu>);
NFS_DIAGNOSTIC_CODE(0x004c0ff0, nfs::shape4::CopyBlocksForward<0xbu>);
// eInitModels, Ecstasy/eModel.cpp -- EA's name for this instantiation.
NFS_BIND_CODE(0x004fb810, nfs::shape4::CreateGlobal<
    ::nfs::render::kModelPool, NFS_COPY_LOCATION(rdata_00899D54), 0xe74u, 0x18u>);
NFS_DIAGNOSTIC_CODE(0x004fb810, nfs::shape4::CreateGlobal<
    ::nfs::render::kModelPool, NFS_COPY_LOCATION(rdata_00899D54), 0xe74u, 0x18u>);
NFS_BIND_CODE(0x00572050, nfs::shape4::ReleaseGlobalSlot<NFS_COPY_LOCATION(bss_0091D21C)>);
NFS_DIAGNOSTIC_CODE(0x00572050, nfs::shape4::ReleaseGlobalSlot<NFS_COPY_LOCATION(bss_0091D21C)>);
NFS_BIND_CODE(0x00582d00, nfs::frontend::screen_layer_entries::Delete);
NFS_DIAGNOSTIC_CODE(0x00582d00, nfs::frontend::screen_layer_entries::Delete);
NFS_BIND_CODE(0x005dd790, nfs::attrib::GameplayManager::DestroyCurrent);
NFS_DIAGNOSTIC_CODE(0x005dd790, nfs::attrib::GameplayManager::DestroyCurrent);
NFS_BIND_CODE(0x007a56a0, nfs::shape4::CallOnFieldBase<0x8u, 0x677fe0u>);
NFS_DIAGNOSTIC_CODE(0x007a56a0, nfs::shape4::CallOnFieldBase<0x8u, 0x677fe0u>);

}  // namespace
