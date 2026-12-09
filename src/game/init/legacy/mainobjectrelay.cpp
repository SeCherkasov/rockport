#include "core/hook.h"
#include "core/original.h"
#include "game/input/devices/device_runtime_slots.h"

// A relay into the object kept at 0x009203B4, whose slots +0x08 and +0x18
// are called in init/mainhelpers2.cpp (0x006284A0). Belongs next to that
// file.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// Slot 0x04 of the object, entered with it in ecx. The bare jump leaves the
// caller's stack words and the answer to the slot, so the slot's arity does
// not enter.
using Slot6287c0Fn = void NFS_THISCALL(void* self);

// 0x006287C0, 11 bytes. `mov ecx,[0x009203B4]; mov eax,[ecx]; jmp
// [eax+0x4]`: incoming ecx is not read. Cdecl, the stack is the slot's.
void MainObjectSlot4_6287c0() {
    void* const object = input::ActionDispatcherStorage();
    Slot<Slot6287c0Fn>(object, 0x4u)(object);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006287c0, nfs::init::MainObjectSlot4_6287c0);
NFS_DIAGNOSTIC_CODE(0x006287c0, nfs::init::MainObjectSlot4_6287c0);
