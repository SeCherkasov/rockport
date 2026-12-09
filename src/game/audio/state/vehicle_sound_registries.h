#pragma once

#include "game/containers/policy_array.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

// The original dispatch block contains one helicopter interface and five
// array policy tables for Audio; the generic array routines only use them.
inline constexpr auto kHelicopterConnectionDispatch = NFS_COPY_LOCATION(rdata_00897764);
inline constexpr auto kPlayerCarSoundDispatch = NFS_COPY_LOCATION(rdata_00897764, 0x10);
inline constexpr auto kHelicopterSoundDispatch = NFS_COPY_LOCATION(rdata_00897764, 0x28);
inline constexpr auto kCarSoundConnectionDispatch = NFS_COPY_LOCATION(rdata_00897764, 0x40);
inline constexpr auto kHelicopterArrayDispatch = NFS_COPY_LOCATION(rdata_00897764, 0x58);
inline constexpr auto kSampleRegistryDispatch = NFS_COPY_LOCATION(rdata_00897764, 0x70);

// The three original allocation policies return the inline words at +0x10.
struct VehicleSoundRegistry {
    static constexpr unsigned kInlineCapacity = 20;

    array::Array descriptor;
    unsigned inlineWords[kInlineCapacity];
};
static_assert(offsetof(VehicleSoundRegistry, descriptor) == 0);
static_assert(offsetof(VehicleSoundRegistry, inlineWords) == 0x10);
static_assert(sizeof(VehicleSoundRegistry) == 0x60);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern VehicleSoundRegistry playerCarSoundRegistryStorage
    __asm__("playerCarSoundRegistryStorage");
extern VehicleSoundRegistry helicopterSoundRegistryStorage
    __asm__("helicopterSoundRegistryStorage");
extern VehicleSoundRegistry carSoundConnectionRegistryStorage
    __asm__("carSoundConnectionRegistryStorage");
#endif

[[gnu::always_inline]] inline array::Array& PlayerCarSoundRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return playerCarSoundRegistryStorage.descriptor;
#else
    return reinterpret_cast<VehicleSoundRegistry*>(0x00913db0u)->descriptor;
#endif
}

[[gnu::always_inline]] inline array::Array& HelicopterSoundRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return helicopterSoundRegistryStorage.descriptor;
#else
    return reinterpret_cast<VehicleSoundRegistry*>(0x00913e10u)->descriptor;
#endif
}

[[gnu::always_inline]] inline array::Array& CarSoundConnectionRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return carSoundConnectionRegistryStorage.descriptor;
#else
    return reinterpret_cast<VehicleSoundRegistry*>(0x00913e70u)->descriptor;
#endif
}

}  // namespace nfs::audio
