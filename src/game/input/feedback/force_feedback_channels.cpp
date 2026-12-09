#include "game/runtime/locale/wall_clock.h"
#include "game/input/feedback/force_feedback_channels.h"

#include "core/original.h"
#include "game/input/devices/steering_device.h"
#include "game/input/devices/device_runtime_slots.h"

namespace nfs::input {
namespace {

template <class T>
volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
const volatile T& Field(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}

void* CurrentSteeringDevice() {
    return ActiveSteeringDevice();
}

unsigned ChannelOffset(int channel) {
    return static_cast<unsigned>(channel) * 4u;
}

}  // namespace

void** ForceFeedbackChannels::DeviceSlot(int channel) {
    return reinterpret_cast<void**>(reinterpret_cast<unsigned>(this) +
        offsetof(ForceFeedbackChannels, devices) + ChannelOffset(channel));
}

void* ForceFeedbackChannels::Axis(int channel) const {
    return Field<void*>(this, offsetof(ForceFeedbackChannels, axes) +
        ChannelOffset(channel));
}

volatile unsigned& ForceFeedbackChannels::Suppression(int channel) {
    return Field<unsigned>(this, offsetof(ForceFeedbackChannels, suppressed) +
        ChannelOffset(channel));
}

volatile PendingForceEffects& ForceFeedbackChannels::Pending(int channel) {
    return Field<PendingForceEffects>(this,
        offsetof(ForceFeedbackChannels, pending) +
        static_cast<unsigned>(channel) * sizeof(PendingForceEffects));
}

bool ForceFeedbackChannels::MatchesCondition(
    int channel, int first, int second, int third) const {
    const unsigned offset = static_cast<unsigned>(channel) * 12u;
    if (Field<int>(conditionValues, offset) != first) {
        return false;
    }
    if (Field<int>(conditionValues, offset + 4u) != second) {
        return false;
    }
    return Field<int>(conditionValues, offset + 8u) == third;
}

bool ForceFeedbackChannels::MatchesPeriodic(
    int channel, int kind, int magnitude, int duration) const {
    const unsigned offset = static_cast<unsigned>(channel) * 12u;
    if (Field<int>(periodicValues, offset) != kind) {
        return false;
    }
    if (Field<int>(periodicValues, offset + 4u) != magnitude) {
        return false;
    }
    return Field<int>(periodicValues, offset + 8u) == duration;
}

int ForceFeedbackChannels::QueryForceState(int channel, int kind) const {
    switch (kind) {
        case 0: return effectBanks[1].IsPlaying(channel, 0) != 0 ? 1 : 0;
        case 1: return effectBanks[2].IsPlaying(channel, 0) != 0 ? 1 : 0;
        case 2: return effectBanks[1].IsPlaying(channel, 1) != 0 ? 1 : 0;
        case 3: return effectBanks[2].IsPlaying(channel, 1) != 0 ? 1 : 0;
        case 4: return effectBanks[3].IsPlaying(channel, 0) != 0 ? 1 : 0;
        case 5: return effectBanks[3].IsPlaying(channel, 1) != 0 ? 1 : 0;
        case 6: return effectBanks[3].IsPlaying(channel, 2) != 0 ? 1 : 0;
        case 7: return effectBanks[1].IsPlaying(channel, 2) != 0 ? 1 : 0;
        case 8: return effectBanks[3].IsPlaying(channel, 3) != 0 ? 1 : 0;
        case 9:
            return Field<unsigned>(suppressed, ChannelOffset(channel)) == 1u
                       ? 1 : 0;
        default:
            return 0;
    }
}

void ForceFeedbackChannels::Reset() {
    unsigned char clock[0x10];
    ::nfs::runtime::WallClock::Read(reinterpret_cast<runtime::WallClockRecord*>(clock));

    // The native reset interleaves effect pointers and flags across four banks.
    for (unsigned column = 0; column != 8u; ++column) {
        for (unsigned row = 0; row != 2u; ++row) {
            const unsigned offset = row * 0x20u + column * 4u;
            Field<void*>(effectBanks[1].effects, offset) = nullptr;
            Field<unsigned>(effectBanks[1].started, offset) = 0;
            Field<void*>(effectBanks[2].effects, offset) = nullptr;
            Field<unsigned>(effectBanks[2].started, offset) = 0;
            Field<void*>(effectBanks[3].effects, offset) = nullptr;
            Field<unsigned>(effectBanks[3].started, offset) = 0;
            Field<void*>(effectBanks[4].effects, offset) = nullptr;
            Field<unsigned>(effectBanks[4].started, offset) = 0;
        }
    }

    const unsigned milliseconds = Field<unsigned short>(clock, 4u);
    const unsigned seconds = Field<unsigned>(clock, 0u);
    for (unsigned channel = 0; channel != 2u; ++channel) {
        const unsigned offset = channel * 4u;
        Field<unsigned>(deferredWord, offset) = 0;
        Field<unsigned>(deferredCondition, offset) = 0;
        Field<unsigned>(suppressed, offset) = 0;
        Field<unsigned>(firstSeconds, offset) = seconds;
        Field<unsigned>(firstMilliseconds, offset) = milliseconds;
        Field<unsigned>(secondSeconds, offset) = seconds;
        Field<unsigned>(secondMilliseconds, offset) = milliseconds;
        Field<unsigned>(firstElapsed, offset) = 0;
        Field<unsigned>(secondElapsed, offset) = 0;
        for (unsigned word = 0; word != 10u; ++word) {
            Field<unsigned>(pending, channel * 0x28u + word * 4u) = 0;
        }
    }
}

void ForceFeedbackChannels::StopBankEffect(
    int channel, unsigned bank, int effect) {
    if (effectBanks[bank].IsPlaying(channel, effect) != 0) {
        effectBanks[bank].Stop(channel, effect, DeviceSlot(channel));
    }
}

void ForceFeedbackChannels::StopBankEffectIfPlaying(
    int channel, unsigned bank, int effect) {
    if (Axis(channel) != nullptr) {
        StopBankEffect(channel, bank, effect);
    }
}

void ForceFeedbackChannels::DispatchFirstIfAvailable(int channel) {
    if (Axis(channel) != nullptr) {
        Dispatch(channel, 0u);
    }
}

void ForceFeedbackChannels::Dispatch(int channel, unsigned code) {
    switch (code) {
        case 0u:
            StopBankEffect(channel, 1u, 0);
            return;
        case 1u:
            StopBankEffect(channel, 2u, 0);
            return;
        case 2u:
            StopBankEffect(channel, 1u, 1);
            return;
        case 3u:
            StopBankEffect(channel, 2u, 1);
            return;
        case 4u:
            StopBankEffect(channel, 3u, 0);
            return;
        case 5u:
            StopBankEffect(channel, 3u, 1);
            return;
        case 6u:
            StopBankEffect(channel, 3u, 2);
            return;
        case 8u:
            StopBankEffect(channel, 3u, 3);
            return;
        case 7u: {
            StopBankEffect(channel, 1u, 2);
            const unsigned offset = ChannelOffset(channel);
            if (Field<unsigned>(deferredWord, offset) != 0) {
                const int value = Field<int>(wordValues, offset);
                ApplyPairedCondition(channel, value);
                effectBanks[1].StartedFlag(channel, 1) = 1;
                Field<unsigned>(deferredWord, offset) = 0;
            }
            if (Field<unsigned>(deferredCondition, offset) != 0) {
                const unsigned triple = static_cast<unsigned>(channel) * 12u;
                const int third = Field<int>(conditionValues, triple + 8u);
                const int first = Field<int>(conditionValues, triple);
                const int second = Field<int>(conditionValues, triple + 4u);
                ApplyCondition(channel, first, second, third);
                Field<unsigned>(deferredCondition, offset) = 0;
                effectBanks[1].StartedFlag(channel, 0) = 1;
            }
            return;
        }
        case 9u:
            if (Suppression(channel) == 1u) {
                const unsigned condition = Pending(channel).condition;
                Suppression(channel) = 0;
                ReplayPending(channel, condition);
            }
            return;
        default:
            return;
    }
}

void ForceFeedbackChannels::StopAndServe(int channel) {
    if (Axis(channel) == nullptr) {
        return;
    }
    StopBankEffect(channel, 1u, 2);
    const unsigned offset = ChannelOffset(channel);
    if (Field<unsigned>(deferredWord, offset) != 0) {
        const int value = Field<int>(wordValues, offset);
        ApplyPairedCondition(channel, value);
        effectBanks[1].StartedFlag(channel, 1) = 1;
        Field<unsigned>(deferredWord, offset) = 0;
    }
    if (Field<unsigned>(deferredCondition, offset) != 0) {
        const unsigned triple = static_cast<unsigned>(channel) * 12u;
        const int third = Field<int>(conditionValues, triple + 8u);
        const int second = Field<int>(conditionValues, triple + 4u);
        const int first = Field<int>(conditionValues, triple);
        ApplyCondition(channel, first, second, third);
        effectBanks[1].StartedFlag(channel, 0) = 1;
        Field<unsigned>(deferredCondition, offset) = 0;
    }
}

void ForceFeedbackChannels::Suspend(int channel) {
    if (*static_cast<void* volatile*>(DeviceSlot(channel)) == nullptr) {
        return;
    }
    if (Suppression(channel) != 0) {
        return;
    }
    if (Axis(channel) == nullptr) {
        return;
    }
    Suppression(channel) = 1;

    if (effectBanks[1].IsPlaying(channel, 0) != 0) {
        StopBankEffectIfPlaying(channel, 1u, 0);
        Pending(channel).condition = 1;
    }
    if (effectBanks[2].IsPlaying(channel, 0) != 0) {
        StopBankEffectIfPlaying(channel, 2u, 0);
        Pending(channel).pair = 1;
    }
    if (effectBanks[1].IsPlaying(channel, 1) != 0) {
        StopBankEffectIfPlaying(channel, 1u, 1);
        Pending(channel).word = 1;
    }
    if (effectBanks[3].IsPlaying(channel, 1) != 0) {
        StopBankEffectIfPlaying(channel, 3u, 1);
        Pending(channel).firstLevel = 1;
    }
    if (effectBanks[3].IsPlaying(channel, 2) != 0) {
        StopBankEffectIfPlaying(channel, 3u, 2);
        Pending(channel).secondLevel = 1;
    }
    if (effectBanks[1].IsPlaying(channel, 2) != 0) {
        StopAndServe(channel);
        Pending(channel).damper = 1;
    }
    if (effectBanks[3].IsPlaying(channel, 3) != 0) {
        StopBankEffectIfPlaying(channel, 3u, 3);
        Pending(channel).periodic = 1;
    }
}

void ForceFeedbackChannels::Resume(int channel) {
    if (Axis(channel) == nullptr) {
        return;
    }
    if (Suppression(channel) != 1u) {
        return;
    }
    const unsigned condition = Pending(channel).condition;
    Suppression(channel) = 0;
    ReplayPending(channel, condition);
}

void ForceFeedbackChannels::ReplayPending(int channel, unsigned firstCondition) {
    const unsigned offset = ChannelOffset(channel);
    const unsigned triple = static_cast<unsigned>(channel) * 12u;
    volatile PendingForceEffects& requests = Pending(channel);
    if (firstCondition == 1u) {
        const int third = Field<int>(conditionValues, triple + 8u);
        const int second = Field<int>(conditionValues, triple + 4u);
        const int first = Field<int>(conditionValues, triple);
        ApplyCondition(channel, first, second, third);
    }
    if (requests.pair == 1u) {
        const unsigned pair = static_cast<unsigned>(channel) * 8u;
        const int second = Field<int>(pairValues, pair + 4u);
        const int first = Field<int>(pairValues, pair);
        ApplyHeadingMagnitude(channel, first, second);
    }
    if (requests.word == 1u) {
        const int value = Field<int>(wordValues, offset);
        ApplyPairedCondition(channel, value);
    }
    if (requests.firstLevel == 1u) {
        const int value = Field<int>(firstLevelValues, offset);
        ApplyFirstLevel(channel, value);
    }
    if (requests.secondLevel == 1u) {
        const int value = Field<int>(secondLevelValues, offset);
        ApplySecondLevel(channel, value);
    }
    if (requests.damper == 1u) {
        const int value = Field<int>(damperValues, offset);
        ApplyDamper(channel, value);
    }
    if (requests.periodic == 1u) {
        const int third = Field<int>(periodicValues, triple + 8u);
        const int second = Field<int>(periodicValues, triple + 4u);
        const int first = Field<int>(periodicValues, triple);
        PlayPeriodic(channel, first, second, third);
    }
    const unsigned record = static_cast<unsigned>(channel) * 0x28u;
    for (unsigned word = 0; word != 10u; ++word) {
        Field<unsigned>(pending, record + word * 4u) = 0;
    }
}


void ForceFeedbackChannels::StopAllForces() {
    if (CurrentSteeringDevice() == nullptr) {
        return;
    }
    for (int channel = 0; channel != 2; ++channel) {
        if (!static_cast<SteeringDevice*>(CurrentSteeringDevice())->
                HasDevice(static_cast<unsigned>(channel))) {
            continue;
        }
        static_cast<ForceFeedbackChannels*>(CurrentSteeringDevice())->
            StopBankEffectIfPlaying(channel, 2u, 0);
        static_cast<ForceFeedbackChannels*>(CurrentSteeringDevice())->
            StopBankEffectIfPlaying(channel, 3u, 3);
        static_cast<SteeringDeviceState*>(CurrentSteeringDevice())->
            ResetForceFeedback(channel);
        static_cast<ForceFeedbackChannels*>(CurrentSteeringDevice())->
            Resume(channel);
        static_cast<ForceFeedbackChannels*>(CurrentSteeringDevice())->
            StopAndServe(channel);
        static_cast<ForceFeedbackChannels*>(CurrentSteeringDevice())->
            ApplyCondition(channel, 0, 200, 200);
    }
}

}  // namespace nfs::input
