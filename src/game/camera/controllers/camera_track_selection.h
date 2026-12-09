#pragma once

#include "game/camera/controllers/ice_manager.h"

#include "game/camera/controllers/camera_track_kinds.h"
#include <cstddef>
namespace nfs::camera {
#if defined(__x86_64__)
struct CameraTrackSelectionArguments {
    void* volatile subject;
    ICERecord* volatile groups;
    volatile int count;
};
struct CameraTrackSelectionRuntime {
    void* context;
    CameraTrackKind* kinds; // Exactly the original six registered kinds.
    const volatile unsigned char* bonus;
    volatile unsigned char* directionFlip;
    void* (*allocate)(void*,std::size_t);
    void (*release)(void*,void*);
};
void SetCameraTrackSelectionRuntime(const CameraTrackSelectionRuntime&);
class CameraTrackSelection final {
public:
    static void* Choose(CameraTrackSelectionArguments&);
    static void* Choose(void* subject,ICERecord* groups,int count);
};
void* Choose_4804a0(void*,unsigned char*,int);
#else

// Weights record groups, filters their tracks, and draws one weighted track.
class CameraTrackSelection final {
public:
    // Callbacks may replace any of these original three formal cells.
    static void* __attribute__((naked, noipa)) Choose(void* subject, ICERecord* groups, int count);

private:
    struct Arguments;
    struct Candidate;
    explicit CameraTrackSelection(Arguments*);
    static void* __attribute__((noipa)) ReadIncoming(Arguments*);
    void WeighGroups();
    int CountCandidateSlots();
    void CollectTracks(ICERecord* groups);
    void CollectGroup(ICERecord* group, volatile float& weight);
    void AppendTrack(Candidate* next, void* track, const volatile float& weight);
    void ShareGroupWeight(int first);
    void DrawTrack();

    Arguments* const incoming_;
    void* volatile result_;
    const int initialCount_;
    volatile float total_;
    float* volatile weights_;
    Candidate* volatile candidates_;
    int taken_;
};

void* Choose_4804a0(void* subject, unsigned char* groups, int count);
#endif
}  // namespace nfs::camera
