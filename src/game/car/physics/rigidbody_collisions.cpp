#include "game/car/physics/collision_geometry.h"
#include "game/car/physics/rigidbody_collisions.h"

#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_primitives.h"

namespace nfs::world { void* NFS_THISCALL Construct_4048c0(void*); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Ask = unsigned char NFS_THISCALL(void*);
struct __attribute__((may_alias)) CollisionTable {
    unsigned char unknown_00[0x4c];
    Ask* collideWorld;
    Ask* collideInstances;
};
struct __attribute__((may_alias)) InstanceRange {
    unsigned char unknown_00[0x40];
    unsigned first;
    unsigned end;
};
struct CollisionRecord { unsigned words[0x58 / 4]; };
struct CollisionGeometry { unsigned words[0xb0 / 4]; };
struct InstanceQuery { unsigned collider; unsigned kind; };
static_assert(offsetof(CollisionTable, collideWorld) == 0x4c);
static_assert(offsetof(CollisionTable, collideInstances) == 0x50);
static_assert(offsetof(InstanceRange, first) == 0x40);
static_assert(offsetof(InstanceRange, end) == 0x44);
static_assert(sizeof(CollisionRecord) == 0x58);
static_assert(sizeof(CollisionGeometry) == 0xb0);
using Pass = void NFS_THISCALL(void*, unsigned);
using Construct = void* NFS_THISCALL(void*);
using TestInstance = void NFS_THISCALL(InstanceQuery*, CollisionGeometry*,
                                      void*, void*, RigidBodyPrimitive*);
const volatile CollisionTable* Table(RigidBody& body) {
    return *reinterpret_cast<const volatile CollisionTable* const volatile*>(&body);
}
}

void RigidBodyCollisions::CollideWorld(float timeStep) {
    CollideWorldArgument(timeStep);
}

void RigidBodyCollisions::CollideWorldArgument(const float& timeStep) {
    const bool worldEnabled = Table(body_)->collideWorld(&body_) != 0;
    // The first virtual callback can change the physical argument. All later
    // passes receive the same captured bits, including after either solver.
    const unsigned timeStepWord = *reinterpret_cast<const volatile Word*>(&timeStep);
    if (worldEnabled) {
        CodeAt<Pass>(0x006a7290u)(&body_, timeStepWord);
        CodeAt<Pass>(0x006a7110u)(&body_, timeStepWord);
    }
    if (Table(body_)->collideInstances(&body_) == 0) return;
    const auto* const collider = static_cast<const volatile InstanceRange*>(
        static_cast<volatile RigidBody&>(body_).worldCollider);
    const unsigned first = collider->first;
    if (first == 0) return;
    if (((collider->end - first) >> 2) == 0) return;
    DispatchInstances(timeStepWord);
}

void RigidBodyCollisions::DispatchInstances(unsigned timeStepWord) {
    const auto* const policy = static_cast<const volatile BodyCollisionPolicy*>(
        static_cast<volatile RigidBody&>(body_).collisionPolicy);
    if (policy->instance3D == 0)
        CodeAt<Pass>(0x006ba510u)(&body_, timeStepWord);
    else
        CollideInstances();
}

void RigidBodyCollisions::CollideInstances() {
    auto& body = static_cast<volatile RigidBody&>(body_);
    RigidBodyState* const state = *static_cast<RigidBodyState* volatile*>(body.state);
    CollisionRecord record;
    CollisionGeometry geometry;
    Named<Construct>(&world::Construct_4048c0)(&record);
    Named<Construct>(&DynamicsCollisionGeometry::ResetEntry)(&geometry);
    void* const against = static_cast<unsigned char*>(body.worldCollider) + 0x3c;
    auto* const sentinel = reinterpret_cast<RigidBodyPrimitive*>(&body_.geometryList);
    auto* item = static_cast<RigidBodyPrimitive*>(body.geometryList.next);
    while (item != sentinel) {
        const auto& primitive = static_cast<const volatile RigidBodyPrimitive&>(*item);
        const unsigned flags = primitive.flags;
        if ((flags & 1u) != 0 && (flags & 8u) == 0 &&
            item->SetCollision(state, &geometry)) {
            InstanceQuery query{body.colliderWord, 3};
            CodeAt<TestInstance>(0x0077aa30u)(&query, &geometry, against,
                                            &body_.articulationTertiaryTable, item);
        }
        item = primitive.next;
    }
}
}  // namespace nfs::car
