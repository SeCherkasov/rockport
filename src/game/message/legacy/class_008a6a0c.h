#pragma once

#include <cstddef>

namespace nfs::message {

// The class whose vtable is at 0x008A6A0C, as its methods read it. The
// constructor 0x0062BA50 stores the table at +0 (at 0x0062BA60). Offsets are
// from the body at 0x0062BA50 (this-flow attribution); the size is not known
// (no allocation site read).
struct Class_008A6A0C {
    unsigned field_0;
    unsigned field_4;
    unsigned char pad_8[0x4];
    unsigned field_c;
};
static_assert(offsetof(Class_008A6A0C, field_0) == 0x0);
static_assert(offsetof(Class_008A6A0C, field_4) == 0x4);
static_assert(offsetof(Class_008A6A0C, field_c) == 0xc);

}  // namespace nfs::message
