#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/car/physics/collision_frame.h"

namespace nfs::car {
struct RigidBody;
struct RigidBodyPrimitive;
void OnObjectOverlap_6998c0(void*, void*);
unsigned char ResolveObjectCollision_698650(void*, void*, void*, void*,
    const unsigned*, const unsigned*, unsigned, unsigned);

// Partial geometry written by the primitive/intersection providers.
struct __attribute__((may_alias)) ObjectCollisionGeometry {
    unsigned char unknown_00[0x70];
    ContactVector point;
    unsigned char unknown_7c[4];
    ContactVector normal;
    unsigned char unknown_8c[0x12];
    unsigned short edgeMarker;
    unsigned char unknown_a0[0x0c];
    float depth;
};
static_assert(offsetof(ObjectCollisionGeometry, point) == 0x70);
static_assert(offsetof(ObjectCollisionGeometry, normal) == 0x80);
static_assert(offsetof(ObjectCollisionGeometry, edgeMarker) == 0x9e);
static_assert(offsetof(ObjectCollisionGeometry, depth) == 0xac);
static_assert(sizeof(ObjectCollisionGeometry) == 0xb0);

// The event constructor consumes this exact 0x80-byte value record.
struct __attribute__((may_alias)) ObjectCollisionInfo {
    static ObjectCollisionInfo* NFS_THISCALL Initialize(void* storage);

    ContactVector point;
    unsigned firstSurface;
    ContactVector normal;
    unsigned flags;
    ContactVector normalVelocity;
    float magnitude;
    ContactVector firstOffset;
    unsigned firstIdentity;
    ContactVector secondOffset;
    unsigned secondIdentity;
    ContactVector firstVelocity;
    float firstImpact;
    ContactVector secondVelocity;
    float secondImpact;
    ContactVector tangentVelocity;
    unsigned secondSurface;
};
static_assert(offsetof(ObjectCollisionInfo, normal) == 0x10);
static_assert(offsetof(ObjectCollisionInfo, flags) == 0x1c);
static_assert(offsetof(ObjectCollisionInfo, normalVelocity) == 0x20);
static_assert(offsetof(ObjectCollisionInfo, firstOffset) == 0x30);
static_assert(offsetof(ObjectCollisionInfo, firstIdentity) == 0x3c);
static_assert(offsetof(ObjectCollisionInfo, secondOffset) == 0x40);
static_assert(offsetof(ObjectCollisionInfo, firstVelocity) == 0x50);
static_assert(offsetof(ObjectCollisionInfo, secondVelocity) == 0x60);
static_assert(offsetof(ObjectCollisionInfo, tangentVelocity) == 0x70);
static_assert(sizeof(ObjectCollisionInfo) == 0x80);

// Visits the two primitive rings after the bodies accept the broadphase pair.
class ObjectCollisionPass {
public:
    static void Run(RigidBody& first, RigidBody& second);
    static void Visit(void* first, void* second, void* context);
private:
    static void RunArguments(void* const& first, void* const& second);
    friend void OnObjectOverlap_6998c0(void*, void*);
};

// Resolves one primitive contact and publishes its event. Neither body is owned.
class ObjectCollisionResponse {
public:
    static unsigned char Resolve(RigidBody& first, RigidBody& second,
        RigidBodyPrimitive* firstPrimitive, RigidBodyPrimitive* secondPrimitive,
        const float* normal, const float* point, float depth, unsigned char edge);
private:
    struct Operation;
    static void Respond(void* payload);
    static void ReleaseAllocation(void* payload);
    static unsigned char ResolveArguments(void* const& first, void* const& second,
        void* const& firstPrimitive, void* const& secondPrimitive,
        const unsigned* const& normal, const unsigned* const& point,
        const unsigned& depth, const unsigned& edge);
    friend unsigned char ResolveObjectCollision_698650(void*, void*, void*, void*,
        const unsigned*, const unsigned*, unsigned, unsigned);
};
}  // namespace nfs::car
