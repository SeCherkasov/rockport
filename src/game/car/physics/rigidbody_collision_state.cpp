#include "game/car/physics/rigidbody.h"
#include "game/world/collision/wcollider.h"

#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using GetWorldPosition = void* NFS_THISCALL(void*);
using IsInterfaceImmobile = unsigned char NFS_THISCALL(void*);
using UpdateWorldPosition = bool NFS_THISCALL(
    void*, void*, void*, int, void*, int);
struct __attribute__((may_alias)) WorldPositionTable {
    unsigned char unknown_00[0x4c];
    GetWorldPosition* worldPosition;
};
struct __attribute__((may_alias)) CollisionTable {
    unsigned char unknown_00[0x34];
    IsInterfaceImmobile* isImmobile;
};
static_assert(offsetof(WorldPositionTable, worldPosition) == 0x4c);
static_assert(offsetof(CollisionTable, isImmobile) == 0x34);

void* WorldPosition(void* owner) {
    const auto* const table =
        *static_cast<const volatile WorldPositionTable* const volatile*>(owner);
    return table->worldPosition(owner);
}
unsigned char InterfaceIsImmobile(RigidBody* body) {
    void* const interface = reinterpret_cast<unsigned char*>(body) + 0x50;
    const auto* const table =
        *static_cast<const volatile CollisionTable* const volatile*>(interface);
    return table->isImmobile(interface);
}
}

void RigidBody::SetReferenceVector(const unsigned* vector) {
    auto* const record = *static_cast<volatile RigidBody*>(this)->state;
    auto* const fields = static_cast<volatile RigidBodyState*>(record);
    const auto* const input = reinterpret_cast<const volatile RawWord*>(vector);
    fields->referenceVector[0] = input[0];
    fields->referenceVector[1] = input[1];
    fields->referenceVector[2] = input[2];
}

void RigidBody::EnableModeling() {
    auto* const fields = static_cast<volatile RigidBody*>(this);
    auto* const record = *fields->state;
    auto* const motion = static_cast<volatile RigidBodyState*>(record);
    if (motion->modelingState != 2) return;
    motion->modelingState = 0;
    void* const position = WorldPosition(fields->simable);
    CodeAt<UpdateWorldPosition>(0x00789cc0u)(
        position, record->position, worldDimensions, 0, nullptr, 1);
}

bool RigidBody::UpdateCollider() {
    auto* const fields = static_cast<volatile RigidBody*>(this);
    const float radius = fields->broadphaseRadius;
    auto* const record = *fields->state;
    volatile float roundedRadius = radius >
        *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008AAC70))
            ? radius : 3.0f;
    void* const position = record->position;
    world::WCollider::Refresh(fields->worldCollider,
        static_cast<const unsigned*>(position),
        *reinterpret_cast<const volatile RawWord*>(&roundedRadius), 1);
    void* const collider = fields->worldCollider;
    void* const owner = fields->simable;
    void* const worldPosition = WorldPosition(owner);
    return CodeAt<UpdateWorldPosition>(0x00789cc0u)(
        worldPosition, position, worldDimensions, 1, collider, 1);
}

bool RigidBody::CanCollideWithWorld() {
    auto* const fields = static_cast<volatile RigidBody*>(this);
    const auto* const record = static_cast<const volatile RigidBodyState*>(*fields->state);
    if ((record->collisionFlags & 0x40) == 0) return false;
    if (static_cast<const volatile BodyCollisionPolicy*>(fields->collisionPolicy)->disableWorld != 0)
        return false;
    if (InterfaceIsImmobile(this) != 0) return false;
    return fields->worldCollisionContext != nullptr;
}

bool RigidBody::CanCollideWithGround() const {
    const auto* const fields = static_cast<const volatile RigidBody*>(this);
    if (static_cast<const volatile BodyCollisionPolicy*>(fields->collisionPolicy)->disableGround != 0)
        return false;
    const auto* const record = static_cast<const volatile RigidBodyState*>(*fields->state);
    return record->modelingState == 0;
}

bool RigidBody::IsImmobile() const {
    const auto* const fields = static_cast<const volatile RigidBody*>(this);
    if (static_cast<const volatile BodyCollisionPolicy*>(fields->collisionPolicy)->immobile != 0)
        return true;
    const auto* const record = static_cast<const volatile RigidBodyState*>(*fields->state);
    return (record->collisionFlags & 2) != 0;
}

unsigned RigidBody::CollisionFlags() {
    const auto* const fields = static_cast<const volatile RigidBody*>(this);
    const auto* const record = static_cast<const volatile RigidBodyState*>(*fields->state);
    if ((record->collisionFlags & 1) != 0) return 0;
    return InterfaceIsImmobile(this) == 0 ? 0x40 : 0;
}
}  // namespace nfs::car
