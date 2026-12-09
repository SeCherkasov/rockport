#include "game/world/original_data/world_object_slots.h"
#include "game/world/streaming/car_loaded_resource_state.h"
#include "game/world/render/view_listener_registry.h"
#include "game/memory/runtime_memory.h"
#include "game/car/render/car_render_info_construction.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// zWorld.obj bodies around the tree of heard vehicles (0x00760700 and
// its neighbours).

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x007605B0, 278 bytes. For every car render connection in the array at
// [0x009B37CC] (count [0x009B37D4]) whose state +0x28 is 1: the car loader
// in the list headed at 0x009B2C58 (link at +0, id at +0x6D0) matching the
// id at +0x304 of the connection's car (+0x40) must exist, have +0x08 set
// and be loaded -- the inlined 0x0073A760: +0x348 with +0x18 == 2, +0x34C
// with +0x08 == 2, +0x350 answering yes to 0x0073A2A0. Then a new 0x17E0-
// byte render info (0x0075F5D0 on the car, or null) is handed to slot +0x14
// of the connection and the array base is read again; the walk pointer
// itself runs on, as in the original. The EH frame only unwinds. Cdecl, no
// arguments, bare `ret`.
using Attach7605b0SetFn = void NFS_THISCALL(void* self, void* info);

static bool Ready_7605b0(void* conn) {
    const unsigned id = At<unsigned>(At<void*>(conn, 0x40), 0x304);
    void* const head = &NFS_OBJ(carLoaderStorage, .field_58);
    void* loader = NFS_OBJ(carLoaderStorage, .field_58);
    if (loader == head) {
        return false;
    }
    while (At<unsigned>(loader, 0x6d0) != id) {
        loader = At<void*>(loader, 0x0);
        if (loader == head) {
            return false;
        }
    }
    if (At<void*>(loader, 0x8) == nullptr) {
        return false;
    }
    void* const first = At<void*>(loader, 0x348);
    if (first == nullptr || At<int>(first, 0x18) != 2) {
        return false;
    }
    void* const second = At<void*>(loader, 0x34c);
    if (second == nullptr || At<int>(second, 0x8) != 2) {
        return false;
    }
    void* const skin = At<void*>(loader, 0x350);
    if (skin == nullptr) {
        return false;
    }
    return ::nfs::world::CarLoadedResourceState::SkinIsComplete(
        static_cast<const ::nfs::world::CarLoadedSkinState*>(skin)) != 0;
}

void Attach_7605b0() {
    const auto& listeners = ::nfs::world::RenderViewListeners();
    void** begin = listeners.Entries();
    for (void** entry = begin;
         entry != begin + listeners.Count(); ++entry) {
        void* const conn = *entry;
        if (At<int>(conn, 0x28) != 1 || !Ready_7605b0(conn)) {
            continue;
        }
        void* info = ::nfs::memory::runtime::Allocate(0x17e0u);
        if (info != nullptr) {
            info = ::nfs::car::ConstructCarRenderInfo(
                static_cast<::nfs::car::CarRenderInfoConstruction*>(info),
                At<void*>(conn, 0x40));
        }
        Slot<Attach7605b0SetFn>(conn, 0x14)(conn, info);
        begin = listeners.Entries();
    }
}

}  // namespace nfs::world
NFS_BIND_CODE(0x007605b0, nfs::world::Attach_7605b0);
NFS_DIAGNOSTIC_CODE(0x007605b0, nfs::world::Attach_7605b0);
