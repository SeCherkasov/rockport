#include "game/ai/racing/aivehicleracecar.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/ai/vehicles/aivehicleworldcollision.h"
#include "core/hook.h"

namespace nfs::ai {
void AIVehicleRacecar::UpdatePhysicsMode() {
    void* const vehicle = driver::VehicleAI(this);
    driver::TableOf<driver::VehicleTable>(vehicle).owner(vehicle);
    void* const state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    const bool kindTwo = driver::TableOf<driver::StateTable>(state).kind(state) == 2;
    if (ShouldUseSimplePhysics()) {
        if (!kindTwo) driver::TableOf<driver::VehicleTable>(vehicle).leaveGround(vehicle);
    } else if (kindTwo) {
        driver::TableOf<driver::VehicleTable>(vehicle).enterGround(vehicle);
    }
}
void AIVehicleRacecar::UpdateCollisionProbe() {
    auto& vehicle = base.base.base;
    auto* const target = static_cast<unsigned char*>(
        *reinterpret_cast<void* const volatile*>(&vehicle.field_a0));
    if (target[0x2c] == 0) return;
    void* const body = *reinterpret_cast<void* const volatile*>(&vehicle.field_d0);
    const float* const from = driver::TableOf<copcar::CollisionBodyTable>(body).position(body);
    auto* const fresh = static_cast<unsigned char*>(
        *reinterpret_cast<void* const volatile*>(&vehicle.field_a0));
    const bool hit = AIVehicle_WorldCollision(from, reinterpret_cast<const float*>(fresh + 0x10));
    vehicle.field_a6 = hit ? 0 : 1;
}
void AIVehicleRacecar::StepAttachment(unsigned elapsedWord) {
    void* const helper = driver::Cell<void* volatile>(this, 0xb8);
    if (helper != nullptr) driver::TableOf<copcar::AttachedTable>(helper).update(helper, elapsedWord);
}
void AIVehicleRacecar::UpdateArgument(AIVehicleRacecar* self,
                                      const volatile unsigned& elapsedWord) {
    self->UpdatePhysicsMode();
    const unsigned snapshot = elapsedWord;
    self->base.Update(snapshot);
    auto& clock = driver::Cell<float>(self, 0xb0);
    // Native42AAD9 reads the caller's actual cell after the Perp call.
    asm volatile("flds %[elapsed]\n\tfadds %[clock]\n\tfstps %[clock]"
                 : [clock] "+m"(clock) : [elapsed] "m"(elapsedWord) : "st", "memory");
    self->base.base.base.UpdateReverseOverride(snapshot);
    self->UpdateCollisionProbe();
    self->StepAttachment(snapshot);
}
void NFS_THISCALL AIVehicleRacecar::Update(AIVehicleRacecar*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : "i"(&UpdateArgument) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042aa80, nfs::ai::AIVehicleRacecar::Update);
NFS_DIAGNOSTIC_CODE(0x0042aa80, nfs::ai::AIVehicleRacecar::Update);
