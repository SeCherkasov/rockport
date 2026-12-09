#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008ACB9C, as its methods read it. The
// table: the instructions at 0x006B7E39, 0x006B80EE carry it as an
// immediate; its slot 1 is 0x0069B630. Offsets are from the body at
// 0x0069B630; the size is not known.
struct Class_008ACB9C {
    unsigned char pad_0[0x19c];
    void* field_19c;
    unsigned char pad_1a0[0x4];
    void* field_1a4;
};
static_assert(offsetof(Class_008ACB9C, field_19c) == 0x19c);
static_assert(offsetof(Class_008ACB9C, field_1a4) == 0x1a4);

}  // namespace nfs::car
