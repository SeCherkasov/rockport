#pragma once

#include "core/original.h"
#include "game/car/physics/collision_frame.h"

namespace nfs::math {
unsigned char NFS_THISCALL ResolveContact_488f70(void*, void*, void*, int);
}

namespace nfs::car {
// Exchanges impulses between two borrowed body frames at one borrowed contact.
// The caller owns the frames, the contact and the iteration limit.
class PairContactSolver {
public:
    explicit PairContactSolver(CollisionFrame& first) : first_(first) {}
    bool Resolve(CollisionFrame& other, WorldContact& contact, int passes);

private:
    unsigned char ResolveArguments(void* const& other, void* const& contact,
                                   const int& passes);
    friend unsigned char NFS_THISCALL ::nfs::math::ResolveContact_488f70(
        void*, void*, void*, int);
    CollisionFrame& first_;
};
}  // namespace nfs::car
