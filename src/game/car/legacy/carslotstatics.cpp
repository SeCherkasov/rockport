#include "core/hook.h"
#include "core/opaque.h"
#include "game/anim/scenes/scene_car_slots.h"

// The static initialiser of the sixteen 0x10-byte car slots from 0x0090DBA0
// that BindCars_44ae50 (anim/bindcars.cpp) later fills; slot 79 of the
// `_initterm` table 0x008EA004.

namespace nfs::car {
// 0x00884AF0, 35 bytes. Walking a pointer from 0x0090DBAC in 0x10-byte
// steps sixteen times, the words at -0xC and -0x4 get 0 and the word at
// the pointer gets -1. Cdecl, bare `ret`.
void Initialise_884af0() {
    auto* slot = ::nfs::Opaque(&anim::SceneCarSlots()[0]);
    for (unsigned count = ::nfs::Opaque(anim::kSceneCarSlotCount); count != 0; --count, ++slot) {
        slot->controller = nullptr;
        slot->placementCount = 0;
        slot->number = -1;
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00884af0, nfs::car::Initialise_884af0);
NFS_DIAGNOSTIC_CODE(0x00884af0, nfs::car::Initialise_884af0);
