#include "game/input/devices/native_device.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/library/input_library_memory.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {

void NativeDeviceState::Clear() {
    auto* const fields = static_cast<volatile NativeDeviceState*>(this);
    fields->kind = 0u;
    fields->unk_04 = 0u;
    InputLibraryMemory::Fill(&unk_04, 0, 0x218u);
    InputLibraryMemory::Fill(unk_21c, 0, 0x18u);
}

void NativeDeviceState::Initialize() {
    static_cast<volatile NativeDeviceState*>(this)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::NativeDeviceState);
    Clear();
}

void NativeDeviceState::InitializeWithValues(
    const unsigned& first, const unsigned& kindWord) {
    Initialize();
    auto* const fields = static_cast<volatile NativeDeviceState*>(this);
    fields->unk_04 = static_cast<const volatile unsigned&>(first);
    fields->kind = static_cast<const volatile unsigned&>(kindWord);
}

void NativeDeviceState::Destroy() {
    static_cast<volatile NativeDeviceState*>(this)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::NativeDeviceState);
}

void* NativeDeviceState::Delete(const unsigned& flags) {
    const unsigned char captured =
        *reinterpret_cast<const volatile unsigned char*>(&flags);
    Destroy();
    if ((captured & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x464u);
    }
    return this;
}

void NativeDeviceBuffer::Initialize(unsigned first, unsigned kind) {
    state.InitializeWithValues(first, kind);
    static_cast<volatile NativeDeviceState*>(&state)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::NativeDeviceBuffer);
}

void NativeDeviceBuffer::Destroy() {
    static_cast<volatile NativeDeviceState*>(&state)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::NativeDeviceBuffer);
    state.Destroy();
}

void* NativeDeviceBuffer::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x464u);
    }
    return this;
}

unsigned char* NativeDeviceBuffer::Snapshot() {
    return reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(this) + 0x234u);
}

}  // namespace nfs::input
