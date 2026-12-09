#include "game/car/physics/rigidbody_geometry.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/rbvehicle.h"
#include "game/car/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// RBVehicle_ShouldSleep, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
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

// ds:0x008AAC9C -- the float 2.0 in the image's .rdata.
constexpr auto kTwo = NFS_DATA_LOCATION(rdata_008AAC9C);

}  // namespace

// 0x0069AB90, 86 bytes, thiscall, no stack arguments, bare `ret`;
// vtable_008AC938[16] and four more tables at the same slot.
//
// Four refusals and a tail jump. The last of the four is a comparison against
// the constant 2.0 in .rdata, and its polarity is the one the mask decides:
// `test ah,0x5` takes C0 and C2, and `jp` sends "greater", "equal" and
// "unordered" together down the branch that does NOT refuse -- so the test
// written here is `!(value < 2.0)` and not `value >= 2.0`. On a NaN the
// original goes on to 0x00699D60, and so does this.
//
// 0x00699D60 is thiscall with no stack arguments and a bare `ret` of its own,
// so the tail jump of the original is a plain call-and-return here.
bool NFS_THISCALL RBVehicle::ShouldSleep(RBVehicle* self) {
    auto* const obj = static_cast<RBVehicle*>(self);
    void* const owner = obj->field_138;
    if (Slot<BoolSlotFn>(owner, 0xbc)(owner)) {
        return false;
    }

    void* const first = reinterpret_cast<unsigned char*>(self) + 0x50;
    if (Slot<BoolSlotFn>(first, 0x48)(first)) {
        return false;
    }

    void* const holder = obj->field_13c;
    if (holder != nullptr && Slot<IntSlotFn>(holder, 0x4c)(holder) != 0) {
        const float value = At<float>(self, 0x154);
        if (!(value < Global<const float>(NFS_LOCATION_ADDRESS(kTwo)))) {
            return BodyCollisionRules::CanSleep(self);
        }
        return false;
    }

    return BodyCollisionRules::CanSleep(self);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069ab90, nfs::car::RBVehicle::ShouldSleep);
NFS_DIAGNOSTIC_CODE(0x0069ab90, nfs::car::RBVehicle::ShouldSleep);
