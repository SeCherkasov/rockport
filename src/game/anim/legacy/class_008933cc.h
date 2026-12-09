#pragma once

#include <cstddef>

#include "core/original.h"

namespace nfs::anim {

// The class whose vtable is at 0x008933CC.
// It is written at +0 by 0x004457D0 (at 0x004457F3), 0x0044F160 (at 0x0044F1C8).
// Offsets are from the bodies at 0x0044F160, 0x004457D0;
// the size is not known.
struct Class_008933CC {
    static void* NFS_THISCALL Initialize(void* storage);
    static void* Create();
    static void NFS_THISCALL Destroy(void* storage);
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static unsigned ProcessBusted();
    static unsigned NFS_THISCALL BustedMessageEntry(Class_008933CC*, const void*)
        __attribute__((noipa, force_align_arg_pointer));

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    unsigned field_2c;
    unsigned char pad_30[0x8];
    unsigned field_38;
};

static_assert(offsetof(Class_008933CC, field_0) == 0x0);
static_assert(offsetof(Class_008933CC, field_8) == 0x8);
static_assert(offsetof(Class_008933CC, field_2c) == 0x2c);
static_assert(offsetof(Class_008933CC, field_38) == 0x38);

}  // namespace nfs::anim
