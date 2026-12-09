#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/car/physics/contact_limits.h"

namespace nfs::car {
unsigned NFS_THISCALL SetCollisionMass(void* self, float value);
union __attribute__((may_alias)) ContactVector {
    float values[3];
    unsigned words[3];
};

// Borrowed layouts produced by the collision query builder at 0x00487160.
// Word views preserve bit copies before arithmetic starts, including NaNs.
struct __attribute__((may_alias)) CollisionFrame {
    float basis[16];
    float inverseBasis[16];
    float inertiaScale[3];
    float localCenter[3];
    ContactVector linearVelocity;
    ContactVector angularVelocity;
    float worldOrigin[3];
    float inertiaDiagonal[3];
    unsigned char sourceStatus;
    unsigned char unknownc9[3];
    unsigned unknowncc;
    union {
        float value;
        unsigned word;
    } velocityScale;
    float inverseMass;
    float normalVelocity[3];
    float tangentVelocity[3];
    float normalImpulse[3];
    float limitedImpulse[3];
    int limitKind;
    float responseWeight;
    unsigned char responseStatus;
    unsigned char unknown111[3];

    // Vector setters return the final transported DWORD, as do their native entries.
    unsigned SetInertiaScale(const void* values);
    unsigned SetLocalCenter(const void* values);
    unsigned SetWorldOrigin(const void* values);
    unsigned SetInertiaDiagonal(const void* values);
    unsigned SetMass(float value);

private:
    friend unsigned NFS_THISCALL SetCollisionMass(void*, float);
    unsigned SetMassArgument(const float& value);
};
static_assert(offsetof(CollisionFrame, inertiaScale) == 0x80);
static_assert(offsetof(CollisionFrame, linearVelocity) == 0x98);
static_assert(offsetof(CollisionFrame, angularVelocity) == 0xa4);
static_assert(offsetof(CollisionFrame, inertiaDiagonal) == 0xbc);
static_assert(offsetof(CollisionFrame, velocityScale) == 0xd0);
static_assert(offsetof(CollisionFrame, normalVelocity) == 0xd8);
static_assert(offsetof(CollisionFrame, tangentVelocity) == 0xe4);
static_assert(offsetof(CollisionFrame, normalImpulse) == 0xf0);
static_assert(offsetof(CollisionFrame, limitedImpulse) == 0xfc);
static_assert(offsetof(CollisionFrame, limitKind) == 0x108);
static_assert(offsetof(CollisionFrame, responseWeight) == 0x10c);
static_assert(sizeof(CollisionFrame) == 0x114);

struct __attribute__((may_alias)) WorldContact {
    ContactVector point;
    ContactVector normal;
    ContactLimits constraints;
};
static_assert(offsetof(WorldContact, normal) == 0x0c);
static_assert(offsetof(WorldContact, constraints) == 0x18);

static_assert(offsetof(CollisionFrame, basis) == 0);
static_assert(offsetof(CollisionFrame, localCenter) == 0x8c);
static_assert(offsetof(CollisionFrame, worldOrigin) == 0xb0);
static_assert(offsetof(CollisionFrame, inverseMass) == 0xd4);
}  // namespace nfs::car

static_assert(offsetof(nfs::car::CollisionFrame, sourceStatus) == 0xc8);
static_assert(offsetof(nfs::car::CollisionFrame, unknowncc) == 0xcc);
static_assert(offsetof(nfs::car::CollisionFrame, responseStatus) == 0x110);
