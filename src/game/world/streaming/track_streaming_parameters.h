#pragma once

#include <cstddef>

namespace nfs::world {

struct __attribute__((may_alias)) TrackStreamingParameters {
    float motionSpeedLimit;
    char moveAllocationName[16];
    char undoAllocationName[20];

    static const TrackStreamingParameters& Current();
};
static_assert(offsetof(TrackStreamingParameters, motionSpeedLimit) == 0x00);
static_assert(offsetof(TrackStreamingParameters, moveAllocationName) == 0x04);
static_assert(offsetof(TrackStreamingParameters, undoAllocationName) == 0x14);
static_assert(sizeof(TrackStreamingParameters) == 0x28);
static_assert(alignof(TrackStreamingParameters) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern const TrackStreamingParameters trackStreamingParameters;
}
#endif

inline const TrackStreamingParameters& TrackStreamingParameters::Current() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::trackStreamingParameters;
#else
    return *reinterpret_cast<const TrackStreamingParameters*>(0x008b2b10u);
#endif
}

}  // namespace nfs::world
