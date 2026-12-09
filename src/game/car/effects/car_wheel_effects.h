#pragma once

#include "game/car/effects/tire_state_effect.h"
#include "game/attrib/collections/collection_handle.h"
#include <cstddef>

namespace nfs::car {
struct __attribute__((may_alias)) WheelContactInput {
    void* collider;
    unsigned middleTierWord;
    unsigned upperTierWord;
};
static_assert(sizeof(WheelContactInput) == 12);

struct __attribute__((may_alias)) WheelSurfaceInput {
    unsigned surfaceOrUpperIndex;
};
struct __attribute__((may_alias)) WheelEffectInput {
    unsigned slipBits[3];
    const float* velocity;
    const void* matrix;
    unsigned stepBits;
};
static_assert(sizeof(WheelEffectInput) == 24);

// Contact and emitter-facing view of TireState. The strip provider retains
// its existing view of the same object; no implicit lifetime changes.
struct __attribute__((may_alias)) CarWheelEffects {
    void UpdateContact(volatile WheelContactInput& incoming);
    void RefreshSurfaceIncoming(volatile WheelSurfaceInput& incoming);
    void UpdateIncoming(volatile WheelEffectInput& incoming);

    unsigned char unk_00[0x50];
    volatile unsigned char flags;
    unsigned char unk_51[7];
    volatile unsigned surfaceKey;
    unsigned char unk_5c[4];
    volatile unsigned contactInputWords[3];
    unsigned char unk_6c[4];
    unsigned positionWords[3];
    unsigned char unk_7c[8];
    volatile unsigned char middleTier;
    volatile unsigned char upperTier;
    unsigned char unk_86[2];
    attrib::CollectionHandle boundSurface;
    TireStateEffect upperEffect;
    TireStateEffect middleEffect;
    TireStateEffect baseEffect;

private:
    struct ContactSurface;
    static void BindContactSurface(void* payload);
    static void ReleaseContactSurface(void* payload);
    void* ContactProbe();
    struct SurfaceUpdate;
    static void SelectSurface(void* payload);
    static void ReleaseSurface(void* payload);
    void ReleaseEffects();
    void UpdateEffects(volatile WheelEffectInput& incoming);
};
static_assert(offsetof(CarWheelEffects, flags) == 0x50);
static_assert(offsetof(CarWheelEffects, surfaceKey) == 0x58);
static_assert(offsetof(CarWheelEffects, contactInputWords) == 0x60);
static_assert(offsetof(CarWheelEffects, positionWords) == 0x70);
static_assert(offsetof(CarWheelEffects, middleTier) == 0x84);
static_assert(offsetof(CarWheelEffects, upperTier) == 0x85);
static_assert(offsetof(CarWheelEffects, boundSurface) == 0x88);
static_assert(offsetof(CarWheelEffects, upperEffect) == 0x9c);
static_assert(offsetof(CarWheelEffects, middleEffect) == 0xb4);
static_assert(offsetof(CarWheelEffects, baseEffect) == 0xcc);
static_assert(sizeof(CarWheelEffects) == 0xe4);

void NFS_THISCALL UpdateCarWheelContact(CarWheelEffects*, void*, unsigned char, unsigned char);
void NFS_THISCALL RefreshCarWheelSurface(CarWheelEffects*, attrib::CollectionHandle*);
// Value-typed public arguments retain the existing caller F32 boundaries;
// the naked front borrows their physical words without evaluating them.
void NFS_THISCALL UpdateCarWheelEffects(CarWheelEffects*, float, float, float,
                                       const float*, const void*, float);
}  // namespace nfs::car
