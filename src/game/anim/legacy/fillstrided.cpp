#include "core/hook.h"
#include "core/opaque.h"
#include "game/anim/scenes/scene_car_slots.h"

namespace nfs::anim {
namespace {

template <auto Member, typename Value>
void SetSceneCarSlotField(Value value) {
    auto* slot = Opaque(&SceneCarSlots()[0]);
    for (unsigned remaining = Opaque(kSceneCarSlotCount); remaining != 0; --remaining, ++slot) {
        slot->*Member = value;
    }
}

}  // namespace

void ResetSceneCarSlotNumbers() {
    SetSceneCarSlotField<&SceneCarSlot::number>(-1);
}

void ClearSceneCarPlacementCounts() {
    SetSceneCarSlotField<&SceneCarSlot::placementCount>(0u);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00447a80, nfs::anim::ResetSceneCarSlotNumbers);
NFS_DIAGNOSTIC_CODE(0x00447a80, nfs::anim::ResetSceneCarSlotNumbers);
NFS_BIND_CODE(0x00447ac0, nfs::anim::ClearSceneCarPlacementCounts);
NFS_DIAGNOSTIC_CODE(0x00447ac0, nfs::anim::ClearSceneCarPlacementCounts);
