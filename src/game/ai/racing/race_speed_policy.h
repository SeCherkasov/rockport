#pragma once
#include "game/ai/racing/acceleration_potential.h"

namespace nfs::ai {
struct __attribute__((may_alias)) RaceSpeedArguments {
    RacePotentialWord road;
    RacePotentialWord skill;
    RacePotentialWord direct;
};
struct RaceSpeedTuning {
    float frontScale, backScale, lowerScale, fadeScale;
};
struct RaceSpeedSource {
    void* context;
    const volatile float& maximumSpeed;
    const volatile float& minimumGrip;
    const volatile float& maximumGrip;
    const volatile unsigned char& engaged;
    const volatile unsigned char& fleeing;
    void* (*navigator)(void*);
    bool (*stopped)(void*, void* navigator);
    math::Calculation (*roadResponse)(void*, float skill);
    math::Calculation (*limit)(void*, float road, float low, float fraction, float high);
    void (*bodyHeading)(void*, float*);
    const float* (*navHeading)(void*, void* navigator);
    void* (*target)(void*);
    const float* (*targetPosition)(void*, void* target);
    const float* (*goalPosition)(void*);
    const float* (*navPosition)(void*, void* navigator);
    const float* (*bodyPosition)(void*);
    const float* (*leaderPosition)(void*, void* target);
    math::Calculation (*targetSpeed)(void*, void* target);
    float (*attributeCap)(void*);
    bool (*driverEnhanced)(void*);
    unsigned (*strengthBits)(void*);
    bool (*raceEnhanced)(void*);
};
math::Calculation PotentialRaceSpeed(volatile RaceSpeedArguments&, const RaceSpeedSource&,
                                     const RaceSpeedTuning&);
} // namespace nfs::ai
