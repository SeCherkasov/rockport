#pragma once

#include "game/input/devices/device_binding.h"
#include "game/input/feedback/force_effect_bank.h"

#include <cstddef>

namespace nfs::input {

struct DeviceStateFrame {
    unsigned char bytes[0x110];
};

// Polling and binding state; the driver implementation remains external.
struct __attribute__((may_alias)) DevicePollingState {
    DeviceStateFrame current[2];
    int responseCurves[2][0x400];
    union {
        unsigned char unk_2220[0x28];
        DeviceCapabilities capabilities;
    };
    void* devices[2];
    union {
        void* axes[2];
        unsigned axisCounts[2];
    };
    DeviceStateFrame previous[2];
    int forceStarted[2];

    void Reset();
    int Rebind();
    int BindForceFeedback();
    void Initialize();
    int ConfigureAxisRanges(int channel);

    int PollChannel(int channel);
    void BuildResponseCurve(int channel, int weight);
    void ReleaseDevices();

private:
    void* volatile& Device(int channel);
    void* const volatile& Axis(int channel) const;
    volatile int& ForceStarted(int channel);

    friend struct SteeringDeviceState;
    friend struct SteeringDevice;
};

// Observed prefix of the steering aggregate, not its allocation size.
// ForceFeedbackChannels is an overlapping view, not a base class.
struct __attribute__((may_alias)) SteeringDeviceState {
    DeviceStateFrame published[2];
    int responseCurves[2][0x400];
    unsigned char unk_2220[8];
    DevicePollingState polling;
    ForceEffectBank effectBanks[5];

    void Poll();
    void ResetForceFeedback(int channel);
    unsigned SetGain(int channel, unsigned percent);
    unsigned GainPercent(int channel);
    void SetResponseCurve(int channel, int weight);
    void ShutdownEffects();

private:
    unsigned* DeviceWordSlot(int channel);
};

static_assert(sizeof(DeviceStateFrame) == 0x110);
static_assert(sizeof(DevicePollingState) == 0x2480);
static_assert(offsetof(DevicePollingState, responseCurves) == 0x220);
static_assert(offsetof(DevicePollingState, capabilities) == 0x2220);
static_assert(offsetof(DevicePollingState, axisCounts) == 0x2250);
static_assert(offsetof(DevicePollingState, devices) == 0x2248);
static_assert(offsetof(DevicePollingState, axes) == 0x2250);
static_assert(offsetof(DevicePollingState, previous) == 0x2258);
static_assert(offsetof(DevicePollingState, forceStarted) == 0x2478);
static_assert(sizeof(SteeringDeviceState) == 0x4928);
static_assert(offsetof(SteeringDeviceState, responseCurves) == 0x220);
static_assert(offsetof(SteeringDeviceState, polling) == 0x2228);
static_assert(offsetof(SteeringDeviceState, effectBanks) == 0x46a8);

}  // namespace nfs::input
