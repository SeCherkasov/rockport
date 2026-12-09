#pragma once

#include <cstddef>

namespace nfs::car {

struct DoorTransformBank {
    static constexpr unsigned DoorCount = 4;
    static constexpr unsigned MatrixWords = 16;
    static constexpr unsigned TranslationWord = 12;

    float values[DoorCount * MatrixWords];

    const float* Matrix(unsigned door) const { return values + door * MatrixWords; }
    float* Matrix(unsigned door) { return values + door * MatrixWords; }
    const float* Translation(unsigned door) const { return Matrix(door) + TranslationWord; }
};
static_assert(sizeof(float) == 4);
static_assert(alignof(DoorTransformBank) == 4);
static_assert(offsetof(DoorTransformBank, values) == 0);
static_assert(DoorTransformBank::MatrixWords * sizeof(float) == 0x40);
static_assert(DoorTransformBank::TranslationWord * sizeof(float) == 0x30);
static_assert(sizeof(DoorTransformBank) == 0x100);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DoorTransformBank closedDoorTransformsStorage asm("closedDoorTransformsStorage");
extern DoorTransformBank openDoorTransformsStorage asm("openDoorTransformsStorage");
#endif

inline DoorTransformBank& ClosedDoorTransforms() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return closedDoorTransformsStorage;
#else
    return *reinterpret_cast<DoorTransformBank*>(0x009b2800u);
#endif
}

inline DoorTransformBank& OpenDoorTransforms() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return openDoorTransformsStorage;
#else
    return *reinterpret_cast<DoorTransformBank*>(0x009b2af0u);
#endif
}

}  // namespace nfs::car
