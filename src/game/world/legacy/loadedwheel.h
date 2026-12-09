#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

struct LoadedWheelArguments;

// LoadedWheel, as its methods read it. Offsets are from the bodies at
// 0x00752940; the size is not known.
struct LoadedWheel {
    static LoadedWheel* NFS_THISCALL Construct(LoadedWheel*, void*, unsigned char);
    static LoadedWheel* ConstructIncoming(LoadedWheel*, const volatile LoadedWheelArguments*);
    unsigned char pad_0[0x8];
    int field_8;
    int field_c;
    int field_10;
    unsigned field_14;
    void* field_18;
    void* field_1c;
    unsigned char pad_20[0x14];
    unsigned field_34;
    unsigned char pad_38[0x3c];
    int field_74;
    int field_78;
};
static_assert(offsetof(LoadedWheel, field_8) == 0x8);
static_assert(offsetof(LoadedWheel, field_c) == 0xc);
static_assert(offsetof(LoadedWheel, field_10) == 0x10);
static_assert(offsetof(LoadedWheel, field_14) == 0x14);
static_assert(offsetof(LoadedWheel, field_18) == 0x18);
static_assert(offsetof(LoadedWheel, field_1c) == 0x1c);
static_assert(offsetof(LoadedWheel, field_34) == 0x34);
static_assert(offsetof(LoadedWheel, field_74) == 0x74);
static_assert(offsetof(LoadedWheel, field_78) == 0x78);

}  // namespace nfs::world
