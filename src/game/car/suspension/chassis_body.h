#pragma once

#include "game/car/suspension/chassis_native_interfaces.h"
#include <cstddef>

namespace nfs::car {
struct RigidBody;

// Borrowed adapter from native Chassis interfaces to the actual rigid-body
// state and dynamics. The rigid body and world scene stay externally owned.
class ChassisRigidBody {
  public:
    // Keep the table first, as required by ChassisNativeBodyTable dispatch.
    const ChassisNativeBodyTable* table_;
    RigidBody* body_;
    struct Owner {
        const ChassisNativeOwnerTable* table;
        ChassisRigidBody* adapter;
    } owner_;
    const world::WorldQueryScene* scene;

    ChassisRigidBody(RigidBody& body, const world::WorldQueryScene* scene);
    void* BodyInterface() { return this; }
    void* OwnerInterface() { return &owner_; }
    RigidBody& Body() const { return *body_; }
};
static_assert(offsetof(ChassisRigidBody, table_) == 0);
} // namespace nfs::car
