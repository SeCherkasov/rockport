#include "game/input/devices/native_device.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/input/devices/device_manager.h"

namespace nfs::input {

void NFS_THISCALL Clear_7f3534(void* self) {
    static_cast<NativeDeviceState*>(self)->Clear();
}

void* NFS_THISCALL Construct_7f3563(void* self) {
    static_cast<NativeDeviceState*>(self)->Initialize();
    return self;
}

void* NFS_THISCALL Construct_7f3575(void* self, unsigned first, unsigned kind) {
    static_cast<NativeDeviceState*>(self)->InitializeWithValues(first, kind);
    return self;
}

void* NFS_THISCALL Delete_7f359f(void* self, unsigned flags) {
    return static_cast<NativeDeviceState*>(self)->Delete(flags);
}

void* NFS_THISCALL Construct_7f320f(void* self, unsigned first, unsigned kind) {
    static_cast<NativeDeviceBuffer*>(self)->Initialize(first, kind);
    return self;
}

void NFS_THISCALL Destroy_7f322d(void* self) {
    static_cast<NativeDeviceBuffer*>(self)->Destroy();
}

void* NFS_THISCALL Delete_7f3241(void* self, unsigned flags) {
    return static_cast<NativeDeviceBuffer*>(self)->Delete(flags);
}

void* NFS_THISCALL Block_7f20a9(void* self) {
    return static_cast<NativeDeviceBuffer*>(self)->Snapshot();
}

void* NFS_THISCALL Construct_7f326c(void* self, unsigned kind, unsigned managerWord) {
    static_cast<NativeDeviceConnection*>(self)->Initialize(kind, managerWord);
    return self;
}

int NFS_THISCALL Settle_7f3367(void* self) {
    return static_cast<NativeDeviceConnection*>(self)->Acquire();
}

int NFS_THISCALL Release_7f33a8(void* self) {
    return static_cast<NativeDeviceConnection*>(self)->Release();
}

void NFS_THISCALL Destroy_7f33d9(void* self) {
    static_cast<NativeDeviceConnection*>(self)->Destroy();
}

void* NFS_THISCALL Delete_7f340d(void* self, unsigned flags) {
    return static_cast<NativeDeviceConnection*>(self)->Delete(flags);
}

void* NFS_THISCALL MakeSource_7f1f22(void* self, void* owner, const void* descriptor) {
    static_cast<NativeMouse*>(self)->Initialize(static_cast<DeviceManager*>(owner), descriptor);
    return self;
}

void NFS_THISCALL Destroy_7f1f74(void* self) {
    static_cast<NativeMouse*>(self)->Destroy();
}

int NFS_THISCALL PollMouse_7f1f96(void* self) {
    return static_cast<NativeMouse*>(self)->Poll();
}

void* NFS_THISCALL Delete_7f20bd(void* self, unsigned flags) {
    return static_cast<NativeMouse*>(self)->Delete(flags);
}

void* NFS_THISCALL Construct_7f20e2(void* self, void* owner, const void* descriptor) {
    static_cast<NativeKeyboard*>(self)->Initialize(static_cast<DeviceManager*>(owner), descriptor);
    return self;
}

void NFS_THISCALL Destroy_7f2148(void* self) {
    static_cast<NativeKeyboard*>(self)->Destroy();
}

unsigned NFS_THISCALL KeyState_7f25a5(void* self, unsigned key) {
    return static_cast<NativeKeyboard*>(self)->KeyState(key);
}

void* NFS_THISCALL Delete_7f25b7(void* self, unsigned flags) {
    return static_cast<NativeKeyboard*>(self)->Delete(flags);
}

}  // namespace nfs::input

