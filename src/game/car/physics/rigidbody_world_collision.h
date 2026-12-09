#pragma once
#include "game/car/physics/world_collision_numerics.h"
#include "game/world/collision/collider_queries.h"
#include "game/world/collision/world_queries.h"
#include <array>
#include <vector>

namespace nfs::car {
struct GroundCollisionMesh {
    std::span<const std::array<float, 4>> vertices;
    unsigned char flags;
    const void* surface;
};
#if defined(__x86_64__)
// The world owns all referenced collections and services. This context borrows
// their live state; constructing it neither creates nor clears collision data.
struct RigidBodyWorldCollisionContext {
    world::WCollider& collider;
    world::ColliderRefreshContext& refresh;
    const world::WorldQueryScene& scene;
    world::WWorldPos& position;
    const std::vector<const void*>& worldBoxes;
    const std::vector<GroundCollisionMesh>& meshes;
    WorldCollisionServices& services;
};
void SampleRigidBodyGround(RigidBody&, RigidBodyWorldCollisionContext&, float);
void CollideRigidBodyWorldBoxes(RigidBody&, RigidBodyWorldCollisionContext&, float);
void CollideRigidBodyBarriers(RigidBody&, RigidBodyWorldCollisionContext&, float);
#endif
} // namespace nfs::car
