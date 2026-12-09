#pragma once
#include "game/world/collision/world_queries.h"
namespace nfs::camera {
struct CameraTrackViewServices {
    virtual const void* CinematicWorld() = 0;
    virtual const void* View(const void* world) = 0;
    virtual bool Ready(const void* view) = 0;
    virtual const float* Matrix(const void* view) = 0;
    virtual ~CameraTrackViewServices() = default;
};
struct CameraTrackPointEnvironment {
    CameraTrackViewServices& services;
    const world::WorldQueryScene& scene;
    const volatile int& flowState;
    const volatile int& heightHoldCount;
    volatile float& referenceHeight;
    const volatile unsigned char& directionFlip;
};
#if defined(__x86_64__)
void SetCameraTrackPointEnvironment(CameraTrackPointEnvironment&);
CameraTrackPointEnvironment& CurrentCameraTrackPointEnvironment();
void AdjustCameraTrackPoint(CameraTrackPointEnvironment&, float* const volatile& point);
#else
CameraTrackViewServices& OriginalCameraTrackViewServices();
#endif
} // namespace nfs::camera
