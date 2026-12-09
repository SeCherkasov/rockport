#include "game/car/physics/vehicle_registries.h"
#include "game/car/physics/vehicle_grid.h"

#include "game/car/physics/rigidbody.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

physics::SweepBox* VehicleGrid::Attach(unsigned index, void* owner,
                                       const float* position, float radius) {
    if (index >= 0x40u) return nullptr;
    auto* const cell = reinterpret_cast<physics::SweepBox*>(
        NFS_AT(vehicleBroadphaseRegistry, offsetof(copy::VehicleBroadphaseRegistry, cells)) +
        index * sizeof(physics::SweepBox));
    if (cell == nullptr) return nullptr;
    cell->Initialize(physics::SweepSpace::Vehicles(), owner, position, radius);
    return cell;
}

void RigidBody::UpdateBroadphase(int* xCrossings, int* zCrossings) {
    UpdateBroadphaseArguments(xCrossings, zCrossings);
}

void RigidBody::UpdateBroadphaseArguments(int* const& xCrossings, int*& zCrossings) {
    auto* const fields = static_cast<volatile RigidBody*>(this);
    RigidBodyState* const record = *fields->state;
    auto* const stateFields = static_cast<volatile RigidBodyState*>(record);
    stateFields->collisionFlags &= 0xf3u;
    using NeedsBox = bool NFS_THISCALL(void*);
    auto* const methods = reinterpret_cast<NeedsBox**>(fields->field_0);
    const bool needed = methods[0x54 / 4](this);
    physics::SweepBox* const box = fields->sweepBox;
    if (!needed) {
        if (box != nullptr) {
            box->Detach();
            fields->sweepBox = nullptr;
        }
        return;
    }
    if (box == nullptr) {
        unsigned radiusBits;
        CopyWords(&radiusBits, &broadphaseRadius, 1);
        CopyWords(&zCrossings, &radiusBits, 1);
        float radius;
        CopyWords(&radius, &radiusBits, 1);
        fields->sweepBox = VehicleGrid::Attach(stateFields->gridIndex, this,
                                               record->position, radius);
        return;
    }
    const long double radius = fields->broadphaseRadius;
    const long double x = stateFields->position[0];
    auto* const bounds = static_cast<volatile physics::SweepBox*>(box);
    bounds->x.minimum.pendingKey = static_cast<float>(x - radius);
    bounds->x.maximum.pendingKey = static_cast<float>(x + radius);
    const long double z = stateFields->position[2];
    bounds->z.minimum.pendingKey = static_cast<float>(z - radius);
    bounds->z.maximum.pendingKey = static_cast<float>(z + radius);
    physics::SweepBox* const currentX = fields->sweepBox;
    using CounterWord = unsigned __attribute__((may_alias));
    if (currentX->x.minimum.next != &currentX->x.maximum) {
        int* const counter = static_cast<int* const volatile&>(xCrossings);
        ++*reinterpret_cast<CounterWord*>(counter);
    }
    physics::SweepBox* const currentZ = fields->sweepBox;
    if (currentZ->z.minimum.next != &currentZ->z.maximum) {
        int* const counter = static_cast<int* const volatile&>(zCrossings);
        ++*reinterpret_cast<CounterWord*>(counter);
    }
}

}  // namespace nfs::car
