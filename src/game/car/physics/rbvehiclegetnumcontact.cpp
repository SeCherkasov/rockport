#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/rbvehicle.h"

// RBVehicle_GetNumContactPoints, zPhysicsBehaviors.obj.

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

// 0x0069AB00, 33 bytes, thiscall, no stack arguments, bare `ret`;
// vtable_008AC448[259] and four more tables at slots 31 and 81.
//
// A count of seats, or of whatever [[this+0x28]]+0x5C counts: the byte is
// signed (`movsx`), it is read before the branch, and the holder at
// this+0xEC adds its own answer to it when it is there at all.
int NFS_THISCALL RBVehicle_GetNumContactPoints(void* self) {
    auto* const rbvehicle = static_cast<::nfs::car::RBVehicle*>(self);
    void* const description = rbvehicle->field_28;
    int count = At<signed char>(At<void*>(description, 0x00), 0x5c);

    void* const holder = rbvehicle->field_ec;
    if (holder != nullptr) {
        count += Slot<IntSlotFn>(holder, 0x4c)(holder);
    }
    return count;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069ab00, nfs::car::RBVehicle_GetNumContactPoints);
NFS_DIAGNOSTIC_CODE(0x0069ab00, nfs::car::RBVehicle_GetNumContactPoints);
