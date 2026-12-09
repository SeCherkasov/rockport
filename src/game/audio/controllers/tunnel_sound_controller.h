#pragma once

#include <cstddef>
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/curves/interpolation_line.h"

namespace nfs::audio {

// Native 0x004be350 allocates 0xe0 bytes. Only the observed 0xd8-byte prefix
// is described; the final eight bytes remain owned by the original layout.
struct __attribute__((may_alias)) TunnelSoundController {
    SoundController base;
    unsigned char unk_20[2];
    unsigned char sourceKind;
    unsigned char unk_23;
    unsigned unk_24;
    unsigned char inTunnel;
    unsigned char publishedInTunnel;
    unsigned char unk_2a[2];
    float occlusionTimer;
    unsigned char occluded;
    unsigned char unk_31[3];
    int driveByKind;
    int tunnelKind;
    unsigned char approachEvent;
    unsigned char unk_3d[3];
    float eventPosition[3];
    unsigned unk_4c;
    float approachGain;
    float approachCooldown;
    void* approachZone;
    unsigned char exitEvent;
    unsigned char unk_5d[3];
    float exitGain;
    float exitCooldown;
    void* exitZone;
    unsigned char wasInterpolating;
    unsigned char unk_6d[3];
    int previousReverbIndex;
    int reverbIndex;
    InterpolationLine transition;
    unsigned char transitionRequested;
    unsigned char transitionPending;
    unsigned char transitionEvent;
    unsigned char announceTransition;
    int reverbType;
    float reverbShift;
    unsigned requestedReverbType;
    // Current/scaled channels are ordered 0,1,2,3; their target channels
    // are 0,2,1,3. Preserve this crossing when advancing a transition.
    float currentLevels[4];
    float targetLevels[4];
    int scaledLevels[4];
    unsigned char ditherPhase;
    unsigned char unk_d5[3];

    TunnelSoundController* Construct();
    void Destroy();
    static void NFS_THISCALL DestroyEntry(TunnelSoundController*);
    TunnelSoundController* Delete(const volatile unsigned& flags);
    void RefreshSource();
    void* FindTunnel(const float* point, int kind);
    void PublishMixerOutputs();
    void SetReverbShift(int shift);
    void RequestReverb(unsigned type, int shift);
    void Update(const volatile unsigned& stepWord);
    void UpdateTunnelState();
    void UpdateReverb();
    void UpdateDriveBy(float step);
    void UpdateReflection(unsigned stepWord);
    void UpdateOcclusion(float step);

    // Construction body runs under the native cleanup boundary.
    void InitializeFields();
};
static_assert(sizeof(TunnelSoundController) == 0xd8);
static_assert(offsetof(TunnelSoundController, base) == 0);
static_assert(offsetof(TunnelSoundController, sourceKind) == 0x22);
static_assert(offsetof(TunnelSoundController, inTunnel) == 0x28);
static_assert(offsetof(TunnelSoundController, occlusionTimer) == 0x2c);
static_assert(offsetof(TunnelSoundController, occluded) == 0x30);
static_assert(offsetof(TunnelSoundController, driveByKind) == 0x34);
static_assert(offsetof(TunnelSoundController, tunnelKind) == 0x38);
static_assert(offsetof(TunnelSoundController, approachEvent) == 0x3c);
static_assert(offsetof(TunnelSoundController, eventPosition) == 0x40);
static_assert(offsetof(TunnelSoundController, approachGain) == 0x50);
static_assert(offsetof(TunnelSoundController, approachCooldown) == 0x54);
static_assert(offsetof(TunnelSoundController, approachZone) == 0x58);
static_assert(offsetof(TunnelSoundController, exitEvent) == 0x5c);
static_assert(offsetof(TunnelSoundController, exitGain) == 0x60);
static_assert(offsetof(TunnelSoundController, exitCooldown) == 0x64);
static_assert(offsetof(TunnelSoundController, exitZone) == 0x68);
static_assert(offsetof(TunnelSoundController, wasInterpolating) == 0x6c);
static_assert(offsetof(TunnelSoundController, previousReverbIndex) == 0x70);
static_assert(offsetof(TunnelSoundController, reverbIndex) == 0x74);
static_assert(offsetof(TunnelSoundController, transition) == 0x78);
static_assert(offsetof(TunnelSoundController, transitionRequested) == 0x94);
static_assert(offsetof(TunnelSoundController, reverbType) == 0x98);
static_assert(offsetof(TunnelSoundController, reverbShift) == 0x9c);
static_assert(offsetof(TunnelSoundController, requestedReverbType) == 0xa0);
static_assert(offsetof(TunnelSoundController, currentLevels) == 0xa4);
static_assert(offsetof(TunnelSoundController, targetLevels) == 0xb4);
static_assert(offsetof(TunnelSoundController, scaledLevels) == 0xc4);
static_assert(offsetof(TunnelSoundController, ditherPhase) == 0xd4);
}  // namespace nfs::audio
