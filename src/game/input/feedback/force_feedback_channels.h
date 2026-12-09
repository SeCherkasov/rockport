#pragma once

#include "game/input/feedback/force_effect_bank.h"

#include <cstddef>

namespace nfs::input {

struct PendingForceEffects {
    unsigned condition;
    unsigned pair;
    unsigned word;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned firstLevel;
    unsigned secondLevel;
    unsigned damper;
    unsigned periodic;
    unsigned unk_24;
};

struct ConstantForceHistory {
    int applied;
    unsigned unk_04;
};

// Observed prefix of the steering-input aggregate, not its allocation size.
// Device creation and whole-aggregate lifecycle remain external.
struct __attribute__((may_alias)) ForceFeedbackChannels {
    unsigned char unk_0000[0x2220];
    unsigned suppressed[2];
    unsigned char unk_2228[0x4460 - 0x2228];
    unsigned unk_4460[2];
    unsigned char unk_4468[8];
    void* devices[2];
    void* axes[2];
    unsigned char unk_4480[0x46a8 - 0x4480];
    ForceEffectBank effectBanks[5];
    unsigned deferredWord[2];
    unsigned deferredCondition[2];
    PendingForceEffects pending[2];
    int headingScale[360];
    unsigned firstSeconds[2];
    unsigned firstMilliseconds[2];
    unsigned secondSeconds[2];
    unsigned secondMilliseconds[2];
    union {
        unsigned firstElapsed[2];
        int squareAccumulated[2];
    };
    union {
        unsigned secondElapsed[2];
        int constantAccumulated[2];
    };
    int conditionValues[2][3];
    int pairValues[2][2];
    int wordValues[2];
    union {
        unsigned char unk_4f88[0x18];
        struct {
            union {
                unsigned char unk_4f88_prefix[0x10];
                ConstantForceHistory constantHistory[2];
            };
            int squareApplied[2];
        };
    };
    int firstLevelValues[2];
    int secondLevelValues[2];
    int damperValues[2];
    int periodicValues[2][3];

    static void StopAllForces();

    int QueryForceState(int channel, int kind) const;

    void Reset();
    void Dispatch(int channel, unsigned code);
    void DispatchFirstIfAvailable(int channel);
    void StopBankEffectIfPlaying(int channel, unsigned bank, int effect);
    void StopAndServe(int channel);
    void Suspend(int channel);
    void Resume(int channel);

    void BuildHeadingScale();
    void ApplyConstant(int channel, int value);
    void AccumulateSquare(int channel, int amount);
    void AccumulateConstant(int channel, int amount);
    void AccumulateConstantFromHeading(int channel, int amount, int heading);

    void ApplyCondition(int channel, int first, int second, int third);
    void ApplyHeadingMagnitude(int channel, int amount, int heading);
    void ApplyPairedCondition(int channel, int value);
    void ApplyFirstLevel(int channel, int value);
    void ApplySecondLevel(int channel, int value);
    void ApplyDamper(int channel, int strength);
    void PlayPeriodic(int channel, int kind, int magnitude, int duration);
    bool MatchesCondition(int channel, int first, int second, int third) const;
    bool MatchesPeriodic(int channel, int kind, int magnitude, int duration) const;

private:
    void** DeviceSlot(int channel);
    void* Axis(int channel) const;
    volatile unsigned& Suppression(int channel);
    volatile PendingForceEffects& Pending(int channel);
    void StopBankEffect(int channel, unsigned bank, int effect);
    void ReplayPending(int channel, unsigned firstCondition);
    int AxisWord(int channel) const;
    void ApplyLevel(int channel, int effect, int value, const void* identity,
                    int playingRate, int idleRate);
};

static_assert(sizeof(PendingForceEffects) == 0x28);
static_assert(sizeof(ConstantForceHistory) == 8);
static_assert(offsetof(ConstantForceHistory, applied) == 0);
static_assert(offsetof(ConstantForceHistory, unk_04) == 4);
static_assert(sizeof(ForceFeedbackChannels) == 0x4fd0);
static_assert(offsetof(ForceFeedbackChannels, suppressed) == 0x2220);
static_assert(offsetof(ForceFeedbackChannels, unk_4460) == 0x4460);
static_assert(offsetof(ForceFeedbackChannels, headingScale) == 0x4988);
static_assert(offsetof(ForceFeedbackChannels, devices) == 0x4470);
static_assert(offsetof(ForceFeedbackChannels, axes) == 0x4478);
static_assert(offsetof(ForceFeedbackChannels, effectBanks) == 0x46a8);
static_assert(offsetof(ForceFeedbackChannels, deferredWord) == 0x4928);
static_assert(offsetof(ForceFeedbackChannels, deferredCondition) == 0x4930);
static_assert(offsetof(ForceFeedbackChannels, pending) == 0x4938);
static_assert(offsetof(ForceFeedbackChannels, firstSeconds) == 0x4f28);
static_assert(offsetof(ForceFeedbackChannels, squareAccumulated) == 0x4f48);
static_assert(offsetof(ForceFeedbackChannels, squareApplied) == 0x4f98);
static_assert(offsetof(ForceFeedbackChannels, secondSeconds) == 0x4f38);
static_assert(offsetof(ForceFeedbackChannels, secondMilliseconds) == 0x4f40);
static_assert(offsetof(ForceFeedbackChannels, constantAccumulated) == 0x4f50);
static_assert(offsetof(ForceFeedbackChannels, constantHistory) == 0x4f88);
static_assert(offsetof(ForceFeedbackChannels, conditionValues) == 0x4f58);
static_assert(offsetof(ForceFeedbackChannels, pairValues) == 0x4f70);
static_assert(offsetof(ForceFeedbackChannels, wordValues) == 0x4f80);
static_assert(offsetof(ForceFeedbackChannels, firstLevelValues) == 0x4fa0);
static_assert(offsetof(ForceFeedbackChannels, secondLevelValues) == 0x4fa8);
static_assert(offsetof(ForceFeedbackChannels, damperValues) == 0x4fb0);
static_assert(offsetof(ForceFeedbackChannels, periodicValues) == 0x4fb8);

}  // namespace nfs::input
