#pragma once

#include "game/car/physics/collision_frame.h"
#include "core/original.h"

namespace nfs::car {
void NFS_THISCALL CalculateContactArm(void*, const float*, float*);
void NFS_THISCALL ApplyContactImpulse(void*, const float*, const float*,
                                     const void*, float*, float*);

class CollisionFrameDynamics {
public:
    explicit CollisionFrameDynamics(CollisionFrame& frame) : frame_(frame) {}
    void ContactArm(const float* point, float* output);
    void ApplyImpulse(const float* impulse, const float* arm, const void* tensor,
                      float* linear, float* angular);

private:
    void ContactArmArguments(const float* const& point, float* const& output);
    void ApplyImpulseArguments(const float* const& impulse,
                               const float* const& arm, const void* const& tensor,
                               float* const& linear, float* const& angular);
    friend void NFS_THISCALL CalculateContactArm(void*, const float*, float*);
    friend void NFS_THISCALL ApplyContactImpulse(void*, const float*, const float*,
                                                const void*, float*, float*);
    CollisionFrame& frame_;
};
}  // namespace nfs::car
