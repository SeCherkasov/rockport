#include "game/input/feedback/device_effect_entry.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

void* NFS_THISCALL Construct_7f347f(void* self) {
    static_cast<DeviceEffectState*>(self)->Initialize();
    return self;
}

void* NFS_THISCALL Setup_7f34a4(void* self, void* device, const void* request) {
    static_cast<DeviceEffectState*>(self)->Configure(device, request);
    return self;
}

void NFS_THISCALL ClearFlag_7f34ca(void* self) {
    static_cast<DeviceEffectState*>(self)->MarkUnused();
}

void NFS_THISCALL Destroy_7f34cf(void* self) {
    static_cast<DeviceEffectState*>(self)->Destroy();
}

unsigned NFS_THISCALL Field70_7f34dc(void* self) {
    return static_cast<DeviceEffectState*>(self)->ReadRunning();
}

unsigned NFS_THISCALL Field6c_7f34e0(void* self) {
    return reinterpret_cast<unsigned>(
        static_cast<DeviceEffectState*>(self)->ReadDevice());
}

void NFS_THISCALL Request_7f34e4(void* self, void* target) {
    static_cast<DeviceEffectState*>(self)->CopyRequest(target);
}

void* NFS_THISCALL Delete_7f3505(void* self, unsigned flags) {
    return static_cast<DeviceEffectState*>(self)->Delete(flags);
}

void* NFS_THISCALL Construct_7f2bd1(void* self) {
    static_cast<DeviceEffectEntry*>(self)->Initialize();
    return self;
}

void NFS_THISCALL Create_7f2be7(void* self, void* device, const void* request) {
    static_cast<DeviceEffectEntry*>(self)->Configure(device, request);
}

void NFS_THISCALL ClearFlag_7f2c0b(void* self) {
    static_cast<DeviceEffectEntry*>(self)->state.MarkUnused();
}

int NFS_THISCALL Release_7f2f16(void* self) {
    return static_cast<DeviceEffectEntry*>(self)->DestroyRaw();
}

int NFS_THISCALL PollRunning_7f2f6b(void* self) {
    return static_cast<DeviceEffectEntry*>(self)->RefreshRunning();
}

int NFS_THISCALL Start_7f2f93(void* self) {
    return static_cast<DeviceEffectEntry*>(self)->Start();
}

int NFS_THISCALL Stop_7f2fe8(void* self) {
    return static_cast<DeviceEffectEntry*>(self)->Stop();
}

void* NFS_THISCALL DeleteThis_7f3019(void* self, unsigned flags) {
    return static_cast<DeviceEffectEntry*>(self)->Delete(flags);
}

void* NFS_THISCALL Delete_7f1c46(void* self, unsigned flags) {
    return static_cast<DeviceEffectEntry*>(self)->DeleteArrayOrObject(flags);
}

}  // namespace nfs::input

namespace nfs::sweep53 {

void* NFS_THISCALL DefaultSettings_7f2b7e(void* self) {
    static_cast<input::DeviceEffectRequest*>(self)->Initialize();
    return self;
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f2b7e, nfs::sweep53::DefaultSettings_7f2b7e);
NFS_DIAGNOSTIC_CODE(0x007f2b7e, nfs::sweep53::DefaultSettings_7f2b7e);
NFS_BIND_CODE(0x007f347f, nfs::input::Construct_7f347f);
NFS_DIAGNOSTIC_CODE(0x007f347f, nfs::input::Construct_7f347f);
NFS_BIND_CODE(0x007f34a4, nfs::input::Setup_7f34a4);
NFS_DIAGNOSTIC_CODE(0x007f34a4, nfs::input::Setup_7f34a4);
NFS_BIND_CODE(0x007f34ca, nfs::input::ClearFlag_7f34ca);
NFS_DIAGNOSTIC_CODE(0x007f34ca, nfs::input::ClearFlag_7f34ca);
NFS_BIND_CODE(0x007f34cf, nfs::input::Destroy_7f34cf);
NFS_DIAGNOSTIC_CODE(0x007f34cf, nfs::input::Destroy_7f34cf);
NFS_BIND_ENTRY(0x007f34dc, nfs::input::Field70_7f34dc);
NFS_BIND_ENTRY(0x007f34e0, nfs::input::Field6c_7f34e0);
NFS_BIND_CODE(0x007f34e4, nfs::input::Request_7f34e4);
NFS_DIAGNOSTIC_CODE(0x007f34e4, nfs::input::Request_7f34e4);
NFS_BIND_CODE(0x007f3505, nfs::input::Delete_7f3505);
NFS_DIAGNOSTIC_CODE(0x007f3505, nfs::input::Delete_7f3505);
NFS_BIND_CODE(0x007f2bd1, nfs::input::Construct_7f2bd1);
NFS_DIAGNOSTIC_CODE(0x007f2bd1, nfs::input::Construct_7f2bd1);
NFS_BIND_CODE(0x007f2be7, nfs::input::Create_7f2be7);
NFS_DIAGNOSTIC_CODE(0x007f2be7, nfs::input::Create_7f2be7);
NFS_BIND_CODE(0x007f2c0b, nfs::input::ClearFlag_7f2c0b);
NFS_DIAGNOSTIC_CODE(0x007f2c0b, nfs::input::ClearFlag_7f2c0b);
NFS_BIND_CODE(0x007f2c10, nfs::input::DeviceEffectEntry::RecreateEntry);
NFS_DIAGNOSTIC_CODE(0x007f2c10, nfs::input::DeviceEffectEntry::RecreateEntry);
NFS_BIND_CODE(0x007f2f16, nfs::input::Release_7f2f16);
NFS_DIAGNOSTIC_CODE(0x007f2f16, nfs::input::Release_7f2f16);
NFS_BIND_CODE(0x007f2f6b, nfs::input::PollRunning_7f2f6b);
NFS_DIAGNOSTIC_CODE(0x007f2f6b, nfs::input::PollRunning_7f2f6b);
NFS_BIND_CODE(0x007f2f93, nfs::input::Start_7f2f93);
NFS_DIAGNOSTIC_CODE(0x007f2f93, nfs::input::Start_7f2f93);
NFS_BIND_CODE(0x007f2fe8, nfs::input::Stop_7f2fe8);
NFS_DIAGNOSTIC_CODE(0x007f2fe8, nfs::input::Stop_7f2fe8);
NFS_BIND_CODE(0x007f3019, nfs::input::DeleteThis_7f3019);
NFS_DIAGNOSTIC_CODE(0x007f3019, nfs::input::DeleteThis_7f3019);
NFS_BIND_CODE(0x007f1c46, nfs::input::Delete_7f1c46);
NFS_DIAGNOSTIC_CODE(0x007f1c46, nfs::input::Delete_7f1c46);
