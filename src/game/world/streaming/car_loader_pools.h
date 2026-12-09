#pragma once

#include <cstddef>

namespace nfs::memory { struct SlotPool; }
namespace nfs::world {

// The four pool slots beginning at 0x009B0A00. SlotPool owns allocation and
// reclamation; the loader publishes their handles in native startup order.
struct __attribute__((may_alias)) CarLoaderPools {
    memory::SlotPool* texturePacks;
    memory::SlotPool* solidPacks;
    memory::SlotPool* skinLayers;
    memory::SlotPool* rideInfos;

    static CarLoaderPools& Shared();
    static void Initialize();
private:
    void CreatePackPools();
    void CreateRecordPools();
};
static_assert(offsetof(CarLoaderPools, texturePacks) == 0x00);
static_assert(offsetof(CarLoaderPools, solidPacks) == 0x04);
static_assert(offsetof(CarLoaderPools, skinLayers) == 0x08);
static_assert(offsetof(CarLoaderPools, rideInfos) == 0x0c);
static_assert(sizeof(CarLoaderPools) == 0x10);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CarLoaderPools carLoaderPools;
#endif

inline CarLoaderPools& CarLoaderPools::Shared() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return carLoaderPools;
#else
    return *reinterpret_cast<CarLoaderPools*>(0x009b0a00u);
#endif
}

// Cleanup callbacks borrow the slot, so they can read its pool after a node's destructor.
template <memory::SlotPool* CarLoaderPools::*Member, unsigned ComparisonAddress>
struct CarLoaderPoolSlot {
    static unsigned Address() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(&(CarLoaderPools::Shared().*Member));
#else
        return ComparisonAddress;
#endif
    }
};

inline constexpr CarLoaderPoolSlot<&CarLoaderPools::texturePacks, 0x009b0a00u>
    kCarTexturePackPool{};
inline constexpr CarLoaderPoolSlot<&CarLoaderPools::solidPacks, 0x009b0a04u>
    kCarSolidPackPool{};
inline constexpr CarLoaderPoolSlot<&CarLoaderPools::skinLayers, 0x009b0a08u>
    kCarSkinLayerPool{};
inline constexpr CarLoaderPoolSlot<&CarLoaderPools::rideInfos, 0x009b0a0cu>
    kCarRideInfoPool{};

}  // namespace nfs::world
