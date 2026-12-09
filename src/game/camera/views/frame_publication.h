#pragma once
#include "game/camera/views/camera_frame.h"
namespace nfs::camera {
// Borrow live publication controls and the externally supplied override frame.
// Their storage belongs to the camera service, not a reconstructed address map.
struct FramePublicationEnvironment {
    const volatile unsigned& gate;
    const volatile unsigned& overrideEnabled;
    const volatile unsigned& overrideSuppressed;
    volatile unsigned& overridePublished;
    const float* overrideFrame;
};
void PublishCameraFrame(CameraFrame&, const void* frame,
                        const volatile unsigned& stepWord,
                        FramePublicationEnvironment&);
void BuildTransformFromAngles_46b7e0(void* matrix, const void* angles);
}
