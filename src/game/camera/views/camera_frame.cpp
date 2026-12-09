#include "game/camera/views/camera_frame.h"
#if defined(__x86_64__)
#include "game/camera/views/frame_publication.h"
#include "game/time/native_real_time.h"
#else
#include "core/hook.h"
#include "core/opaque.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
// Accepted placement operation: thiscall, matrix and float step, RET 8.
void NFS_THISCALL PublishFrameDeltas_4700d0(void*, const void*, float);
}
#endif

namespace nfs::camera {

void CameraFrame::ResetHistoryParameters() {
    resetHistory = 0;
    unknown2A8 = 0x80000000u;
    step = 1.0f;
#if defined(__x86_64__)
    unknown2AC = static_cast<unsigned>(copy::realTimeTicks);
#else
    unknown2AC = *::nfs::OpaqueAt<const volatile unsigned>(NFS_AT(realTimeTicks));
#endif
    unknown2B0 = 0;
}

void CameraFrame::ResetProjectionParameters() {
    focusDistance = 10.0f;
    unknownB4 = 0;
    unknownB8 = 0;
    projectionBC = 0.5f;
    projectionC0 = 10000.0f;
    projectionAngle = 0x36fb;
    unknownC8 = 0;
    projectionCC = 1.0f;
}

void CameraFrame::ResetFrameParameters() {
    // Keep the four separate native publication runs in their original order.
    for (unsigned i = 0; i != 4; ++i) parameters70[i] = 0x3f800000u;
    for (unsigned i = 0; i != 4; ++i) parameters90[i] = 0x3f800000u;
    for (unsigned i = 0; i != 4; ++i) parameters80[i] = 0;
    for (unsigned i = 0; i != 4; ++i) parametersA0[i] = 0;
}

CameraFrame* NFS_THISCALL CameraFrame::Initialize(CameraFrame* self) {
    self->ResetHistoryParameters();
    self->ResetProjectionParameters();
    self->ResetFrameParameters();

    // One mutable matrix survives both placements. The second call observes
    // any changes made by the first; no native private stack layout is copied.
    alignas(16) float frame[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, -1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, -1.0f, 100.0f,
        0.0f, 0.0f, 1200.0f, 1.0f
    };
#if defined(__x86_64__)
    // This frame is private to the new mover until StartTrack publishes it.
    const unsigned disabled = 0;
    unsigned published = 0;
    FramePublicationEnvironment publication{disabled, disabled, disabled, published, nullptr};
    const unsigned stepWord = 0x3f800000u;
    PublishCameraFrame(*self, frame, stepWord, publication);
    PublishCameraFrame(*self, frame, stepWord, publication);
#else
    ::nfs::math::PublishFrameDeltas_4700d0(self, frame, 1.0f);
    ::nfs::math::PublishFrameDeltas_4700d0(self, frame, 1.0f);
#endif
    return self;
}

}  // namespace nfs::camera

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00479640, nfs::camera::CameraFrame::Initialize);
NFS_DIAGNOSTIC_CODE(0x00479640, nfs::camera::CameraFrame::Initialize);
#endif
