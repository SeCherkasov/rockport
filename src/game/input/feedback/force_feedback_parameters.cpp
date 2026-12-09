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

}  // namespace

int ForceFeedbackChannels::AxisWord(int channel) const {
    return std::bit_cast<int>(Axis(channel));
}

void ForceFeedbackChannels::ApplyHeadingMagnitude(
    int channel, int amount, int heading) {
    const unsigned offset = static_cast<unsigned>(heading % 360) * 4u;
    const unsigned factor = Field<unsigned>(headingScale, offset);
    const int product = std::bit_cast<int>(
        factor * static_cast<unsigned>(amount));
    ApplyConstant(channel, product / 1000);
}

void ForceFeedbackChannels::ApplyCondition(
    int channel, int first, int second, int third) {
    ForceEffectBank* const table = &effectBanks[1];

    if (table->IsPlaying(channel, 2) != 0) {
        return;
    }

    void** const device = DeviceSlot(channel);
    if (*static_cast<void* volatile*>(device) == nullptr) {
        return;
    }
    if (Suppression(channel) != 0) {
        return;
    }
    if (AxisWord(channel) == 0) {
        return;
    }

    const unsigned record = static_cast<unsigned>(channel) * 12u;

    if (table->IsPlaying(channel, 0) != 0) {
        if (MatchesCondition(channel, first, second, third) != 0) {
            return;
        }
        if (table->SetCondition(
            channel, 0, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 1},
                },
                .condition = {
                    .offset = first,
                    .positiveCoefficient = third,
                    .negativeCoefficient = third,
                    .positiveSaturation = static_cast<unsigned>(second),
                    .negativeSaturation = static_cast<unsigned>(second),
                    .deadBand = 0,
                },
                .startDelay = 0u,
            }) < 0) {
            return;
        }
        Field<int>(conditionValues, record) = first;
        Field<int>(conditionValues, record + 8u) = third;
        Field<int>(conditionValues, record + 4u) = second;
        return;
    }

    if (Field<void*>(table->effects, static_cast<unsigned>(channel) * 0x20u) ==
        nullptr) {
        if (table->CreateCondition(
            channel, 0, device, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 1},
                },
                .condition = {
                    .offset = first,
                    .positiveCoefficient = third,
                    .negativeCoefficient = third,
                    .positiveSaturation = static_cast<unsigned>(second),
                    .negativeSaturation = static_cast<unsigned>(second),
                    .deadBand = 0,
                },
                .startDelay = 0u,
            },
            reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0x56))) >= 0) {
            Field<int>(conditionValues, record) = first;
            Field<int>(conditionValues, record + 4u) = second;
            Field<int>(conditionValues, record + 8u) = third;
        }
    } else if (MatchesCondition(channel, first, second, third) == 0) {
        if (table->SetCondition(
            channel, 0, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 1},
                },
                .condition = {
                    .offset = first,
                    .positiveCoefficient = third,
                    .negativeCoefficient = third,
                    .positiveSaturation = static_cast<unsigned>(second),
                    .negativeSaturation = static_cast<unsigned>(second),
                    .deadBand = 0,
                },
                .startDelay = 0u,
            }) >= 0) {
            Field<int>(conditionValues, record) = first;
            Field<int>(conditionValues, record + 4u) = second;
            Field<int>(conditionValues, record + 8u) = third;
        }
    }

    table->Start(channel, 0, device);
}

