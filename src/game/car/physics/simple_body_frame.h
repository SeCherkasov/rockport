#pragma once

#include "core/original.h"

namespace nfs::car {
struct SimpleRigidBody;
void NFS_THISCALL IntegrateBody_69a1d0(void*, float);

// Borrows one simple body; its record can be rebound independently of the body.
class SimpleRigidBodyFrameCycle {
public:
    explicit SimpleRigidBodyFrameCycle(SimpleRigidBody& body) : body_(body) {}
    void Integrate(float timeStep);
    void Damp();

private:
    void IntegrateArgument(const float& timeStep);
    friend void NFS_THISCALL IntegrateBody_69a1d0(void*, float);
    SimpleRigidBody& body_;
};
}  // namespace nfs::car
