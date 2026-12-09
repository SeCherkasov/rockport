#pragma once
#include "game/message/queues/actionqueue.h"
#include "game/message/queues/input_mapping.h"
#include "game/input/replay/numeric_transport.h"

namespace nfs::message {
// The device owns its live channel cells, identifier and enumeration. In
// particular Count is sampled for each binding, as in the virtual accessor.
struct InputDeviceValues {
    virtual ~InputDeviceValues() = default;
    virtual int Count() = 0;
    virtual const volatile float* Value(int index) = 0;
    virtual unsigned Identifier() = 0;
};
struct InputQueueDevices {
    virtual ~InputQueueDevices() = default;
    virtual InputDeviceValues* Device(int port) = 0;
};
struct InputQueueEnvironment {
    InputQueueDevices& devices;
    replay::NumericStream& replay;
    const volatile unsigned& ticks;
    volatile unsigned& lastActivity;
    const volatile float& gapThreshold;
};
} // namespace nfs::message
