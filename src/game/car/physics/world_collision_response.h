#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::math {
char NFS_THISCALL RigidBody_OnWCollide(void*, void*, void*, void*);
}
namespace nfs::car {
struct RigidBody;
struct __attribute__((may_alias)) WorldCollisionContact {
    unsigned char unknown_00[0x10];
    union { float point[3]; unsigned pointWords[3]; };
    union { float scale; unsigned scaleWord; };
    unsigned char unknown_20[0x20];
    void* surface;
};
static_assert(offsetof(WorldCollisionContact, point) == 0x10);
static_assert(offsetof(WorldCollisionContact, scale) == 0x1c);
static_assert(offsetof(WorldCollisionContact, surface) == 0x40);

// Applies a world contact and publishes the collision event returned by the body.
class WorldCollisionResponse {
public:
    explicit WorldCollisionResponse(RigidBody& body) : body_(body) {}
    unsigned char Handle(WorldCollisionContact* contact, void* message, void* owner);

private:
    struct Operation;
    static void Respond(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
    unsigned char HandleArguments(WorldCollisionContact* contact,
                                   void* const& message, void* const& owner);
    friend char NFS_THISCALL math::RigidBody_OnWCollide(void*, void*, void*, void*);
    RigidBody& body_;
};
}  // namespace nfs::car
