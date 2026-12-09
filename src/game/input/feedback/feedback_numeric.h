#pragma once
#include "game/math/calculation.h"

namespace nfs::input {
struct FeedbackSurface {
    volatile int kind;
    volatile unsigned short period;
    volatile unsigned char wear;
};
struct FeedbackDrive {
    virtual math::Calculation Level(int side) = 0;
    virtual bool Active(int side) = 0;
    virtual FeedbackSurface& Surface(int side) = 0;
};
struct FeedbackEngine {
    virtual FeedbackDrive* Drive() = 0;
    virtual math::Calculation Speed() = 0;
};
struct FeedbackSource {
    virtual bool Enabled() = 0;
    virtual FeedbackEngine* Engine() = 0;
};
struct FeedbackOutput {
    virtual bool HasDevice(int channel) = 0;
    virtual bool CanPlay() = 0;
    virtual bool SessionActive() = 0;
    virtual void Reset() = 0;
    virtual bool DragRace() = 0;
    virtual bool PlayerSteering() = 0;
    virtual bool HasKind(int channel, int kind) = 0;
    virtual void Condition(int channel, int effect, int first, int second) = 0;
    virtual void Stop(int channel, unsigned bank, int effect) = 0;
    virtual void Heading(int channel, int amount, int heading) = 0;
    virtual void PairedCondition(int channel, int amount) = 0;
    virtual int State(int channel, int kind) = 0;
    virtual void Suspend(int channel) = 0;
    virtual void Resume(int channel) = 0;
    virtual void Square(int channel, int amount) = 0;
    virtual void Periodic(int channel, int mode, int amount, int period) = 0;
    virtual void Constant(int channel, int amount) = 0;
    virtual void Clock(int& seconds, int& milliseconds) = 0;
};
struct FeedbackHistory {
    float stamp[2]{};
    float speed[2]{};
    int seconds[2]{};
    int milliseconds[2]{};
    int constant[2]{};
};
struct FeedbackEnvironment {
    FeedbackOutput* volatile& output;
    FeedbackHistory& history;
    FeedbackSurface& defaultSurface;
    const volatile int& clockTicks;
    const volatile float& forceLoadScale;
};
struct FeedbackNumeric {
    volatile int channel{};
    int headingScale[360]{};
    FeedbackEnvironment& environment;
    explicit FeedbackNumeric(FeedbackEnvironment& value) : environment(value) {}
    void BuildHeadingScale();
    void AccumulateConstant(int index, int amount);
    void AccumulateConstantFromHeading(int index, int amount, int heading);
    void Update(FeedbackSource& source);
};
} // namespace nfs::input
