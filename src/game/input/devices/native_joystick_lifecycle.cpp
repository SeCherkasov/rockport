#include "game/input/devices/native_joystick.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/devices/native_guid.h"
#include "game/input/library/input_library_memory.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/input/devices/device_manager.h"
#include "game/input/devices/native_device_formats.h"
#include "platform/input.h"
#include "game/ai/original_data/objects.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep53 {
int NFS_STDCALL NoteSupportedEffect_7f2615(const void* info, void* reference);
}

namespace nfs::input {

namespace {

bool MatchesGuid(const volatile unsigned* source, unsigned address) {
    const volatile NativeGuid* const target = OpaqueAt<const volatile NativeGuid>(address);
    return reinterpret_cast<const volatile NativeGuid*>(source)->Equals(*target);
}

volatile unsigned& EffectMask() {
    static constinit volatile unsigned mask = 0;
    return mask;
}

void RecordWord(const volatile unsigned* source, unsigned address, unsigned bit) {
    if (MatchesGuid(source, address)) {
        auto* const mask = &EffectMask();
        *mask = *mask | bit;
    }
}

void RecordByte(const volatile unsigned* source, unsigned address, unsigned char bit) {
    if (MatchesGuid(source, address)) {
        auto* const mask = reinterpret_cast<volatile unsigned char*>(
            &EffectMask()) + 1;
        *mask = static_cast<unsigned char>(*mask | bit);
    }
}

}  // namespace

void NativeJoystick::Initialize(DeviceManager* owner, const void* const& specification) {
    const unsigned ownerWord = reinterpret_cast<unsigned>(owner);
    connection.Initialize(3u, ownerWord);
    auto* const fields = static_cast<volatile NativeJoystick*>(this);
    fields->vtable = InputDeviceVtableAddress(InputDeviceTable::NativeJoystick);
    fields->connectedEventSent = 0u;
    fields->unk_49c = 0u;
    if (*reinterpret_cast<const volatile unsigned*>(ownerWord + 8u) != 0u) {
        fields->unk_49c = 1u;
    }
    const void* const descriptor =
        static_cast<const void* const volatile&>(specification);
    void* const format = JoystickFormat();
    connection.Open(descriptor, format);
    void* device = fields->driver;
    fields->capabilities.size = 0x2cu;
    if (platform::input::DeviceCapabilities(device, &capabilities) >= 0) {
        fields->axisCount = fields->capabilities.axes;
        fields->hatCount = fields->capabilities.hats;
        fields->buttonCount = fields->capabilities.buttons;
        const unsigned deviceFlags = fields->capabilities.flags;
        const unsigned oldFlags = fields->flags;
        fields->flags = (oldFlags & 0xfffffffcu) |
                        ((deviceFlags >> 7) & 2u) | (deviceFlags & 1u);
    }
    device = fields->driver;
    unsigned request[5] = {0x14u, 0x10u, 0u, 0u, 0u};
    platform::input::SetDeviceProperty(device, reinterpret_cast<const void*>(9u), request);
    connection.Acquire();
    InputLibraryMemory::Fill(connection.buffer.Snapshot(), 0, 0x230u);
    const unsigned char effectGate =
        *reinterpret_cast<const volatile unsigned char*>(&fields->flags);
    fields->attachedEffect = nullptr;
    fields->supportedEffects = 0u;
    if ((effectGate & 2u) != 0u) {
        device = fields->driver;
        auto* const mask = &EffectMask();
        *mask = 0u;
        platform::input::EnumerateCreatedEffects(
            device, reinterpret_cast<void*>(&sweep53::NoteSupportedEffect_7f2615),
            nullptr, 0);
        fields->supportedEffects = *mask;
    }
    DeviceManager* const currentOwner = fields->manager;
    currentOwner->state.AddDevice(&connection.buffer.state);
}

void NativeJoystick::Destroy() {
    auto* const fields = static_cast<volatile NativeJoystick*>(this);
    void* const effect = fields->attachedEffect;
    fields->vtable = InputDeviceVtableAddress(InputDeviceTable::NativeJoystick);
    if (effect != nullptr) {
        const unsigned table = *static_cast<const volatile unsigned*>(effect);
        using Stop = void NFS_THISCALL(void*);
        auto* const stop = *reinterpret_cast<Stop* const volatile*>(table + 0x20u);
        stop(effect);
    }
    connection.Release();
    DeviceManager* const currentOwner = fields->manager;
    currentOwner->state.RemoveDevice(&connection.buffer.state);
    connection.Destroy();
}

void* NativeJoystick::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x4a4u);
    }
    return this;
}

void* NativeJoystick::AttachEffect(const unsigned& request) {
    auto* const fields = static_cast<volatile NativeJoystick*>(this);
    const unsigned char gate =
        *reinterpret_cast<const volatile unsigned char*>(&fields->flags);
    if ((gate & 2u) == 0u) {
        return nullptr;
    }
    void* const entry = DeviceManager::Current()->FindFreeEffectEntry();
    const unsigned capturedRequest = static_cast<const volatile unsigned&>(request);
    fields->attachedEffect = entry;
    const unsigned table = *static_cast<const volatile unsigned*>(entry);
    using Attach = void NFS_THISCALL(void*, void*, unsigned);
    auto* const attach = *reinterpret_cast<Attach* const volatile*>(table + 0x1cu);
    attach(entry, this, capturedRequest);
    return fields->attachedEffect;
}

void* NativeJoystick::AttachedEffect() {
    return static_cast<volatile NativeJoystick*>(this)->attachedEffect;
}

int NativeJoystick::RecordSupportedEffect(const void* info, void* reference) {
    static_cast<void>(reference);
    const auto* const guid = reinterpret_cast<const volatile unsigned*>(
        reinterpret_cast<unsigned>(info) + 4u);
    RecordWord(guid, NFS_AT(rdata_008C03C6, 0xc6), 0x01u);
    RecordWord(guid, NFS_AT(rdata_008C03C6, 0xb6), 0x02u);
    RecordByte(guid, NFS_AT(rdata_008C03C6, 0x16), 0x10u);
    RecordWord(guid, NFS_AT(rdata_008C03C6, 0xa6), 0x04u);
    RecordWord(guid, NFS_AT(rdata_008C03C6, 0x96), 0x08u);
    RecordWord(guid, NFS_AT(rdata_008C03C6, 0x86), 0x10u);
    RecordWord(guid, NFS_AT(rdata_008C03C6, 0x76), 0x20u);
    RecordWord(guid, NFS_AT(rdata_008C03C6, 0x66), 0x40u);
    RecordByte(guid, NFS_AT(rdata_008C03C6, 0x56), 0x01u);
    RecordByte(guid, NFS_AT(rdata_008C03C6, 0x46), 0x02u);
    RecordByte(guid, NFS_AT(rdata_008C03C6, 0x36), 0x04u);
    RecordByte(guid, NFS_AT(rdata_008C03C6, 0x26), 0x08u);
    return 1;
}

}  // namespace nfs::input
