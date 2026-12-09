#pragma once
#include "game/math/calculation.h"

namespace nfs::game {
struct PresentedFrame {
    volatile int& holdoff;
    volatile unsigned &previous, &current, &started, &finished;
    volatile float& elapsed;
};
struct FramePresentation {
    virtual unsigned Ticker() = 0;
    virtual void Render() = 0;
};
unsigned PresentGameFrame(PresentedFrame, FramePresentation&);
unsigned CommitPresentedFrame(volatile unsigned& finished, volatile float& elapsed, unsigned stamp);

struct FrameTimeServices {
    virtual bool Playing() = 0;
    virtual unsigned ReadReplay(unsigned bits, unsigned operation) = 0;
    virtual bool Pending() = 0;
    virtual float BudgetScale() = 0;
    virtual float Limit() = 0;
    virtual void Record(unsigned ticks, unsigned frame) = 0;
};
void PrepareFrameTicks(float step, unsigned frame, float& carry, int& ticks, float& seconds,
                       FrameTimeServices&);

struct FrameBudgetClock {
    virtual float Step() = 0;
    virtual unsigned Now() = 0;
    virtual float Scale() = 0;
    virtual void Initialize() = 0;
};
math::Calculation ReadFrameBudget(const volatile int& frames, const volatile unsigned& started,
                                  FrameBudgetClock&);
}
