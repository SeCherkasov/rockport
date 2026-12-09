#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::world {

// ParameterAccessor, as its methods read it. Offsets are from the bodies at
// 0x0074B640, 0x00758600 and full constructor 0x0075E850.
// +0x10 is the raw hash word, also tested as a DWORD. The size is not known.
struct ParameterAccessor {
    static void NFS_THISCALL ClearCapturedData(ParameterAccessor*);
    void* field_0;
    void* field_4;
    void* field_8;
    void* field_c;
    unsigned field_10_bits;
    const void* field_14;
    int field_18;
};
static_assert(offsetof(ParameterAccessor, field_0) == 0x0);
static_assert(offsetof(ParameterAccessor, field_4) == 0x4);
static_assert(offsetof(ParameterAccessor, field_8) == 0x8);
static_assert(offsetof(ParameterAccessor, field_c) == 0xc);
static_assert(offsetof(ParameterAccessor, field_10_bits) == 0x10);
static_assert(offsetof(ParameterAccessor, field_14) == 0x14);
static_assert(offsetof(ParameterAccessor, field_18) == 0x18);

void ReleaseAutoParameterAccessors();
void NFS_THISCALL Destroy_75a650(void* self);

}  // namespace nfs::world
