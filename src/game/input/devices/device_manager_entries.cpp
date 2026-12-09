#include "game/input/devices/device_manager.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

void* Instance_7f1889(void** config) {
    return DeviceManager::Instance(
        reinterpret_cast<const DeviceManagerDescription*>(config));
}

void NFS_THISCALL Destroy_7f19fe(void* self) {
    static_cast<DeviceManager*>(self)->Destroy();
}

void* NFS_THISCALL FindFree_7f1a47(void* self) {
    return static_cast<DeviceManager*>(self)->FindFreeEffectEntry();
}

int NFS_STDCALL Create_7f1a6b(void* descriptor, void* owner) {
    return static_cast<DeviceManager*>(owner)->OnEnumeratedDevice(descriptor);
}

int NFS_THISCALL Enumerate_7f1b26(void* self) {
    return static_cast<DeviceManager*>(self)->Enumerate();
}

void* NFS_THISCALL Construct_7f1b3f(void* self, void* config) {
    static_cast<DeviceManager*>(self)->Initialize(
        static_cast<const DeviceManagerDescription*>(config));
    return self;
}

unsigned NFS_THISCALL DeviceManager_ReadUnkAc_7f1be2(void* self) {
    return static_cast<DeviceManagerState*>(self)->ReadUnkAc();
}

unsigned NFS_THISCALL Word_7f1be9(void* self) {
    return static_cast<DeviceManagerState*>(self)->ReadUnkA4();
}

void* NFS_THISCALL Delete_7f1c21(void* self, unsigned flags) {
    return static_cast<DeviceManager*>(self)->Delete(flags);
}

void NFS_THISCALL Destroy_7f1cf9(void* self) {
    static_cast<DeviceManagerState*>(self)->Destroy();
}

int NFS_THISCALL AddRef_7f1d2f(void* self) {
    return static_cast<DeviceManagerState*>(self)->AddRef();
}

int NFS_THISCALL Release_7f1d36(void* self) {
    return static_cast<DeviceManagerState*>(self)->Release();
}

void NFS_THISCALL Poll_7f1d5c(void* self) {
    static_cast<DeviceManagerState*>(self)->Poll();
}

void* NFS_THISCALL NextEvent_7f1d98(void* self) {
    return static_cast<DeviceManagerState*>(self)->NextEvent();
}

void* NFS_THISCALL Delete_7f1ef6(void* self, unsigned flags) {
    return static_cast<DeviceManagerState*>(self)->Delete(flags);
}

}  // namespace nfs::input

namespace nfs::sweep53 {

void* NFS_THISCALL MakeQueue_7f1e60(void* self, const void* description) {
    static_cast<::nfs::input::DeviceManagerState*>(self)->Initialize(
        static_cast<const ::nfs::input::DeviceManagerDescription*>(description));
    return self;
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f1889, nfs::input::Instance_7f1889);
NFS_DIAGNOSTIC_CODE(0x007f1889, nfs::input::Instance_7f1889);
NFS_BIND_CODE(0x007f19fe, nfs::input::Destroy_7f19fe);
NFS_DIAGNOSTIC_CODE(0x007f19fe, nfs::input::Destroy_7f19fe);
NFS_BIND_CODE(0x007f1a47, nfs::input::FindFree_7f1a47);
NFS_DIAGNOSTIC_CODE(0x007f1a47, nfs::input::FindFree_7f1a47);
NFS_BIND_CODE(0x007f1a6b, nfs::input::Create_7f1a6b);
NFS_DIAGNOSTIC_CODE(0x007f1a6b, nfs::input::Create_7f1a6b);
NFS_BIND_CODE(0x007f1b26, nfs::input::Enumerate_7f1b26);
NFS_DIAGNOSTIC_CODE(0x007f1b26, nfs::input::Enumerate_7f1b26);
NFS_BIND_CODE(0x007f1b3f, nfs::input::Construct_7f1b3f);
NFS_DIAGNOSTIC_CODE(0x007f1b3f, nfs::input::Construct_7f1b3f);
NFS_BIND_CODE(0x007f1be2, nfs::input::DeviceManager_ReadUnkAc_7f1be2);
NFS_DIAGNOSTIC_CODE(0x007f1be2, nfs::input::DeviceManager_ReadUnkAc_7f1be2);
NFS_BIND_CODE(0x007f1be9, nfs::input::Word_7f1be9);
NFS_DIAGNOSTIC_CODE(0x007f1be9, nfs::input::Word_7f1be9);
NFS_BIND_CODE(0x007f1bf0, nfs::input::DeviceManagerState::ReadKeyboard);
NFS_DIAGNOSTIC_CODE(0x007f1bf0, nfs::input::DeviceManagerState::ReadKeyboard);
NFS_BIND_CODE(0x007f1c21, nfs::input::Delete_7f1c21);
NFS_DIAGNOSTIC_CODE(0x007f1c21, nfs::input::Delete_7f1c21);
NFS_BIND_CODE(0x007f1cf9, nfs::input::Destroy_7f1cf9);
NFS_DIAGNOSTIC_CODE(0x007f1cf9, nfs::input::Destroy_7f1cf9);
NFS_BIND_CODE(0x007f1d2f, nfs::input::AddRef_7f1d2f);
NFS_DIAGNOSTIC_CODE(0x007f1d2f, nfs::input::AddRef_7f1d2f);
NFS_BIND_CODE(0x007f1d36, nfs::input::Release_7f1d36);
NFS_DIAGNOSTIC_CODE(0x007f1d36, nfs::input::Release_7f1d36);
NFS_BIND_CODE(0x007f1d5c, nfs::input::Poll_7f1d5c);
NFS_DIAGNOSTIC_CODE(0x007f1d5c, nfs::input::Poll_7f1d5c);
NFS_BIND_CODE(0x007f1d98, nfs::input::NextEvent_7f1d98);
NFS_DIAGNOSTIC_CODE(0x007f1d98, nfs::input::NextEvent_7f1d98);
NFS_BIND_CODE(0x007f1e60, nfs::sweep53::MakeQueue_7f1e60);
NFS_DIAGNOSTIC_CODE(0x007f1e60, nfs::sweep53::MakeQueue_7f1e60);
NFS_BIND_CODE(0x007f1ef6, nfs::input::Delete_7f1ef6);
NFS_DIAGNOSTIC_CODE(0x007f1ef6, nfs::input::Delete_7f1ef6);
