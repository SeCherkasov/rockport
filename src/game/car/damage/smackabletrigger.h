#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::car {

// SmackableTrigger, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// Native scalar deletion releases eight bytes; Move/Destroy prove +4.
struct SmackableTrigger {
    // 667E70: five physical stack words; the final home is reused for cleanup.
    static SmackableTrigger* Construct(SmackableTrigger* self, unsigned value,
        unsigned mode, const float* matrix, const float* extent, unsigned flags);
    static SmackableTrigger* NFS_THISCALL ConstructEntry(SmackableTrigger* self,
        unsigned value, unsigned mode, const float* matrix, const float* extent,
        unsigned flags) __attribute__((naked, noipa));

    // Native scalar deletion borrows the flags byte until after destruction.
    static void* NFS_THISCALL Delete(void* self, unsigned flags)
        __attribute__((naked, noipa));

    void* field_0;
    void* field_4;

    unsigned Enable() __attribute__((noipa));
    unsigned Disable() __attribute__((noipa));
    unsigned Move(const float*, const float*, unsigned) __attribute__((noipa));
    unsigned Destroy() __attribute__((noipa));
    static unsigned NFS_THISCALL EnableEntry(SmackableTrigger*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL DisableEntry(SmackableTrigger*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL DestroyEntry(SmackableTrigger*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL MoveEntry(SmackableTrigger*, const float*, const float*, unsigned)
        __attribute__((naked, noipa));

private:
    struct Construction;
    static SmackableTrigger* ConstructIncoming(SmackableTrigger* self,
        volatile unsigned* arguments) __attribute__((noipa, force_align_arg_pointer));
    static unsigned MoveIncoming(SmackableTrigger*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void* DeleteIncoming(SmackableTrigger*, const volatile unsigned char*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(SmackableTrigger, field_0) == 0x0);
static_assert(offsetof(SmackableTrigger, field_4) == 0x4);
static_assert(sizeof(SmackableTrigger) == 8);

}  // namespace nfs::car
