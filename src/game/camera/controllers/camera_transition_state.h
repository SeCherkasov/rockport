#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::camera {

// The seven original stack words remain live during destination writes.
struct __attribute__((may_alias)) CameraTransitionSeedInput {
    const float* volatile place;
    volatile unsigned first;
    volatile unsigned second;
    const float* volatile auxiliary;
    volatile unsigned last;
    volatile unsigned before;
    volatile unsigned after;
};
#if defined(__i386__)
static_assert(sizeof(CameraTransitionSeedInput) == 28);
#endif

// Observed state prefix, not the complete camera object. The five primary
// channels include three channels that are aligned to the previous turn.
struct __attribute__((may_alias)) CameraTransitionState {
    struct Snapshot {
        volatile unsigned primary[5];
        unsigned char unk_14[12];
        volatile unsigned auxiliary[3];
        unsigned char unk_2c[4];
    };
    unsigned char unk_00[0x80];
    volatile unsigned phase;
    unsigned char unk_84[12];
    Snapshot current;
    Snapshot previous;
    Snapshot target;
    unsigned char unk_120[8];
    volatile unsigned presetValue;
    volatile unsigned unk_12c;
    volatile unsigned unk_130;
    volatile unsigned transitionReset;
    volatile unsigned completionParameter;

    void SeedFull(CameraTransitionSeedInput& incoming);
    // 476F30: phase-dependent idle preset, publishing slot +128 last.
    void Preset(unsigned value);

private:
    const float* SeedSnapshots(CameraTransitionSeedInput& incoming);
    void PublishTarget(const float* place, CameraTransitionSeedInput& incoming);
    void AlignTargetTurns();
    void CommitTransition(CameraTransitionSeedInput& incoming);
};
static_assert(sizeof(CameraTransitionState::Snapshot) == 0x30);
static_assert(offsetof(CameraTransitionState, phase) == 0x80);
static_assert(offsetof(CameraTransitionState, current) == 0x90);
static_assert(offsetof(CameraTransitionState, previous) == 0xc0);
static_assert(offsetof(CameraTransitionState, target) == 0xf0);
static_assert(offsetof(CameraTransitionState, presetValue) == 0x128);
static_assert(offsetof(CameraTransitionState, unk_12c) == 0x12c);
static_assert(offsetof(CameraTransitionState, completionParameter) == 0x138);

void NFS_THISCALL SeedCameraTransitionState(CameraTransitionState*, const float*,
    unsigned, unsigned, const float*, unsigned, unsigned, unsigned);
} // namespace nfs::camera
