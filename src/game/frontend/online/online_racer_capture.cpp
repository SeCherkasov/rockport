#include "game/sim/object_index_storage.h"
#include "game/sim/bound_interface_registry.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/frontend/online/onlineracer.h"
#include "game/containers/ordered_tree_construction.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/world/vehicles/car_state_record.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "game/sim/clock.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);
}
namespace nfs::world {
void* NFS_THISCALL Construct_74d510(void* self, void* description);
}

namespace nfs::frontend {

__attribute__((naked, noipa))
float NFS_THISCALL OnlineRacer::ReadTimeRemaining(const OnlineRacer*) {
    asm volatile("flds %c0(%%ecx)\n\tret"
                 :: "i"(offsetof(OnlineRacer, timeRemaining)) : "memory");
}

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00760700, 677 bytes. A node hears a vehicle (first stack word; null
// does nothing). Under the node's mutex (+0xF90, 0x007EC1BD/0x007EC1C8)
// the record picked by +0xF88 (stride 0x74) is stamped with the vehicle
// and the sim time (0x007407C0 after 0x006E8DE0). If the vehicle says no
// through slot +0x24 that is all. Otherwise every child of the map at
// +0xF6C whose key is unknown to the keyed table at [0x0092FEB4] (count
// [0x0092FEBC], 0x005D51F0) or maps to nothing is dropped: its key leaves
// the 15-word table at 0x009B08A8, the child is destroyed (0x00760A50) and
// deleted (0x00652B00), and the tree node erased (0x0075DC50) -- the
// iterator is advanced (0x0073FB50) before the erase. Then for every
// entity in the array at [0x0092CE9C] (count [0x0092CEA4]) that answers
// yes to +0x88 and no to +0xBC and +0x7C: the map is created on first use
// (gFastMem 0x0C bytes, 0x0075F1D0), the key +8 of what slot +4 answers is
// inserted (0x0075DB90) and, when new, recorded in the first empty word of
// the table and given a fresh 0xFA4-byte child (0x00652AC0, 0x0074D510 on
// what slot +0x50 answers); the child then hears it through this very
// address. Thiscall, `ret 0x4`. The EH frame only unwinds.
using Hear760700TestFn = bool NFS_THISCALL(void* self);
using Hear760700PlainFn = void NFS_THISCALL(void* self);
using Hear760700EraseFn = void* NFS_THISCALL(void* tree, void* result,
                                             void* node);
using Hear760700AnswerFn = void* NFS_THISCALL(void* self);
using Hear760700InsertFn = void* NFS_THISCALL(void* tree, void* result,
                                              const void* value);
using Hear760700BuildFn = void* NFS_THISCALL(void* self, void* description);

__attribute__((force_align_arg_pointer))
void NFS_THISCALL OnlineRacer::CaptureVehicle(void* self, void* source) {
    if (source == nullptr) {
        return;
    }
    ::nfs::thread::SystemMutex::Lock(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90);
    const float now = ::nfs::sim::SimulationClock::ElapsedSeconds();
    unsigned char* const record =
        static_cast<unsigned char*>(self) + At<int>(self, 0xf88) * 0x74;
    ::nfs::world::CarStateRecord::CaptureFrom(reinterpret_cast<::nfs::world::CarStateRecord*>(record), source, now);
    if (!Slot<Hear760700TestFn>(source, 0x24)(source)) {
        ::nfs::thread::SystemMutex::Unlock(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90);
        return;
    }
    if (static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c != nullptr) {
        void* it = *At<void**>(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c, 0x4);
        while (it != At<void*>(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c, 0x4)) {
            void* const node = it;
            reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&it)->Next(
                ::nfs::containers::OrderedTreeNilByte::Byte15);
            const unsigned key = At<unsigned>(node, 0xc);
            if (key != 0) {
                unsigned char* const table =
                    reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
                void* const found = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
                    table, table + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8, key);
                if (found != nullptr && At<void*>(found, 0x4) != nullptr) {
                    continue;
                }
            }
            unsigned* const slots = ::nfs::OpaqueAt<unsigned>(NFS_AT(bss_009B08A8));
            for (unsigned i = 0; i < 15; ++i) {
                if (slots[i] == At<unsigned>(node, 0xc)) {
                    slots[i] = 0;
                }
            }
            void* const child = At<void*>(node, 0x10);
            if (child != nullptr) {
                ::nfs::frontend::OnlineRacer::Destroy(child);
                ::nfs::memory::runtime::Release(child);
            }
            void* erased;
            CodeAt<Hear760700EraseFn>(0x0075dc50u)(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c,
                                                   &erased, node);
        }
    }
    for (void** entry = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
         entry != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) + Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)));
         ++entry) {
        void* const entity = *entry;
        if (!Slot<Hear760700TestFn>(entity, 0x88)(entity)) {
            continue;
        }
        if (Slot<Hear760700TestFn>(entity, 0xbc)(entity)) {
            continue;
        }
        if (Slot<Hear760700TestFn>(entity, 0x7c)(entity)) {
            continue;
        }
        if (static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c == nullptr) {
            void* tree = ::nfs::memory::FastMemAlloc(::nfs::memory::kFastMem, 0xcu, nullptr);
            if (tree != nullptr) {
                static_cast<containers::OrderedTreeStorage*>(tree)->ConstructEmpty(
                    {&containers::AllocateSentinel_74cd10, 0x15});
            }
            static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c = tree;
        }
        void* const heard = Slot<Hear760700AnswerFn>(entity, 0x4)(entity);
        const unsigned key = At<unsigned>(heard, 0x8);
        unsigned value[2] = {key, 0};
        alignas(4) unsigned char result[8];
        void* const pair = CodeAt<Hear760700InsertFn>(0x0075db90u)(
            static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f6c, result, value);
        const bool fresh = At<unsigned char>(pair, 0x4) != 0;
        void* const node = At<void*>(pair, 0x0);
        if (fresh) {
            unsigned* const slots = ::nfs::OpaqueAt<unsigned>(NFS_AT(bss_009B08A8));
            for (unsigned i = 0; i < 15; ++i) {
                if (slots[i] == 0) {
                    slots[i] = key;
                    break;
                }
            }
            void* child = ::nfs::memory::runtime::Allocate(0xfa4u);
            if (child != nullptr) {
                child = ::nfs::Named<Hear760700BuildFn>(&::nfs::world::Construct_74d510)(
                    child, Slot<Hear760700AnswerFn>(entity, 0x50)(entity));
            }
            At<void*>(node, 0x10) = child;
        }
        OnlineRacer::CaptureVehicle(At<void*>(node, 0x10), heard);
    }
    ::nfs::thread::SystemMutex::Unlock(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00760700, nfs::frontend::OnlineRacer::CaptureVehicle);
NFS_DIAGNOSTIC_CODE(0x00760700, nfs::frontend::OnlineRacer::CaptureVehicle);

NFS_BIND_CODE(0x00735180, nfs::frontend::OnlineRacer::ReadTimeRemaining);
NFS_DIAGNOSTIC_CODE(0x00735180, nfs::frontend::OnlineRacer::ReadTimeRemaining);
