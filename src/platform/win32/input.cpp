#include "platform/input.h"
#include "platform/imports.h"
#include "core/original.h"

namespace nfs::platform::input {
namespace {

template <class Method>
Method* DeviceMethod(void* object, unsigned offset) {
    auto* table = *static_cast<unsigned char**>(object);
    return *reinterpret_cast<Method**>(table + offset);
}

}  // namespace


short KeyState(int key) {
    using Import = short NFS_STDCALL(int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetKeyState)))(key);
}

unsigned KeyStateWord(int key) {
    using Import = unsigned NFS_STDCALL(int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetKeyState)))(key);
}

unsigned MapKeyForLayout(unsigned code, unsigned kind, void* layout) {
    using Import = unsigned NFS_STDCALL(unsigned, unsigned, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(MapVirtualKeyExA)))(code, kind, layout);
}

void* KeyboardLayout(unsigned thread) {
    using Import = void* NFS_STDCALL(unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetKeyboardLayout)))(thread);
}

unsigned MapKey(unsigned code, unsigned kind) {
    using Import = unsigned NFS_STDCALL(unsigned, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(MapVirtualKeyA)))(code, kind);
}

int KeyText(unsigned key, unsigned scan, const unsigned char* state, wchar_t* text, int size, unsigned flags) {
    using Import = int NFS_STDCALL(unsigned, unsigned, const unsigned char*, wchar_t*, int, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(ToUnicode)))(key, scan, state, text, size, flags);
}

unsigned SendEvents(unsigned count, void* events, int size) {
    using Import = unsigned NFS_STDCALL(unsigned, void*, int);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SendInput)))(count, events, size);
}

int ReadDeviceState(void* device, unsigned size, void* state) {
    using Method = int NFS_STDCALL(void*, unsigned, void*);
    return DeviceMethod<Method>(device, 0x24u)(device, size, state);
}

int PollDevice(void* device) {
    using Method = int NFS_STDCALL(void*);
    return DeviceMethod<Method>(device, 0x64u)(device);
}

int AcquireDevice(void* device) {
    using Method = int NFS_STDCALL(void*);
    return DeviceMethod<Method>(device, 0x1cu)(device);
}

int OpenDriver(void* instance, unsigned version, const void* interfaceId, void** out, void* outer) {
    using Import = int NFS_STDCALL(void*, unsigned, const void*, void**, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(DirectInput8Create)))(instance, version, interfaceId, out, outer);
}

int CreateDevice(void* driver, const void* guid, void** device, void* outer) {
    using Method = int NFS_STDCALL(void*, const void*, void**, void*);
    return DeviceMethod<Method>(driver, 0x0cu)(driver, guid, device, outer);
}

int EnumerateDevices(void* driver, unsigned type, const void* callback, void* context, unsigned flags) {
    using Method = int NFS_STDCALL(void*, unsigned, const void*, void*, unsigned);
    return DeviceMethod<Method>(driver, 0x10u)(driver, type, callback, context, flags);
}

int EnumerateObjects(void* device, const void* callback, void* context, unsigned flags) {
    using Method = int NFS_STDCALL(void*, const void*, void*, unsigned);
    return DeviceMethod<Method>(device, 0x10u)(device, callback, context, flags);
}

int SetDeviceProperty(void* device, const void* property, const void* header) {
    using Method = int NFS_STDCALL(void*, const void*, const void*);
    return DeviceMethod<Method>(device, 0x18u)(device, property, header);
}

int SetDeviceDataFormat(void* device, const void* format) {
    using Method = int NFS_STDCALL(void*, const void*);
    return DeviceMethod<Method>(device, 0x2cu)(device, format);
}

int SetDeviceCooperativeLevel(void* device, void* window, unsigned flags) {
    using Method = int NFS_STDCALL(void*, void*, unsigned);
    return DeviceMethod<Method>(device, 0x34u)(device, window, flags);
}

int CreateEffect(void* device, const void* guid, const void* parameters, void** effect, void* outer) {
    using Method = int NFS_STDCALL(void*, const void*, const void*, void**, void*);
    return DeviceMethod<Method>(device, 0x48u)(device, guid, parameters, effect, outer);
}

int SetEffectParameters(void* effect, const void* parameters, unsigned flags) {
    using Method = int NFS_STDCALL(void*, const void*, unsigned);
    return DeviceMethod<Method>(effect, 0x18u)(effect, parameters, flags);
}

unsigned ReleaseDriver(void* driver) {
    using Method = unsigned NFS_STDCALL(void*);
    return DeviceMethod<Method>(driver, 0x08u)(driver);
}

unsigned ReleaseDevice(void* device) {
    using Method = unsigned NFS_STDCALL(void*);
    return DeviceMethod<Method>(device, 0x08u)(device);
}

unsigned ReleaseEffect(void* effect) {
    using Method = unsigned NFS_STDCALL(void*);
    return DeviceMethod<Method>(effect, 0x08u)(effect);
}

int UnacquireDevice(void* device) {
    using Method = int NFS_STDCALL(void*);
    return DeviceMethod<Method>(device, 0x20u)(device);
}

int SendForceFeedbackCommand(void* device, unsigned command) {
    using Method = int NFS_STDCALL(void*, unsigned);
    return DeviceMethod<Method>(device, 0x58u)(device, command);
}

int EffectStatus(void* effect, unsigned* status) {
    using Method = int NFS_STDCALL(void*, unsigned*);
    return DeviceMethod<Method>(effect, 0x24u)(effect, status);
}

int StartEffect(void* effect, unsigned count, unsigned flags) {
    using Method = int NFS_STDCALL(void*, unsigned, unsigned);
    return DeviceMethod<Method>(effect, 0x1cu)(effect, count, flags);
}

int StopEffect(void* effect) {
    using Method = int NFS_STDCALL(void*);
    return DeviceMethod<Method>(effect, 0x20u)(effect);
}

int UnloadEffect(void* effect) {
    using Method = int NFS_STDCALL(void*);
    return DeviceMethod<Method>(effect, 0x2cu)(effect);
}

int GetDeviceProperty(void* device, const void* property, void* header) {
    using Method = int NFS_STDCALL(void*, const void*, void*);
    return DeviceMethod<Method>(device, 0x14u)(device, property, header);
}

int DeviceInfo(void* device, void* description) {
    using Method = int NFS_STDCALL(void*, void*);
    return DeviceMethod<Method>(device, 0x3cu)(device, description);
}

int DeviceCapabilities(void* device, void* caps) {
    using Method = int NFS_STDCALL(void*, void*);
    return DeviceMethod<Method>(device, 0x0cu)(device, caps);
}

int EnumerateCreatedEffects(void* device, void* callback, void* context, unsigned flags) {
    using Method = int NFS_STDCALL(void*, void*, void*, unsigned);
    return DeviceMethod<Method>(device, 0x4cu)(device, callback, context, flags);
}

}  // namespace nfs::platform::input
