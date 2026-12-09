#pragma once
#include "game/audio/curves/interpolation_line.h"
#include "game/audio/curves/range_curve.h"
#include "game/audio/vehicle/stitch_effect_services.h"
namespace nfs::audio {
struct PreCollisionSource { void* ownerIdentity; void* stateIdentity; bool hasState; float velocity[3]; };
struct PreCollisionRuntime {
    unsigned* levels;
    unsigned* packedParameters;
    const PreCollisionSource* source;
    unsigned char touched, running, fading;
    float elapsed, cooldown;
    InterpolationLine fade;
    StitchEffectVoice* wrapper;
    RangeCurve* speedCurve;
    int* counter;
    StitchEffectServices* services;
};
void InitializePreCollisionEffect(PreCollisionRuntime&);
void BeginPreCollisionFade(PreCollisionRuntime&);
void PreCollisionBarrier(PreCollisionRuntime&,void* subject);
void PreCollisionBarrierHit(PreCollisionRuntime&,void* subject);
void UpdatePreCollisionState(PreCollisionRuntime&,unsigned stepWord);
void PublishPreCollisionParameters(PreCollisionRuntime&);
}
