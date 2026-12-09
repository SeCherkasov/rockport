#pragma once

#include <cstddef>

namespace nfs::ai {

// The class whose vtable is at 0x00892D20, as its methods read it. The
// table: the instructions at 0x0043C0E7, 0x0043C152 carry it as an
// immediate; its slot 2 is 0x00418E20. Offsets are from the body at
// 0x00418E20; the size is not known.
struct Class_00892D20 {
    unsigned char pad_0[0x4];
    void* field_4;
    unsigned char pad_8[0xc];
    void* field_14;
};
static_assert(offsetof(Class_00892D20, field_4) == 0x4);
static_assert(offsetof(Class_00892D20, field_14) == 0x14);

}  // namespace nfs::ai
