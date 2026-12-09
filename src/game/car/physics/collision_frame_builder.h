#pragma once

#include "game/car/physics/collision_frame.h"
#include "core/original.h"

namespace nfs::car {
void* NFS_THISCALL BuildCollisionFrameValues(void*, const void*, float,
    const float*, const float*, const float*, const float*, const float*);

// Builds the shared solver record without owning its source or storage.
class CollisionFrameBuilder {
public:
    explicit CollisionFrameBuilder(CollisionFrame& frame) : frame_(frame) {}
    CollisionFrame& FromSource(void* source);
    CollisionFrame& FromValues(const void* basis, float mass,
        const float* inertiaScale, const float* localCenter,
        const float* linearVelocity, const float* angularVelocity,
        const float* worldOrigin);

private:
    CollisionFrame& FromValueArguments(const void* const& basis, const float& mass,
        const float* const& inertiaScale, const float* const& localCenter,
        const float* const& linearVelocity, const float* const& angularVelocity,
        const float* const& worldOrigin);
    void ClearVelocities();
    void ClearResponse();
    void Finish(const void* basis);
    friend void* NFS_THISCALL BuildCollisionFrameValues(void*, const void*, float,
        const float*, const float*, const float*, const float*, const float*);
    CollisionFrame& frame_;
};
}  // namespace nfs::car
