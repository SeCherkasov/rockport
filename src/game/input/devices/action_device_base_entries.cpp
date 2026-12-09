#include "game/input/devices/action_device_base.h"

#include "game/input/devices/action_device.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::init {

void* NFS_THISCALL Construct_633df0(void* self, unsigned channel) {
    static_cast<::nfs::input::ActionDeviceBase*>(self)->Initialize(channel);
    return self;
}

void* NFS_THISCALL Record_61ffe0(void* self, int index) {
    return static_cast<::nfs::input::ActionDeviceBase*>(self)->FindRow(index);
}

bool NFS_THISCALL Differs_627110(void* self) {
    return static_cast<::nfs::input::ActionDeviceBase*>(self)->HasChangedValues();
}

bool NFS_THISCALL AnyNonZero_627160(void* self) {
    return static_cast<::nfs::input::ActionDeviceBase*>(self)->HasNonzeroValues();
}

unsigned* NFS_THISCALL CopyWords_6271a0(void* self) {
    return static_cast<::nfs::input::ActionDeviceBase*>(self)->AllocateValuesCopy();
}

void NFS_THISCALL CopyWords_6271e0(void* self, const unsigned* source) {
    static_cast<::nfs::input::ActionDeviceBase*>(self)->CopyValuesFrom(source);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00633df0, nfs::init::Construct_633df0);
NFS_DIAGNOSTIC_CODE(0x00633df0, nfs::init::Construct_633df0);
NFS_BIND_CODE(0x0063cb70, nfs::input::ActionDeviceBase::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0063cb70, nfs::input::ActionDeviceBase::DeleteEntry);
NFS_BIND_CODE(0x0061ffe0, nfs::init::Record_61ffe0);
NFS_DIAGNOSTIC_CODE(0x0061ffe0, nfs::init::Record_61ffe0);
NFS_BIND_CODE(0x00627110, nfs::init::Differs_627110);
NFS_DIAGNOSTIC_CODE(0x00627110, nfs::init::Differs_627110);
NFS_BIND_CODE(0x00627160, nfs::init::AnyNonZero_627160);
NFS_DIAGNOSTIC_CODE(0x00627160, nfs::init::AnyNonZero_627160);
NFS_BIND_CODE(0x006271a0, nfs::init::CopyWords_6271a0);
NFS_DIAGNOSTIC_CODE(0x006271a0, nfs::init::CopyWords_6271a0);
NFS_BIND_CODE(0x006271e0, nfs::init::CopyWords_6271e0);
NFS_DIAGNOSTIC_CODE(0x006271e0, nfs::init::CopyWords_6271e0);
NFS_BIND_CODE(0x00628bf0, nfs::input::ActionDevice::ActionCount);
NFS_DIAGNOSTIC_CODE(0x00628bf0, nfs::input::ActionDevice::ActionCount);
NFS_BIND_CODE(0x00634cb0, nfs::input::ActionDevice::BindingInterfaceOrNull);
NFS_DIAGNOSTIC_CODE(0x00634cb0, nfs::input::ActionDevice::BindingInterfaceOrNull);
NFS_BIND_CODE(0x00634ce0, nfs::input::ActionDevice::Feedback);
NFS_DIAGNOSTIC_CODE(0x00634ce0, nfs::input::ActionDevice::Feedback);
