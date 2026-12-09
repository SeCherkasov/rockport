#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::camera {

struct CameraTrackNameState {
    volatile std::uint8_t usesScenePlayback;
    std::uint8_t reserved[3];
    const void* names[2];
};

static_assert(offsetof(CameraTrackNameState, names) == 4);
static_assert(sizeof(CameraTrackNameState) == 0xc);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CameraTrackNameState cameraTrackNameState;
#endif

inline CameraTrackNameState& CameraTrackNames() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cameraTrackNameState;
#else
    return *reinterpret_cast<CameraTrackNameState*>(0x008edee0u);
#endif
}

}  // namespace nfs::camera
