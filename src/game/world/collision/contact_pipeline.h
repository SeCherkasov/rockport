#pragma once
#include "game/world/collision/world_queries.h"
#include "game/world/collision/collision_contact.h"
#include "game/car/physics/collision_geometry.h"

namespace nfs::world {
// The responder owns the real contact consumer. Returning true applies its
// contact displacement before the next barrier or box diagonal is tested.
struct CollisionResponder {
    virtual bool Respond(CollisionContact& contact, float* point, void* extra) = 0;
    virtual ~CollisionResponder() = default;
};
void ConfigureLiftedShape(const void* source, float scale, car::DynamicsCollisionGeometry& target,
                          float* cleared, unsigned short& packed);
bool ProbeCollisionSegment(unsigned char filter, CollisionInstances instances,
                           std::span<const CollisionBarrier> barriers, const float* segment,
                           CollisionContact& result);
bool CollideBoxWithInstances(unsigned char filter, car::DynamicsCollisionGeometry& box,
                             CollisionInstances instances, CollisionResponder* responder, void* extra);
bool CollideBodyWithBarriers(unsigned char filter, car::DynamicsCollisionGeometry& body,
                             std::span<const CollisionBarrier> barriers, CollisionResponder* responder,
                             void* extra, bool always);
} // namespace nfs::world
