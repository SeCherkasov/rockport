#pragma once
#include "game/math/calculation.h"
#include "game/math/transforms/transform.h"
namespace nfs::world {
struct WorldQueryScene;
}

namespace nfs::anim {
struct CWorldAnimCtrl;
struct WorldPlaybackSpace {
    math::Matrix4& transform;
    volatile unsigned& xWord;
    volatile float& y;
    volatile float& z;
    volatile unsigned& dirty;
    volatile unsigned& poseDirty;
    void* owner;
    void (*markDirty)(void*);
};
void SetPlaybackTransform(WorldPlaybackSpace&, const math::Matrix4&);
void SetPlaybackPosition(WorldPlaybackSpace&, const float*);
struct PlaybackVisibility {
    volatile int index;
};
struct PlaybackWorldContext {
    PlaybackVisibility* volatile visibility;
};
struct WorldPlaybackEntity {
    PlaybackWorldContext* volatile context;
    volatile unsigned char* volatile visible;
    CWorldAnimCtrl* volatile controller;
    WorldPlaybackSpace* volatile space;
    const volatile unsigned* key{};
    volatile unsigned char* playbackFlag{};
};
void UpdateWorldPlaybackEntity(WorldPlaybackEntity&, const volatile unsigned&,
                               const unsigned char* const volatile& visibilityBits);
struct WorldPlaybackLink {
    WorldPlaybackLink* volatile next;
    WorldPlaybackEntity* volatile entity;
};
struct WorldPlaybackTree {
    WorldPlaybackTree* volatile next;
    WorldPlaybackLink& entities;
};
struct WorldPlayback {
    WorldPlaybackTree& trees;
    const volatile unsigned& suppressed;
    const volatile unsigned char& paused;
    const unsigned char* const volatile& visibilityBits;
};
void UpdateWorldPlayback(WorldPlayback&, const volatile unsigned&);
math::Matrix4* FindPlaybackActorTransform(WorldPlayback&, const volatile int&);
void SetWorldPlaybackTreeTime(WorldPlaybackTree&, const volatile unsigned&,
                              const unsigned char* const volatile& visibilityBits);
void SetWorldPlaybackTreeState(WorldPlaybackTree&, int state);
math::Calculation LongestWorldPlaybackDuration(WorldPlaybackTree&);
struct PlaybackOrigin {
    volatile unsigned* position;
    volatile unsigned short& heading;
    // If supplied, its low half aliases heading; its upper half stays borrowed.
    const volatile unsigned* packedTurn{};
};
void SetPlaybackOrigin(PlaybackOrigin&, const volatile unsigned* position,
                       const volatile unsigned short& heading);
void GetPlaybackOrigin(const PlaybackOrigin&, volatile unsigned* position,
                       volatile unsigned short& heading, unsigned char active);
bool AnimationWorldHeight(const world::WorldQueryScene&, const float*, float*, float*);
void BuildPlaybackOriginMatrices(const PlaybackOrigin&, const world::WorldQueryScene&,
                                 float* spin, float* shift,
                                 const volatile unsigned& active);
}  // namespace nfs::anim
