#include "game/input/library/device_interfaces.h"
#include "game/input/devices/native_guid.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

void NFS_THISCALL SetBaseTable_7f1c95(void* self) {
    static_cast<DeviceManagerInterface*>(self)->Destroy();
}

void* NFS_THISCALL Delete_7f1c9c(void* self, unsigned flags) {
    return static_cast<DeviceManagerInterface*>(self)->Delete(flags);
}

void NFS_THISCALL Destroy_7f35ce(void* self) {
    static_cast<DeviceEffectInterface*>(self)->Destroy();
}

void* NFS_THISCALL Delete_7f35e3(void* self, unsigned flags) {
    return static_cast<DeviceEffectInterface*>(self)->Delete(flags);
}

int SameGuid_7f25f5(const unsigned* first, const unsigned* second) {
    return reinterpret_cast<const volatile NativeGuid*>(first)->Equals(
        *reinterpret_cast<const volatile NativeGuid*>(second)) ? 1 : 0;
}

}  // namespace nfs::input

NFS_BIND_CODE(0x007f1c95, nfs::input::SetBaseTable_7f1c95);
NFS_DIAGNOSTIC_CODE(0x007f1c95, nfs::input::SetBaseTable_7f1c95);
NFS_BIND_CODE(0x007f1c9c, nfs::input::Delete_7f1c9c);
NFS_DIAGNOSTIC_CODE(0x007f1c9c, nfs::input::Delete_7f1c9c);
NFS_BIND_CODE(0x007f35ce, nfs::input::Destroy_7f35ce);
NFS_DIAGNOSTIC_CODE(0x007f35ce, nfs::input::Destroy_7f35ce);
NFS_BIND_CODE(0x007f35e3, nfs::input::Delete_7f35e3);
NFS_DIAGNOSTIC_CODE(0x007f35e3, nfs::input::Delete_7f35e3);
NFS_BIND_CODE(0x007f25dc, nfs::input::SameGuid_7f25f5);
NFS_DIAGNOSTIC_CODE(0x007f25dc, nfs::input::SameGuid_7f25f5);
NFS_BIND_CODE(0x007f25f5, nfs::input::SameGuid_7f25f5);
NFS_DIAGNOSTIC_CODE(0x007f25f5, nfs::input::SameGuid_7f25f5);
