#pragma once

#include <cstddef>

namespace nfs::input {

struct EffectSettings {
    unsigned flags;
    unsigned duration;
    unsigned samplePeriod;
    unsigned gain;
    unsigned triggerButton;
    unsigned triggerRepeat;
    unsigned axisCount;
    unsigned axes[2];
    int directions[2];
};

struct ConditionForceParameters {
    int offset;
    int positiveCoefficient;
    int negativeCoefficient;
    unsigned positiveSaturation;
    unsigned negativeSaturation;
    int deadBand;
};

struct RampForceParameters {
    int start;
    int end;
};

struct PeriodicForceParameters {
    unsigned magnitude;
    int offset;
    unsigned phase;
    unsigned period;
};

struct ForceEnvelopeSettings {
    unsigned attackLevel;
    unsigned attackTime;
    unsigned fadeLevel;
    unsigned fadeTime;
};

struct ConditionEffectParameters {
    EffectSettings settings;
    ConditionForceParameters condition;
    unsigned startDelay;
};

struct ConstantEffectParameters {
    EffectSettings settings;
    int magnitude;
    unsigned startDelay;
    ForceEnvelopeSettings envelope;
};

struct PeriodicEffectParameters {
    EffectSettings settings;
    PeriodicForceParameters periodic;
    unsigned startDelay;
    ForceEnvelopeSettings envelope;
};

struct RampEffectParameters {
    EffectSettings settings;
    RampForceParameters ramp;
    unsigned startDelay;
};

// Exact 32-bit packets consumed by the existing platform boundary.
struct NativeForceEnvelope {
    unsigned size;
    unsigned attackLevel;
    unsigned attackTime;
    unsigned fadeLevel;
    unsigned fadeTime;
};

struct NativeForceEffectPacket {
    unsigned size;
    unsigned flags;
    unsigned duration;
    unsigned samplePeriod;
    unsigned gain;
    unsigned triggerButton;
    unsigned triggerRepeat;
    unsigned axisCount;
    unsigned* axes;
    int* directions;
    const NativeForceEnvelope* envelope;
    unsigned typeSpecificBytes;
    void* typeSpecific;
    unsigned startDelay;
};

static_assert(sizeof(EffectSettings) == 0x2c);
static_assert(offsetof(EffectSettings, axes) == 0x1c);
static_assert(offsetof(EffectSettings, directions) == 0x24);
static_assert(sizeof(ConditionForceParameters) == 0x18);
static_assert(offsetof(ConditionForceParameters, deadBand) == 0x14);
static_assert(sizeof(RampForceParameters) == 8);
static_assert(offsetof(RampForceParameters, end) == 4);
static_assert(sizeof(RampEffectParameters) == 0x38);
static_assert(offsetof(RampEffectParameters, ramp) == 0x2c);
static_assert(offsetof(RampEffectParameters, startDelay) == 0x34);
static_assert(sizeof(PeriodicForceParameters) == 0x10);
static_assert(sizeof(ForceEnvelopeSettings) == 0x10);
static_assert(sizeof(ConditionEffectParameters) == 0x48);
static_assert(offsetof(ConditionEffectParameters, condition) == 0x2c);
static_assert(offsetof(ConditionEffectParameters, startDelay) == 0x44);
static_assert(sizeof(ConstantEffectParameters) == 0x44);
static_assert(offsetof(ConstantEffectParameters, magnitude) == 0x2c);
static_assert(offsetof(ConstantEffectParameters, startDelay) == 0x30);
static_assert(offsetof(ConstantEffectParameters, envelope) == 0x34);
static_assert(sizeof(PeriodicEffectParameters) == 0x50);
static_assert(offsetof(PeriodicEffectParameters, periodic) == 0x2c);
static_assert(offsetof(PeriodicEffectParameters, startDelay) == 0x3c);
static_assert(offsetof(PeriodicEffectParameters, envelope) == 0x40);
static_assert(sizeof(NativeForceEnvelope) == 0x14);
static_assert(sizeof(NativeForceEffectPacket) == 0x38);
static_assert(offsetof(NativeForceEffectPacket, axisCount) == 0x1c);
static_assert(offsetof(NativeForceEffectPacket, axes) == 0x20);
static_assert(offsetof(NativeForceEffectPacket, directions) == 0x24);
static_assert(offsetof(NativeForceEffectPacket, envelope) == 0x28);
static_assert(offsetof(NativeForceEffectPacket, typeSpecificBytes) == 0x2c);
static_assert(offsetof(NativeForceEffectPacket, typeSpecific) == 0x30);
static_assert(offsetof(NativeForceEffectPacket, startDelay) == 0x34);

}  // namespace nfs::input
