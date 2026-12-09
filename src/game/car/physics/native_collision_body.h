#pragma once
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "game/car/physics/world_collision_numerics.h"
#include <span>

#include "game/car/physics/native_vehicle_penetration.h"

namespace nfs::car {
// Borrowed providers for the existing 6998C0/698Dxx pair-contact pipeline.
struct NativeCollisionBody {
    RigidBody& body;
    RigidBodyState& physical;
    // Representative retained for existing borrowed callers; contacts visit body.geometryList.
    RigidBodyPrimitive& primitive;
    std::span<const unsigned char> policy;
    WorldCollisionServices& services;
    bool noCarEffect=false;
    bool noCarDamage=false;
    float collisionMass=0;
    NativeVehiclePenetration* penetration=nullptr;
};
bool NativeBodiesIntersect(NativeCollisionBody, NativeCollisionBody);
bool ResolveNativeBodyContact(NativeCollisionBody, NativeCollisionBody);
}
