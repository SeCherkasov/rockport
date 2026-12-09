#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::car {

struct CarEffectMarkerRecord {
    unsigned hashes[4];
    unsigned char count;
    unsigned char reserved[3];
};
static_assert(sizeof(CarEffectMarkerRecord) == 0x14);
static_assert(offsetof(CarEffectMarkerRecord, count) == 0x10);

// Attachment slot10, consumed by the primary 7561C0 exhaust ring.
inline constexpr CarEffectMarkerRecord kPrimaryCarEffectMarkers{{0xa5b28001u,0xbcf8a18bu,0xbd7cf15eu,0u},3,{}};
inline constexpr unsigned kCarEffectMarkerRecordCount = 28;
inline constexpr unsigned char kUseFallbackCarEffectMarkers = 0xff;

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const CarEffectMarkerRecord carEffectMarkerCatalog[kCarEffectMarkerRecordCount];
#endif
}  // namespace detail

// The original getters calculate an unchecked 32-bit byte offset.
inline const CarEffectMarkerRecord* CarEffectMarkerRecordAt(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto base = reinterpret_cast<std::uintptr_t>(detail::carEffectMarkerCatalog);
#else
    constexpr std::uintptr_t base = 0x008b2c30u;
#endif
    return reinterpret_cast<const CarEffectMarkerRecord*>(
        base + index * static_cast<unsigned>(sizeof(CarEffectMarkerRecord)));
}

}  // namespace nfs::car
