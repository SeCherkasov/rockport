#pragma once
#include "game/camera/controllers/camera_track_point.h"
#include "game/camera/controllers/native_player_camera_frame.h"

namespace nfs::math {
// Runtime links borrow their packed, pointer-free scene payloads.
struct AlignedCameraLink {
    AlignedCameraLink* volatile next;
    volatile short count;
    const unsigned char* payload;
};
struct AlignedCameraGroup {
    volatile unsigned key;
    volatile int count;
    AlignedCameraLink& links;
};
struct AlignedCameraGroups {
    AlignedCameraGroup* volatile entries;
    const volatile int& count;
    camera::CameraTrackPointEnvironment& adjustment;
};
// view is the captured player frame; callerMatrix is the selected scene frame.
int PickBestAlignedCameraLink(AlignedCameraGroups&, unsigned key,
                              const float* callerMatrix, const float* view);
int PickBestAlignedCameraLink(AlignedCameraGroups&, unsigned key,
                              const float* callerMatrix,
                              camera::PlayerCameraFrameServices&);
}  // namespace nfs::math
