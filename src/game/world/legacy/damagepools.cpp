#include "game/car/original_data/car_resource_slots.h"
#include "core/hook.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Teardown of the two slot pools the damage zones are taken from
// (car/partdamagebehaviour.cpp takes from them).

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0073EB60, 27 bytes. bDeleteSlotPool (0x00466330, cdecl, the pool) on
// the pool at [0x009B0A78], then on the one at [0x009B0A7C]. cdecl, no
// arguments, `ret`.
void DeleteDamagePools_73eb60() {
    ::nfs::memory::SlotPoolManager::DestroyCurrent(NFS_OBJ(vehicleDamagePartPool));
    ::nfs::memory::SlotPoolManager::DestroyCurrent(NFS_OBJ(vehicleDamageZonePoolStorage, .pool));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073eb60, nfs::world::DeleteDamagePools_73eb60);
NFS_DIAGNOSTIC_CODE(0x0073eb60, nfs::world::DeleteDamagePools_73eb60);
