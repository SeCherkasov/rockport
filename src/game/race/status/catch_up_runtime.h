#pragma once

#include "game/race/status/catch_up_tuning.h"
#include <cstddef>

namespace nfs::race {
struct __attribute__((may_alias)) CatchUpCurve {
    int count;
    float samples[11];
};
struct __attribute__((may_alias)) CatchUpState {
    float integralGain;
    float derivativeGain;
    union {
        float input;
        float postRaceRating;
    };
    union {
        unsigned char unk_0c[4];
        float averageRaceProgress;
    };
    CatchUpCurve factor;
    CatchUpCurve divisor;
};
static_assert(sizeof(CatchUpCurve) == 0x30);
static_assert(offsetof(CatchUpCurve, samples) == 4);
static_assert(sizeof(CatchUpState) == 0x70);
static_assert(offsetof(CatchUpState, averageRaceProgress) == 0x0c);
static_assert(offsetof(CatchUpState, factor) == 0x10);
static_assert(offsetof(CatchUpState, divisor) == 0x40);

// The subject is reread between queries, as in the race-state consumer.
// Providers query the real race settings; no default policy is installed.
struct CatchUpQueries {
    unsigned char (*overrideCurve)(const void* subject);
    unsigned char (*overrideOpponents)(const void* subject);
    unsigned char (*enabled)(const void* subject);
    int (*band)(const void* subject);
};
struct CatchUpRuntime {
    const int& mode;
    void* const& subject;
    CatchUpState& state;
    const float* bands;
    const CatchUpQueries& queries;
};

bool ComputeCatchUp(const CatchUpRuntime& race, const CatchUpSpeed& speed, const CatchUpTuning& tuning,
                    float* firstAnswer, float* secondAnswer, unsigned flag);
#if !defined(__x86_64__)
struct RaceStatus;
CatchUpRuntime BindCatchUpRuntime(RaceStatus& status);
#endif
} // namespace nfs::race
