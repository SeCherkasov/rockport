#include "game/input/devices/native_joystick.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

void NFS_THISCALL Destroy_7f2871(void* self) {
    static_cast<NativeJoystick*>(self)->Destroy();
}

void* NFS_THISCALL Attach_7f2b11(void* self, unsigned request) {
    return static_cast<NativeJoystick*>(self)->AttachEffect(request);
}

void* NFS_THISCALL Attached_7f2b4b(void* self) {
    return static_cast<NativeJoystick*>(self)->AttachedEffect();
}

void* NFS_THISCALL Delete_7f2b52(void* self, unsigned flags) {
    return static_cast<NativeJoystick*>(self)->Delete(flags);
}

}  // namespace nfs::input

namespace nfs::sweep53 {

int NFS_STDCALL NoteSupportedEffect_7f2615(const void* info, void* reference) {
    return input::NativeJoystick::RecordSupportedEffect(info, reference);
}

void* NFS_THISCALL MakeSource_7f2735(void* self, void* owner, void* specification) {
    static_cast<input::NativeJoystick*>(self)->Initialize(
        static_cast<input::DeviceManager*>(owner),
        reinterpret_cast<const void* const&>(specification));
    return self;
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f2615, nfs::sweep53::NoteSupportedEffect_7f2615);
NFS_DIAGNOSTIC_CODE(0x007f2615, nfs::sweep53::NoteSupportedEffect_7f2615);
NFS_BIND_CODE(0x007f2735, nfs::sweep53::MakeSource_7f2735);
NFS_DIAGNOSTIC_CODE(0x007f2735, nfs::sweep53::MakeSource_7f2735);
NFS_BIND_CODE(0x007f2871, nfs::input::Destroy_7f2871);
NFS_DIAGNOSTIC_CODE(0x007f2871, nfs::input::Destroy_7f2871);
NFS_BIND_CODE(0x007f28a4, nfs::input::NativeJoystick::Poll);
NFS_DIAGNOSTIC_CODE(0x007f28a4, nfs::input::NativeJoystick::Poll);
NFS_BIND_CODE(0x007f2b11, nfs::input::Attach_7f2b11);
NFS_DIAGNOSTIC_CODE(0x007f2b11, nfs::input::Attach_7f2b11);
NFS_BIND_CODE(0x007f2b4b, nfs::input::Attached_7f2b4b);
NFS_DIAGNOSTIC_CODE(0x007f2b4b, nfs::input::Attached_7f2b4b);
NFS_BIND_CODE(0x007f2b52, nfs::input::Delete_7f2b52);
NFS_DIAGNOSTIC_CODE(0x007f2b52, nfs::input::Delete_7f2b52);
