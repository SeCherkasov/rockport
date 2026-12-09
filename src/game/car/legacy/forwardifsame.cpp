#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/legacy/class_008acb9c.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// ForwardIfSame, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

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

}  // namespace

// 0x0069B630, 64 bytes, thiscall, two stack arguments, `ret 0x8`;
// vtable_008ACA48[86].
//
// A notification that is only forwarded when it names the thing this object
// is already holding -- the first argument against this+0x1A4. The forward
// goes to 0x0069B430 on the object eight bytes below this one, which is the
// same object seen through its other base.
//
// The answer is the byte al: true whenever the names matched, whether or not
// anything was forwarded.
bool NFS_THISCALL ForwardIfSame_69b630(void* self, void* subject,
                                       void* argument) {
    auto* const obj = static_cast<Class_008ACB9C*>(self);
    if (subject != obj->field_1a4) {
        return false;
    }

    void* const holder = obj->field_19c;
    if (holder != nullptr && Slot<BoolSlotFn>(holder, 0x88)(holder)) {
        void* const below = static_cast<unsigned char*>(self) - 0x08;
        ::nfs::CodeAt<void NFS_THISCALL(void*, void*)>(0x0069b430u)(below, argument);
    }
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069b630, nfs::car::ForwardIfSame_69b630);
NFS_DIAGNOSTIC_CODE(0x0069b630, nfs::car::ForwardIfSame_69b630);
