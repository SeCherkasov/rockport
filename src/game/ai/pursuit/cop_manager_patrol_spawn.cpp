#include "game/ai/spawn/spawn_candidates.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}

unsigned char AICopManager::SpawnPatrol() {
    void* const car = AcquireVehicle(this, NFS_OBJ(carVehicleKindHash), 1u);
    if (car == nullptr) return 0;
    // Native430dd1 initializes only the low direction byte; placement reads
    // the whole caller word after the location and reset callbacks.
    volatile unsigned spot[3];
    asm volatile("" : "=m"(spot));
    spot[2] = 0;
    *reinterpret_cast<volatile unsigned char*>(&spot[1]) = 0;
    spot[0] = 0;
    if ((GetSpawnLocation_42fa40(&field_48, &spot[2], &spot[1], &spot[0]) & 0xffu) == 0)
        return 0;
    void* const ai = cop::TableOf<cop::VehicleTable>(car).ai(car);
    void* const patrol = stl::SortedFindValue8(cop::Registry(ai), CodeAddress(0x004038e0u));
    if (patrol == nullptr) return 0;
    cop::TableOf<cop::VehicleTable>(car).reset(car);
    cop::TableOf<cop::VehicleAITable>(ai).placeOnRoad(ai, spot[2], spot[1], spot[0]);
    cop::TableOf<cop::VehicleAITable>(ai).activate(ai);
    cop::TableOf<cop::PursuitAITable>(patrol).patrol(patrol);
    activeCars = static_cast<int>(static_cast<unsigned>(activeCars) + 1u);
    return 1;
}

unsigned char NFS_THISCALL SpawnPatrolCar_430d90(void* self) {
    return static_cast<AICopManager*>(self)->SpawnPatrol();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00430d90, nfs::ai::SpawnPatrolCar_430d90);
NFS_DIAGNOSTIC_CODE(0x00430d90, nfs::ai::SpawnPatrolCar_430d90);
