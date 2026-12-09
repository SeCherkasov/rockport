#pragma once
#include "game/math/sampling/average.h"
namespace nfs::audio {
struct HybridSoundBounds {
    unsigned start, end;
    float startShare, endShare, firstSpan, secondSpan;
    float leadingFrom, leadingTo, middleFrom, middleTo, trailingFrom, trailingTo;
    float restFrom, restTo, stationary;
    unsigned leadingCount, middleCount, trailingCount, openingCount;
    float levelFrom, levelTo;
};
struct HybridSoundEngine {
    float controlReading;
    math::Calculation rangeReading;
    int volume, ceiling;
    unsigned char redlining, risingRpm, compressionPending;
    float volumeScale, redlineScale, rpm;
    unsigned previousRpm;
};
struct HybridSoundShape { int kind, phase; };
struct HybridSoundMode { int kind; };
struct HybridSoundVehicle {
    HybridSoundBounds* bounds;
    unsigned rangeToken;
    unsigned char enginePresent, sourceFlag, ownerLate, gear;
    int mixMode;
    float counter, velocity[3];
    bool grounded[4];
};
class HybridSoundServices {
public:
    // Attribute resolution, including the original default-value fallback.
    virtual const float* RestAttribute() = 0;
    virtual const int* FloorAttribute() = 0;
    virtual ~HybridSoundServices() = default;
};
struct HybridSoundRuntime {
    HybridSoundEngine* engine;
    HybridSoundShape* shape;
    HybridSoundMode* mode;
    HybridSoundVehicle* vehicle;
    HybridSoundServices* services;
    int* output;
    const float* soundClock;
    unsigned* randomSeed;
    unsigned field_24;
    float lastRefusedTime;
    int field_38, field_3c, field_40;
    union {
        float graphPoints[10];
        struct { float field_4c, field_50, field_54, field_58, field_5c, field_60, field_64, field_68, field_6c, field_70; };
    };
    int field_74, previousThrottle;
    float field_7c;
    unsigned char field_80;
    unsigned short leanCountdown;
    math::Average samples;
    unsigned counterDeltaBits, gapBits;
    float lastCounter, field_b8;
    unsigned previousDeltaBits;
    float field_c0, field_c4, field_c8;
    int field_cc;
    float field_d0, field_d4;
};
void SetHybridSoundRange(HybridSoundRuntime&);
void FeedHybridSoundSamples(HybridSoundRuntime&);
void UpdateHybridSoundSingleMix(HybridSoundRuntime&);
void UpdateHybridSoundDualMix(HybridSoundRuntime&);
void UpdateHybridSoundRedlining(HybridSoundRuntime&);
void UpdateHybridSoundParameters(HybridSoundRuntime&);
void UpdateHybridSoundMixerOutputs(HybridSoundRuntime&);
}
