#pragma once
#include "game/anim/world_scene/world_playback.h"

namespace nfs::anim {
struct PlaybackAnimation {
    volatile unsigned flags;
    volatile unsigned speedWord;
    volatile float firstBlendSpan, secondBlendSpan;
    volatile unsigned short firstFrame, lastFrame;
    volatile unsigned firstOverride, secondOverride;
};
struct WorldPlaybackConfiguration {
    PlaybackAnimation* volatile animation;
    CWorldAnimCtrl* volatile controller;
    const volatile unsigned& nodeFlags;
};
void InitializeWorldPlaybackControl(WorldPlaybackConfiguration&);
void ConfigureWorldPlaybackControl(WorldPlaybackConfiguration&,
                                   volatile unsigned* scratch);
struct PlaybackMarker {
    PlaybackMarker* volatile next;
    volatile unsigned hash;
    float position[3];
    volatile unsigned short heading;
};
struct PlaybackCandidateKey {
    unsigned key;
    int nameIndex;
};
struct PlaybackCandidates {
    const volatile int& count;
    const PlaybackCandidateKey* keys;
    PlaybackMarker& markers;
    void* owner;
    const char* (*name)(void*, int index);
    unsigned (*hash)(const char*);
    void (*rebuild)(void*, unsigned hash);
    const volatile float& headingPenalty;
};
PlaybackMarker* ClosestPlaybackMarker(PlaybackCandidates&, unsigned key,
                                      const float* origin, int* matched, float* score,
                                      int heading);
}  // namespace nfs::anim
