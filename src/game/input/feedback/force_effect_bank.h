#pragma once

#include "game/input/feedback/force_effect_parameters.h"

#include <cstddef>

namespace nfs::input {

// Each channel has eight started flags and eight owned effect interfaces.
struct __attribute__((may_alias)) ForceEffectBank {
    unsigned started[2][8];
    void* effects[2][8];

    long Start(int channel, int effect, void** device);
    long Stop(int channel, int effect, void** device);
    long Unload(int channel, int effect, void** device);
    int IsPlaying(int channel, int effect) const;
    void Release();

    int CreateCondition(int channel, int effect, void* const* device,
                        ConditionEffectParameters parameters,
                        const void* identity);
    int SetCondition(int channel, int effect,
                     ConditionEffectParameters parameters);
    int CreatePeriodic(int channel, int effect, void* const* device,
                       PeriodicEffectParameters parameters,
                       const void* identity);
    int SetPeriodic(int channel, int effect,
                    PeriodicEffectParameters parameters);

    int CreateConstant(int channel, int effect, void* const* device,
                       ConstantEffectParameters parameters,
                       const void* identity);
    int SetConstant(int channel, int effect,
                    ConstantEffectParameters parameters);

    int CreateRamp(int channel, int effect, void* const* device,
                   RampEffectParameters parameters, const void* identity);
    int SetRamp(int channel, int effect, RampEffectParameters parameters);

    static long SetDeviceGain(unsigned* holder, unsigned percent);
    static unsigned DeviceGainPercent(unsigned* holder);
    static void RestoreDeviceGain(unsigned* holder);

    volatile unsigned& StartedFlag(int channel, int effect);

private:
    void* volatile& Effect(int channel, int effect);
    void* const volatile& Effect(int channel, int effect) const;
};

static_assert(sizeof(ForceEffectBank) == 0x80);
static_assert(offsetof(ForceEffectBank, effects) == 0x40);

}  // namespace nfs::input
