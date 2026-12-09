#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::attrib {

// Behavior, as its methods read it. Offsets are from the bodies at
// 0x006717F0; `this` is the object itself in each. The component starts at +0x48.
struct Behavior {
    static void* NFS_THISCALL ConstructEntry(void* storage, void* description, unsigned kind);
    static void* ConstructIncoming(void* storage, volatile unsigned* arguments);
    static void* NFS_THISCALL ReleaseBaseEntry(void* storage);
    // Scalar deletion returns this same pointer; pool extent is the native 0x48.
    static Behavior* NFS_THISCALL DeletePooled(Behavior* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    // Borrow the original caller's flag byte through the entire destruction.
    static Behavior* ReleasePooled(Behavior* self, const volatile unsigned char& flags)
        __attribute__((noipa, force_align_arg_pointer));

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x21];
    unsigned char field_2d;
    unsigned char pad_2e[0x2];
    union { void* field_30; void* volatile sourceOwner; };
    union { void* field_34; void* volatile sourceInterface; };
    union { unsigned field_38; unsigned volatile matchingValue; };
    union { unsigned field_3c; unsigned volatile descriptionValue; };
    union { unsigned field_40; unsigned volatile matchedIndex; };
    unsigned field_44;

private:
    struct Construction;
};
static_assert(offsetof(Behavior, field_0) == 0x0);
static_assert(offsetof(Behavior, field_8) == 0x8);
static_assert(offsetof(Behavior, field_2d) == 0x2d);
static_assert(offsetof(Behavior, field_30) == 0x30);
static_assert(offsetof(Behavior, field_34) == 0x34);
static_assert(offsetof(Behavior, field_38) == 0x38);
static_assert(offsetof(Behavior, field_3c) == 0x3c);
static_assert(offsetof(Behavior, field_40) == 0x40);
static_assert(offsetof(Behavior, field_44) == 0x44);

}  // namespace nfs::attrib
