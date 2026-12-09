#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x00895C98, as its methods read it. Offsets
// are from the bodies at 0x004A8220, 0x004A8270; the size is not known (no
// constructor read). The words at +0x0C, +0x10 and +0x18 are read with
// different types by different methods of the table and stay At<> there.
struct Class_00895C98 {
    unsigned char pad_0[0x14];
    unsigned field_14;
    unsigned char pad_18[0x1];
    unsigned char field_19;
};
static_assert(offsetof(Class_00895C98, field_14) == 0x14);
static_assert(offsetof(Class_00895C98, field_19) == 0x19);

}  // namespace nfs::anim
