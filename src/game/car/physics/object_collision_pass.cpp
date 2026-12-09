#include "game/car/physics/collision_geometry.h"
#include "game/car/physics/object_collision.h"

#include "game/car/physics/rigidbody.h"
#include "game/car/physics/rigidbody_primitives.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Accept = unsigned char NFS_THISCALL(RigidBody*, RigidBody*);
using Wake = void* NFS_THISCALL(void*);
using InitializeGeometry = void* NFS_THISCALL(void*);
struct __attribute__((may_alias)) PairTable {
    unsigned char unknown_00[0x48];
    Accept* accept;
};
struct __attribute__((may_alias)) MotionTable {
    unsigned char unknown_00[4];
    Wake* wake;
};
static_assert(offsetof(PairTable, accept) == 0x48);
static_assert(offsetof(MotionTable, wake) == 4);
template<class T> T Capture(const T& value) {
    return static_cast<const volatile T&>(value);
}
const volatile PairTable* Table(RigidBody* body) {
    return *reinterpret_cast<const volatile PairTable* const volatile*>(body);
}
void WakeBody(RigidBody* body) {
    void* const motion = &body->motionTable;
    const auto* const table =
        *reinterpret_cast<const volatile MotionTable* const volatile*>(motion);
    table->wake(motion);
}
float One() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}
}

void ObjectCollisionPass::Run(RigidBody& first, RigidBody& second) {
    void* firstValue = &first;
    void* secondValue = &second;
    RunArguments(firstValue, secondValue);
}

void ObjectCollisionPass::Visit(void* first, void* second, void*) {
    RunArguments(first, second);
}

void ObjectCollisionPass::RunArguments(void* const& actualFirst,
                                      void* const& actualSecond) {
    auto* const second = static_cast<RigidBody*>(Capture(actualSecond));
    auto* const secondState = static_cast<const volatile RigidBodyState*>(
        *static_cast<RigidBodyState* volatile*>(
            static_cast<volatile RigidBody*>(second)->state));
    auto* const first = static_cast<RigidBody*>(Capture(actualFirst));
    const long double firstRadius = static_cast<volatile RigidBody*>(first)->broadphaseRadius;
    auto* const firstHolder = static_cast<volatile RigidBody*>(first)->state;
    const long double reach = firstRadius + static_cast<volatile RigidBody*>(second)->broadphaseRadius;
    auto* const firstState = static_cast<const volatile RigidBodyState*>(
        *static_cast<RigidBodyState* volatile*>(firstHolder));
    long double limit = reach * reach;
    if (static_cast<long double>(One()) > limit) limit = One();
    const long double dz = static_cast<long double>(firstState->position[2]) - secondState->position[2];
    const long double dy = static_cast<long double>(firstState->position[1]) - secondState->position[1];
    const long double dx = static_cast<long double>(firstState->position[0]) - secondState->position[0];
    if ((dx * dx + dy * dy) + dz * dz > limit) return;
    if (Table(first)->accept(first, second) == 0) return;
    if (Table(second)->accept(second, first) == 0) return;
    WakeBody(first);
    WakeBody(second);

    ObjectCollisionGeometry geometry;
    ObjectCollisionGeometry other;
    Named<InitializeGeometry>(&DynamicsCollisionGeometry::ResetEntry)(&geometry);
    Named<InitializeGeometry>(&DynamicsCollisionGeometry::ResetEntry)(&other);
    auto* const firstEnd = reinterpret_cast<RigidBodyPrimitive*>(&first->geometryList);
    auto* const secondEnd = reinterpret_cast<RigidBodyPrimitive*>(&second->geometryList);
    auto* p = static_cast<RigidBodyPrimitive*>(static_cast<volatile RigidBody*>(first)->geometryList.next);
    while (p != firstEnd) {
        const unsigned flags = static_cast<volatile RigidBodyPrimitive*>(p)->flags;
        if ((flags & 2u) != 0 && (flags & 8u) == 0 &&
            p->SetCollision(const_cast<RigidBodyState*>(firstState), &geometry)) {
            auto* q = static_cast<RigidBodyPrimitive*>(static_cast<volatile RigidBody*>(second)->geometryList.next);
            while (q != secondEnd) {
                const unsigned otherFlags = static_cast<volatile RigidBodyPrimitive*>(q)->flags;
                if ((otherFlags & 2u) != 0 && (otherFlags & 8u) == 0 &&
                    q->SetCollision(const_cast<RigidBodyState*>(secondState), &other) &&
                    DynamicsCollisionGeometry::FindIntersection(&geometry, &other, &geometry) != 0) {
                    const unsigned char edge = static_cast<volatile ObjectCollisionGeometry&>(geometry).edgeMarker != 0;
                    volatile float depth = -static_cast<long double>(
                        static_cast<volatile ObjectCollisionGeometry&>(geometry).depth);
                    ObjectCollisionResponse::Resolve(*first, *second, p, q,
                        geometry.normal.values, geometry.point.values, depth, edge);
                }
                q = static_cast<volatile RigidBodyPrimitive*>(q)->next;
            }
        }
        p = static_cast<volatile RigidBodyPrimitive*>(p)->next;
    }
}
}  // namespace nfs::car
