#pragma once

#include "game/audio/registry/audio_factory_tag.h"

namespace nfs::audio {

// The registry follows parent links and invokes factory entries at +8 and +12
// (original 0x004e57fa–0x004e5833). The tag pointer is also the record pointer.
struct VehicleSoundFactoryDescriptor {
    AudioFactoryTag tag;
    const char* className;
    AudioFactoryTag* parent;
    void (*factoryEntry)();
};
static_assert(offsetof(VehicleSoundFactoryDescriptor, tag) == 0);
static_assert(offsetof(VehicleSoundFactoryDescriptor, className) == 4);
static_assert(offsetof(VehicleSoundFactoryDescriptor, parent) == 8);
static_assert(offsetof(VehicleSoundFactoryDescriptor, factoryEntry) == 12);
static_assert(sizeof(VehicleSoundFactoryDescriptor) == 16);

struct VehicleSoundFactorySet {
    VehicleSoundFactoryDescriptor aiTuner;
    VehicleSoundFactoryDescriptor police;
    VehicleSoundFactoryDescriptor truck;
    VehicleSoundFactoryDescriptor traffic;
    VehicleSoundFactoryDescriptor tuner;
};
static_assert(sizeof(VehicleSoundFactorySet) == 0x50);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern VehicleSoundFactorySet vehicleSoundFactories;
#endif

inline VehicleSoundFactorySet& GetVehicleSoundFactories() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<VehicleSoundFactorySet*>(0x008ee5f8u);
#else
    return vehicleSoundFactories;
#endif
}

}  // namespace nfs::audio
