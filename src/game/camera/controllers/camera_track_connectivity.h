#pragma once
#include "game/camera/controllers/camera_cut_track.h"
#include <cstdint>

namespace nfs::camera {
struct CameraTrackSide {
    const void* record;
    unsigned side;
    bool Joins(const CameraTrackSide& other) const;
private:
    const volatile float& Coordinate(unsigned offset) const;
};

// The original fourth pointer cell becomes a live F32 scratch before search.
struct __attribute__((may_alias)) CameraJoinedWalkArguments {
    CameraCutTrack* volatile track;
    unsigned unused;
    volatile std::uintptr_t distanceOrAnchor;
    volatile std::uintptr_t subjectOrRate;
};
#if defined(__i386__)
static_assert(sizeof(CameraJoinedWalkArguments) == 16);
#endif

class CameraJoinedTrackWalk {
public:
    static math::Calculation Evaluate(CameraJoinedWalkArguments& incoming);
private:
    CameraCutTrack* track;
    int last;
    int step;
    unsigned side;

    void VisitNeighbours(int start, const volatile std::uintptr_t& actualAnchor) const;
    static bool CaptureDirection(CameraJoinedWalkArguments& incoming);
    static math::Calculation FinishRate(const volatile std::uintptr_t& actualRate);
};

bool CameraTrackSidesJoined(const void*, unsigned, const void*, unsigned);
math::Calculation WalkCameraJoinedTrack(CameraCutTrack*, void*, unsigned, void*);
} // namespace nfs::camera
