#include "game/runtime/locale/wall_clock.h"
#include "game/input/feedback/force_feedback_channels.h"

#include "core/original.h"
#include "game/ai/original_data/objects.h"

#include <bit>

namespace nfs::input {
namespace {

template <class T>
volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}

using SystemTime = runtime::WallClockRecord;

ConstantEffectParameters ConstantParameters(unsigned axisCount, int magnitude) {
    return {
        .settings = {
            .flags = 0x12u, .duration = 0xffffffffu,
            .samplePeriod = 0u, .gain = 0x2710u,
            .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
            .axisCount = axisCount, .axes = {0u, 4u}, .directions = {1, 0},
        },
        .magnitude = magnitude,
        .startDelay = 0u,
        .envelope = {0u, 0u, 0u, 0u},
    };
}

ConstantEffectParameters AccumulatedConstantParameters(
    unsigned axisCount, int magnitude) {
    ConstantEffectParameters parameters =
        ConstantParameters(axisCount, magnitude);
    parameters.settings.duration = 0x249f0u;
    return parameters;
}

PeriodicEffectParameters SquareParameters(unsigned axisCount, int magnitude) {
    return {
        .settings = {
            .flags = 0x12u, .duration = 0x249f0u,
            .samplePeriod = 0u, .gain = 0x2710u,
            .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
            .axisCount = axisCount, .axes = {0u, 4u}, .directions = {1, 0},
        },
        .periodic = {
            .magnitude = static_cast<unsigned>(magnitude), .offset = 0,
            .phase = 0u, .period = 0x124f8u,
        },
        .startDelay = 0u,
        .envelope = {0u, 0u, 0u, 0x4e1fu},
    };
}

}  // namespace

void ForceFeedbackChannels::ApplyConstant(int channel, int value) {
    const unsigned offset = static_cast<unsigned>(channel) * 4u;
    void** const holder = DeviceSlot(channel);
    if (*static_cast<void* volatile*>(holder) == nullptr) {
        return;
    }
    if (Field<unsigned>(unk_4468, offset) != 0u) {
        return;
    }
    if (Suppression(channel) != 0u) {
        return;
    }
    if (AxisWord(channel) == 0) {
        return;
    }

    ForceEffectBank* const bank = &effectBanks[2];
    volatile int& remembered = Field<int>(
        pairValues, static_cast<unsigned>(channel) * 8u);
    if (bank->IsPlaying(channel, 0) != 0) {
        if (remembered == value) {
            return;
        }
        if (bank->SetConstant(
                channel, 0,
                ConstantParameters(static_cast<unsigned>(AxisWord(channel)),
                                   value)) >= 0) {
            remembered = value;
        }
        if (Field<unsigned>(unk_4460, offset) == 0u) {
            return;
        }
        // Both native calls target Start, including the first one.
        bank->Start(channel, 0, holder);
        bank->Start(channel, 0, holder);
        return;
    }

    int result;
    if (Field<void*>(bank->effects,
                     static_cast<unsigned>(channel) * 0x20u) == nullptr) {
        result = bank->CreateConstant(
            channel, 0, holder,
            ConstantParameters(static_cast<unsigned>(AxisWord(channel)), value),
            reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0xc6)));
    } else if (remembered == value) {
        bank->Start(channel, 0, holder);
        return;
    } else {
        result = bank->SetConstant(
            channel, 0,
            ConstantParameters(static_cast<unsigned>(AxisWord(channel)), value));
    }
    if (result >= 0) {
        remembered = value;
    }
    bank->Start(channel, 0, holder);
}

