#pragma once
#include "game/car/physics/collision_frame.h"
#include "game/car/physics/collision_geometry.h"
#include <cstdint>
#include <span>

namespace nfs::car {
struct RigidBody;
struct GroundCollisionProbe {
    ContactVector arm;
    const void* bodySurface;
    ContactVector normal;
    float depth;
    ContactVector localPoint;
    const void* worldSurface;
};
// Native pointers are transported separately from the original DWORD event
// layout. The event arena adapter owns allocation and packet serialization.
struct WorldCollisionEvent {
    ContactVector point;
    const void* firstSurface;
    ContactVector normal;
    unsigned flags;
    ContactVector normalVelocity;
    float magnitude;
    ContactVector firstOffset;
    std::uintptr_t firstIdentity;
    ContactVector secondOffset;
    std::uintptr_t secondIdentity;
    ContactVector firstVelocity;
    float firstImpact;
    ContactVector secondVelocity;
    float secondImpact;
    ContactVector tangentVelocity;
    const void* secondSurface;
};
struct BoundCollisionSurface {
    const void* collection;
    float groundReach;    // bound collection +E0
    float collisionReach; // bound collection +E8
    void* binding;        // retained collection handle, owned by the service
};
// Required attribute and event services. No default surface, empty attribute
// array, allocator or cleanup implementation is supplied here.
struct WorldCollisionServices {
    virtual const float* Coefficient(RigidBody&, unsigned arrayOffset, unsigned element) = 0;
    virtual BoundCollisionSurface BindSurface(const void* collection) = 0;
    virtual BoundCollisionSurface& SharedSurface() = 0;
    virtual void ReleaseSurface(BoundCollisionSurface&) = 0;
    virtual void PlaceContact(RigidBody&, BoundCollisionSurface&, WorldContact&, CollisionFrame&) = 0;
    virtual std::uintptr_t Identity(RigidBody&) = 0;
    virtual void ReportOffset(RigidBody&, float* offset) = 0;
    virtual void Publish(const WorldCollisionEvent&) = 0;
    virtual ~WorldCollisionServices() = default;
};
// 699410, 698EA0 and 697CE0, respectively. These operate on the actual body
// records and collision-frame providers on both ABIs; i686 entry packets stay
// in their original adapters.
float ResolveWorldCollision(RigidBody&, const float* normal, const float* point, const void* bodySurface,
                            const float* velocityOffset, BoundCollisionSurface&, WorldCollisionServices&,
                            WorldCollisionEvent* event);
bool ResolveWorldBoxCollision(RigidBody&, const float* normal, const float* point,
                              const DynamicsCollisionGeometry& source, const float* sourceVelocity,
                              const void* bodySurface, BoundCollisionSurface&, WorldCollisionServices&,
                              WorldCollisionEvent& event);
bool ResolveGroundCollisionProbes(RigidBody&, std::span<const GroundCollisionProbe>, WorldCollisionServices&);
} // namespace nfs::car
