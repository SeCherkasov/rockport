#pragma once

#include "core/original.h"

namespace nfs::car {
struct RigidBody;
struct RigidBodyWorldCollisionContext;
void NFS_THISCALL Advance_6a7050(void*, unsigned);
void NFS_THISCALL EndFrame_6bb770(void*, float);
void NFS_THISCALL IntegrateRigidBody(void*, float);

// Coordinates one body's primitive positions, accumulators and frame passes.
class RigidBodyFrameCycle {
public:
    explicit RigidBodyFrameCycle(RigidBody& body) : body_(body) {}
    void BeginFrame(unsigned integrationWord);
    void EndFrame(float timeStep);
    void EndFrame(RigidBodyWorldCollisionContext&, float timeStep);
    void ApplyDrag();
    void Integrate(float timeStep);

private:
    void BeginFrameArgument(const unsigned& integrationWord);
    void EndFrameArgument(const float& timeStep);
    void IntegrateArgument(float& timeStep);
    friend void NFS_THISCALL Advance_6a7050(void*, unsigned);
    friend void NFS_THISCALL EndFrame_6bb770(void*, float);
    friend void NFS_THISCALL IntegrateRigidBody(void*, float);
    RigidBody& body_;
};
}  // namespace nfs::car
