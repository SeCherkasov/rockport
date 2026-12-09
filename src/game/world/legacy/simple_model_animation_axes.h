#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::world {

struct SimpleModelAnimationAxis {
    std::uint32_t nameHash;
    std::uint8_t axisFlags;
    std::uint8_t reserved[3];
    float phaseScale;
    float phase;
    float previousTime;
};
static_assert(sizeof(SimpleModelAnimationAxis) == 0x14);
static_assert(offsetof(SimpleModelAnimationAxis, axisFlags) == 0x4);
static_assert(offsetof(SimpleModelAnimationAxis, phaseScale) == 0x8);
static_assert(offsetof(SimpleModelAnimationAxis, phase) == 0xc);
static_assert(offsetof(SimpleModelAnimationAxis, previousTime) == 0x10);

using SimpleModelAnimationAxisTable = SimpleModelAnimationAxis[2];
static_assert(sizeof(SimpleModelAnimationAxisTable) == 0x28);

void PublishSimpleModelAnimationTimes();

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SimpleModelAnimationAxisTable simpleModelAnimationAxisTable __asm__("simple_model_animation_axes");
#endif

inline SimpleModelAnimationAxisTable& SimpleModelAnimationAxes() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return simpleModelAnimationAxisTable;
#else
    return *reinterpret_cast<SimpleModelAnimationAxisTable*>(0x00904b44u);
#endif
}

}  // namespace nfs::world
