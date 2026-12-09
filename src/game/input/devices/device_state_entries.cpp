#include "game/input/devices/steering_device.h"

#include "core/hook.h"
#include "core/original.h"

#include <bit>

namespace nfs::input {

void NFS_THISCALL ReleaseDevices_6c9f80(void* self) {
    static_cast<DevicePollingState*>(self)->ReleaseDevices();
}

void NFS_THISCALL DispatchCodeTwo_6ca2a0(void* self, int index) {
    static_cast<SteeringDeviceState*>(self)->ResetForceFeedback(index);
}

int NFS_THISCALL ReadChannel_6d8310(void* self, int channel) {
    return static_cast<DevicePollingState*>(self)->PollChannel(channel);
}

void NFS_THISCALL BuildResponseCurve_6d8440(void* self, int channel,
                                         int weight) {
    static_cast<DevicePollingState*>(self)->BuildResponseCurve(channel, weight);
}

void NFS_THISCALL PollChannels_6d84d0(void* self) {
    static_cast<SteeringDeviceState*>(self)->Poll();
}

unsigned NFS_THISCALL PostToEffect_6d85e0(void* self, int index,
                                       unsigned value) {
    return static_cast<SteeringDeviceState*>(self)->SetGain(index, value);
}

unsigned NFS_THISCALL QueryEffect_6d8610(void* self, int index) {
    return static_cast<SteeringDeviceState*>(self)->GainPercent(index);
}

void NFS_THISCALL PublishApplied_6d8640(void* self, unsigned first,
                                      unsigned second) {
    static_cast<SteeringDeviceState*>(self)->SetResponseCurve(
        std::bit_cast<int>(first), std::bit_cast<int>(second));
}

void NFS_THISCALL ShutdownEffects_6d90e0(void* self) {
    static_cast<SteeringDeviceState*>(self)->ShutdownEffects();
}

}  // namespace nfs::input

namespace nfs::sweep12 {

void NFS_THISCALL ResetLargeRecord_c9d70(void* self) {
    static_cast<input::DevicePollingState*>(self)->Reset();
}

}  // namespace nfs::sweep12

namespace nfs::world {

unsigned NFS_THISCALL Reacquire_6e0ec0(void* self) {
    return std::bit_cast<unsigned>(
        static_cast<input::DevicePollingState*>(self)->Rebind());
}

void* NFS_THISCALL Construct_6e2640(void* self) {
    static_cast<input::DevicePollingState*>(self)->Initialize();
    return self;
}

}  // namespace nfs::world

namespace nfs::input {

void* NFS_THISCALL Construct_6e2690(void* self, void* window) {
    static_cast<SteeringDevice*>(self)->Initialize(window);
    return self;
}

void Create_628d30() {
    SteeringDevice::EnsureCreated();
}

int NFS_THISCALL RangeChannel_6dc730(void* self, int channel) {
    return static_cast<DevicePollingState*>(self)->ConfigureAxisRanges(channel);
}

void NFS_THISCALL OpenChannels_6dc790(void* self, void* window) {
    static_cast<SteeringDevice*>(self)->OpenChannels(window);
}

}  // namespace nfs::input

namespace nfs::ai {

void NFS_THISCALL Destruct_6e0f00(void* self) {
    static_cast<input::SteeringDevice*>(self)->Destroy();
}

}  // namespace nfs::ai

namespace nfs::init {

unsigned NFS_THISCALL SlotTaken_6ca110(void* self, unsigned index) {
    return static_cast<input::SteeringDevice*>(self)->HasDevice(index) ? 1u : 0u;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006c9f80, nfs::input::ReleaseDevices_6c9f80);
NFS_DIAGNOSTIC_CODE(0x006c9f80, nfs::input::ReleaseDevices_6c9f80);
NFS_BIND_CODE(0x006d80b0, nfs::input::ReleaseDevices_6c9f80);
NFS_DIAGNOSTIC_CODE(0x006d80b0, nfs::input::ReleaseDevices_6c9f80);
NFS_BIND_CODE(0x006ca2a0, nfs::input::DispatchCodeTwo_6ca2a0);
NFS_DIAGNOSTIC_CODE(0x006ca2a0, nfs::input::DispatchCodeTwo_6ca2a0);
NFS_BIND_CODE(0x006d8310, nfs::input::ReadChannel_6d8310);
NFS_DIAGNOSTIC_CODE(0x006d8310, nfs::input::ReadChannel_6d8310);
NFS_BIND_CODE(0x006d8440, nfs::input::BuildResponseCurve_6d8440);
NFS_DIAGNOSTIC_CODE(0x006d8440, nfs::input::BuildResponseCurve_6d8440);
NFS_BIND_CODE(0x006d84d0, nfs::input::PollChannels_6d84d0);
NFS_DIAGNOSTIC_CODE(0x006d84d0, nfs::input::PollChannels_6d84d0);
NFS_BIND_CODE(0x006d85e0, nfs::input::PostToEffect_6d85e0);
NFS_DIAGNOSTIC_CODE(0x006d85e0, nfs::input::PostToEffect_6d85e0);
NFS_BIND_CODE(0x006d8610, nfs::input::QueryEffect_6d8610);
NFS_DIAGNOSTIC_CODE(0x006d8610, nfs::input::QueryEffect_6d8610);
NFS_BIND_CODE(0x006d8640, nfs::input::PublishApplied_6d8640);
NFS_DIAGNOSTIC_CODE(0x006d8640, nfs::input::PublishApplied_6d8640);
NFS_BIND_CODE(0x006d90e0, nfs::input::ShutdownEffects_6d90e0);
NFS_DIAGNOSTIC_CODE(0x006d90e0, nfs::input::ShutdownEffects_6d90e0);
NFS_BIND_CODE(0x006c9d70, nfs::sweep12::ResetLargeRecord_c9d70);
NFS_DIAGNOSTIC_CODE(0x006c9d70, nfs::sweep12::ResetLargeRecord_c9d70);
NFS_BIND_CODE(0x006e0ec0, nfs::world::Reacquire_6e0ec0);
NFS_DIAGNOSTIC_CODE(0x006e0ec0, nfs::world::Reacquire_6e0ec0);
NFS_BIND_CODE(0x006e2640, nfs::world::Construct_6e2640);
NFS_DIAGNOSTIC_CODE(0x006e2640, nfs::world::Construct_6e2640);
NFS_BIND_CODE(0x006e2690, nfs::input::Construct_6e2690);
NFS_DIAGNOSTIC_CODE(0x006e2690, nfs::input::Construct_6e2690);
NFS_BIND_CODE(0x006e0f00, nfs::ai::Destruct_6e0f00);
NFS_DIAGNOSTIC_CODE(0x006e0f00, nfs::ai::Destruct_6e0f00);
NFS_BIND_CODE(0x00628d30, nfs::input::Create_628d30);
NFS_DIAGNOSTIC_CODE(0x00628d30, nfs::input::Create_628d30);
NFS_BIND_CODE(0x006ca110, nfs::init::SlotTaken_6ca110);
NFS_DIAGNOSTIC_CODE(0x006ca110, nfs::init::SlotTaken_6ca110);
NFS_BIND_CODE(0x006dc730, nfs::input::RangeChannel_6dc730);
NFS_DIAGNOSTIC_CODE(0x006dc730, nfs::input::RangeChannel_6dc730);
NFS_BIND_CODE(0x006dc790, nfs::input::OpenChannels_6dc790);
NFS_DIAGNOSTIC_CODE(0x006dc790, nfs::input::OpenChannels_6dc790);
