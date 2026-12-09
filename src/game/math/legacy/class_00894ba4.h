#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::math {

// The class whose vtable is at 0x00894BA4 (stored in [this] at 0x0046F396 and
// 0x0046F697). Offsets are from the body at 0x00478C40: a count byte at +0x6,
// a pointer to 16-byte points at +0x8, a sum at +0x10 and a mean at +0x20.
// The deleting entry returns exactly 0x30 bytes to FastMem.
// Further offsets are from the body at 0x0046F690.
struct Class_00894BA4 {
    void Destroy();
    static void NFS_THISCALL DestroyEntry(Class_00894BA4*);
    static Class_00894BA4* NFS_THISCALL DeleteEntry(Class_00894BA4*, unsigned)
        __attribute__((naked, noipa));

    unsigned field_0;
    unsigned char pad_4[0x2];
    unsigned char field_6;
    unsigned char pad_7[0x1];
    const char* field_8;
    unsigned char pad_c[0x4];
    float field_10;
    float field_14;
    float field_18;
    unsigned char pad_1c[0x4];
    float field_20;
    float field_24;
    float field_28;
    unsigned char unk_2c[4];

private:
    static Class_00894BA4* DeleteIncoming(Class_00894BA4*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};

static_assert(offsetof(Class_00894BA4, field_0) == 0x0);
static_assert(offsetof(Class_00894BA4, field_6) == 0x6);
static_assert(offsetof(Class_00894BA4, field_8) == 0x8);
static_assert(offsetof(Class_00894BA4, field_10) == 0x10);
static_assert(offsetof(Class_00894BA4, field_14) == 0x14);
static_assert(offsetof(Class_00894BA4, field_18) == 0x18);
static_assert(offsetof(Class_00894BA4, field_20) == 0x20);
static_assert(offsetof(Class_00894BA4, field_24) == 0x24);
static_assert(offsetof(Class_00894BA4, field_28) == 0x28);
static_assert(sizeof(Class_00894BA4) == 0x30);

}  // namespace nfs::math