namespace nfs::sweep53 {

void* NFS_THISCALL Capture_7f3292(void* self, const void* descriptor, void* format) {
    return static_cast<input::NativeDeviceConnection*>(self)->Open(descriptor, format);
}

bool NFS_THISCALL Enqueue_7f1daa(void* self, void* device) {
    return static_cast<input::DeviceManagerState*>(self)->AddDevice(
        static_cast<input::NativeDeviceState*>(device));
}

bool NFS_THISCALL Dequeue_7f1df1(void* self, void* device) {
    return static_cast<input::DeviceManagerState*>(self)->RemoveDevice(
        static_cast<input::NativeDeviceState*>(device));
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f3534, nfs::input::Clear_7f3534);
NFS_DIAGNOSTIC_CODE(0x007f3534, nfs::input::Clear_7f3534);
NFS_BIND_CODE(0x007f3563, nfs::input::Construct_7f3563);
NFS_DIAGNOSTIC_CODE(0x007f3563, nfs::input::Construct_7f3563);
NFS_BIND_CODE(0x007f3575, nfs::input::Construct_7f3575);
NFS_DIAGNOSTIC_CODE(0x007f3575, nfs::input::Construct_7f3575);
NFS_BIND_CODE(0x007f359f, nfs::input::Delete_7f359f);
NFS_DIAGNOSTIC_CODE(0x007f359f, nfs::input::Delete_7f359f);
NFS_BIND_CODE(0x007f320f, nfs::input::Construct_7f320f);
NFS_DIAGNOSTIC_CODE(0x007f320f, nfs::input::Construct_7f320f);
NFS_BIND_CODE(0x007f322d, nfs::input::Destroy_7f322d);
NFS_DIAGNOSTIC_CODE(0x007f322d, nfs::input::Destroy_7f322d);
NFS_BIND_CODE(0x007f3241, nfs::input::Delete_7f3241);
NFS_DIAGNOSTIC_CODE(0x007f3241, nfs::input::Delete_7f3241);
NFS_BIND_CODE(0x007f20a9, nfs::input::Block_7f20a9);
NFS_DIAGNOSTIC_CODE(0x007f20a9, nfs::input::Block_7f20a9);
NFS_BIND_CODE(0x007f326c, nfs::input::Construct_7f326c);
NFS_DIAGNOSTIC_CODE(0x007f326c, nfs::input::Construct_7f326c);
NFS_BIND_CODE(0x007f3292, nfs::sweep53::Capture_7f3292);
NFS_DIAGNOSTIC_CODE(0x007f3292, nfs::sweep53::Capture_7f3292);
NFS_BIND_CODE(0x007f3367, nfs::input::Settle_7f3367);
NFS_DIAGNOSTIC_CODE(0x007f3367, nfs::input::Settle_7f3367);
NFS_BIND_CODE(0x007f33a8, nfs::input::Release_7f33a8);
NFS_DIAGNOSTIC_CODE(0x007f33a8, nfs::input::Release_7f33a8);
NFS_BIND_CODE(0x007f33d9, nfs::input::Destroy_7f33d9);
NFS_DIAGNOSTIC_CODE(0x007f33d9, nfs::input::Destroy_7f33d9);
NFS_BIND_CODE(0x007f340d, nfs::input::Delete_7f340d);
NFS_DIAGNOSTIC_CODE(0x007f340d, nfs::input::Delete_7f340d);
NFS_BIND_CODE(0x007f1f22, nfs::input::MakeSource_7f1f22);
NFS_DIAGNOSTIC_CODE(0x007f1f22, nfs::input::MakeSource_7f1f22);
NFS_BIND_CODE(0x007f1f74, nfs::input::Destroy_7f1f74);
NFS_DIAGNOSTIC_CODE(0x007f1f74, nfs::input::Destroy_7f1f74);
NFS_BIND_CODE(0x007f1f96, nfs::input::PollMouse_7f1f96);
NFS_DIAGNOSTIC_CODE(0x007f1f96, nfs::input::PollMouse_7f1f96);
NFS_BIND_CODE(0x007f20bd, nfs::input::Delete_7f20bd);
NFS_DIAGNOSTIC_CODE(0x007f20bd, nfs::input::Delete_7f20bd);
NFS_BIND_CODE(0x007f20e2, nfs::input::Construct_7f20e2);
NFS_DIAGNOSTIC_CODE(0x007f20e2, nfs::input::Construct_7f20e2);
NFS_BIND_CODE(0x007f2148, nfs::input::Destroy_7f2148);
NFS_DIAGNOSTIC_CODE(0x007f2148, nfs::input::Destroy_7f2148);
NFS_BIND_CODE(0x007f216a, nfs::input::NativeKeyboard::Poll);
NFS_DIAGNOSTIC_CODE(0x007f216a, nfs::input::NativeKeyboard::Poll);
NFS_BIND_CODE(0x007f25a5, nfs::input::KeyState_7f25a5);
NFS_DIAGNOSTIC_CODE(0x007f25a5, nfs::input::KeyState_7f25a5);
NFS_BIND_CODE(0x007f25b7, nfs::input::Delete_7f25b7);
NFS_DIAGNOSTIC_CODE(0x007f25b7, nfs::input::Delete_7f25b7);
NFS_BIND_CODE(0x007f1daa, nfs::sweep53::Enqueue_7f1daa);
NFS_DIAGNOSTIC_CODE(0x007f1daa, nfs::sweep53::Enqueue_7f1daa);
NFS_BIND_CODE(0x007f1df1, nfs::sweep53::Dequeue_7f1df1);
NFS_DIAGNOSTIC_CODE(0x007f1df1, nfs::sweep53::Dequeue_7f1df1);
