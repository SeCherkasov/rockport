#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

struct LoadedPartArguments;

// LoadedCar, as its methods read it. Offsets are from the bodies at
// 0x007483E0, 0x00752B60; the size is not known (no allocation-site witness).
struct LoadedCar {
    static LoadedCar* NFS_THISCALL Construct(LoadedCar*, void*, void*, void*);
    static LoadedCar* ConstructIncoming(LoadedCar*, const volatile LoadedPartArguments*);
    unsigned char pad_0[0x8];
    void* field_8;
    void* field_c;
    // 0x7483F7 stores argument bits;0x752B8B/0x752BD2 test the DWORD.
    unsigned field_10;
    void* field_14;
    unsigned field_18;
    unsigned field_1c;
};

static_assert(offsetof(LoadedCar, field_8) == 0x8);
static_assert(offsetof(LoadedCar, field_c) == 0xc);
static_assert(offsetof(LoadedCar, field_10) == 0x10);
static_assert(offsetof(LoadedCar, field_14) == 0x14);
static_assert(offsetof(LoadedCar, field_18) == 0x18);
static_assert(offsetof(LoadedCar, field_1c) == 0x1c);

}  // namespace nfs::world
