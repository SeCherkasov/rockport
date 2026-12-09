#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

struct LoadedPartArguments;

// LoadedSkin, as its methods read it. Offsets are from the bodies at
// 0x00748380; the size is not known (no allocation site read).
struct LoadedSkin {
    static LoadedSkin* NFS_THISCALL Construct(LoadedSkin*, void*, void*, void*);
    static LoadedSkin* ConstructIncoming(LoadedSkin*, const volatile LoadedPartArguments*);
    unsigned char pad_0[0x8];
    void* field_8;
    unsigned char field_c;
    unsigned char field_d;
    unsigned char field_e;
    unsigned char pad_f[0x1];
    void* field_10;
    void* field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned char pad_24[0x15c];
    unsigned field_180;
};

static_assert(offsetof(LoadedSkin, field_8) == 0x8);
static_assert(offsetof(LoadedSkin, field_c) == 0xc);
static_assert(offsetof(LoadedSkin, field_d) == 0xd);
static_assert(offsetof(LoadedSkin, field_e) == 0xe);
static_assert(offsetof(LoadedSkin, field_10) == 0x10);
static_assert(offsetof(LoadedSkin, field_14) == 0x14);
static_assert(offsetof(LoadedSkin, field_18) == 0x18);
static_assert(offsetof(LoadedSkin, field_1c) == 0x1c);
static_assert(offsetof(LoadedSkin, field_20) == 0x20);
static_assert(offsetof(LoadedSkin, field_180) == 0x180);

}  // namespace nfs::world
