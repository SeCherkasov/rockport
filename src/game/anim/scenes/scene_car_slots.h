#pragma once

#include <cstddef>

namespace nfs::anim {

struct SceneCarSlot {
    void* volatile controller;
    void* volatile car;
    unsigned volatile placementCount;
    int volatile number;
};
static_assert(sizeof(SceneCarSlot) == 0x10);
static_assert(offsetof(SceneCarSlot, car) == 0x4);
static_assert(offsetof(SceneCarSlot, placementCount) == 0x8);
static_assert(offsetof(SceneCarSlot, number) == 0xc);

inline constexpr unsigned kSceneCarSlotCount = 16;
using SceneCarSlotTable = SceneCarSlot[kSceneCarSlotCount];
static_assert(sizeof(SceneCarSlotTable) == 0x100);

namespace detail {
extern SceneCarSlotTable sceneCarSlots;
}

inline SceneCarSlotTable& SceneCarSlots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::sceneCarSlots;
#else
    return *reinterpret_cast<SceneCarSlotTable*>(0x0090dba0u);
#endif
}

}  // namespace nfs::anim
