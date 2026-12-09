#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/original.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Function> Function* VirtualMethod(void* object, unsigned offset) {
    return reinterpret_cast<Function**>(*static_cast<void***>(object))[offset / 4u];
}
struct __attribute__((may_alias)) PlayerObject {
    void* vtable;
    void* interfaces;
};
struct __attribute__((may_alias)) GameplayStatus {
    unsigned char unk_00[0x1960];
    void* activity;
};
static_assert(offsetof(PlayerObject, interfaces) == 4);
static_assert(offsetof(GameplayStatus, activity) == 0x1960);
}

void GameplayManager::ReadPursuitInterfaces(void** pursuit, void** statistics) {
    PlayerObject* object = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        const unsigned playerListAddress = ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset);
        void* const player = *Global<void**>(playerListAddress);
        if (player != nullptr) {
            object = static_cast<PlayerObject*>(
                VirtualMethod<void* NFS_THISCALL(void*)>(player, 4)(player));
        }
    }
    void* active = nullptr;
    if (object != nullptr) {
        void* const handle = stl::SortedFindValue8(object->interfaces,
                                                  CodeAddress(0x00403700u));
        if (handle != nullptr) {
            active = VirtualMethod<void* NFS_THISCALL(void*)>(handle, 0xa0)(handle);
        }
    }
    *pursuit = active;
    // The first output can alias the object's interface pointer. Read it again.
    *statistics = object != nullptr
        ? stl::SortedFindValue8(object->interfaces, CodeAddress(0x004037e0u))
        : nullptr;
}

void GameplayManager::UpdateTriggers() {
    const bool idle = Global<GameplayStatus*>(::nfs::race::PublishedRaceStatus::Address())->activity == nullptr;
    void* pursuit = nullptr;
    void* statistics;
    ReadPursuitInterfaces(&pursuit, &statistics);
    const bool pursued = pursuit != nullptr;
    const bool stateIsTwo = pursued &&
        VirtualMethod<int NFS_THISCALL(void*)>(pursuit, 0x114)(pursuit) == 2;
    field_2d0 = idle && !pursued;
    field_2ce = idle && !pursued;
    field_2cf = idle && (!pursued || stateIsTwo);
}

}  // namespace nfs::attrib
