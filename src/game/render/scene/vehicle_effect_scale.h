#pragma once

#include <cstdint>

namespace nfs::render {

struct VehicleEffectScaleStorage {
    float vehicleEffectScale;
    std::uint32_t unk_04;
};
static_assert(sizeof(VehicleEffectScaleStorage) == 8);
static_assert(alignof(VehicleEffectScaleStorage) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern VehicleEffectScaleStorage vehicleEffectScaleStorage __asm__("vehicleEffectScaleStorage");
#endif

[[gnu::always_inline]] inline float& VehicleEffectScale() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return vehicleEffectScaleStorage.vehicleEffectScale;
#else
    return *reinterpret_cast<float*>(0x008f2260u);
#endif
}

}  // namespace nfs::render
