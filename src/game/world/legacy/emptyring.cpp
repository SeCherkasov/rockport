#include "game/world/original_data/world_object_slots.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// EmptyRing, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0074C6F0, 45 bytes. Empties the ring list headed at this (first at
// +0x0, last at +0x4): unlinks the first node, points the last back at the
// head when it was that node, and returns the node to the pool at
// 0x009B0950 (bFree 0x00463CA0, cdecl, pool then block). thiscall, bare
// `ret`.
using Empty74c6f0FreeFn = void(void* pool, void* block);

void NFS_THISCALL EmptyRing_74c6f0(void* self) {
    while (At<void*>(self, 0x0) != self) {
        void* const node = At<void*>(self, 0x0);
        At<void*>(self, 0x0) = At<void*>(node, 0x0);
        if (At<void*>(self, 0x4) == node) {
            At<void*>(self, 0x4) = self;
        }
        ::nfs::CodeAt<Empty74c6f0FreeFn>(0x00463ca0u)(NFS_OBJ(carEffectPositionPoolStorage, .pool),
                                               node);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074c6f0, nfs::world::EmptyRing_74c6f0);
NFS_DIAGNOSTIC_CODE(0x0074c6f0, nfs::world::EmptyRing_74c6f0);