void ForceFeedbackChannels::ApplyPairedCondition(int channel, int value) {
    ForceEffectBank* const bank = &effectBanks[1];
    const unsigned offset = static_cast<unsigned>(channel) * 4u;

    if (bank->IsPlaying(channel, 2) != 0) {
        return;
    }
    if (Field<void*>(devices, offset) == nullptr) {
        return;
    }
    void** const holder = DeviceSlot(channel);
    if (Suppression(channel) != 0) {
        return;
    }
    if (AxisWord(channel) == 0) {
        return;
    }

    volatile int& remembered = Field<int>(wordValues, offset);

    if (bank->IsPlaying(channel, 1) != 0) {
        if (remembered == value) {
            return;
        }
        const int answer = bank->SetCondition(
            channel, 1, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .condition = {
                    .offset = 0,
                    .positiveCoefficient = value,
                    .negativeCoefficient = value,
                    .positiveSaturation = 0x2710u,
                    .negativeSaturation = 0x2710u,
                    .deadBand = 0,
                },
                .startDelay = 0u,
            });
        if (answer >= 0) {
            remembered = value;
        }
        return;
    }

    int answer;
    if (Field<void*>(bank->effects,
                    static_cast<unsigned>(channel) * 0x20u + 4u) == nullptr) {
        answer = bank->CreateCondition(
            channel, 1, holder, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .condition = {
                    .offset = 0,
                    .positiveCoefficient = value,
                    .negativeCoefficient = value,
                    .positiveSaturation = 0x2710u,
                    .negativeSaturation = 0x2710u,
                    .deadBand = 0,
                },
                .startDelay = 0u,
            },
            reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0x46)));
    } else if (remembered == value) {
        bank->Start(channel, 1, holder);
        return;
    } else {
        answer = bank->SetCondition(
            channel, 1, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .condition = {
                    .offset = 0,
                    .positiveCoefficient = value,
                    .negativeCoefficient = value,
                    .positiveSaturation = 0x2710u,
                    .negativeSaturation = 0x2710u,
                    .deadBand = 0,
                },
                .startDelay = 0u,
            });
    }
    if (answer >= 0) {
        remembered = value;
    }
    bank->Start(channel, 1, holder);
}

void ForceFeedbackChannels::ApplyDamper(int channel, int strength) {
    ForceEffectBank* const table = &effectBanks[1];
    const unsigned slot = static_cast<unsigned>(channel) * 4u;
    const unsigned pad = static_cast<unsigned>(channel) * 0x20u;

    if (table->IsPlaying(channel, 1) != 0) {
        if (AxisWord(channel) != 0) {
            Dispatch(channel, 2u);
        }
        Field<unsigned>(table->started, pad + 4u) = 0;
        Field<unsigned>(deferredWord, slot) = 1;
    }

    if (table->IsPlaying(channel, 0) != 0) {
        if (AxisWord(channel) != 0) {
            Dispatch(channel, 0u);
        }
        Field<unsigned>(table->started, pad) = 0;
        Field<unsigned>(deferredCondition, slot) = 1;
    }

    void** const device = DeviceSlot(channel);
    if (*static_cast<void* volatile*>(device) == nullptr) {
        return;
    }
    if (Suppression(channel) != 0) {
        return;
    }
    if (AxisWord(channel) == 0) {
        return;
    }

    const int negated =
        std::bit_cast<int>(0u - static_cast<unsigned>(strength));
    volatile int& applied = Field<int>(damperValues, slot);

    if (table->IsPlaying(channel, 2) != 0) {
        if (applied == strength) {
            return;
        }
        if (table->SetCondition(
            channel, 2, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .condition = {
                    .offset = 0,
                    .positiveCoefficient = negated,
                    .negativeCoefficient = negated,
                    .positiveSaturation = 0x2710u,
                    .negativeSaturation = 0x2710u,
                    .deadBand = 0,
                },
                .startDelay = 0u,
            }) >= 0) {
            applied = strength;
        }
        return;
    }

    if (Field<void*>(table->effects, pad + 8u) == nullptr) {
        if (table->CreateCondition(
            channel, 2, device, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .condition = {
                    .offset = 0,
                    .positiveCoefficient = negated,
                    .negativeCoefficient = negated,
                    .positiveSaturation = 0x2710u,
                    .negativeSaturation = 0x2710u,
                    .deadBand = 0,
                },
                .startDelay = 0u,
            },
            reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0x46))) >= 0) {
            applied = strength;
        }
        table->Start(channel, 2, device);
        return;
    }

    if (applied != strength) {
        if (table->SetCondition(
            channel, 2, ConditionEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .condition = {
                    .offset = 0,
                    .positiveCoefficient = negated,
                    .negativeCoefficient = negated,
                    .positiveSaturation = 0x2710u,
                    .negativeSaturation = 0x2710u,
                    .deadBand = 0,
                },
                .startDelay = 0u,
            }) >= 0) {
            applied = strength;
        }
    }

    table->Start(channel, 2, device);
}

