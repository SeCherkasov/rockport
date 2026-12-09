#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::math {

struct TireLateralForceTuning {
    std::uint32_t unk_00[2];
    std::int32_t multiplier;
    std::uint32_t unk_0C;
};
static_assert(sizeof(TireLateralForceTuning) == 0x10);
static_assert(offsetof(TireLateralForceTuning, multiplier) == 0x08);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern TireLateralForceTuning* tireLateralForceTuning __asm__("tireLateralForceTuning");
#endif

inline TireLateralForceTuning*& TireLateralForceTuningSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return tireLateralForceTuning;
#else
    return *reinterpret_cast<TireLateralForceTuning**>(0x008f8aa8u);
#endif
}

}  // namespace nfs::math
