#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::render { struct EmitterGroup; }
namespace nfs::car {

// The five original stack cells remain borrowed through all emitter callbacks.
struct TireEffectInput {
    unsigned speedBits;
    const float* velocity;
    const void* matrix;
    unsigned stepBits;
    const float* position;
};
static_assert(sizeof(TireEffectInput) == 20);

struct __attribute__((may_alias)) TireStateEffect {
    TireStateEffect* Initialize();
    void Reset();
    void ReleaseEmitter();
    void Adopt(const TireStateEffect& source);
    void EnsureEmitter();
    void UpdateIncoming(volatile TireEffectInput& incoming);

    volatile unsigned char dirty;
    unsigned char padding[3];
    volatile unsigned key;
    render::EmitterGroup* volatile emitter;
    // Raw F32 thresholds: adoption and reset do not perform FP arithmetic.
    volatile unsigned lowerSpeedBits;
    volatile unsigned upperSpeedBits;
    volatile unsigned idleUpdates;

private:
    struct Creation;
    static void CreateEmitter(void* payload);
    static void ReleaseCreation(void* payload);
    void Unsubscribe(render::EmitterGroup* held);
    void RetireEmitter(render::EmitterGroup* held);
    void PlaceAndAdvance(volatile TireEffectInput& incoming, unsigned intensityBits);
};
static_assert(sizeof(TireStateEffect) == 0x18);
static_assert(offsetof(TireStateEffect, key) == 4);
static_assert(offsetof(TireStateEffect, emitter) == 8);
static_assert(offsetof(TireStateEffect, lowerSpeedBits) == 0xc);
static_assert(offsetof(TireStateEffect, upperSpeedBits) == 0x10);
static_assert(offsetof(TireStateEffect, idleUpdates) == 0x14);

TireStateEffect* NFS_THISCALL InitializeTireEffect(TireStateEffect* effect);
void NFS_THISCALL ResetTireEffect(TireStateEffect* effect);
void* TireEffectEmitterDeleted(void* effect);
void NFS_THISCALL ReleaseTireEmitter(TireStateEffect* effect);
void NFS_THISCALL AdoptTireEffect(TireStateEffect* effect, const TireStateEffect* source);
void NFS_THISCALL EnsureTireEmitter(TireStateEffect* effect);
void NFS_THISCALL UpdateTireEffect(TireStateEffect* effect, unsigned speedBits,
                                 const float* velocity, const void* matrix,
                                 unsigned stepBits, const float* position);
}  // namespace nfs::car
