#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// Keep both legacy views in one allocation; quantizer accesses use a live row count.
struct alignas(4) CarSkinQuantizationStorage {
    unsigned char bytes[0x1c0];
};
inline constexpr unsigned kCarSkinCacheOffset = 0x80;
inline constexpr unsigned kCarSkinCacheSlots = 4;
static_assert(sizeof(CarSkinQuantizationStorage) == 0x1c0);

extern CarSkinQuantizationStorage carSkinQuantizationStorage __asm__("carSkinQuantizationStorage");

namespace raw {
extern unsigned char carSkinQuantizationStorage[] __asm__("carSkinQuantizationStorage");
}  // namespace raw

namespace at {
inline constexpr unsigned carSkinQuantizationStorage = 0x009AE8B0u;
}  // namespace at
}  // namespace nfs::copy
