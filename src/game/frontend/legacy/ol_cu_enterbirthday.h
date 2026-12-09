#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// OL_CU_EnterBirthday, as its methods read it (vtable 0x0089C858, constructor
// 0x005214C0). Offsets are from the bodies at 0x00521540 and 0x005353F0; the
// size is not known (no allocation site read).
struct OL_CU_EnterBirthday {
    static unsigned NFS_THISCALL YearCeiling(void*);
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
    unsigned char pad_34[0x18];
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    void* field_58;
};

static_assert(offsetof(OL_CU_EnterBirthday, field_2c) == 0x2c);
static_assert(offsetof(OL_CU_EnterBirthday, field_30) == 0x30);
static_assert(offsetof(OL_CU_EnterBirthday, field_4c) == 0x4c);
static_assert(offsetof(OL_CU_EnterBirthday, field_50) == 0x50);
static_assert(offsetof(OL_CU_EnterBirthday, field_54) == 0x54);
static_assert(offsetof(OL_CU_EnterBirthday, field_58) == 0x58);

}  // namespace nfs::frontend
