#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::camera {
struct CameraAI_Director;
struct TrackMomentCar;
struct TrackMomentCarCallbacks {
    unsigned char unk00[0x60];
    const float* NFS_THISCALL (*position)(TrackMomentCar*);
    void* unk64;
    void NFS_THISCALL (*velocity)(TrackMomentCar*, float*);
    void* unk6c;
    int NFS_THISCALL (*directorKey)(TrackMomentCar*);
};
struct __attribute__((may_alias)) TrackMomentCar {
    const TrackMomentCarCallbacks* volatile callbacks;
    void* volatile interfaces;
};
static_assert(offsetof(TrackMomentCarCallbacks, position) == 0x60);
static_assert(offsetof(TrackMomentCarCallbacks, velocity) == 0x68);
static_assert(offsetof(TrackMomentCarCallbacks, directorKey) == 0x70);

// One attempt owns its velocity/clearance scratch through all callbacks. The
// car formal stays borrowed until the global gates have finished calling out.
class CameraTrackCarMoment {
public:
    static void SubmitArguments(TrackMomentCar* const volatile& actualCar);

private:
    explicit CameraTrackCarMoment(TrackMomentCar* heldCar) : car(heldCar) {}
    bool ResolveDirector();
    bool MeasureMotion();
    bool MeasureClearance();
    bool CanRaiseMoment() const;
    void SubmitMoment();
    void ReportArc();

    TrackMomentCar* car;
    CameraAI_Director* director;
    unsigned zoneKind;
    volatile float speed;
    volatile float peak;
    volatile float reached;
    volatile float clearance;
};

__attribute__((noipa)) void TrackCarMoment(TrackMomentCar* car);
} // namespace nfs::camera
