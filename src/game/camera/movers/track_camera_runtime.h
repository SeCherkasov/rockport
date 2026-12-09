#pragma once
#include "game/camera/views/frame_publication.h"
namespace nfs::camera {
// Runtime services own the UI decision; every numerical output is published
// through the real CameraFrame owner and its normal frame publisher.
struct TrackCameraRuntime {
    void* context;
    bool (*frontendBlocked)(void*);
    FramePublicationEnvironment& publication;
};
#if defined(__x86_64__)
void SetTrackCameraRuntime(TrackCameraRuntime&);
void ClearTrackCameraRuntime(TrackCameraRuntime&);
#else
bool TrackCameraFrontendBlocked(void*);
#endif
}
