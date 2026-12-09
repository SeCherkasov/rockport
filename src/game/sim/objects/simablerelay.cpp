#include "core/hook.h"
#include "core/original.h"

// The virtual-call entry the Lua bindings hand out for ISimable.IsPlayer
// (lua/gamebindings.cpp binds 0x00609F10 as a property): `mov eax,[ecx];
// jmp [eax+0x24]`.

namespace nfs::sim {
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

// Slot 0x24 of the simable, entered with it in ecx. The bare jump leaves
// the caller's stack words and the answer to the slot, so the slot's arity
// does not enter.
using Slot609f10Fn = void NFS_THISCALL(void* self);

// 0x00609F10, 5 bytes. Slot 0x24 of `this`. Thiscall, the stack is the
// slot's.
void NFS_THISCALL IsPlayerRelay_609f10(void* self) {
    Slot<Slot609f10Fn>(self, 0x24u)(self);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x00609f10, nfs::sim::IsPlayerRelay_609f10);
NFS_DIAGNOSTIC_CODE(0x00609f10, nfs::sim::IsPlayerRelay_609f10);
