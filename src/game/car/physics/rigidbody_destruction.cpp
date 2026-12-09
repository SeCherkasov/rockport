#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/physics/body_interfaces.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/legacy/behavior.h"
#include "game/sim/object.h"
#include "game/car/physics/rigidbody.h"

#include "game/car/physics/body_registry.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Cleanup = void NFS_THISCALL(void*);
using Free = void(void*);
using Remove = void NFS_THISCALL(void*, void*);

void* Offset(void* body, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(body) + offset);
}
RigidBodyState* Record(volatile RigidBody* body) {
    return *static_cast<RigidBodyState* volatile*>(body->state);
}
void ReleaseStateSlot(volatile RigidBody* body) {
    *static_cast<RigidBodyState* volatile*>(body->state) = nullptr;
}
}  // namespace

void RigidBody::ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int credit = lifetime.stage;
    lifetime.stage = credit - 1;
    Cleanup* cleanup;
    unsigned offset;
    switch (credit) {
    case 8: cleanup = CodeAt<Cleanup>(0x006b1890u); offset = 0x120; break;
    case 7: cleanup = CodeAt<Cleanup>(0x006b18b0u); offset = 0x110; break;
    case 6:
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(
            Offset(lifetime.body, 0x7c)));
        return;
    case 5: ReleaseStateSlot(lifetime.body); return;
    case 4: cleanup = CodeAt<Cleanup>(0x0068b270u); offset = 0x68; break;
    case 3: cleanup = CodeAt<Cleanup>(0x0068b480u); offset = 0x58; break;
    case 2: cleanup = CodeAt<Cleanup>(0x006b5620u); offset = 0x50; break;
    case 1: cleanup = &PhysicsBodyInterfaces::ReleaseRigid; offset = 0x48; break;
    default: attrib::Behavior::ReleaseBaseEntry(lifetime.body); return;
    }
    // Destruction's four interface funclets preserve a null this value.
    void* const subject = !lifetime.constructing && credit >= 1 && credit <= 4 && lifetime.body == nullptr
        ? nullptr : Offset(lifetime.body, offset);
    cleanup(subject);
}

void RigidBody::ReleaseRemaining(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}

void RigidBody::Destruct(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const body = lifetime.body;
    auto* const fields = static_cast<volatile RigidBody*>(body);
    fields->table = NFS_AT(rdata_008AC448);
    fields->secondaryTable = NFS_AT(rdata_008AC2C0, 0x17c);
    fields->motionTable = NFS_AT(rdata_008AC2C0, 0xd0);
    fields->collisionTable = NFS_AT(rdata_008AC448, 0x58);
    fields->articulationTable = NFS_AT(rdata_008AC2C0, 0xcc);
    fields->articulationSecondaryTable = NFS_AT(rdata_008AC2C0, 0x94);
    fields->articulationTertiaryTable = NFS_AT(rdata_008AC2C0, 0x90);
    fields->listedTable = NFS_AT(rdata_008AC2C0, 0x80);
    physics::SweepBox* const pending = fields->sweepBox;
    lifetime.stage = 8;
    if (pending != nullptr) {
        pending->Detach();
        fields->sweepBox = nullptr;
    }
    const unsigned slot = static_cast<volatile RigidBodyState*>(Record(fields))->gridIndex;
    auto& count = *reinterpret_cast<volatile Word*>(NFS_AT(bss_009377C8));
    const unsigned remaining = count - 1u;
    PhysicsBodyRegistry::Rigid().Store(slot, nullptr);
    count = remaining;
    void* const collider = fields->worldCollider;
    if (collider != nullptr) CodeAt<Free>(0x00785270u)(collider);
    fields->worldCollider = nullptr;
    CodeAt<Cleanup>(0x006b0b40u)(&body->ownedList);
    CodeAt<Cleanup>(0x006b0bc0u)(&body->geometryList);
    CodeAt<Free>(0x0048cd20u)(&body->articulationSecondaryTable);
    void* const previous = fields->previous;
    void* const next = fields->next;
    *static_cast<void* volatile*>(previous) = next;
    *reinterpret_cast<void* volatile*>(reinterpret_cast<unsigned>(next) + 4u) = previous;
    lifetime.stage = 7;
    CodeAt<Cleanup>(0x006b0b00u)(&body->ownedList);
    lifetime.stage = 6;
    CodeAt<Cleanup>(0x006b0b80u)(&body->geometryList);
    lifetime.stage = 5;
    ::nfs::attrib::HandleRelease(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(body->attributeHandle));
    ReleaseStateSlot(fields);
    fields->listedTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    void* const listedOwner = fields->listedOwner;
    lifetime.stage = 3;
    CodeAt<Remove>(0x005d5a50u)(listedOwner, &body->listedTable);
    fields->articulationSecondaryTable = NFS_AT(rdata_008AAF88, 0xe8);
    fields->articulationTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    void* const articulationOwner = fields->articulationOwner;
    lifetime.stage = 2;
    CodeAt<Remove>(0x005d5a50u)(articulationOwner, &body->articulationTable);
    lifetime.stage = 1;
    fields->collisionTable = NFS_AT(rigidBodyCollisionRegistrationDispatch);
    CodeAt<Cleanup>(0x006b1450u)(&body->articulationTable);
    fields->collisionTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    void* const collisionOwner = fields->collisionOwner;
    CodeAt<Remove>(0x005d5a50u)(collisionOwner, &body->collisionTable);
    lifetime.stage = 0;
    fields->motionTable = NFS_AT(registeredRigidBodyInterfaceTables);
    PhysicsBodyInterfaces::UnregisterRigid(&body->collisionTable);
    fields->motionTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    void* const motionOwner = fields->motionOwner;
    CodeAt<Remove>(0x005d5a50u)(motionOwner, &body->motionTable);
    lifetime.stage = -1;
    fields->table = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
    fields->secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
    reinterpret_cast<::nfs::sim::SimObject*>(body)->Destroy();
}

void RigidBody::Destroy() {
    Lifetime lifetime{this, nullptr, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(Destruct, ReleaseRemaining, &lifetime);
}

RigidBody* RigidBody::Delete(const unsigned& flags) {
    Destroy();
    const auto& lowFlags = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0 && this != nullptr)
        memory::FastMem::Global().Free(this, 0x130, nullptr);
    return this;
}
}  // namespace nfs::car
