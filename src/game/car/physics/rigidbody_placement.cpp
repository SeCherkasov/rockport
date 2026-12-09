#include "game/car/physics/rigidbody.h"
#include "game/world/collision/wcollider.h"
#include "core/hook.h"

// 0x006A6FB0, 148 bytes, `ret 0x8` -- thiscall with two stack arguments.
//
// Slot 80 of vtable_008A9770 and slot 90 of vtable_008AC2C0, reached from
// 0x006A77A0 and 0x006A77D0. It clears the record the object points at through
// +0x30, seeds it with the three-word vector the second argument holds, and
// hands the first argument on to slot 0x70 of the object's own vtable.
//
// The record is `*(self->_30)` -- two dereferences, not one -- and the
// original reads it twice: once at the top and once again at 0x006A701E,
// after the vtable call that sits between them. Reading it once and keeping
// it would be a different body, because that call is free to move the object.
//
// The flag byte at +0x1C is worked over three times: bit 1 cleared, and bit 6
// either set or cleared depending on whether +0xC0 of the object equals one.
// Then the pair of bytes at +0x1C..+0x1D is copied over +0x1E..+0x1F -- a
// 16-bit `mov`, the "current becomes previous" shadow.
//
// That copy is why it goes through __builtin_memcpy rather than through a
// `unsigned short` field. The byte stores above and a half-word load at the
// same address are two types at one place, which at -O3 lets GCC assume the
// load cannot see the stores and hoist it above them -- and then the shadow
// would be missing bit 6. memcpy is a copy of the object's bytes rather than
// an access through a type, so every store above it has to be visible. Same
// bits, same instruction; only the compiler's licence changes. This is the
// rule core/field.h's StoreWord exists for, in the width it does not cover.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn>(table[offset / 4]);
}

using TakeFn = void NFS_THISCALL (*)(void*, void*);

}  // namespace

// Native callers supply the motion interface at full RigidBody +0x48.
// Keep the pre-callback record and the later double-dereference distinct.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL RigidBody::PlaceObjectFromMotion(void* self, void* subject,
                                     const unsigned* vector) {
    // `this` is +0x48 into the full object (the base whose table
    // the constructor lays there); the fields are counted from the start.
    auto* const rigidBody = reinterpret_cast<::nfs::car::RigidBody*>(
        static_cast<char*>(self) - 0x48);
    void* const record = At<void*>(At<void*>(self, 0x30), 0x0);

    At<unsigned char>(record, 0x5d) = 0;
    Slot<TakeFn>(self, 0x70)(self, subject);

    At<unsigned char>(record, 0x1c) &= 0xfdu;

    At<unsigned>(record, 0x50) = 0u;
    At<unsigned>(record, 0x54) = 0u;
    At<unsigned>(record, 0x58) = 0u;
    At<unsigned>(record, 0x60) = 0u;
    At<unsigned>(record, 0x64) = 0u;
    At<unsigned>(record, 0x68) = 0u;
    At<unsigned>(record, 0x20) = 0u;
    At<unsigned>(record, 0x24) = 0u;
    At<unsigned>(record, 0x28) = 0u;
    At<unsigned>(record, 0x30) = 0u;
    At<unsigned>(record, 0x34) = 0u;
    At<unsigned>(record, 0x38) = 0u;

    // Three plain `mov`s in the original, so three words rather than a copy
    // primitive: nothing here goes through the coprocessor.
    At<unsigned>(record, 0x10) = vector[0];
    At<unsigned>(record, 0x14) = vector[1];
    At<unsigned>(record, 0x18) = vector[2];

    At<unsigned char>(record, 0x5c) = 0;

    if (rigidBody->field_108 == 1) {
        At<unsigned char>(record, 0x1c) |= 0x40u;
    } else {
        At<unsigned char>(record, 0x1c) &= 0xbfu;
    }

    // Read through +0x30 again, as the original does at 0x006A701E.
    void* const again = At<void*>(At<void*>(self, 0x30), 0x0);
    unsigned char shadow[2];
    __builtin_memcpy(shadow, static_cast<unsigned char*>(again) + 0x1c,
                     sizeof shadow);
    __builtin_memcpy(static_cast<unsigned char*>(again) + 0x1e, shadow,
                     sizeof shadow);

    static_cast<::nfs::world::WCollider*>(rigidBody->field_ec)->Clear();
    rigidBody->UpdateCollider();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a6fb0, nfs::car::RigidBody::PlaceObjectFromMotion);
NFS_DIAGNOSTIC_CODE(0x006a6fb0, nfs::car::RigidBody::PlaceObjectFromMotion);
