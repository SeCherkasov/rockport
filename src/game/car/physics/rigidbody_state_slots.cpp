#include "game/car/physics/rigidbody_state_slots.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/physics/vehicle_fallback_storage.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {

constexpr unsigned kSlotCount = detail::rigidBodyFallbackCount;
static_assert(sizeof(RigidBodyState) == 0xb0);

RigidBodyState* StaticRecords() {
    return Opaque(static_cast<RigidBodyState*>(detail::rigidBodyFallbackRecords));
}

void ClearReferenceVector(volatile RigidBodyState& record) {
    record.referenceVector[0] = 0;
    record.referenceVector[1] = 0;
    record.referenceVector[2] = 0;
}

}  // namespace

RigidBodyState*** NFS_THISCALL RigidBodyStateSlots::Acquire(
    RigidBodyState*** destination) {
    auto& handle = *static_cast<RigidBodyState** volatile*>(destination);
    handle = nullptr;
    auto* const slots = OpaqueAt<RigidBodyState*>(NFS_AT(bss_009383B0));
    unsigned index = 0;
    while (index != kSlotCount && slots[index] != nullptr) ++index;

    RigidBodyState** selected;
    if (index != kSlotCount) {
        auto* const active = *reinterpret_cast<RigidBodyState**>(NFS_AT(bss_009383A8));
        selected = &slots[index];
        *selected = &(active ? active : StaticRecords())[index];
    } else {
        // The native entry publishes a null handle and faults on its slot load.
        selected = Opaque(static_cast<RigidBodyState**>(nullptr));
    }

    handle = selected;
    auto* const record = *selected;
    if (record != nullptr) ClearReferenceVector(*record);
    return destination;
}

void RigidBodyStateSlots::InitializeStaticRecords() {
    auto* const records = StaticRecords();
    for (unsigned index = 0; index != kSlotCount; ++index) {
        ClearReferenceVector(records[index]);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a6440, nfs::car::RigidBodyStateSlots::Acquire);
NFS_DIAGNOSTIC_CODE(0x006a6440, nfs::car::RigidBodyStateSlots::Acquire);
NFS_BIND_CODE(0x00887e10, nfs::car::RigidBodyStateSlots::InitializeStaticRecords);
NFS_DIAGNOSTIC_CODE(0x00887e10, nfs::car::RigidBodyStateSlots::InitializeStaticRecords);
