#pragma once

#include "core/original.h"
#include "game/car/physics/collision_frame.h"

namespace nfs::car {
bool NFS_THISCALL ResolveWorldContact(void*, WorldContact*, int);

// Iterates one contact against a borrowed collision frame and publishes its
// normal/tangent response and accumulated linear/angular velocity changes.
class WorldContactSolver {
public:
    explicit WorldContactSolver(CollisionFrame& frame) : frame_(frame) {}
    bool Resolve(WorldContact& contact, int passes);

private:
    bool ResolveArguments(WorldContact* const& contact, const int& passes);
    friend bool NFS_THISCALL ResolveWorldContact(void*, WorldContact*, int);
    CollisionFrame& frame_;
};
}  // namespace nfs::car
