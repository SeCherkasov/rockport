#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::car {

struct HelicopterAccelerationTuning {
    float maximum;
    float baseAtRest;
    float velocityErrorGain;
    std::uint32_t unk_0C[2];
};
static_assert(sizeof(HelicopterAccelerationTuning) == 0x14);
static_assert(alignof(HelicopterAccelerationTuning) == 4);
static_assert(offsetof(HelicopterAccelerationTuning, baseAtRest) == 4);
static_assert(offsetof(HelicopterAccelerationTuning, velocityErrorGain) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern HelicopterAccelerationTuning helicopterAccelerationTuning __asm__("helicopterAccelerationTuning");
#endif

[[gnu::always_inline]] inline HelicopterAccelerationTuning& HelicopterAcceleration() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return helicopterAccelerationTuning;
#else
    return *reinterpret_cast<HelicopterAccelerationTuning*>(0x008f8dccu);
#endif
}

[[gnu::always_inline]] inline unsigned HelicopterAccelerationMaximumAddress() {
    return reinterpret_cast<unsigned>(&HelicopterAcceleration().maximum);
}
[[gnu::always_inline]] inline unsigned HelicopterAccelerationBaseAddress() {
    return reinterpret_cast<unsigned>(&HelicopterAcceleration().baseAtRest);
}
[[gnu::always_inline]] inline unsigned HelicopterVelocityErrorGainAddress() {
    return reinterpret_cast<unsigned>(&HelicopterAcceleration().velocityErrorGain);
}

}  // namespace nfs::car
