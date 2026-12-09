#pragma once
namespace nfs::camera {
// Borrowed scalar fields of the live camera view; no pointer cells from the
// original process layout are copied into this native view.
struct CameraTrackFilterView {
    const float* nearPlace;
    const float* farPlace;
    const float* upward;
    const volatile unsigned short* fieldOfView;
};
struct CameraTrackFilterEnvironment {
    CameraTrackFilterView* const volatile& view;
    const volatile unsigned char& directionFlip;
};
#if defined(__x86_64__)
void SetCameraTrackFilterEnvironment(CameraTrackFilterEnvironment&);
bool TestCameraTrackView(const void* candidate, const void* placement);
#endif
}
