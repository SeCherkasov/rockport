#pragma once

#include <cstddef>

namespace nfs::camera {

struct CameraServerLookupState {
    int complete;
    unsigned char unk_04[4];
};
static_assert(sizeof(CameraServerLookupState) == 8);

struct DriveCameraState {
    unsigned char primaryBlendActive;
    unsigned char secondaryBlendActive;
    unsigned char forcedRoadsideProfile;
    unsigned char unk_03;
};
static_assert(sizeof(DriveCameraState) == 4);
static_assert(offsetof(DriveCameraState, secondaryBlendActive) == 1);
static_assert(offsetof(DriveCameraState, forcedRoadsideProfile) == 2);

struct CameraTrackDisplayState {
    unsigned char directionFlip;
    unsigned char overlaySelection;
    unsigned char unk_02[14];
};
static_assert(sizeof(CameraTrackDisplayState) == 16);
static_assert(offsetof(CameraTrackDisplayState, overlaySelection) == 1);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned nisStreamingCameraGate __asm__("nisStreamingCameraGate");
extern CameraServerLookupState cameraServerLookupState __asm__("cameraServerLookupState");
extern DriveCameraState driveCameraState __asm__("driveCameraState");
extern CameraTrackDisplayState cameraTrackDisplayState __asm__("cameraTrackDisplayState");
#endif

[[gnu::always_inline]] inline unsigned& NisStreamingCameraGate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return nisStreamingCameraGate;
#else
    return *reinterpret_cast<unsigned*>(0x00911024u);
#endif
}
[[gnu::always_inline]] inline int& CameraServerLookupComplete() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cameraServerLookupState.complete;
#else
    return *reinterpret_cast<int*>(0x0091102cu);
#endif
}
[[gnu::always_inline]] inline DriveCameraState& CurrentDriveCameraState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return driveCameraState;
#else
    return *reinterpret_cast<DriveCameraState*>(0x00911054u);
#endif
}
[[gnu::always_inline]] inline CameraTrackDisplayState& CurrentCameraTrackDisplayState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cameraTrackDisplayState;
#else
    return *reinterpret_cast<CameraTrackDisplayState*>(0x009110a0u);
#endif
}

}  // namespace nfs::camera
