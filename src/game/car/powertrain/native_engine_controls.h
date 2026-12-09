#pragma once
#include "game/car/powertrain/native_drivetrain.h"
#include <cstdint>
namespace nfs::car {
struct EngineRacer;
struct __attribute__((may_alias)) PowertrainNudge {
    unsigned char unk_00[0x14];
    volatile float nitrous;
    volatile float induction;
};
struct __attribute__((may_alias)) PowertrainInductionRecord {
    volatile float low, falling, vacuum, crossover, rising, peakPressure, high;
};
struct __attribute__((may_alias)) PowertrainNitrousRecord {
    volatile float recovery, boost;
    unsigned char unk_08[4];
    volatile float slowRate, duration, fastRate, rampEnd, rampStart;
};
struct NativeNitrousSwitch {
    volatile unsigned char disabled;
    unsigned char unk_01[3];
};
extern NativeNitrousSwitch nativeNitrousSwitch __asm__("bss_00937804");
math::Calculation InductionCrossover(const PowertrainCollection*, const PowertrainCollection*,
                                     const PowertrainNudge*);
int InductionState(const PowertrainCollection*);
math::Calculation NitrousLowerEnd(const PowertrainCollection*, const PowertrainNudge*);
math::Calculation NitrousUpperEnd(const PowertrainCollection*, const PowertrainNudge*);
void EngineRacerDoInduction(EngineRacer*, std::uintptr_t, unsigned);
math::Calculation EngineRacerDoNitrous(EngineRacer*, std::uintptr_t, unsigned, unsigned);
} // namespace nfs::car
