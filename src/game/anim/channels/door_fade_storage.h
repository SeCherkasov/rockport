#pragma once

#include <cstddef>

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#endif

namespace nfs::anim {

inline constexpr unsigned kDoorFadeChannelCount = 4;
using DoorFadeValues = float[kDoorFadeChannelCount];
struct DoorFadeState {
    DoorFadeValues elapsed;
    DoorFadeValues duration;
    DoorFadeValues start;
    DoorFadeValues delta;
};
static_assert(sizeof(DoorFadeValues) == 0x10);
static_assert(sizeof(DoorFadeState) == 0x40);
static_assert(offsetof(DoorFadeState, duration) == 0x10);
static_assert(offsetof(DoorFadeState, start) == 0x20);
static_assert(offsetof(DoorFadeState, delta) == 0x30);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DoorFadeState doorFadeState;
extern DoorFadeValues doorFadeOutput;
#endif

inline DoorFadeState& DoorFadeChannelsState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return doorFadeState;
#else
    return *reinterpret_cast<DoorFadeState*>(NFS_DATA(0x0090DA28u));
#endif
}

inline DoorFadeValues& DoorFadeChannelsOutput() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return doorFadeOutput;
#else
    return *reinterpret_cast<DoorFadeValues*>(NFS_DATA(0x009AE8A0u));
#endif
}

}  // namespace nfs::anim
