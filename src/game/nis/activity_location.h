#pragma once
#include "game/anim/world_scene/world_playback.h"

namespace nfs::nis {
struct ActivityLocation {
    volatile unsigned* startPosition;
    volatile unsigned* renderPosition;
    volatile unsigned* cachedPosition;
    anim::PlaybackOrigin& origin;
    const world::WorldQueryScene& world;
    const volatile unsigned& loadedScene;
    const volatile unsigned& cameraTrack;
    const volatile unsigned& useCached;
    void* owner;
    void* (*camera)(void*, unsigned scene, unsigned track);
    unsigned char (*cameraKind)(void*);
    void (*eye)(void*, unsigned timeWord, float*);
};
void SetActivityStartLocation(ActivityLocation&, const float*,
                              const volatile unsigned& angle);
void SetActivityRenderStartLocation(ActivityLocation&, const float*,
                                    const volatile unsigned& angle);
bool GetActivityNisStartLocation(ActivityLocation&, float* const volatile& output);
float* GetActivityRaceStartLocation(ActivityLocation&);
}  // namespace nfs::nis
