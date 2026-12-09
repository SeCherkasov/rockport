#include "game/car/physics/rigidbody.h"
#include "game/car/physics/body_vector_words.h"
#include "core/hook.h"
#include "game/world/collision/wcollider.h"

namespace nfs::car {
namespace {
const BodyCollisionPolicy* CollisionPolicyFromInterface(const void* collisionInterface) {
    static_assert(offsetof(RigidBody, collisionPolicy) - offsetof(RigidBody, collisionTable) == 0x34);
    const auto* body = reinterpret_cast<const RigidBody*>(
        static_cast<const unsigned char*>(collisionInterface) - offsetof(RigidBody, collisionTable));
    return body->collisionPolicy;
}
}  // namespace

unsigned NFS_THISCALL SetRigidBodyPivotOffset(void* collisionInterface,
                                               const unsigned* source) {
    constexpr auto faceOffset = offsetof(RigidBody, collisionTable);
    static_assert(offsetof(RigidBody, pivotOffset) - faceOffset == 0xa0);
    auto* const owner = reinterpret_cast<RigidBody*>(
        static_cast<unsigned char*>(collisionInterface) - faceOffset);
    return CopyBodyVectorWords(owner->pivotOffset, source).last;
}

unsigned NFS_THISCALL WorldMomentScaleEntry(const void* collisionInterface) {
    return reinterpret_cast<unsigned>(CollisionPolicyFromInterface(collisionInterface)) + 0x20u;
}

unsigned NFS_THISCALL GroundMomentScaleEntry(const void* collisionInterface) {
    return reinterpret_cast<unsigned>(CollisionPolicyFromInterface(collisionInterface)) + 0x80u;
}

void NFS_THISCALL Store_6970a0(void* self, const unsigned* vector) {
    reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(self) - 0x50)->SetReferenceVector(vector);
}
void NFS_THISCALL EnableModeling_697290(void* self) {
    reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(self) - 0x50)->EnableModeling();
}
bool NFS_THISCALL UpdateCollider_699a90(void* self) {
    return static_cast<RigidBody*>(self)->UpdateCollider();
}
bool NFS_THISCALL ResetRigidBody(RigidBody* body) {
    static_cast<world::WCollider*>(body->worldCollider)->Clear();
    return body->UpdateCollider();
}
bool NFS_THISCALL CanCollideWithWorld_699b00(void* self) {
    return static_cast<RigidBody*>(self)->CanCollideWithWorld();
}
unsigned NFS_THISCALL Flags_699f60(void* self) {
    return reinterpret_cast<RigidBody*>(static_cast<unsigned char*>(self) - 0x48)->CollisionFlags();
}
bool NFS_THISCALL RigidBody_CanCollideWithGround(const void* self) {
    return static_cast<const RigidBody*>(self)->CanCollideWithGround();
}
__attribute__((naked, noipa))
unsigned NFS_THISCALL SmackableCanCollideWithGround(void*) {
    // On rejection native clears AL without changing the rest of EAX.
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 6,-8\n\t"
                 "movl %%ecx,%%esi\n\tmovl 0x50(%%esi),%%eax\n\t"
                 "leal 0x50(%%esi),%%ecx\n\tcall *0x5c(%%eax)\n\t"
                 "testb %%al,%%al\n\tjz 1f\n\txorb %%al,%%al\n\t"
                 ".cfi_remember_state\n\tpopl %%esi\n\t.cfi_restore 6\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret\n\t"
                 "1: .cfi_restore_state\n\tmovl %%esi,%%ecx\n\t"
                 "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "jmp %P0" :: "i"(&RigidBody_CanCollideWithGround) : "memory");
    __builtin_unreachable();
}
bool NFS_THISCALL RigidBody_IsImmobile(const void* self) {
    return reinterpret_cast<const RigidBody*>(static_cast<const unsigned char*>(self) - 0x60)->IsImmobile();
}

unsigned NFS_THISCALL RigidBodyGeometryNodeEntry(const void* face) {
    static_assert(offsetof(RigidBody, geometryWord) - offsetof(RigidBody, listedTable) == 0x94);
    const auto* owner = reinterpret_cast<const RigidBody*>(
        static_cast<const unsigned char*>(face) - offsetof(RigidBody, listedTable));
    return owner->geometryWord;
}

