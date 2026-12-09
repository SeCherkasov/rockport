#include "game/race/characters/gameplay_character.h"

#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/stl/algorithms/sortedmap.h"

namespace nfs::sweep13 {
void NFS_THISCALL WRoadNav_CancelPathFinding(void* self);
}
namespace nfs::stl {
template<class T>
unsigned* NFS_THISCALL MapIndex(TreeOf<T>* self, const unsigned* key);
}

namespace nfs::race {
namespace {
struct __attribute__((may_alias)) VehicleInterface {
    unsigned vtable;
    void* interfaces;
};
static_assert(offsetof(VehicleInterface, interfaces) == 4);

template<class Function>
Function* VirtualMethod(unsigned table, unsigned offset) {
    return reinterpret_cast<Function**>(table)[offset / 4u];
}

void* FindInterface(void* object, unsigned key) {
    void* const list = static_cast<volatile VehicleInterface*>(object)->interfaces;
    return stl::SortedFindValue8(list, CodeAddress(key));
}
}

void GameplayCharacter::CancelVehicleNavigation(void* vehicle) {
    void* const driver = FindInterface(vehicle, 0x00403700u);
    if (driver == nullptr) {
        return;
    }
    const unsigned table = static_cast<volatile VehicleInterface*>(driver)->vtable;
    void* const navigator = VirtualMethod<void* NFS_THISCALL(void*)>(table, 0x48)(driver);
    if (navigator != nullptr) {
        sweep13::WRoadNav_CancelPathFinding(navigator);
    }
}

void GameplayCharacter::ReturnVehicleToCache(void* vehicle, volatile unsigned& key) {
    auto& owner = *static_cast<volatile GameplayCharacter*>(this);
    void* const attached = owner.attachedObject;
    const unsigned attachedTable = static_cast<volatile VehicleInterface*>(attached)->vtable;
    VirtualMethod<void* NFS_THISCALL(void*)>(attachedTable, 0x84)(attached);

    // Keep this table and manager across the instance callback, in native order.
    const unsigned vehicleTable = static_cast<volatile VehicleInterface*>(vehicle)->vtable;
    attrib::GameplayManager* const manager = attrib::GameplayManager::Current();
    auto* const instance = static_cast<attrib::CollectionHandle*>(
        VirtualMethod<void* NFS_THISCALL(void*)>(vehicleTable, 0x44)(vehicle));
    key = instance->Key();
    unsigned* const slot = stl::MapIndex<stl::Node18>(
        &manager->tree_8c, const_cast<const unsigned*>(&key));
    *slot = reinterpret_cast<unsigned>(vehicle);
    // The map operation can change the owner flags; clear the fresh byte.
    owner.flags &= 0xfeu;
}

void GameplayCharacter::ReleaseVehicle(volatile unsigned& argument) {
    if (FindInterface(reinterpret_cast<void*>(argument), 0x004040e0u) == nullptr) {
        return;
    }
    auto& owner = *static_cast<volatile GameplayCharacter*>(this);
    void* const vehicle = FindInterface(owner.attachedObject, 0x00402830u);
    CancelVehicleNavigation(vehicle);
    if ((owner.flags & 1u) != 0) {
        ReturnVehicleToCache(vehicle, argument);
    }
    owner.attachedObject = nullptr;
    Unspawn();
}
}  // namespace nfs::race