void ForceFeedbackChannels::PlayPeriodic(
    int channel, int kind, int magnitude, int duration) {
    if (duration > 0x96) {
        duration = 0x96;
    }

    const unsigned slot = static_cast<unsigned>(channel) * 4u;
    void** const device = DeviceSlot(channel);
    if (*static_cast<void* volatile*>(device) == nullptr) {
        return;
    }
    if (Field<unsigned>(unk_4460, slot) != 0) {
        return;
    }
    if (Suppression(channel) != 0) {
        return;
    }
    if (AxisWord(channel) == 0) {
        return;
    }

    const void* guid = nullptr;
    switch (kind) {
        case 0:
            guid = reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0x96));
            break;
        case 1:
            guid = reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0xa6));
            break;
        case 2:
            guid = reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0x86));
            break;
        case 3:
            guid = reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0x76));
            break;
        case 4:
            guid = reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0x66));
            break;
        default:
            break;
    }

    ForceEffectBank* const table = &effectBanks[3];
    const unsigned record = static_cast<unsigned>(channel) * 12u;
    const int period = std::bit_cast<int>(
        static_cast<unsigned>(duration) * 1000u);

    if (table->IsPlaying(channel, 3) != 0) {
        if (MatchesPeriodic(channel, kind, magnitude, duration) != 0) {
            return;
        }
        int answer;
        if (kind != Field<int>(periodicValues, record)) {
            table->Unload(channel, 3, device);
            answer = table->CreatePeriodic(
                channel, 3, device, PeriodicEffectParameters{
                    .settings = {
                        .flags = 0x12u, .duration = 0xffffffffu,
                        .samplePeriod = 0u, .gain = 0x2710u,
                        .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                        .axisCount = static_cast<unsigned>(AxisWord(channel)),
                        .axes = {0u, 4u},
                        .directions = {1, 0},
                    },
                    .periodic = {static_cast<unsigned>(magnitude), 0, 0u, static_cast<unsigned>(period)},
                    .startDelay = 0u,
                    .envelope = {0u, 0u, 0u, 0u},
                },
                guid);
            table->Start(channel, 3, device);
        } else {
            answer = table->SetPeriodic(
                channel, 3, PeriodicEffectParameters{
                    .settings = {
                        .flags = 0x12u, .duration = 0xffffffffu,
                        .samplePeriod = 0u, .gain = 0x2710u,
                        .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                        .axisCount = static_cast<unsigned>(AxisWord(channel)),
                        .axes = {0u, 4u},
                        .directions = {1, 0},
                    },
                    .periodic = {static_cast<unsigned>(magnitude), 0, 0u, static_cast<unsigned>(period)},
                    .startDelay = 0u,
                    .envelope = {0u, 0u, 0u, 0u},
                });
        }
        if (answer < 0) {
            return;
        }
        Field<int>(periodicValues, record) = kind;
        Field<int>(periodicValues, record + 4u) = magnitude;
        Field<int>(periodicValues, record + 8u) = duration;
        return;
    }

    if (Field<void*>(table->effects,
                    static_cast<unsigned>(channel) * 0x20u + 12u) == nullptr) {
        if (table->CreatePeriodic(
            channel, 3, device, PeriodicEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .periodic = {static_cast<unsigned>(magnitude), 0, 0u, static_cast<unsigned>(period)},
                .startDelay = 0u,
                .envelope = {0u, 0u, 0u, 0u},
            },
            guid) >= 0) {
            Field<int>(periodicValues, record) = kind;
            Field<int>(periodicValues, record + 4u) = magnitude;
            Field<int>(periodicValues, record + 8u) = duration;
        }
        table->Start(channel, 3, device);
        return;
    }

    if (MatchesPeriodic(channel, kind, magnitude, duration) == 0) {
        int answer;
        if (kind != Field<int>(periodicValues, record)) {
            table->Unload(channel, 3, device);
            answer = table->CreatePeriodic(
                channel, 3, device, PeriodicEffectParameters{
                    .settings = {
                        .flags = 0x12u, .duration = 0xffffffffu,
                        .samplePeriod = 0u, .gain = 0x2710u,
                        .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                        .axisCount = static_cast<unsigned>(AxisWord(channel)),
                        .axes = {0u, 4u},
                        .directions = {1, 0},
                    },
                    .periodic = {static_cast<unsigned>(magnitude), 0, 0u, static_cast<unsigned>(period)},
                    .startDelay = 0u,
                    .envelope = {0u, 0u, 0u, 0u},
                },
                guid);
        } else {
            answer = table->SetPeriodic(
                channel, 3, PeriodicEffectParameters{
                    .settings = {
                        .flags = 0x12u, .duration = 0xffffffffu,
                        .samplePeriod = 0u, .gain = 0x2710u,
                        .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                        .axisCount = static_cast<unsigned>(AxisWord(channel)),
                        .axes = {0u, 4u},
                        .directions = {1, 0},
                    },
                    .periodic = {static_cast<unsigned>(magnitude), 0, 0u, static_cast<unsigned>(period)},
                    .startDelay = 0u,
                    .envelope = {0u, 0u, 0u, 0u},
                });
        }
        if (answer >= 0) {
            Field<int>(periodicValues, record) = kind;
            Field<int>(periodicValues, record + 4u) = magnitude;
            Field<int>(periodicValues, record + 8u) = duration;
        }
    }
    table->Start(channel, 3, device);
}

