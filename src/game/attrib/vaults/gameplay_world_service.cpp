#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"
#include "game/sim/interface_index_storage.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/streaming/track_streamer_readiness.h"

namespace nfs::init {
void* NFS_THISCALL Construct_621e80(void* self, unsigned value);
}
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}
namespace nfs::world {
void World_RestoreProps_74d320();
}

namespace nfs::attrib {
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

// Native 0x005EBB10: ECX is the manager; there are no stack arguments.
void NFS_THISCALL GameplayManager::NotifyWorldService(GameplayManager* manager) {
    using MarkerFn = void* NFS_THISCALL(void* self, unsigned key);
    using ObjectFn = void* NFS_THISCALL(void* player);
    using FindFn = void* NFS_THISCALL(void* list, unsigned iid);
    using PlaceFn = void NFS_THISCALL(void* iface, const void* position,
                                      const void* heading);
    using PlainSlotFn = void NFS_THISCALL(void* object);
    using IntSlotFn = void NFS_THISCALL(void* object, int value);
    using AskFn = bool NFS_THISCALL(void* object);
    using PlainFn = void();
    using AllocateFn = void*(unsigned bytes);
    using FadeOffFn = void* NFS_THISCALL(void* event, unsigned message);

    volatile auto& jumpPending = manager->field_2b4;
    volatile auto& garageVisit = manager->field_2b5;
    volatile auto& markerKey = manager->field_2b8;
    if (jumpPending == 0) {
        return;
    }
    if (world::TrackLoadingInProgress(&world::TrackStreamer::Current())) {
        return;
    }

    const unsigned key = markerKey;
    if (key != 0) {
        auto* const marker = static_cast<unsigned char*>(
            CodeAt<MarkerFn>(0x005dd930u)(manager, key));
        const unsigned count = *reinterpret_cast<unsigned*>(
            sim::RegisteredInterfaceIndices::Address(sim::kWorldPlayerCountOffset));
        void* const player = count != 0
            ? *reinterpret_cast<void**>(sim::RegisteredInterfaceIndices::Address(
                  sim::kWorldPlayerWordsOffset))
            : nullptr;
        void* const object = Slot<ObjectFn>(player, 0x4)(player);
        void* const iface = Named<FindFn>(&stl::SortedFindValue8)(
            At<void*>(object, 0x4), CodeAddress(0x004040e0u));
        if (iface != nullptr) {
            Slot<PlaceFn>(iface, 0x68)(iface, marker + 0x28, marker + 0x34);
            Slot<PlainSlotFn>(iface, 0x80)(iface);
        }
        const bool restoreGarage = garageVisit != 0;
        markerKey = 0;
        if (restoreGarage) {
            Named<PlainFn>(&world::World_RestoreProps_74d320)();
            CodeAt<PlainFn>(0x0041ace0u)();
            void* const first = NFS_OBJ(trafficManagerListener);
            Slot<IntSlotFn>(first, 0x4)(first, 1);
            // A callback may replace the object before the next slot call.
            void* second = NFS_OBJ(copManagerPursuitFace);
            Slot<IntSlotFn>(second, 0x8)(second, 1);
            second = NFS_OBJ(copManagerPursuitFace);
            Slot<IntSlotFn>(second, 0x2c)(second, 0);
            second = NFS_OBJ(copManagerPursuitFace);
            Slot<IntSlotFn>(second, 0x34)(second, 1);
        }
    }
    if (garageVisit != 0) {
        void* const second = NFS_OBJ(copManagerPursuitFace);
        if (!Slot<AskFn>(second, 0x20)(second)) {
            void* const again = NFS_OBJ(copManagerPursuitFace);
            Slot<IntSlotFn>(again, 0x34)(again, 1);
        } else {
            garageVisit = 0;
            jumpPending = 0;
        }
    } else {
        jumpPending = 0;
    }
    if (jumpPending != 0) {
        return;
    }
    void* const event = Named<AllocateFn>(&memory::BumpAllocate)(0xc);
    if (event != nullptr) {
        Named<FadeOffFn>(&init::Construct_621e80)(event, 0x0161a918u);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ebb10, nfs::attrib::GameplayManager::NotifyWorldService);
NFS_DIAGNOSTIC_CODE(0x005ebb10, nfs::attrib::GameplayManager::NotifyWorldService);
