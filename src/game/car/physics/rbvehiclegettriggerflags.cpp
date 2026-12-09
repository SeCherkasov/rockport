#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/rbvehicle.h"

// RBVehicle_GetTriggerFlags, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A real vtable: the object's first word is the table, and the object goes in
// ecx. Every indirect call in this file is of that shape -- the original
// loads the table out of the object (`mov edx,[esi+0x50]`) and then puts the
// object itself into ecx (`lea ecx,[esi+0x50]`).
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn*>(table[offset / 4]);
}

using BoolSlotFn = bool NFS_THISCALL(void* object);
using IntSlotFn = int NFS_THISCALL(void* object);

}  // namespace

// 0x0069AFD0, 85 bytes, thiscall, no stack arguments, bare `ret`;
// vtable_008AC448[290] and four more tables at slots 62 and 112.
//
// A set of flags, or zero when the object is in no state to have any. Zero
// comes of either the bit 0x01 at [[this+0x30]]+0x1C or the answer of the
// object at this+0x08.
//
// The two live values are written by the original as `neg al; sbb eax,eax;
// and eax,0xfffffffc; add eax,0x68` -- which is 0x64 when the answer was
// true and 0x68 when it was false, and nothing else -- and the bit 0x20000 is
// added when the thing at this+0xF0 answers exactly two.
unsigned NFS_THISCALL RBVehicle_GetTriggerFlags(void* self) {
    auto* const rbvehicle = static_cast<::nfs::car::RBVehicle*>(self);
    if ((At<unsigned char>(At<void*>(rbvehicle->field_30, 0x00), 0x1c) & 1u)
        != 0u) {
        return 0u;
    }

    void* const first = static_cast<unsigned char*>(self) + 0x08;
    if (Slot<BoolSlotFn>(first, 0x34)(first)) {
        return 0u;
    }

    void* const self_member = Slot<void* NFS_THISCALL(void*)>(self, 0x04)(self);
    void* const owner = rbvehicle->field_f0;

    unsigned flags = Slot<BoolSlotFn>(self_member, 0x24)(self_member) ? 0x64u
                                                                     : 0x68u;
    if (Slot<IntSlotFn>(owner, 0x58)(owner) == 2) {
        flags |= 0x20000u;
    }
    return flags;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069afd0, nfs::car::RBVehicle_GetTriggerFlags);
NFS_DIAGNOSTIC_CODE(0x0069afd0, nfs::car::RBVehicle_GetTriggerFlags);
