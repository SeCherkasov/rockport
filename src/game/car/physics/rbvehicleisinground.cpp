#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/rbvehicle.h"

// RBVehicle_IsInGroundContact, zPhysicsBehaviors.obj.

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
using IntSlotFn = int NFS_THISCALL(void* object);

}  // namespace

// 0x0069AB30, 43 bytes, thiscall, no stack arguments, bare `ret`;
// vtable_008AC448[258] and four more tables at slots 30 and 80.
//
// The same pair of places asked as a question instead of a number. The holder
// is asked first and its answer is taken whole; only when there is no holder,
// or the holder answers zero, does the byte at [[this+0x28]]+0x5C decide.
bool NFS_THISCALL RBVehicle_IsInGroundContact(void* self) {
    auto* const rbvehicle = static_cast<::nfs::car::RBVehicle*>(self);
    void* const holder = rbvehicle->field_ec;
    if (holder != nullptr && Slot<IntSlotFn>(holder, 0x4c)(holder) != 0) {
        return true;
    }

    void* const description = rbvehicle->field_28;
    return At<signed char>(At<void*>(description, 0x00), 0x5c) != 0;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069ab30, nfs::car::RBVehicle_IsInGroundContact);
NFS_DIAGNOSTIC_CODE(0x0069ab30, nfs::car::RBVehicle_IsInGroundContact);
