#include "game/input/feedback/vehicle_force_feedback.h"

#include "game/input/devices/steering_device.h"
#include "game/input/devices/device_runtime_slots.h"
#include "game/input/feedback/force_feedback_channels.h"
#include "core/original.h"

namespace nfs::input {
namespace {

using ReadyFn = bool NFS_THISCALL(void*);
using HasKindFn = int NFS_THISCALL(void*, int, int);

void* SteeringOwner() {
    return ActiveSteeringDevice();
}

}  // namespace

int VehicleForceFeedback::DevicePresentUnchecked() const {
    const int index = static_cast<const volatile VehicleForceFeedback*>(this)->channel;
    auto* const owner = static_cast<SteeringDevice*>(SteeringOwner());
    return owner->HasDevice(static_cast<unsigned>(index)) ? 1 : 0;
}

bool VehicleForceFeedback::HasDevice() const {
    auto* const owner = static_cast<SteeringDevice*>(SteeringOwner());
    if (owner == nullptr) {
        return false;
    }
    const int index = static_cast<const volatile VehicleForceFeedback*>(this)->channel;
    return owner->HasDevice(static_cast<unsigned>(index));
}

int VehicleForceFeedback::CanPlayHeading() {
    const unsigned table = static_cast<volatile VehicleForceFeedback*>(this)->vtable;
    ReadyFn* const ready = *reinterpret_cast<ReadyFn* const volatile*>(table + 0xcu);
    if (!ready(this)) {
        return 0;
    }
    const int index = static_cast<volatile VehicleForceFeedback*>(this)->channel;
    void* const owner = SteeringOwner();
    const unsigned gateAddress = reinterpret_cast<unsigned>(owner) +
                                 0x4468u + 4u * static_cast<unsigned>(index);
    if (*reinterpret_cast<const volatile unsigned*>(gateAddress) != 0u) {
        return 0;
    }
    return CodeAt<HasKindFn>(0x006ca130u)(owner, index, 2) == 0 ? 1 : 0;
}

void VehicleForceFeedback::Reset() {
    auto* const fields = static_cast<volatile VehicleForceFeedback*>(this);
    {
        const int index = fields->channel;
        auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
        owner->StopBankEffectIfPlaying(index, 2u, 0);
    }
    {
        const int index = fields->channel;
        auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
        owner->StopBankEffectIfPlaying(index, 3u, 3);
    }
    {
        const int index = fields->channel;
        auto* const owner = static_cast<SteeringDeviceState*>(SteeringOwner());
        owner->ResetForceFeedback(index);
    }
    {
        const int index = fields->channel;
        auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
        owner->Resume(index);
    }
    {
        const int index = fields->channel;
        auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
        owner->StopAndServe(index);
    }
    const int index = fields->channel;
    auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
    owner->ApplyCondition(index, 0, 0x1e54, 0x1e54);
}

}  // namespace nfs::input