void ForceFeedbackChannels::AccumulateSquare(int channel, int amount) {
    SystemTime now;
    ::nfs::runtime::WallClock::Read(&now);

    const unsigned offset = static_cast<unsigned>(channel) * 4u;
    const unsigned milliseconds = now.milliseconds;
    const int elapsedSeconds = std::bit_cast<int>(
        now.seconds - Field<unsigned>(firstSeconds, offset));
    int total = amount;
    if (elapsedSeconds == 0) {
        const int elapsed = std::bit_cast<int>(
            milliseconds - Field<unsigned>(firstMilliseconds, offset));
        if (elapsed <= 0x96) {
            total = std::bit_cast<int>(
                static_cast<unsigned>(amount) +
                Field<unsigned>(squareAccumulated, offset));
        }
    } else if (elapsedSeconds == 1) {
        const int elapsed = std::bit_cast<int>(
            milliseconds - Field<unsigned>(firstMilliseconds, offset) + 1000u);
        if (elapsed <= 0x96) {
            total = std::bit_cast<int>(
                static_cast<unsigned>(amount) +
                Field<unsigned>(squareAccumulated, offset));
        }
    }

    void** const holder = DeviceSlot(channel);
    Field<unsigned>(firstMilliseconds, offset) = milliseconds;
    const bool hasDevice = *static_cast<void* volatile*>(holder) != nullptr;
    Field<unsigned>(firstSeconds, offset) = now.seconds;
    Field<int>(squareAccumulated, offset) = total;
    if (!hasDevice) {
        return;
    }
    if (AxisWord(channel) == 0) {
        return;
    }

    ForceEffectBank* const bank = &effectBanks[3];
    volatile int& applied = Field<int>(squareApplied, offset);
    if (bank->IsPlaying(channel, 0) != 0) {
        if (applied != total) {
            if (bank->SetPeriodic(
                    channel, 0,
                    SquareParameters(static_cast<unsigned>(AxisWord(channel)),
                                     total)) >= 0) {
                applied = total;
            }
        }
        bank->Start(channel, 0, holder);
        return;
    }

    if (Field<void*>(bank->effects,
                     static_cast<unsigned>(channel) * 0x20u) == nullptr) {
        if (bank->CreatePeriodic(
                channel, 0, holder,
                SquareParameters(static_cast<unsigned>(AxisWord(channel)), total),
                reinterpret_cast<const void*>(
                    NFS_AT(rdata_008C03C6, 0xa6))) >= 0) {
            applied = total;
        }
        bank->Start(channel, 0, holder);
        return;
    }

    if (applied != total) {
        if (bank->SetPeriodic(
                channel, 0,
                SquareParameters(static_cast<unsigned>(AxisWord(channel)),
                                 total)) >= 0) {
            applied = total;
        }
        if (Field<unsigned>(unk_4460, offset) != 0u) {
            bank->Stop(channel, 0, holder);
        }
    }
    bank->Start(channel, 0, holder);
}

void ForceFeedbackChannels::AccumulateConstant(int channel, int amount) {
    SystemTime now;
    ::nfs::runtime::WallClock::Read(&now);

    const unsigned offset = static_cast<unsigned>(channel) * 4u;
    const unsigned milliseconds = now.milliseconds;
    const int elapsedSeconds = std::bit_cast<int>(
        now.seconds - Field<unsigned>(secondSeconds, offset));
    int total = amount;
    if (elapsedSeconds == 0) {
        const int elapsed = std::bit_cast<int>(
            milliseconds - Field<unsigned>(secondMilliseconds, offset));
        if (elapsed <= 0x96) {
            total = std::bit_cast<int>(
                static_cast<unsigned>(amount) +
                Field<unsigned>(constantAccumulated, offset));
        }
    } else if (elapsedSeconds == 1) {
        const int elapsed = std::bit_cast<int>(
            milliseconds - Field<unsigned>(secondMilliseconds, offset) + 1000u);
        if (elapsed <= 0x96) {
            total = std::bit_cast<int>(
                static_cast<unsigned>(amount) +
                Field<unsigned>(constantAccumulated, offset));
        }
    }

    void** const holder = DeviceSlot(channel);
    Field<unsigned>(secondMilliseconds, offset) = milliseconds;
    const bool hasDevice = *static_cast<void* volatile*>(holder) != nullptr;
    Field<unsigned>(secondSeconds, offset) = now.seconds;
    Field<int>(constantAccumulated, offset) = total;
    if (!hasDevice) {
        return;
    }
    if (AxisWord(channel) == 0) {
        return;
    }

    ForceEffectBank* const bank = &effectBanks[2];
    volatile int& applied = Field<int>(
        constantHistory,
        static_cast<unsigned>(channel) * sizeof(ConstantForceHistory));
    if (bank->IsPlaying(channel, 1) != 0) {
        if (applied != total) {
            if (bank->SetConstant(
                    channel, 1,
                    AccumulatedConstantParameters(
                        static_cast<unsigned>(AxisWord(channel)), total)) >= 0) {
                applied = total;
            }
        }
        bank->Start(channel, 1, holder);
        return;
    }

    if (Field<void*>(bank->effects,
                     static_cast<unsigned>(channel) * 0x20u + 4u) == nullptr) {
        if (bank->CreateConstant(
                channel, 1, holder,
                AccumulatedConstantParameters(
                    static_cast<unsigned>(AxisWord(channel)), total),
                reinterpret_cast<const void*>(
                    NFS_AT(rdata_008C03C6, 0xc6))) >= 0) {
            applied = total;
        }
        bank->Start(channel, 1, holder);
        return;
    }

    if (applied != total) {
        if (bank->SetConstant(
                channel, 1,
                AccumulatedConstantParameters(
                    static_cast<unsigned>(AxisWord(channel)), total)) >= 0) {
            applied = total;
        }
        if (Field<unsigned>(unk_4460, offset) != 0u) {
            bank->Stop(channel, 1, holder);
        }
    }
    bank->Start(channel, 1, holder);
}

}  // namespace nfs::input
