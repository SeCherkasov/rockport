#pragma once

#include <cstddef>

namespace nfs::car {

// Retail CullParts reads the first word as an x87 single-precision divisor.
// The following six words stay in the record; their purpose is unconfirmed.
struct CarPartCullAngles {
    float divisor;
    unsigned unk_04[6];
};

static_assert(offsetof(CarPartCullAngles, divisor) == 0);
static_assert(offsetof(CarPartCullAngles, unk_04) == 4);
static_assert(sizeof(CarPartCullAngles) == 0x1c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CarPartCullAngles carPartCullAngles __asm__("carPartCullAngles");
#endif

inline const CarPartCullAngles& PartCullAngles() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return carPartCullAngles;
#else
    return *reinterpret_cast<const CarPartCullAngles*>(0x009032f0u);
#endif
}

}  // namespace nfs::car
