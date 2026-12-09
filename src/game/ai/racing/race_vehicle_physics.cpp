#include "game/ai/racing/aivehicleracecar.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "core/hook.h"

namespace nfs::ai {
unsigned char AIVehicleRacecar::ShouldUseSimplePhysics() {
    void* const vehicle = driver::VehicleAI(this);
    void* state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    if (driver::TableOf<driver::DriverStateTable>(state).stopped(state) != 0) return 0;
    state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    if (driver::TableOf<driver::DriverStateTable>(state).stage(state) != 0) return 0;
    void* const owner = base.base.base.field_34;
    if (driver::TableOf<driver::DriverOwnerTable>(owner).suspended(owner) != 0) return 0;
    state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    return driver::TableOf<driver::DriverStateTable>(state).simplePhysics(state) != 0 ? 1 : 0;
}
unsigned char NFS_THISCALL ShouldDoSimplePhysics_4097c0(void* self) {
    return static_cast<AIVehicleRacecar*>(self)->ShouldUseSimplePhysics();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x004097c0, nfs::ai::ShouldDoSimplePhysics_4097c0);
NFS_DIAGNOSTIC_CODE(0x004097c0, nfs::ai::ShouldDoSimplePhysics_4097c0);
