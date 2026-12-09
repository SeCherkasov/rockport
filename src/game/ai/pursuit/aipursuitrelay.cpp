#include "core/hook.h"
#include "core/original.h"

// The this-adjusting entry of the pursuit class in the table 0x0089223C
// (index 363): `add ecx,-0x1C; mov eax,[ecx]; jmp [eax+0x8]`.

namespace nfs::ai {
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

// Slot 0x08 is Attach_402900: one object argument, byte result, ret 0x4.
// Keep the argument explicit when the compiler emits a call instead of a
// tail jump (as the Linux stack-aligned build does).
using Slot4338a0Fn = unsigned char NFS_THISCALL(void* self, void* object);

// 0x004338A0, 8 bytes. `this` of the base at +0x1C moved back to the full
// object, then a bare tail jump through slot 0x08 of its table. Thiscall,
// one stack argument, byte result, ret 0x4.
unsigned char NFS_THISCALL AdjustorSlot8_4338a0(void* self, void* object) {
    void* const whole = static_cast<unsigned char*>(self) - 0x1c;
    return Slot<Slot4338a0Fn>(whole, 0x8u)(whole, object);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004338a0, nfs::ai::AdjustorSlot8_4338a0);
NFS_DIAGNOSTIC_CODE(0x004338a0, nfs::ai::AdjustorSlot8_4338a0);
