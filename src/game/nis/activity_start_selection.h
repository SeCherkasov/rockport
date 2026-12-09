#pragma once
#include "game/anim/world_scene/world_configuration.h"
#include "game/math/legacy/best_aligned_link.h"
#include "game/nis/activity_location.h"

namespace nfs::nis {
struct ActivityStartSelection {
    ActivityLocation& location;
    anim::PlaybackCandidates& candidates;
    math::AlignedCameraGroups& cameraGroups;
    camera::PlayerCameraFrameServices& player;
    const volatile int& wallClockTicks;
    const volatile float& clockScale;
    const volatile int& introGate;
    const volatile int& busy;
    const volatile int& suppressKindOne;
    const volatile unsigned char& allowKindFour;
    const volatile int& heightHoldCount;
    const volatile float& headingScale;
    const volatile float& kindFourMaximumScore;
    volatile float& loadAfterTime;
    volatile unsigned& loadedScene;
    volatile int& kind;
    volatile unsigned& sceneState;
    volatile unsigned char& ready;
    volatile unsigned char& noPause;
    volatile unsigned& animationKey;
    volatile unsigned& cameraTrack;
    void* owner;
    void (*clearSmackables)(void*, const float*, float);
    void (*becomeAi)(void*);
    void* (*createScene)(void*, unsigned key, int track, const float* spin,
                         const float* product);
    void* volatile& scene;
};
enum class ActivityStartResult { Continue, Stopped, CreatedScene };
ActivityStartResult SelectActivityStart(ActivityStartSelection&,
                                        const volatile unsigned& kind, unsigned sceneKey,
                                        volatile int& track,
                                        const volatile unsigned& ready);
// Loading's numerical clock gate, after its resource/car/sound readiness gates.
bool ActivityLoadingClockReady(int ticks, float scale, float loadAfterTime);
bool PublishActivityLoadingReady(ActivityStartSelection&, bool resourcesReady);
}  // namespace nfs::nis
