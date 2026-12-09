#pragma once

#include "core/original.h"

namespace nfs::car {
struct RigidBody;
struct RigidBodyWorldCollisionContext;
void NFS_THISCALL CollideWorld_6bb4d0(void*, float);

// Coordinates the body's world passes and visits its instance primitives.
// Individual geometry tests and the ground/barrier solvers remain providers.
class RigidBodyCollisions {
public:
    explicit RigidBodyCollisions(RigidBody& body) : body_(body) {}
    void CollideWorld(float timeStep);
    void CollideWorld(RigidBodyWorldCollisionContext&, float timeStep);
    void DispatchInstances(unsigned timeStepWord);
    void CollideInstances();

private:
    void CollideWorldArgument(const float& timeStep);
    friend void NFS_THISCALL CollideWorld_6bb4d0(void*, float);
    RigidBody& body_;
};
}  // namespace nfs::car