void ForceFeedbackChannels::ApplyFirstLevel(int channel, int value) {
    ApplyLevel(channel, 1, value,
        reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0x96)),
        0xfde7, 0xfde8);
}

void ForceFeedbackChannels::ApplySecondLevel(int channel, int value) {
    ApplyLevel(channel, 2, value,
        reinterpret_cast<const void*>(NFS_AT(rdata_008C03C6, 0xa6)),
        0x186a0, 0x186a0);
}

void ForceFeedbackChannels::ApplyLevel(
    int channel, int effect, int value, const void* identity,
    int playingRate, int idleRate) {
    const unsigned offset = static_cast<unsigned>(channel) * 4u;
    void** const device = DeviceSlot(channel);
    if (*static_cast<void* volatile*>(device) == nullptr) {
        return;
    }
    if (Field<unsigned>(unk_4460, offset) != 0) {
        return;
    }
    if (Suppression(channel) != 0) {
        return;
    }
    if (AxisWord(channel) == 0) {
        return;
    }

    ForceEffectBank* const bank = &effectBanks[3];
    int* const values = effect == 1 ? firstLevelValues : secondLevelValues;
    volatile int& remembered = Field<int>(values, offset);
    if (bank->IsPlaying(channel, effect) != 0) {
        if (remembered == value) {
            return;
        }
        const int answer = bank->SetPeriodic(
            channel, effect, PeriodicEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .periodic = {static_cast<unsigned>(value), 0, 0u, static_cast<unsigned>(playingRate)},
                .startDelay = 0u,
                .envelope = {0u, 0u, 0u, 0u},
            });
        if (answer >= 0) {
            remembered = value;
        }
        return;
    }

    int answer;
    const unsigned effectOffset = static_cast<unsigned>(channel) * 0x20u +
        static_cast<unsigned>(effect) * 4u;
    if (Field<void*>(bank->effects, effectOffset) == nullptr) {
        answer = bank->CreatePeriodic(
            channel, effect, device, PeriodicEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .periodic = {static_cast<unsigned>(value), 0, 0u, static_cast<unsigned>(idleRate)},
                .startDelay = 0u,
                .envelope = {0u, 0u, 0u, 0u},
            },
            identity);
    } else if (remembered == value) {
        bank->Start(channel, effect, device);
        return;
    } else {
        answer = bank->SetPeriodic(
            channel, effect, PeriodicEffectParameters{
                .settings = {
                    .flags = 0x12u, .duration = 0xffffffffu,
                    .samplePeriod = 0u, .gain = 0x2710u,
                    .triggerButton = 0xffffffffu, .triggerRepeat = 0u,
                    .axisCount = static_cast<unsigned>(AxisWord(channel)),
                    .axes = {0u, 4u},
                    .directions = {1, 0},
                },
                .periodic = {static_cast<unsigned>(value), 0, 0u, static_cast<unsigned>(idleRate)},
                .startDelay = 0u,
                .envelope = {0u, 0u, 0u, 0u},
            });
    }
    if (answer >= 0) {
        remembered = value;
    }
    bank->Start(channel, effect, device);
}

}  // namespace nfs::input
