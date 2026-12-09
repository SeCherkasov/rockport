#include "game/input/devices/device_binding.h"
#include "game/input/devices/device_enumeration_callbacks.h"
#include "game/input/devices/device_state.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

int CreateDirectInput_6d80c0() {
    return DeviceEnumeration::OpenDriver();
}

unsigned NFS_THISCALL OpenEnumeratedDevice_6d8100(void* unused_this,
                                                void* instance) {
    (void)unused_this;
    return DeviceEnumeration::OpenEnumeratedDevice(
        static_cast<const DeviceInstance*>(instance));
}

unsigned NFS_STDCALL OnEnumeratedDevice(void* instance, void* ref) {
    (void)ref;
    return DeviceEnumeration::OnDevice(
        static_cast<const DeviceInstance*>(instance));
}

int NFS_THISCALL ConfigureDevices_6d81f0(void* unused_this, void* window) {
    (void)unused_this;
    return DeviceEnumeration::Configure(window);
}

unsigned NFS_STDCALL SetAxisRange_6d8270(const void* object, void* device) {
    return DeviceEnumeration::SetAxisRange(
        static_cast<const DeviceObjectView*>(object), device);
}

unsigned NFS_STDCALL OnEnumeratedAxis(const void* object, void* device) {
    return DeviceEnumeration::OnAxis(
        static_cast<const DeviceObjectView*>(object), device);
}

int NFS_THISCALL BindForceFeedback_6dc590(void* self) {
    return static_cast<DevicePollingState*>(self)->BindForceFeedback();
}

int NFS_STDCALL OnForceAxis(const void* object, unsigned* count) {
    return DeviceEnumeration::CountForceAxis(
        static_cast<const DeviceObjectView*>(object), count);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x006d80c0, nfs::input::CreateDirectInput_6d80c0);
NFS_DIAGNOSTIC_CODE(0x006d80c0, nfs::input::CreateDirectInput_6d80c0);
NFS_BIND_CODE(0x006d8100, nfs::input::OpenEnumeratedDevice_6d8100);
NFS_DIAGNOSTIC_CODE(0x006d8100, nfs::input::OpenEnumeratedDevice_6d8100);
NFS_BIND_CODE(0x006d81d0, nfs::input::OnEnumeratedDevice);
NFS_DIAGNOSTIC_CODE(0x006d81d0, nfs::input::OnEnumeratedDevice);
NFS_BIND_CODE(0x006d81f0, nfs::input::ConfigureDevices_6d81f0);
NFS_DIAGNOSTIC_CODE(0x006d81f0, nfs::input::ConfigureDevices_6d81f0);
NFS_BIND_CODE(0x006d8270, nfs::input::SetAxisRange_6d8270);
NFS_DIAGNOSTIC_CODE(0x006d8270, nfs::input::SetAxisRange_6d8270);
NFS_BIND_CODE(0x006d82f0, nfs::input::OnEnumeratedAxis);
NFS_DIAGNOSTIC_CODE(0x006d82f0, nfs::input::OnEnumeratedAxis);
NFS_BIND_CODE(0x006dc590, nfs::input::BindForceFeedback_6dc590);
NFS_DIAGNOSTIC_CODE(0x006dc590, nfs::input::BindForceFeedback_6dc590);
NFS_BIND_CODE(0x006c9e30, nfs::input::OnForceAxis);
NFS_DIAGNOSTIC_CODE(0x006c9e30, nfs::input::OnForceAxis);