// IRigidBody face slot 2. Its constant reply does not consume the face.
__attribute__((naked, noipa)) bool NFS_THISCALL RigidBodyIsSimple(const void*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

unsigned NFS_THISCALL RigidBodySimableTypeEntry(const void* face) {
    static_assert(offsetof(RigidBody, kind) - offsetof(RigidBody, motionTable) == 0xc0);
    const auto* owner = reinterpret_cast<const RigidBody*>(
        static_cast<const unsigned char*>(face) - offsetof(RigidBody, motionTable));
    return static_cast<unsigned>(owner->kind);
}

void* NFS_THISCALL RigidBodyWorldColliderEntry(const void* face) {
    static_assert(offsetof(RigidBody, worldCollider) - offsetof(RigidBody, motionTable) == 0xa4);
    const auto* owner = reinterpret_cast<const RigidBody*>(
        static_cast<const unsigned char*>(face) - offsetof(RigidBody, motionTable));
    return owner->worldCollider;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006970a0, nfs::car::Store_6970a0);
NFS_DIAGNOSTIC_CODE(0x006970a0, nfs::car::Store_6970a0);
NFS_BIND_CODE(0x00697290, nfs::car::EnableModeling_697290);
NFS_DIAGNOSTIC_CODE(0x00697290, nfs::car::EnableModeling_697290);
NFS_BIND_CODE(0x00699a90, nfs::car::UpdateCollider_699a90);
NFS_DIAGNOSTIC_CODE(0x00699a90, nfs::car::UpdateCollider_699a90);
NFS_BIND_CODE(0x00699b00, nfs::car::CanCollideWithWorld_699b00);
NFS_DIAGNOSTIC_CODE(0x00699b00, nfs::car::CanCollideWithWorld_699b00);
NFS_BIND_CODE(0x00699f60, nfs::car::Flags_699f60);
NFS_DIAGNOSTIC_CODE(0x00699f60, nfs::car::Flags_699f60);
NFS_BIND_CODE(0x0066a3a0, nfs::car::SmackableCanCollideWithGround);
NFS_DIAGNOSTIC_CODE(0x0066a3a0, nfs::car::SmackableCanCollideWithGround);
NFS_BIND_CODE(0x00698240, nfs::car::RigidBody_CanCollideWithGround);
NFS_DIAGNOSTIC_CODE(0x00698240, nfs::car::RigidBody_CanCollideWithGround);
NFS_BIND_CODE(0x006a6d80, nfs::car::ResetRigidBody);
NFS_DIAGNOSTIC_CODE(0x006a6d80, nfs::car::ResetRigidBody);
NFS_BIND_CODE(0x00698270, nfs::car::RigidBody_IsImmobile);
NFS_DIAGNOSTIC_CODE(0x00698270, nfs::car::RigidBody_IsImmobile);

NFS_BIND_CODE(0x00670f80, nfs::car::WorldMomentScaleEntry);
NFS_DIAGNOSTIC_CODE(0x00670f80, nfs::car::WorldMomentScaleEntry);
NFS_BIND_CODE(0x00670f90, nfs::car::GroundMomentScaleEntry);
NFS_DIAGNOSTIC_CODE(0x00670f90, nfs::car::GroundMomentScaleEntry);

NFS_BIND_CODE(0x00670de0, nfs::car::RigidBodyGeometryNodeEntry);
NFS_DIAGNOSTIC_CODE(0x00670de0, nfs::car::RigidBodyGeometryNodeEntry);
NFS_BIND_CODE(0x00670e10, nfs::car::RigidBodySimableTypeEntry);
NFS_DIAGNOSTIC_CODE(0x00670e10, nfs::car::RigidBodySimableTypeEntry);
NFS_BIND_CODE(0x00670e20, nfs::car::RigidBodyWorldColliderEntry);
NFS_DIAGNOSTIC_CODE(0x00670e20, nfs::car::RigidBodyWorldColliderEntry);

NFS_BIND_CODE(0x00670e00, nfs::car::RigidBodyIsSimple);
NFS_DIAGNOSTIC_CODE(0x00670e00, nfs::car::RigidBodyIsSimple);

NFS_BIND_CODE(0x00670d90, nfs::car::SetRigidBodyPivotOffset);
NFS_DIAGNOSTIC_CODE(0x00670d90, nfs::car::SetRigidBodyPivotOffset);
