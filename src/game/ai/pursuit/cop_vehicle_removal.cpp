#include "game/ai/pursuit/aicopmanager.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/ai/pursuit/cop_vehicle_removal.h"

#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

void* AICopManager::DetachVehicleFromPursuit(
        void* vehicle, const cop::VehicleTable* initialTable) {
    void* const originalAi = initialTable->ai(vehicle);
    void* const target = cop::TableOf<cop::VehicleAITable>(originalAi).target(originalAi);
    if (target != nullptr) {
        cop::TableOf<cop::PursuitTable>(target).detach(target, vehicle);
    } else {
        void* const nextAi = cop::TableOf<cop::VehicleTable>(vehicle).ai(vehicle);
        if (cop::TableOf<cop::VehicleAITable>(nextAi).pursuit(nextAi) != nullptr) {
            void* const latestAi = cop::TableOf<cop::VehicleTable>(vehicle).ai(vehicle);
            void* const pursuit = cop::TableOf<cop::VehicleAITable>(latestAi).pursuit(latestAi);
            cop::TableOf<cop::PursuitTable>(pursuit).remove(pursuit, vehicle);
        }
    }
    return originalAi;
}

unsigned* AICopManager::ResetDetachedVehicle(
        void* vehicle, void* originalAi, const cop::VehicleTable* keyTable) {
    const unsigned* const key = keyTable->key(vehicle);
    const unsigned kind = *static_cast<const volatile unsigned*>(key);
    const unsigned helicopterKind = ::nfs::car::HelicopterVehicleKind();
    const bool helicopter = kind == helicopterKind;
    cop::TableOf<cop::VehicleAITable>(originalAi).reset(originalAi);
    // Read the chosen count only after reset. Unsigned access is the
    // corresponding integer type and retains native DWORD decrement wrap.
    return reinterpret_cast<unsigned*>(helicopter ? &activeHelicopters : &activeCars);
}

unsigned AICopManager::RemoveVehicle(void* vehicle) {
    const auto* const initialTable = &cop::TableOf<cop::VehicleTable>(vehicle);
    void* const originalAi = DetachVehicleFromPursuit(vehicle, initialTable);
    const auto* const keyTable = &cop::TableOf<cop::VehicleTable>(vehicle);
    unsigned* const count = ResetDetachedVehicle(vehicle, originalAi, keyTable);
    const unsigned remaining = *count - 1u;
    *count = remaining;
    return remaining;
}

void* cop::VehicleRemoval::Detach(AICopManager* manager, void* vehicle,
                                 const VehicleTable* initialTable) {
    return manager->DetachVehicleFromPursuit(vehicle, initialTable);
}

unsigned* cop::VehicleRemoval::Reset(AICopManager* manager, void* vehicle,
                                    void* originalAi, const VehicleTable* keyTable) {
    return manager->ResetDetachedVehicle(vehicle, originalAi, keyTable);
}

}  // namespace nfs::ai
