#pragma once

#include "game/math/calculation.h"
#include "game/math/sampling/average_window.h"

namespace nfs::ai {
struct PidTermBounds {
    float minimum, maximum;
};
struct PidTermState {
    unsigned unk_00, unk_04;
};
struct __attribute__((may_alias)) PidAdaptScratch {
    volatile unsigned rate;
    volatile unsigned roundedGain;
};

// These references describe only the state consumed by adaptation. The game
// adapter and native owners supply their own clock and virtual term reader.
struct AdaptivePidView {
    void* context;
    int (*clock)(void*);
    unsigned (*kind)(void*);
    math::Calculation (*term)(void*, int);
    const volatile unsigned& period;
    const volatile unsigned* thresholds;
    const volatile unsigned* weights;
    const volatile unsigned& denominator;
    PidTermState* limits;
    float* gains;
    math::AverageWindow* volatile* channels;
    volatile unsigned& previous;
    math::AverageWindow& response;
    const volatile PidTermBounds* bounds;
};

void RecordPidErrorSample(volatile unsigned& current, volatile unsigned& previous, unsigned sample,
                          unsigned step, bool noDerivative, bool noIntegral, unsigned& integral,
                          unsigned& derivative);
math::Calculation IntegratePidError(int count, const volatile float& integral, const volatile unsigned& scale,
                                    const volatile float& steps);
math::Calculation CalculatePidOutput(const AdaptivePidView&);
float CalculatePidRatio(const volatile float& response, float divisor);
math::Calculation CalculatePidResponse(const AdaptivePidView&, volatile unsigned* arguments,
                                       volatile unsigned& weight);
unsigned AdaptPid(const AdaptivePidView&, volatile unsigned* arguments, PidAdaptScratch&);
unsigned AdaptPidSpan(const AdaptivePidView&, const volatile unsigned* arguments);

} // namespace nfs::ai

namespace nfs::ai {
struct PidError;
unsigned TrackPid(const AdaptivePidView&, PidError&, volatile unsigned* arguments, volatile unsigned& error);
} // namespace nfs::ai
