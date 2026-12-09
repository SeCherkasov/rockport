#pragma once

#include <cstddef>

namespace nfs::ai {

// The class whose vtable is at 0x00892B20, as its methods read it. The
// table: the constructor 0x00435400 stores it at +0x0 (0x00435409); its
// slot 2 is 0x0040A6D0, 3 is 0x0042B040. Offsets are from the body at
// 0x00435400; the size is not known.
struct Class_00892B20 {
    unsigned field_0;
    unsigned field_4;
    unsigned char pad_8[0x4];
    void* field_c;
    unsigned field_10;
    void* field_14;
};
static_assert(offsetof(Class_00892B20, field_0) == 0x0);
static_assert(offsetof(Class_00892B20, field_4) == 0x4);
static_assert(offsetof(Class_00892B20, field_c) == 0xc);
static_assert(offsetof(Class_00892B20, field_10) == 0x10);
static_assert(offsetof(Class_00892B20, field_14) == 0x14);

}  // namespace nfs::ai
