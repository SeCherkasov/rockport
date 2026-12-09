#pragma once
#include "game/math/calculation.h"

namespace nfs::nis {
struct ModeParticipant {
    void* owner;
    bool (*flag)(void*);
    int (*state)(void*);
    math::Calculation (*share)(void*);
};
struct ModePursuer {
    void* owner;
    int (*active)(void*);
    math::Calculation (*value)(void*);
};
struct ModeTimingShared {
    volatile float& threshold;
    ModeParticipant* volatile& participant;
    volatile int& sharedState;
    volatile int& mode;
    volatile int& modeStamp;
    volatile int& runStamp;
    const volatile int& intensityCount;
    const volatile signed char& intensityCountLimit;
    const volatile float& intensity;
    const volatile float& intensityThreshold;
    ModePursuer* const* const volatile& pursuersBegin;
    ModePursuer* const* const volatile& pursuersEnd;
};
struct ModeTimingState {
    volatile int& counter;
    volatile int& heldStamp;
    volatile int& shareStamp;
    volatile int& startStamp;
    volatile float& angle;
    volatile float& share;
    volatile float& secondAngle;
    volatile float& thirdAngle;
    volatile unsigned char& holding;
    volatile unsigned char& started;
    volatile float& nearRate;
    volatile float& farRate;
    void* owner;
    void (*postMode)(void*, int);
    void (*deliverStart)(void*);
};
struct ModeTimingEnvironment {
    ModeTimingShared* const volatile& shared;
    const volatile int& clock;
};
// Original 71B4E0, 71B740 and 71B1A0, through the mode publication sink.
void BlendModeTimers(ModeTimingState&, const ModeTimingEnvironment&);
void ReviewModeTimers(ModeTimingState&, const ModeTimingEnvironment&);
void WeighModeTimers(ModeTimingState&, const ModeTimingEnvironment&);
math::Calculation LeastModePursuerValue(const ModeTimingShared&);
}  // namespace nfs::nis
