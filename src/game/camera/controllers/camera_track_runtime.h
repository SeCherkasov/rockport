#pragma once
#include "game/math/calculation.h"
namespace nfs::camera {
// Runtime-owned clock cells and the existing distance-owner interface.
// All pointers remain live across the original ordered calls.
struct CameraTrackRuntime {
    void* context;
    const volatile unsigned char* useGameClock;
    const volatile int* gameTicks;
    const volatile int* realTicks;
    void* const volatile* world;
    void* (*distanceOwner)(void*, void* world);
    math::Calculation (*distanceEnd)(void*, void* owner);
    math::Calculation (*distanceStart)(void*, void* owner);
    math::Calculation (*distanceLength)(void*, void* owner);
};
#if defined(__x86_64__)
void SetCameraTrackRuntime(const CameraTrackRuntime&);
#else
CameraTrackRuntime OriginalCameraTrackRuntime();
#endif
} // namespace nfs::camera
